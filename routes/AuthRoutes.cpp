/************************************************************
    ABSTRACT: AuthRoutes.cpp
 
    DESCRIPTION:

    This implementation file contains the definitions for the use authentication related routes.


*************************************************************
    RESPONSIBILITIES:
        createAuthBlueprint():      A Crow Blueprint function that creates a user authentication route blueprint.
        authBlueprint("user"):      A Crow Blueprint that holds all user authentication related routes.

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

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial UserRoutes.cpp implementation file
            Implemented CROW_BP_ROUTE's for user registration login, and profile.
            Added an route to upload a user bio.

PROGRAMMER: Kristofer Starkov
9NOV2026:   Renamed from UserRoutes.cpp to AuthRoutes.cpp
            Further modularization: This class will handle authenticating a user.
            Moved /update_bio and /profile/<int> to ProfileRoutes.cpp

PROGRAMMER: Kristofer Starkov
13NOV2026:  updated crow::response handling. removed from parameter list.
            
*************************************************************/
#include "AuthRoutes.hpp"
#include "models/User.hpp"

crow::Blueprint createAuthBlueprint() {
    crow::Blueprint authBlueprint("user");

    CROW_BP_ROUTE(authBlueprint, "/register").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("email_address")
                 || !jsonData.has("password_hash") || !jsonData.has("given_name") || !jsonData.has("surname")) {
            return crow::response(400, "Missing required registration fields.");
        }

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();
        std::string givenName = jsonData["given_name"].s();
        std::string surname = jsonData["surname"].s();

        User newUser(email, password, givenName, surname);
        
        if (!newUser.createNewAccount()) {
            return crow::response(400, "Error saving profile details.");
        }

        return crow::response(201, newUser.toJSON());
    });

    CROW_BP_ROUTE(authBlueprint, "/login").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("email_address") || !jsonData.has("password_hash")) {
            return crow::response(400, "Missing required login fields.");
        }

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();

        User authenticatedUser = User::authenticateUser(email, password);

        if (authenticatedUser.getUserID() == 0) {
            return crow::response(401, "Invalid email or password.");
        }

        return crow::response(200, authenticatedUser.toJSON());
    });

       return authBlueprint;
}