
/************************************************************
   ABSTRACT: MessageController.cpp

   DESCRIPTION:

   This file handles the WebSocket messaging system for the
   Fairy Penguin social networking application.

   It allows logged-in users to send private messages to
   their accepted friends and saves messages in MySQL.

   It also loads saved chat history from the database.

*************************************************************
   RESPONSIBILITIES:

       registerRoutes() - Registers the messaging routes.

       CROW_ROUTE(/homePage.html) - Displays the homepage
                                   after login.

       CROW_ROUTE(/api/current-user) - Gets the logged-in
                                       user's ID.

       CROW_ROUTE(/api/friends) - Gets the accepted friends
                                  of the logged-in user.

       CROW_ROUTE(/api/messages) - Loads saved chat history
                                   for the selected friend.

       CROW_ROUTE(/api/messages/delete) - Clears a chat
                                         for the current user.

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
              Added chat history loading from MySQL.
              Updated history filtering to use message IDs.
              Added Delete Chat for Me API.

*************************************************************/

#include "MessageController.hpp"
#include "database/Database.hpp"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <algorithm>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <string>

static std::unordered_map<
    int, std::unordered_set<crow::websocket::connection*>
> connectedUsers;

static std::mutex usersMutex;

void MessageController::registerRoutes(crow::App<
    crow::CORSHandler,
    crow::CookieParser,
    crow::SessionMiddleware<crow::InMemoryStore>
>& app) {

    // Homepage route
    CROW_ROUTE(app, "/homePage.html")([]() {
        auto page = crow::mustache::load("homePage.html");
        return page.render();
    });

    // Get the currently logged-in user
    CROW_ROUTE(app, "/api/current-user")
    .methods(crow::HTTPMethod::GET)
    ([&app](const crow::request& req) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int userID = session.get("userID", 0);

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
    ([&app](const crow::request& req) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int userID = session.get("userID", 0);

        if (userID <= 0) {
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

            crow::json::wvalue friends =
                crow::json::wvalue::list();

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

    // Load saved chat history
    CROW_ROUTE(app, "/api/messages/<int>")
    .methods(crow::HTTPMethod::GET)
    ([&app](const crow::request& req, int friendID) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int userID = session.get("userID", 0);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (friendID <= 0 || friendID == userID) {
            return crow::response(400, "Invalid friend.");
        }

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

            checkFriend->setInt(
                1, std::min(userID, friendID)
            );

            checkFriend->setInt(
                2, std::max(userID, friendID)
            );

            std::unique_ptr<sql::ResultSet> friendship(
                checkFriend->executeQuery()
            );

            if (!friendship->next()) {
                return crow::response(
                    403, "Not an accepted friend."
                );
            }

            std::unique_ptr<sql::PreparedStatement> statement(
                connection->prepareStatement(
                    "SELECT m.messageID, m.senderID, "
                    "m.receiverID, m.content "
                    "FROM messages m "
                    "LEFT JOIN chat_deletions d "
                    "ON d.userID = ? AND d.friendID = ? "
                    "WHERE ((m.senderID = ? AND m.receiverID = ?) "
                    "OR (m.senderID = ? AND m.receiverID = ?)) "
                    "AND m.messageID > "
                    "COALESCE(d.last_deleted_messageID, 0) "
                    "ORDER BY m.messageID ASC"
                )
            );

            statement->setInt(1, userID);
            statement->setInt(2, friendID);
            statement->setInt(3, userID);
            statement->setInt(4, friendID);
            statement->setInt(5, friendID);
            statement->setInt(6, userID);

            std::unique_ptr<sql::ResultSet> results(
                statement->executeQuery()
            );

            crow::json::wvalue messages =
                crow::json::wvalue::list();

            int index = 0;

            while (results->next()) {
                messages[index]["messageID"] =
                    results->getInt("messageID");

                messages[index]["senderID"] =
                    results->getInt("senderID");

                messages[index]["receiverID"] =
                    results->getInt("receiverID");

                messages[index]["content"] =
                    results->getString("content").asStdString();

                index++;
            }

            return crow::response(200, messages);

        } catch (const sql::SQLException& e) {
            std::cerr << "Chat history error: "
                      << e.what() << std::endl;

            return crow::response(500, "Database error.");
        }
    });

    // Delete chat history for the logged-in user only
    CROW_ROUTE(app, "/api/messages/<int>/delete")
    .methods(crow::HTTPMethod::POST)
    ([&app](const crow::request& req, int friendID) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int userID = session.get("userID", 0);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (friendID <= 0 || friendID == userID) {
            return crow::response(400, "Invalid friend.");
        }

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

            checkFriend->setInt(
                1, std::min(userID, friendID)
            );

            checkFriend->setInt(
                2, std::max(userID, friendID)
            );

            std::unique_ptr<sql::ResultSet> friendship(
                checkFriend->executeQuery()
            );

            if (!friendship->next()) {
                return crow::response(
                    403, "Not an accepted friend."
                );
            }

            // Save a cutoff without deleting messages
            std::unique_ptr<sql::PreparedStatement> deleteChat(
                connection->prepareStatement(
                    "INSERT INTO chat_deletions "
                    "(userID, friendID, last_deleted_messageID) "
                    "SELECT ?, ?, COALESCE(MAX(messageID), 0) "
                    "FROM messages "
                    "WHERE (senderID = ? AND receiverID = ?) "
                    "OR (senderID = ? AND receiverID = ?) "
                    "ON DUPLICATE KEY UPDATE "
                    "last_deleted_messageID = GREATEST("
                    "last_deleted_messageID, "
                    "VALUES(last_deleted_messageID)), "
                    "deleted_at = CURRENT_TIMESTAMP(6)"
                )
            );

            deleteChat->setInt(1, userID);
            deleteChat->setInt(2, friendID);
            deleteChat->setInt(3, userID);
            deleteChat->setInt(4, friendID);
            deleteChat->setInt(5, friendID);
            deleteChat->setInt(6, userID);

            deleteChat->executeUpdate();

            crow::json::wvalue result;
            result["success"] = true;
            result["message"] = "Chat deleted for you only.";

            return crow::response(200, result);

        } catch (const sql::SQLException& e) {
            std::cerr << "Delete chat error: "
                      << e.what() << std::endl;

            return crow::response(500, "Database error.");
        }
    });

    // WebSocket route
    CROW_WEBSOCKET_ROUTE(app, "/ws/messages")

    .onaccept([&app](const crow::request& req, void** userData) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int userID = session.get("userID", 0);

        if (userID <= 0) {
            return false;
        }

        *userData = new int(userID);
        return true;
    })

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

            // Check accepted friendship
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

            // Save message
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

            // Get the saved message ID
            std::unique_ptr<sql::PreparedStatement> getMessageID(
                connection->prepareStatement(
                    "SELECT LAST_INSERT_ID() AS messageID"
                )
            );

            std::unique_ptr<sql::ResultSet> insertedID(
                getMessageID->executeQuery()
            );

            int messageID = 0;

            if (insertedID->next()) {
                messageID = insertedID->getInt("messageID");
            }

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
