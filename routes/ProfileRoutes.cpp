/************************************************************
    ABSTRACT: ProfileRoutes.cpp

    DESCRIPTION:

    This implementation file contains the definitions for the users profile related routes.

*************************************************************
    RESPONSIBILITIES:
        createProfileBlueprint():       A Crow Blueprint function that creates a profile route blueprint.

        profileBlueprint("profile"):   A Crow Blueprint that holds all user profile related routes.

        ROUTE(/<int>):                  GET Route that gets a user's profile by user ID.

        ROUTE(/update_bio):             POST Route that lets a user update their bio.
                                        NOTE: Very cookie cutter at this point.

        ROUTE(/upload_profile_pic):     POST Route that uploads a user's profile picture
                                        and saves the image path in the MySQL database.

        Database:                       Connects to MySQL to update the user's
                                        profile picture using a prepared statement.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial ProfileRoutes.cpp implementation file
            Implemented CROW_BP_ROUTE's for user registration login, and profile.
            Added an route to upload a user bio.

PROGRAMMER: Kristofer Starkov
13NOV2026:  Updated route responses, removed crow::response from lambda parameter list and
            removed manual res.code/write/end(), replaced with return crow::response().
            Fixed a type in abstract->responsibility subsection.

PROGRAMMER: Mary Kemner
13NOV2026:  Added a route to upload a profile picture.

PROGRAMMER: Rishi Kathram
15NOV2026:  Fixed the profile picture upload route.
            Added a route to display uploaded profile pictures.
            Moved the database update logic to User.cpp
            using the updateProfilePicture() function.
            Removed unnecessary database includes.

PROGRAMMER: Rishi Kathram
15NOV2026:  Added a route to search for users by name.

PROGRAMMER: Mary Kemner
30NOV2026:  Added a route to upload a user's first and last name.

1DEC2026:   Added a route to remove a user's profile picture and default
            it back to initials.

*************************************************************/
#include <chrono>
#include "ProfileRoutes.hpp"
#include "models/User.hpp"
#include "database/Database.hpp"
#include "auth/SessionManager.hpp"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <algorithm>
#include <filesystem>
#include <fstream>


namespace fs = std::filesystem;

