
/************************************************************
    ABSTRACT: UserRoutes.cpp

    DESCRIPTION:

    This implementation file contains the definitions for
    the user-related routes. It handles registration, login,
    profile details, bio updates, and searching for users.

*************************************************************
    RESPONSIBILITIES:
        createUserBlueprint:
            Creates a Crow Blueprint for user routes.

        userBlueprint:
            Holds all user-related routes.

        ROUTE(/register):
            Registers a new user account.

        ROUTE(/login):
            Authenticates a user using email and password.

        ROUTE(/profile/<int>):
            Retrieves a user's profile by user ID.

        ROUTE(/profile/update_bio):
            Updates a user's bio in the database.

        ROUTE(/search):
            Searches registered users by first or last name.
            Returns matching user IDs and names as JSON.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov

8NOV2026:   Created initial UserRoutes.cpp implementation file.
            Implemented routes for user registration,
            login, and profile.
            Added a route to update a user bio.

PROGRAMMER: Rishi Kathram

10NOV2026:  Updated description and responsibilities.
            Added GET /user/search route to search
            registered users by first name or last name.
            Returns search results without private user data.

*************************************************************/

#include "UserRoutes.hpp"
#include "models/User.hpp"

#include <string>
#include <vector>

crow::Blueprint createUserBlueprint() {

    crow::Blueprint userBlueprint("user");

    // Register a new user
    CROW_BP_ROUTE(userBlueprint, "/register")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, crow::response& res) {

        auto jsonData = crow::json::load(req.body);

        if (!jsonData || !jsonData.has("email_address")
                 || !jsonData.has("password_hash")
                 || !jsonData.has("given_name")
                 || !jsonData.has("surname")) {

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


    // Login user
    CROW_BP_ROUTE(userBlueprint, "/login")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, crow::response& res) {

        auto jsonData = crow::json::load(req.body);

        if (!jsonData || !jsonData.has("email_address")
                      || !jsonData.has("password_hash")) {

            res.code = 400;
            res.write("Missing required login fields.");
            res.end();
            return;
        }

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();

        User authenticatedUser =
            User::authenticateUser(email, password);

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


    // Get user profile
    CROW_BP_ROUTE(userBlueprint, "/profile/<int>")
    .methods(crow::HTTPMethod::GET)
    ([](const crow::request& req, crow::response& res,
       int userID) {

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


    // Update user bio
    CROW_BP_ROUTE(userBlueprint, "/profile/update_bio")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, crow::response& res) {

        auto jsonData = crow::json::load(req.body);

        if (!jsonData || !jsonData.has("userID")
                      || !jsonData.has("user_bio")) {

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


    // Search registered users by name
    CROW_BP_ROUTE(userBlueprint, "/search")
    .methods(crow::HTTPMethod::GET)
    ([](const crow::request& req, crow::response& res) {

        const char* searchValue =
            req.url_params.get("q");

        if (searchValue == nullptr) {
            res.code = 400;
            res.write("Please enter a name to search.");
            res.end();
            return;
        }

        std::string searchText = searchValue;

        if (searchText.empty() || searchText.size() > 100 ||
            searchText.find_first_not_of(" \t\n\r") ==
                std::string::npos) {
            res.code = 400;
            res.write("Please enter a valid search name.");
            res.end();
            return;
        }

        std::vector<User> users =
            User::searchUsers(searchText);

        crow::json::wvalue results;
        results = crow::json::wvalue::list();

        for (size_t i = 0; i < users.size(); i++) {

            results[i]["userID"] =
                users[i].getUserID();

            results[i]["given_name"] =
                users[i].getGivenName();

            results[i]["surname"] =
                users[i].getSurname();

            results[i]["display_name"] =
                users[i].getDisplayName();
        }

        res.code = 200;
        res.set_header("Content-Type", "application/json");
        res.write(results.dump());
        res.end();
    });


    return userBlueprint;
}
