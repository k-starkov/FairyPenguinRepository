
/************************************************************
   ABSTRACT: MessageController.cpp

   DESCRIPTION:

   This file handles the WebSocket messaging system for the
   Fairy Penguin social networking application.

   It allows logged-in users to send private messages to
   their accepted friends and saves messages in MySQL.

*************************************************************
   RESPONSIBILITIES:

       registerRoutes() - Registers the messaging routes.

       CROW_ROUTE(/homePage.html) - Displays the homepage
                                   after login.

       CROW_ROUTE(/api/current-user) - Gets the logged-in
                                       user's ID.

       CROW_ROUTE(/api/friends) - Gets the accepted friends
                                  of the logged-in user.

       CROW_WEBSOCKET_ROUTE(/ws/messages) - Creates the
                                           messaging connection.

       onaccept() - Checks the login session and stores
                    the logged-in user's ID.

       onopen() - Adds the connected user to the list.

       onmessage() - Checks friendship, saves messages
                     in MySQL, and delivers them only
                     to the sender and receiver.

       onclose() - Removes the disconnected user.

*************************************************************
   REVISION HISTORY ABSTRACT

   PROGRAMMER: Rishi Kathram
   08NOV2026: Created the WebSocket messaging controller.
              Added sending and receiving messages.
              Added the homepage route.
              Added a login session check for WebSocket
              connections.
              Added an API to retrieve accepted friends
              from the MySQL database.

   09NOV2026: Added private messaging between accepted
              friends and MySQL message storage.
              Added the current-user API.


   11NOV2026: Updated Messaging authentication to use
              the homemade SessionManager instead of
              Crow SessionMiddleware.
              Updated registerRoutes() for crow::SimpleApp.
              Removed the duplicate homepage route.

   11NOV2026:  Added an authenticated message history API.
               Checks accepted friendships before loading
               previous messages from MySQL. 

    

   22NOV2026:   Added Delete Chat for Me functionality.
                Added an API route to record deleted chats.
                Updated message history retrieval to hide
                deleted messages for the logged-in user only.
                Preserved messages and media for the other user.


*************************************************************/

#include "auth/SessionManager.hpp"
#include "MessageController.hpp"
#include "database/Database.hpp"
#include "models/Media.hpp"
#include "storage/MediaStorage.hpp"
#include <filesystem>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <iostream>
#include <algorithm>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <string>
#include <stdexcept>
#include <vector>

// Keep track of logged-in WebSocket users
static std::unordered_map<
    int, std::unordered_set<crow::websocket::connection*>
> connectedUsers;

static std::mutex usersMutex;


