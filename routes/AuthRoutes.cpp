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

        ROUTE(/logout):             POST Route that handles user logout.
                                        - Reads the session token from the request cookie.
                                        - Removes the session using SessionManager.
                                        - Clears the session cookie.
                                        - Returns a 200 response after logout.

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

PROGRAMMER: Rishi Kathram
11NOV2026:  Added session token creation during successful login
            using SessionManager.
            Added a logout route to remove the user session
            and clear the session cookie.

PROGRAMMER: Kristofer Starkov
13NOV2026:  Updated crow::response handling. removed (response& res) from parameter list.
            Resolved merge conflicts
*************************************************************/
#include "AuthRoutes.hpp"
#include "models/User.hpp"
#include "auth/SessionManager.hpp"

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


        std::string token = SessionManager::createSession(
            authenticatedUser.getUserID()
        );

        if (token.empty()) {
            return crow::response(500, "Could not create login session.");
        }


        std::string token = SessionManager::createSession(
            authenticatedUser.getUserID()
        );

        if (token.empty()) {
            return crow::response(500, "Could not create login session.");
        }

        res.set_header(
            "Set-Cookie",
            "session_token=" + token +
            "; HttpOnly; SameSite=Strict; Path=/; Max-Age=86400"
        );


        return crow::response(200, authenticatedUser.toJSON());
    });


    CROW_BP_ROUTE(authBlueprint, "/logout")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        std::string cookies = req.get_header_value("Cookie");
        std::string token = "";

        std::string name = "session_token=";
        size_t start = 0;

        while (start < cookies.size()) {
            size_t end = cookies.find(';', start);

            if (end == std::string::npos) {
                end = cookies.size();
            }

            std::string cookie = cookies.substr(start, end - start);
            size_t first = cookie.find_first_not_of(' ');

            if (first != std::string::npos) {
                cookie = cookie.substr(first);
            }

            if (cookie.compare(0, name.size(), name) == 0) {
                token = cookie.substr(name.size());
                break;
            }

            start = end + 1;
        }

        SessionManager::removeSession(token);

        crow::response res(200, "Logged out successfully.");
        res.set_header(
            "Set-Cookie",
            "session_token=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0"
        );

        return res;
    });


    return authBlueprint;
}