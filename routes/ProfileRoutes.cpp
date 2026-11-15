/************************************************************
    ABSTRACT: ProfileRoutes.cpp
 
    DESCRIPTION:

    This implementation file contains the definitions for the users profile related routes.

*************************************************************
    RESPONSIBILITIES:
        createProfileBlueprint():       A Crow Blueprint function that creates a profile route blueprint.

        profileBlueprint("profilte"):   A Crow Blueprint that holds all user profile related routes.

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

PROGRAMMER: Mary Kemner
13NOV2026:  Added a route to upload a profile picture.

PROGRAMMER: Rishi Kathram
15NOV2026:  Fixed the profile picture upload route.
            Added database connection and prepared statement
            to update the user's profile picture path.

*************************************************************/
#include "ProfileRoutes.hpp"
#include "models/User.hpp"
#include <filesystem>
#include <fstream>
#include "database/Database.hpp"
#include <cppconn/prepared_statement.h>

namespace fs = std::filesystem;

crow::Blueprint createProfileBlueprint() {
    crow::Blueprint profileBlueprint("profile");

       CROW_BP_ROUTE(profileBlueprint, "/<int>").methods(crow::HTTPMethod::GET)([](const crow::request& req, crow::response& res, int userID) {
        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            res.code = 404;
            res.write("User not found.");
            res.end();
            return;
        }
        res.code = 200;
        res.write(user.toJSON().dump());
        res.end();
    });

    CROW_BP_ROUTE(profileBlueprint, "/update_bio").methods(crow::HTTPMethod::POST)([](const crow::request& req, crow::response& res) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("userID") || !jsonData.has("user_bio")) {
            res.code = 400;
            res.write("Missing information.");
            res.end();
            return;
        }

        unsigned int userID = jsonData["userID"].u();
        std::string newBio = jsonData["user_bio"].s();

        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            res.code = 404;
            res.write("User not found.");
            res.end();
            return;
        }

        user.setUserBio(newBio);
        if (!user.saveToDatabase()) {
            res.code = 500;
            res.write("Failed to update bio in database.");
            res.end();
            return;
        }

        res.code = 200;
        res.write("Bio updated successfully.");
        res.end();
    });

    CROW_BP_ROUTE(profileBlueprint, "/upload_profile_pic").methods(crow::HTTPMethod::POST)([](const crow::request& req, crow::response& res) {
        crow::multipart::message msg(req);
        auto userIterator = msg.part_map.find("userID");
        auto picIterator = msg.part_map.find("profile_picture");
        if (userIterator == msg.part_map.end() || picIterator == msg.part_map.end()) {
            res.code = 400;
            res.write("Missing information.");
            res.end();
            return;
        }

        unsigned int userID = 0;
        try {
            userID = std::stoul(userIterator->second.body);
        } catch (...) {
            res.code = 400;
            res.write("Invalid userID format.");
            res.end();
            return;
        }

        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            res.code = 404;
            res.write("User not found.");
            res.end();
            return;
        }

        std::string ext = ".png";
        auto contentTypeHeader = picIterator->second.get_header_object("Content-Type");
        if (contentTypeHeader.value == "image/jpeg" || contentTypeHeader.value == "image/jpg") {
            ext = ".jpg";
        } else if (contentTypeHeader.value == "image/webp") {
            ext = ".webp";
        }

        std::string uploadDirectory = "./profile_pictures";
        fs::create_directories(uploadDirectory);
        std::string filePath = uploadDirectory + "/user_" + std::to_string(userID) + "_" + "pfp" + ext;

        std::ofstream outFile(filePath, std::ios::binary);
        if (!outFile.is_open()) {
            res.code = 500;
            res.write("Failed to save image file to server.");
            res.end();
            return;
        }
        outFile.write(picIterator->second.body.data(), picIterator->second.body.size());
        outFile.close();

        
        try {
            Database db;
            auto conn = db.getConnection();

            auto stmt = conn->prepareStatement(
                "UPDATE user_profile SET profile_picture = ? WHERE userID = ?"
            );

            stmt->setString(1, filePath);
            stmt->setUInt(2, userID);
            stmt->executeUpdate();

            delete stmt;

        } catch (const sql::SQLException& e) {
            fs::remove(filePath);
            res.code = 500;
            res.write("Database update failed.");
            res.end();
            return;
        }


        res.code = 200;
        res.write("Profile picture updated successfully.");
        res.end();
    });

    return profileBlueprint;
}