void MessageController::registerRoutes(crow::SimpleApp& app) {
    // Allow only message participants to view private images
    CROW_ROUTE(app, "/api/messages/media/<string>/<string>")
    .methods(crow::HTTPMethod::GET)
    ([](const crow::request& req,
        const std::string& userFolder,
        const std::string& filename) {

        int userID = SessionManager::getLoggedInUserID(req);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        // Reject unsafe file paths
        if (userFolder.rfind("user_", 0) != 0 ||
            userFolder.find("..") != std::string::npos ||
            filename.find("..") != std::string::npos ||
            userFolder.find('/') != std::string::npos ||
            filename.find('/') != std::string::npos ||
            userFolder.find('\\') != std::string::npos ||
            filename.find('\\') != std::string::npos) {
            return crow::response(400, "Invalid media path.");
        }

        std::string mediaURL =
            "/uploads/messages/" + userFolder + "/" + filename;

        try {
            Database db;
            auto connection = db.getConnection();

            // Verify that the user belongs to this conversation
            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(
                    "SELECT 1 FROM message_media mm "
                    "JOIN messages m ON mm.messageID = m.messageID "
                    "WHERE mm.mediaURL = ? "
                    "AND (m.senderID = ? OR m.receiverID = ?) "
                    "LIMIT 1"
                )
            );

            statement->setString(1, mediaURL);
            statement->setInt(2, userID);
            statement->setInt(3, userID);

            std::unique_ptr<sql::ResultSet> result(
                statement->executeQuery()
            );

            if (!result->next()) {
                return crow::response(403, "Access denied.");
            }

            std::string filePath = mediaURL.substr(1);

            if (!std::filesystem::exists(filePath) ||
                !std::filesystem::is_regular_file(filePath)) {
                return crow::response(404, "Image not found.");
            }

            crow::response res;
            res.set_static_file_info(filePath);
            return res;

        } catch (const sql::SQLException& e) {
            std::cerr << "Private media access error: "
                      << e.what() << std::endl;

            return crow::response(500, "Database error.");
        }
    });
    // Upload an image in a private message    
    CROW_ROUTE(app, "/api/messages/upload")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {

        int senderID = SessionManager::getLoggedInUserID(req);

        if (senderID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        // Read the uploaded form data
        crow::multipart::message msg(req);

        int receiverID = 0;
        bool hasReceiver = false;
        bool hasImage = false;
        const crow::multipart::part* imagePart = nullptr;

        for (const auto& part : msg.parts) {
            auto header = part.get_header_object("Content-Disposition");

            if (!header.params.count("name")) {
                continue;
            }

            std::string fieldName = header.params.at("name");

            if (fieldName == "receiverID") {
                try {
                    size_t used = 0;
                    receiverID = std::stoi(part.body, &used);

                    if (used != part.body.size()) {
                        return crow::response(400, "Invalid receiver ID.");
                    }

                    hasReceiver = true;
                } catch (...) {
                    return crow::response(400, "Invalid receiver ID.");
                }
            }

if (fieldName == "media" && !part.body.empty()) {

    // Maximum image size: 5 MB
    if (part.body.size() > 5 * 1024 * 1024) {
        return crow::response(413, "Image is too large. Maximum 5 MB.");
    }

    // Check image type
    auto typeHeader = part.get_header_object("Content-Type").value;

    if (typeHeader != "image/png" &&
        typeHeader != "image/jpeg") {
        return crow::response(400, "Only PNG and JPEG images are allowed.");
    }

    hasImage = true;
    imagePart = &part;
}
        }

        if (!hasReceiver || receiverID <= 0 || receiverID == senderID) {
            return crow::response(400, "Invalid receiver.");
        }

        if (!hasImage) {
            return crow::response(400, "Please select an image.");
        }

        // Check whether the receiver is an accepted friend
        try {
            Database db;
            auto connection = db.getConnection();

            std::unique_ptr<sql::PreparedStatement> checkFriend(
                connection->prepareStatement(
                    "SELECT 1 FROM friendships "
                    "WHERE userID_lower = ? "
                    "AND userID_higher = ? "
                    "AND status = 'accepted'"
                )
            );

            checkFriend->setInt(1, std::min(senderID, receiverID));
            checkFriend->setInt(2, std::max(senderID, receiverID));

            std::unique_ptr<sql::ResultSet> friendship(
                checkFriend->executeQuery()
            );

            if (!friendship->next()) {
                return crow::response(403, "Not an accepted friend.");
            }

        } catch (const sql::SQLException& e) {
            std::cerr << "Image upload friendship check error: "
                      << e.what() << std::endl;

            return crow::response(500, "Database error.");
        }

        // Save the uploaded image 
        SavedMediaResult savedImage =
            MediaStorage::saveFile(*imagePart, "messages", senderID);

        if (!savedImage.success) {
            return crow::response(400, savedImage.errorMessage);
        }

        // Save the message and image information
        try {
            Database db;
            auto connection = db.getConnection();

            connection->setAutoCommit(false);

            try {
                // Create the message
                std::unique_ptr<sql::PreparedStatement> saveMessage(
                    connection->prepareStatement(
                        "INSERT INTO messages "
                        "(senderID, receiverID, content) "
                        "VALUES (?, ?, ?)"
                    )
                );

                saveMessage->setInt(1, senderID);
                saveMessage->setInt(2, receiverID);
                saveMessage->setString(3, "");
                saveMessage->executeUpdate();

                // Get the new message ID
                std::unique_ptr<sql::Statement> idStatement(
                    connection->createStatement()
                );

                std::unique_ptr<sql::ResultSet> idResult(
                    idStatement->executeQuery(
                        "SELECT LAST_INSERT_ID() AS messageID"
                    )
                );

                if (!idResult->next()) {
                    throw std::runtime_error("Could not get message ID.");
                }

                int messageID = idResult->getInt("messageID");

                // Link the image to the message
                std::unique_ptr<sql::PreparedStatement> saveMedia(
                    connection->prepareStatement(
                        "INSERT INTO message_media "
                        "(messageID, media_type, mediaURL) "
                        "VALUES (?, ?, ?)"
                    )
                );

                saveMedia->setInt(1, messageID);
                saveMedia->setString(2, savedImage.contentType);
                saveMedia->setString(3, savedImage.mediaURL);
                saveMedia->executeUpdate();

                connection->commit();

                crow::json::wvalue result;
                result["success"] = true;
                result["messageID"] = messageID;
                result["senderID"] = senderID;
                result["receiverID"] = receiverID;
                result["content"] = "";
                result["mediaURL"] =
                    "/api/messages/media/" +
                    savedImage.mediaURL.substr(
                        std::string("/uploads/messages/").size()
                    );
            // Send the image to the receiver in real time
            std::string response = result.dump();

{
                    std::lock_guard<std::mutex> lock(usersMutex);

                    auto it = connectedUsers.find(receiverID);

                    if (it != connectedUsers.end()) {
                        for (auto* user : it->second) {
                        user->send_text(response);
        }
    }
}
                

                
            return crow::response(201, result);

            } catch (...) {
                connection->rollback();
                throw;
            }

        } catch (const std::exception& e) {
            MediaStorage::deleteFile(savedImage.mediaURL);

            std::cerr << "Image message save error: "
                      << e.what() << std::endl;

            return crow::response(500, "Could not save image message.");
        }
    });


    

    // Get the currently logged-in user
    CROW_ROUTE(app, "/api/current-user")
    .methods(crow::HTTPMethod::GET)
    

        ([](const crow::request& req) {
            int userID = SessionManager::getLoggedInUserID(req);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        crow::json::wvalue result;
        result["userID"] = userID;

        return crow::response(200, result);
    });

    // Load accepted friends from MySQL
    CROW_ROUTE(app, "/api/friends")
    .methods(crow::HTTPMethod::GET)

         ([](const crow::request& req) {
            int userID = SessionManager::getLoggedInUserID(req);

        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        try {
            Database db;
            auto connection = db.getConnection();

            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(
                    "SELECT u.userID, u.given_name, u.surname "
                    "FROM friendships f "
                    "JOIN user_profile u ON u.userID = "
                    "CASE WHEN f.userID_lower = ? "
                    "THEN f.userID_higher ELSE f.userID_lower END "
                    "WHERE (f.userID_lower = ? OR f.userID_higher = ?) "
                    "AND f.status = 'accepted'"
                )
            );

            statement->setInt(1, userID);
            statement->setInt(2, userID);
            statement->setInt(3, userID);

            std::unique_ptr<sql::ResultSet> results(
                statement->executeQuery()
            );

            crow::json::wvalue friends = crow::json::wvalue::list();

            int index = 0;

            while (results->next()) {
                friends[index]["userID"] =
                    results->getInt("userID");

                friends[index]["given_name"] =
                    results->getString("given_name").asStdString();

                friends[index]["surname"] =
                    results->getString("surname").asStdString();

                index++;
            }

            return crow::response(200, friends);

        } catch (const sql::SQLException& e) {
            std::cerr << "Friends database error: "
                      << e.what() << std::endl;

            return crow::response(500, "Database error.");
        }
    });


    // Load previous messages between accepted friends
    CROW_ROUTE(app, "/api/messages/<int>")
    .methods(crow::HTTPMethod::GET)
    ([](const crow::request& req, int friendID) {

        int userID = SessionManager::getLoggedInUserID(req);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (friendID <= 0 || friendID == userID) {
            return crow::response(400, "Invalid friend.");
        }

        try {
            Database db;
            auto connection = db.getConnection();

            // Check accepted friendship
            std::unique_ptr<sql::PreparedStatement> checkFriend(
                connection->prepareStatement(
                    "SELECT 1 FROM friendships "
                    "WHERE userID_lower = ? "
                    "AND userID_higher = ? "
                    "AND status = 'accepted'"
                )
            );

            checkFriend->setInt(1, std::min(userID, friendID));
            checkFriend->setInt(2, std::max(userID, friendID));

            std::unique_ptr<sql::ResultSet> friendship(
                checkFriend->executeQuery()
            );

            if (!friendship->next()) {
                return crow::response(403, "Not an accepted friend.");
            }

            // Retrieve messages in chronological order
            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(
                    
                    "SELECT m.messageID, m.senderID, m.receiverID, m.content, m.is_deleted "
                    "FROM messages m "
                    "WHERE ((m.senderID = ? AND m.receiverID = ?) "
                    "OR (m.senderID = ? AND m.receiverID = ?)) "
                    "AND m.messageID > COALESCE(("
                    "SELECT dc.deleted_through_messageID "
                    "FROM deleted_chats dc "
                    "WHERE dc.userID = ? AND dc.friendID = ?"
                    "), 0) "
                    "ORDER BY m.messageID ASC"

                )
            );

            statement->setInt(1, userID);
            statement->setInt(2, friendID);
            statement->setInt(3, friendID);
            statement->setInt(4, userID);
            statement->setInt(5, userID);
            statement->setInt(6, friendID);

            std::unique_ptr<sql::ResultSet> results(
                statement->executeQuery()
            );

            crow::json::wvalue messages = crow::json::wvalue::list();

            int index = 0;

            while (results->next()) {
                messages[index]["messageID"] =
                    results->getInt("messageID");

                messages[index]["senderID"] =
                    results->getInt("senderID");

                messages[index]["receiverID"] =
                    results->getInt("receiverID");

                bool isDeleted = results->getBoolean("is_deleted");

messages[index]["is_deleted"] = isDeleted;

messages[index]["content"] =
    isDeleted
    ? "Message was deleted"
    : (results->isNull("content")
        ? ""
        : results->getString("content").asStdString());

// Load the image attached to this message

if (isDeleted) {
    index++;
    continue;
}
int messageID = results->getInt("messageID");

std::unique_ptr<sql::PreparedStatement> mediaStatement(
    connection->prepareStatement(
        "SELECT mediaURL FROM message_media "
        "WHERE messageID = ? LIMIT 1"
    )
);

mediaStatement->setInt(1, messageID);

std::unique_ptr<sql::ResultSet> mediaResult(
    mediaStatement->executeQuery()
);

if (mediaResult->next()) {
    std::string mediaURL =
        mediaResult->getString("mediaURL").asStdString();

    const std::string prefix = "/uploads/messages/";

    if (mediaURL.rfind(prefix, 0) == 0) {
        messages[index]["mediaURL"] =
            "/api/messages/media/" + mediaURL.substr(prefix.size());
    }
}

index++;
            }

            return crow::response(200, messages);

        } catch (const sql::SQLException& e) {
            std::cerr << "Message history database error: "
                      << e.what() << std::endl;

            return crow::response(500, "Database error.");
        }
    });

    
    // Delete chat for the logged-in user only.
    // Permanently remove messages hidden from BOTH users.
    CROW_ROUTE(app, "/api/messages/delete-chat/<int>")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, int friendID) {

        int userID = SessionManager::getLoggedInUserID(req);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (friendID <= 0 || friendID == userID) {
            return crow::response(400, "Invalid user.");
        }

        try {
            Database db;
            auto connection = db.getConnection();
            connection->setAutoCommit(false);

            std::vector<std::string> mediaFiles;

            try {
                // Lock the friendship row so simultaneous
                // delete requests are processed safely.
                std::unique_ptr<sql::PreparedStatement> checkFriend(
                    connection->prepareStatement(
                        "SELECT 1 FROM friendships "
                        "WHERE userID_lower = ? "
                        "AND userID_higher = ? "
                        "AND status = 'accepted' "
                        "FOR UPDATE"
                    )
                );

                checkFriend->setInt(1, std::min(userID, friendID));
                checkFriend->setInt(2, std::max(userID, friendID));

                std::unique_ptr<sql::ResultSet> friendship(
                    checkFriend->executeQuery()
                );

                if (!friendship->next()) {
                    connection->rollback();
                    return crow::response(
                        403, "Not an accepted friend."
                    );
                }

                // Save this user's deletion marker.
                std::unique_ptr<sql::PreparedStatement> saveMarker(
                    connection->prepareStatement(
                        "INSERT INTO deleted_chats "
                        "(userID, friendID, deleted_through_messageID) "
                        "SELECT ?, ?, COALESCE(MAX(messageID), 0) "
                        "FROM messages "
                        "WHERE (senderID = ? AND receiverID = ?) "
                        "OR (senderID = ? AND receiverID = ?) "
                        "ON DUPLICATE KEY UPDATE "
                        "deleted_through_messageID = GREATEST("
                        "deleted_through_messageID, "
                        "VALUES(deleted_through_messageID))"
                    )
                );

                saveMarker->setInt(1, userID);
                saveMarker->setInt(2, friendID);
                saveMarker->setInt(3, userID);
                saveMarker->setInt(4, friendID);
                saveMarker->setInt(5, friendID);
                saveMarker->setInt(6, userID);
                saveMarker->executeUpdate();

                // Find the deletion markers for both users.
                std::unique_ptr<sql::PreparedStatement> getMarkers(
                    connection->prepareStatement(
                        "SELECT userID, deleted_through_messageID "
                        "FROM deleted_chats "
                        "WHERE (userID = ? AND friendID = ?) "
                        "OR (userID = ? AND friendID = ?)"
                    )
                );

                getMarkers->setInt(1, userID);
                getMarkers->setInt(2, friendID);
                getMarkers->setInt(3, friendID);
                getMarkers->setInt(4, userID);

                std::unique_ptr<sql::ResultSet> markers(
                    getMarkers->executeQuery()
                );

                int myMarker = 0;
                int theirMarker = 0;
                bool myDeleted = false;
                bool theirDeleted = false;

                while (markers->next()) {
                    int markerUser = markers->getInt("userID");
                    int marker = markers->getInt(
                        "deleted_through_messageID"
                    );

                    if (markerUser == userID) {
                        myMarker = marker;
                        myDeleted = true;
                    } else {
                        theirMarker = marker;
                        theirDeleted = true;
                    }
                }

                if (myDeleted && theirDeleted) {
                    // Only messages hidden from both users
                    // are eligible for permanent deletion.
                    int cutoff = std::min(
                        myMarker, theirMarker
                    );

                    // Collect attached file paths before
                    // database records are deleted.
                    std::unique_ptr<sql::PreparedStatement> getMedia(
                        connection->prepareStatement(
                            "SELECT mm.mediaURL "
                            "FROM message_media mm "
                            "JOIN messages m "
                            "ON mm.messageID = m.messageID "
                            "WHERE ((m.senderID = ? AND m.receiverID = ?) "
                            "OR (m.senderID = ? AND m.receiverID = ?)) "
                            "AND m.messageID <= ?"
                        )
                    );

                    getMedia->setInt(1, userID);
                    getMedia->setInt(2, friendID);
                    getMedia->setInt(3, friendID);
                    getMedia->setInt(4, userID);
                    getMedia->setInt(5, cutoff);

                    std::unique_ptr<sql::ResultSet> media(
                        getMedia->executeQuery()
                    );

                    while (media->next()) {
                        mediaFiles.push_back(
                            media->getString("mediaURL").asStdString()
                        );
                    }

                    // Delete messages hidden from both users.
                    // MySQL cascades deletion to message_media.
                    std::unique_ptr<sql::PreparedStatement> deleteMessages(
                        connection->prepareStatement(
                            "DELETE FROM messages "
                            "WHERE ((senderID = ? AND receiverID = ?) "
                            "OR (senderID = ? AND receiverID = ?)) "
                            "AND messageID <= ?"
                        )
                    );

                    deleteMessages->setInt(1, userID);
                    deleteMessages->setInt(2, friendID);
                    deleteMessages->setInt(3, friendID);
                    deleteMessages->setInt(4, userID);
                    deleteMessages->setInt(5, cutoff);
                    deleteMessages->executeUpdate();
                }

                connection->commit();

            } catch (...) {
                connection->rollback();
                throw;
            }

            // Delete image files only after the database commits.
            for (const auto& mediaURL : mediaFiles) {
                if (!MediaStorage::deleteFile(mediaURL)) {
                    std::cerr
                        << "Could not remove message file: "
                        << mediaURL << std::endl;
                }
            }

            return crow::response(
                200, "Chat deleted for you."
            );

        } catch (const sql::SQLException& e) {
            std::cerr
                << "Delete chat database error: "
                << e.what() << std::endl;

            return crow::response(500, "Database error.");
        }
    });
        // Delete an individual message for both users
