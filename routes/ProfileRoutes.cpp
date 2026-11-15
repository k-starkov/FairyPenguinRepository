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

        ROUTE(/upload_profile_pic):     TBA: Future Route for uploading a profile picture.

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

*************************************************************/
#include "ProfileRoutes.hpp"
#include "models/User.hpp"

crow::Blueprint createProfileBlueprint() {
    crow::Blueprint profileBlueprint("profile");

    CROW_BP_ROUTE(profileBlueprint, "/<int>").methods(crow::HTTPMethod::GET)
    ([](const crow::request& req, int userID) {
        User user = User::getUserByID(userID);
        if (user.getUserID() == 0) {
            return crow::response(404, "User not found.");
        }
        return crow::response(200, user.toJSON());
    });

    CROW_BP_ROUTE(profileBlueprint, "/update_bio").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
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

    return profileBlueprint;
}