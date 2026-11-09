/************************************************************
    ABSTRACT: UserRoutes.cpp
 
    DESCRIPTION:

    This implementation file contains the definitions for the user-related routes.


*************************************************************
    RESPONSIBILITIES:
        createUserBlueprint:        A Crow Blueprint function that creates a user route blueprint.
        userBlueprint:              A Crow Blueprint that holds all user-related routes.

        ROUTE(/register):           POST Route that handles user registration.
                                        - Accepts a POST request with user registration data in JSON format.
                                        - Validates the input data and creates a new user account.
                                            - requires email_address, password_hash, given_name, and surname fields.
                                            - returns 400 if missing required fields.
                                        - Returns a 400 response with an error message if it could not create a new account,
                                        or if invalid email/password format.
                                        - Returns a 201 response with the new user's JSON data on success.

        ROUTE(/login):              POST Route that handles user login.
                                        - Accepts a POST request with user login data in JSON format.
                                        - Validates the input data and checks the user's credentials.
                                            - requires email_address and password_hash fields.
                                            - returns 400 if missing required fields.
                                        - Returns 400 is it could not successfully authenticate the user.
                                        - Returns a 200 response with the authenticated user's JSON data on success.

        ROUTE(/profile/<int>):      GET Route that gets a user's profile by user ID.
                                        - Accepts a GET request with the user ID as a URL parameter.
                                        - Returns a 404 response if the user is not found.
                                        - Returns a 200 response with the user's JSON data on success.

        ROUTE(/profile/update_bio)  POST Route that lets a user update their bio.
                                        NOTE: Very cookie cutter at this point.
                                    

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial UserRoutes.cpp implementation file
            Implemented CROW_BP_ROUTE's for user registration login, and profile.
            Added an route to upload a user bio.

*************************************************************/
#include "UserRoutes.hpp"
#include "models/User.hpp"

crow::Blueprint createUserBlueprint() {
    crow::Blueprint userBlueprint("user");

    CROW_BP_ROUTE(userBlueprint, "/register").methods(crow::HTTPMethod::POST)([](const crow::request& req, crow::response& res) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("email_address")
                 || !jsonData.has("password_hash") || !jsonData.has("given_name") || !jsonData.has("surname")) {
            res.code = 400;
            res.write("Missing required registration fields.");
            res.end();
            return;
        }

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();
        std::string givenName = jsonData["given_name"].s();
        std::string surname = jsonData["surname"].s();

        User newUser(email, password, givenName, surname);
        
        if (!newUser.createNewAccount()) {
            res.code = 400;
            res.write("Error saving profile details.");
            res.end();
            return;
        }

        res.code = 201;
        res.write(newUser.toJSON().dump());
        res.end();
    });

    CROW_BP_ROUTE(userBlueprint, "/login").methods(crow::HTTPMethod::POST)([](const crow::request& req, crow::response& res) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("email_address") || !jsonData.has("password_hash")) {
            res.code = 400;
            res.write("Missing required login fields.");
            res.end();
            return;
        }

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();

        User authenticatedUser = User::authenticateUser(email, password);

        if (authenticatedUser.getUserID() == 0) {
            res.code = 401;
            res.write("Invalid email or password.");
            res.end();
            return;
        }

        res.code = 200;
        res.write(authenticatedUser.toJSON().dump());
        res.end();
    });

    CROW_BP_ROUTE(userBlueprint, "/profile/<int>").methods(crow::HTTPMethod::GET)([](const crow::request& req, crow::response& res, int userID) {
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

    CROW_BP_ROUTE(userBlueprint, "/profile/update_bio").methods(crow::HTTPMethod::POST)([](const crow::request& req, crow::response& res) {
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

    return userBlueprint;
}