CROW_ROUTE(app, "/api/messages/delete-message/<int>")
.methods(crow::HTTPMethod::POST)
([](const crow::request& req, int messageID) {

    int userID = SessionManager::getLoggedInUserID(req);

    if (userID <= 0) {
        return crow::response(401, "Please log in first.");
    }

    if (messageID <= 0) {
        return crow::response(400, "Invalid message.");
    }

    try {
        Database db;
        auto connection = db.getConnection();

        connection->setAutoCommit(false);

        std::vector<std::string> mediaFiles;
        int receiverID = 0;

        try {
            // Check that the message belongs to the logged-in user
            std::unique_ptr<sql::PreparedStatement> checkMessage(
                connection->prepareStatement(
                    "SELECT receiverID FROM messages "
                    "WHERE messageID = ? AND senderID = ? "
                    "FOR UPDATE"
                )
            );

            checkMessage->setInt(1, messageID);
            checkMessage->setInt(2, userID);

            std::unique_ptr<sql::ResultSet> message(
                checkMessage->executeQuery()
            );

            if (!message->next()) {
                connection->rollback();
                return crow::response(404, "Message not found.");
            }

            receiverID = message->getInt("receiverID");

            // Get attached media files
            std::unique_ptr<sql::PreparedStatement> getMedia(
                connection->prepareStatement(
                    "SELECT mediaURL FROM message_media "
                    "WHERE messageID = ?"
                )
            );

            getMedia->setInt(1, messageID);

            std::unique_ptr<sql::ResultSet> media(
                getMedia->executeQuery()
            );

            while (media->next()) {
                mediaFiles.push_back(
                    media->getString("mediaURL").asStdString()
                );
            }

            // Remove media records
            std::unique_ptr<sql::PreparedStatement> deleteMedia(
                connection->prepareStatement(
                    "DELETE FROM message_media "
                    "WHERE messageID = ?"
                )
            );

            deleteMedia->setInt(1, messageID);
            deleteMedia->executeUpdate();

            // Mark the message as deleted
            std::unique_ptr<sql::PreparedStatement> deleteMessage(
                connection->prepareStatement(
                    "UPDATE messages "
                    "SET content = NULL, is_deleted = 1 "
                    "WHERE messageID = ? AND senderID = ?"
                )
            );

            deleteMessage->setInt(1, messageID);
            deleteMessage->setInt(2, userID);
            deleteMessage->executeUpdate();

            connection->commit();

        } catch (...) {
            connection->rollback();
            throw;
        }

        // Remove physical media files
        for (const auto& mediaURL : mediaFiles) {
            if (!MediaStorage::deleteFile(mediaURL)) {
                std::cerr << "Could not delete media file: "
                          << mediaURL << std::endl;
            }
        }

        // Notify both users
        crow::json::wvalue result;
        result["messageID"] = messageID;
        result["senderID"] = userID;
        result["receiverID"] = receiverID;
        result["content"] = "Message was deleted";
        result["is_deleted"] = true;

        std::string response = result.dump();

        {
            std::lock_guard<std::mutex> lock(usersMutex);

            for (int id : {userID, receiverID}) {
                auto it = connectedUsers.find(id);

                if (it != connectedUsers.end()) {
                    for (auto* user : it->second) {
                        user->send_text(response);
                    }
                }
            }
        }

        return crow::response(200, result);

    } catch (const std::exception& e) {
        std::cerr << "Message deletion error: "
                  << e.what() << std::endl;

        return crow::response(500, "Could not delete message.");
    }
});


  
    CROW_WEBSOCKET_ROUTE(app, "/ws/messages")

    // Check the login session
    .onaccept([](const crow::request& req, void** userData) {

    int userID = SessionManager::getLoggedInUserID(req);

    if (userID <= 0) {
        return false;
    }

    *userData = new int(userID);

    return true;
})

    // Add the connected user
    .onopen([](crow::websocket::connection& conn) {

        int* userID = static_cast<int*>(conn.userdata());

        if (userID == nullptr) {
            return;
        }

        std::lock_guard<std::mutex> lock(usersMutex);
        connectedUsers[*userID].insert(&conn);

        std::cout << "User connected: "
                  << *userID << std::endl;
    })

    // Receive a private message
    .onmessage([](crow::websocket::connection& conn,
                  const std::string& message,
                  bool is_binary) {

        if (is_binary || message.size() > 10000) {
            return;
        }

        int* userID = static_cast<int*>(conn.userdata());

        if (userID == nullptr) {
            return;
        }

        int senderID = *userID;

        
        auto data = crow::json::load(message);

        if (!data || !data.has("receiverID") ||
            !data.has("content")) {
            return;
        }

        int receiverID = 0;
        std::string content;

        try {
            receiverID = data["receiverID"].i();
            content = data["content"].s();
        } catch (...) {
            return;
        }

        if (receiverID <= 0 ||
            receiverID == senderID ||
            content.empty() ||
            content.size() > 5000) {
            return;
        }

        try {
            Database db;
            auto connection = db.getConnection();

            // Check that both users are accepted friends
            std::unique_ptr<sql::PreparedStatement> checkFriend(
                connection->prepareStatement(
                    "SELECT 1 FROM friendships "
                    "WHERE userID_lower = ? "
                    "AND userID_higher = ? "
                    "AND status = 'accepted'"
                )
            );

            checkFriend->setInt(
                1, std::min(senderID, receiverID)
            );

            checkFriend->setInt(
                2, std::max(senderID, receiverID)
            );

            std::unique_ptr<sql::ResultSet> friendship(
                checkFriend->executeQuery()
            );

            if (!friendship->next()) {
                conn.send_text(
                    R"({"error":"You can only message accepted friends."})"
                );
                return;
            }

            // Save the message in MySQL
            std::unique_ptr<sql::PreparedStatement> saveMessage(
                connection->prepareStatement(
                    "INSERT INTO messages "
                    "(senderID, receiverID, content) "
                    "VALUES (?, ?, ?)"
                )
            );

            saveMessage->setInt(1, senderID);
            saveMessage->setInt(2, receiverID);
            saveMessage->setString(3, content);
            saveMessage->executeUpdate();

            
std::unique_ptr<sql::Statement> idStatement(
    connection->createStatement()
);

std::unique_ptr<sql::ResultSet> idResult(
    idStatement->executeQuery(
        "SELECT LAST_INSERT_ID() AS messageID"
    )
);

if (!idResult->next()) {
    return;
}

int messageID = idResult->getInt("messageID");

            // Prepare the message response
            crow::json::wvalue result;
            result["messageID"] = messageID;
            result["senderID"] = senderID;
            result["receiverID"] = receiverID;
            result["content"] = content;

            std::string response = result.dump();

            // Deliver only to sender and receiver
            std::lock_guard<std::mutex> lock(usersMutex);

            for (int id : {senderID, receiverID}) {
                auto it = connectedUsers.find(id);

                if (it != connectedUsers.end()) {
                    for (auto* user : it->second) {
                        user->send_text(response);
                    }
                }
            }

        } catch (const sql::SQLException& e) {
            std::cerr << "Message database error: "
                      << e.what() << std::endl;

            conn.send_text(
                R"({"error":"Could not save message."})"
            );
        }
    })

    // Remove disconnected user
    .onclose([](crow::websocket::connection& conn,
                const std::string& reason,
                uint16_t code) {

        int* userID = static_cast<int*>(conn.userdata());

        if (userID == nullptr) {
            return;
        }

        {
            std::lock_guard<std::mutex> lock(usersMutex);

            auto it = connectedUsers.find(*userID);

            if (it != connectedUsers.end()) {
                it->second.erase(&conn);

                if (it->second.empty()) {
                    connectedUsers.erase(it);
                }
            }
        }

        delete userID;
        conn.userdata(nullptr);

        std::cout << "User disconnected"
                  << std::endl;
    });
}