crow::Blueprint createProfileBlueprint() {
    crow::Blueprint profileBlueprint("profile");


            CROW_BP_ROUTE(profileBlueprint, "/pictures/<string>/<string>")
    ([](const std::string& userFolder, const std::string& filename) {
        if (userFolder.find("..") != std::string::npos ||
            filename.find("..") != std::string::npos ||
            userFolder.find('/') != std::string::npos ||
            filename.find('/') != std::string::npos ||
            userFolder.find('\\') != std::string::npos ||
            filename.find('\\') != std::string::npos) {
            return crow::response(400);
        }

        if (userFolder.rfind("user_", 0) != 0) {
            return crow::response(400);
        }

        crow::response res;
        res.set_static_file_info(
            "profile_pictures/" + userFolder + "/" + filename
        );
        return res;
    });

    CROW_BP_ROUTE(profileBlueprint, "/<int>").methods(crow::HTTPMethod::GET)
    ([](const crow::request& req, int userID) {
        User user = User::getUserByID(userID);

        if (user.getUserID() == 0) {
        return crow::response(404, "User not found.");
    }

        return crow::response(200, user.toJSON().dump());
});
    CROW_BP_ROUTE(profileBlueprint, "/update_bio").methods(crow::HTTPMethod::POST)([](const crow::request& req) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("userID") || !jsonData.has("user_bio")) {
            return crow::response(400, "Missing information.");
        }

        unsigned int userID = jsonData["userID"].u();
        std::string newBio = jsonData["user_bio"].s();

        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            return crow::response(404, "User not found.");
        }

        user.setUserBio(newBio);
        if (!user.saveToDatabase()) {
            return crow::response(500, "Failed to update bio in database.");
        }

        return crow::response(200, "Bio updated successfully.");
    });

    CROW_BP_ROUTE(profileBlueprint, "/update_user_name").methods(crow::HTTPMethod::POST)([](const crow::request& req) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("userID") || !jsonData.has("given_name") || !jsonData.has("surname")) {
            return crow::response(400, "Missing information.");
        }

        unsigned int userID = jsonData["userID"].u();
        std::string newGivenName = jsonData["given_name"].s();
        std::string newSurname = jsonData["surname"].s();

        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            return crow::response(404, "User not found.");
        }

        user.setGivenName(newGivenName);
        user.setSurname(newSurname);
        if (!user.saveToDatabase()) {
            return crow::response(500, "Failed to update name in database.");
        }

        return crow::response(200, "Name updated successfully.");
    });

    CROW_BP_ROUTE(profileBlueprint, "/upload_profile_pic").methods(crow::HTTPMethod::POST)([](const crow::request& req) {
        crow::multipart::message msg(req);
        auto userIterator = msg.part_map.find("userID");
        auto picIterator = msg.part_map.find("profile_picture");
        if (userIterator == msg.part_map.end() || picIterator == msg.part_map.end()) {
            return crow::response(400, "Missing information.");
        }

        unsigned int userID = 0;
        try {
            userID = std::stoul(userIterator->second.body);
        } catch (...) {
            return crow::response(400, "Invalid userID format.");
        }

        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            return crow::response(404, "User not found.");
        }

        std::string ext = ".png";
        auto contentTypeHeader = picIterator->second.get_header_object("Content-Type");
        if (contentTypeHeader.value == "image/jpeg" || contentTypeHeader.value == "image/jpg") {
            ext = ".jpg";
        } else if (contentTypeHeader.value == "image/webp") {
            ext = ".webp";
        }

        std::string uploadDirectory = "./profile_pictures/user_" + std::to_string(userID);
        fs::create_directories(uploadDirectory);

        auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();

        std::string filePath = uploadDirectory + "/pfp_" + std::to_string(timestamp) + ext;

        std::ofstream outFile(filePath, std::ios::binary);

        if (!outFile.is_open()) {
            return crow::response(500, "Failed to save image file to server.");
        }

        outFile.write(picIterator->second.body.data(), picIterator->second.body.size());
        outFile.close();

        user.setProfilePicture(filePath);

        if (!user.updateProfilePicture()) {
            fs::remove(filePath);
            return crow::response(500, "Database update failed.");
        }

        return crow::response(200, "Profile picture updated successfully.");
    });



    
    // Search users and return friendship status
    CROW_BP_ROUTE(profileBlueprint, "/search")
    .methods(crow::HTTPMethod::GET)
    ([](const crow::request& req) {

        int loggedInUserID =
            SessionManager::getLoggedInUserID(req);

        if (loggedInUserID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        const char* name = req.url_params.get("name");

        if (!name || std::string(name).empty()) {
            return crow::response(400, "Please enter a name.");
        }

        try {
            std::vector<User> users = User::searchUsers(name);

            Database db;
            auto connection = db.getConnection();

            crow::json::wvalue result =
                crow::json::wvalue::list();

            int index = 0;

            for (const auto& user : users) {

                unsigned int otherUserID = user.getUserID();

                if (otherUserID == loggedInUserID) {
                    continue;
                }

                std::string friendshipStatus = "none";

                std::unique_ptr<sql::PreparedStatement> statement(
                    connection->prepareStatement(
                        "SELECT status, requested_by FROM friendships "
                        "WHERE userID_lower = ? "
                        "AND userID_higher = ? LIMIT 1"
                    )
                );

                statement->setUInt(
                    1, std::min(
                        loggedInUserID,
                        static_cast<int>(otherUserID)
                    )
                );

                statement->setUInt(
                    2, std::max(
                        loggedInUserID,
                        static_cast<int>(otherUserID)
                    )
                );

                std::unique_ptr<sql::ResultSet> relationship(
                    statement->executeQuery()
                );

                if (relationship->next()) {

                    std::string status =
                        relationship->getString("status").asStdString();

                    unsigned int requestedBy =
                        relationship->getUInt("requested_by");

                    if (status == "accepted") {
                        friendshipStatus = "friends";
                    }
                    else if (status == "pending") {
                        friendshipStatus =
                            requestedBy ==
                            static_cast<unsigned int>(loggedInUserID)
                            ? "pending"
                            : "received";
                    }
                }

                result[index]["userID"] = otherUserID;
                result[index]["given_name"] = user.getGivenName();
                result[index]["surname"] = user.getSurname();
                result[index]["friendshipStatus"] = friendshipStatus;

                index++;
            }

            return crow::response(200, result);

        } catch (const std::exception& e) {
            std::cerr << "User search error: "
                      << e.what() << std::endl;

            return crow::response(500, "Search failed.");
        }
    });

    CROW_BP_ROUTE(profileBlueprint, "/remove_profile_pic").methods(crow::HTTPMethod::POST)([](const crow::request& req) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("userID")) {
            return crow::response(400, "Missing information.");
        }

        unsigned int userID = jsonData["userID"].u();

        // only the logged-in user can remove their own picture
        int loggedInUserID = SessionManager::getLoggedInUserID(req);
        if (loggedInUserID <= 0 || static_cast<unsigned int>(loggedInUserID) != userID) {
            return crow::response(401, "Please log in first.");
        }

        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            return crow::response(404, "User not found.");
        }

        std::string oldPath = user.getProfilePicture();

        user.setProfilePicture("");
        if (!user.updateProfilePicture()) {
            return crow::response(500, "Database update failed.");
        }

        // delete the old image file, but only if it is inside this user's own folder
        std::string expectedPrefix = "./profile_pictures/user_" + std::to_string(userID) + "/";
        if (oldPath.rfind(expectedPrefix, 0) == 0 && oldPath.find("..") == std::string::npos) {
            std::error_code ec;
            fs::remove(oldPath, ec);
        }

        return crow::response(200, "Profile picture removed successfully.");
    });


    return profileBlueprint;
}