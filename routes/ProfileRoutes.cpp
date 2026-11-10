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

        ROUTE(/upload_profile_pic):     TBA: Future Route for uploading a profile picture.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial ProfileRoutes.cpp implementation file
            Implemented CROW_BP_ROUTE's for user registration login, and profile.
            Added an route to upload a user bio.

*************************************************************/
#include "ProfileRoutes.hpp"
#include "models/User.hpp"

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

    return profileBlueprint;
}