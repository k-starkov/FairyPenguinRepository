/************************************************************
    ABSTRACT: main.cpp
 
    DESCRIPTION:

    This file is the entry point for the C++ VibeNest backend application.
    It initializes the Crow web framework and sets up the basic server configuration.
    It currently routes to the register and login endpoints.


*************************************************************
    RESPONSIBILITIES:
        crow::SimpleApp app - This is the core engine instance of our server.

        crow::mustache          - Sets the /templates folder as the base for our .html files

        CROW_ROUTE("/")         - Redirects to "/login", our landing page ("LoginPage.html")

        CROW_ROUTE("/register") - Renders the Create Account page

        CROW_ROUTE("/home")     - Renders the Home Page

        CROW_ROUTE("/messages") - Renders the Messages Page

        CROW_ROUTE("/profile_pictures/<string>") - Displays uploaded profile pictures.       
                                

        Blueprint userBluePrint - Creates a new userBlueprint object

        app.register_blueprint(userBlueprint)   - registers the blueprint and binds the userRoutes to 'app'

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
21OCT2026:  Created initial main.cpp file
            The initial version/creation of this file set up a Crow SimpleApp
            that responds with "Hello World" testing that the docker development environment
            was set up correctly.
            NOTE: It has since been deleted, and replaced with the following revisions.

PROGRAMMER: Kristofer Starkov
24OCT2026:  Created the CROW_ROUTE to register a user from the /api/register endpoint.
            This can be used as a template/layout for other endpoints.
            Created the CROW_ROUTE for a user to login, from the /api/login endpoint.

PROGRAMMER: Kristofer Starkov            
25OCT2026:  Fixed/eliminated dangling pointers {con, res, stmt} in try-catch blocks.
            Set pointers = nullptr.
            Set mustache global_base folder to ../frontend
            Added page render/serve html files. Serve the LoginPage & createAccount files.

PROGRAMMER: Kristofer Starkov
27OCT2026:  Refactored directory layout to include /templates and /static.
            Crowcpp looks for specific folders by default. Updated a few paths in main.cpp.
            *NOTE:  Reminder that I changed the paths in
                    {createAccount.html, LoginPage.html, createAccount.js, LoginPage.js}.
            -Built and tested code: works as expected, barebone functionality.

PROGRAMMER: Kristofer Starkov
8NOV2026:   Removed CORS handler, backend is serving the frontend html files directly.
            Modularization:
                - Moved the User class to User.cpp and User.hpp.
                - Moved the database connection function connectDB() to Database.cpp.
                - Added CROW_ROUTE static mustache to serve/render .html files.
                - Moved and replaced CROW_ROUTE definitions with CROW_BP_ROUTE to UserRoutes.hpp

PROGRAMMER: Kristofer Starkov
9NOV2026:   Added a redirect route from "/" to "/login"
            Registered ProfileRoutes blueprint, and refactored #include paths.

PROGRAMMER: Rishi Kathram
11NOV2026:  Added FriendshipRoutes header and registered
            the Friendship Blueprint in the main application.

PROGRAMMER: Rishi Kathram
11NOV2026:  Included MessageController.hpp and
            registered Messaging routes in the
            main Crow application.

PROGRAMMER: Rishi Kathram
15NOV2026:  Added a route to display uploaded profile pictures.

PROGRAMMER: Kristofer Starkov
21NOV2026:  

*************************************************************/

#include <crow.h>
#include "routes/AuthRoutes.hpp"
#include "routes/ProfileRoutes.hpp"
#include "routes/FriendshipRoutes.hpp"
#include "MessageController.hpp"
#include "routes/PostRoutes.hpp"
#include "routes/MediaRoutes.hpp"
#include "routes/CommentRoutes.hpp"

int main() {
    crow::SimpleApp app;

    crow::mustache::set_global_base("templates");

    CROW_ROUTE(app, "/")([](crow::response& res){
        res.redirect("/login");
        res.end();
    });

    CROW_ROUTE(app, "/login")([]() {
        auto page = crow::mustache::load("LoginPage.html");
        return page.render();
    });

    CROW_ROUTE(app, "/register")([]() {
        auto page = crow::mustache::load("createAccount.html");
        return page.render();
    });

    CROW_ROUTE(app, "/home")([]() {
        auto page = crow::mustache::load("homePage.html");
        return page.render();
    });

    CROW_ROUTE(app, "/messages")([]() {
        auto page = crow::mustache::load("MessageSystem.html");
        return page.render();
    });

    crow::Blueprint mediaBlueprint = createMediaBlueprint();
    crow::Blueprint postBlueprint = createPostBlueprint();
    crow::Blueprint commentBlueprint = createCommentBlueprint();
    crow::Blueprint authBlueprint = createAuthBlueprint();
    crow::Blueprint profileBlueprint = createProfileBlueprint();
    crow::Blueprint friendshipBlueprint = createFriendshipBlueprint();
    app.register_blueprint(mediaBlueprint);
    app.register_blueprint(postBlueprint);
    app.register_blueprint(commentBlueprint);
    app.register_blueprint(authBlueprint);
    app.register_blueprint(profileBlueprint);
    app.register_blueprint(friendshipBlueprint);
    MessageController::registerRoutes(app);

    const char* portEnv = std::getenv("PORT");
    uint16_t port = (portEnv != nullptr) ? static_cast<uint16_t>(std::stoi(portEnv)) : 18080;

    app.bindaddr("0.0.0.0").port(port).multithreaded().run();

}