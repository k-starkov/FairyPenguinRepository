
/*************************************************************
    ABSTRACT: main.cpp

    DESCRIPTION:

    This file is the entry point for the C++ VibeNest backend application.
    It initializes the Crow web framework and sets up the server.
    It handles registration, login, sessions, and messaging routes.

*************************************************************
    RESPONSIBILITIES:

        crow::App - Sets up Crow with CORS, cookies,
                    and session middleware.

        crow::mustache - Sets the /templates folder as the base
                         for our HTML files.

        CROW_ROUTE(/) - Displays the LoginPage.html page.

        CROW_ROUTE(/register) - Displays createAccount.html.

        CROW_ROUTE(/home) - Displays homePage.html.

        CROW_ROUTE(/messages) - Displays MessageSystem.html.

        CROW_ROUTE(/static/MessageSystem.js) - Serves the
                                               messaging JavaScript file.

        CROW_ROUTE(/api/register) - Registers a new user
                                    using the User class.

        CROW_ROUTE(/api/login) - Checks login details and
                                 saves the userID in a session.

        createUserBlueprint() - Registers the modular
                                user routes.

        app.register_blueprint(userBlueprint) - Registers
                                                the user blueprint.

        MessageController::registerRoutes(app) - Registers
                                                 the messaging routes.

*************************************************************
    REVISION HISTORY ABSTRACT

    PROGRAMMER: Kristofer Starkov
    21OCT2026: Created the initial main.cpp file.

    PROGRAMMER: Kristofer Starkov
    24OCT2026: Added user registration and login routes.

    PROGRAMMER: Kristofer Starkov
    25OCT2026: Updated database pointers and HTML page routes.

    PROGRAMMER: Kristofer Starkov
    27OCT2026: Updated templates and static file paths.
               Tested login and registration functionality.

    PROGRAMMER: Kristofer Starkov
    8NOV2026:  Modularized the backend application.

    PROGRAMMER: Rishi Kathram
    08NOV2026: Added messaging page and WebSocket routes.
               Added cookie and session middleware.
               Updated login to save userID in a session.
               Integrated the modular User class and routes.

*************************************************************/

#include <crow.h>
#include "crow/middlewares/cors.h"
#include "crow/middlewares/cookie_parser.h"
#include "crow/middlewares/session.h"

#include <string>

#include "models/User.hpp"
#include "routes/UserRoutes.hpp"
#include "routes/FriendshipRoutes.hpp"
#include "MessageController.hpp"

int main() {

    crow::App<
        crow::CORSHandler,
        crow::CookieParser,
        crow::SessionMiddleware<crow::InMemoryStore>
    > app;

   // Register messaging routes
MessageController::registerRoutes(app);

   // Register friendship routes
   registerFriendshipRoutes(app);

    // Set templates folder
    crow::mustache::set_global_base("templates");

    // Login page
    CROW_ROUTE(app, "/")([]() {
        auto page = crow::mustache::load("LoginPage.html");
        return page.render();
    });

    // Create account page
    CROW_ROUTE(app, "/register")([]() {
        auto page = crow::mustache::load("createAccount.html");
        return page.render();
    });

    // Homepage
    CROW_ROUTE(app, "/home")([]() {
        auto page = crow::mustache::load("homePage.html");
        return page.render();
    });

    // Messaging page
    CROW_ROUTE(app, "/messages")([]() {
        auto page = crow::mustache::load("MessageSystem.html");
        return page.render();
    });

    // Messaging JavaScript
    CROW_ROUTE(app, "/static/MessageSystem.js")([]() {
        crow::response res;
        res.set_static_file_info("static/MessageSystem.js");
        return res;
    });

    // CORS settings
    std::string const ALLOWED_ORIGIN = "http://127.0.0.1:3000";

    auto& cors = app.get_middleware<crow::CORSHandler>();

    cors.global()
        .origin(ALLOWED_ORIGIN)
        .headers("Content-Type", "Authorization")
        .methods(crow::HTTPMethod::GET, crow::HTTPMethod::POST);

    // Register user
    CROW_ROUTE(app, "/api/register")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {

        crow::json::wvalue response;
        auto jsonData = crow::json::load(req.body);

        if (!jsonData ||
            !jsonData.has("email_address") ||
            !jsonData.has("password_hash") ||
            !jsonData.has("given_name") ||
            !jsonData.has("surname")) {

            response["success"] = false;
            response["message"] = "Missing required fields.";

            return crow::response(400, response);
        }

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();
        std::string givenName = jsonData["given_name"].s();
        std::string surname = jsonData["surname"].s();

        User newUser(email, password, givenName, surname);

        if (!newUser.createNewAccount()) {

            response["success"] = false;
            response["message"] = "Error saving profile details.";

            return crow::response(400, response);
        }

        response["success"] = true;
        response["message"] = "User registered successfully.";

        return crow::response(201, response);
    });

    // Login user and create session
    CROW_ROUTE(app, "/api/login")
    .methods(crow::HTTPMethod::POST)
    ([&app](const crow::request& req) {

        crow::json::wvalue response;
        auto jsonData = crow::json::load(req.body);

        if (!jsonData ||
            !jsonData.has("email_address") ||
            !jsonData.has("password_hash")) {

            response["success"] = false;
            response["message"] = "Missing login details.";

            return crow::response(400, response);
        }

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();

        User user = User::authenticateUser(email, password);

        if (user.getUserID() == 0) {

            response["success"] = false;
            response["message"] = "Invalid email or password.";

            return crow::response(401, response);
        }

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        // Save logged-in user ID in the session
        session.set("userID", static_cast<int>(user.getUserID()));

        response["success"] = true;
        response["userID"] = user.getUserID();
        response["message"] = "Logged in!";

        return crow::response(200, response);
    });

    // Register modular user routes
    crow::Blueprint userBlueprint = createUserBlueprint();
    app.register_blueprint(userBlueprint);

    // Start Crow server
    app.bindaddr("0.0.0.0").port(18080).multithreaded().run();
}
