/************************************************************
    ABSTRACT: main.cpp
 
    DESCRIPTION:

    This file is the entry point for the C++ VibeNest backend application.
    It initializes the Crow web framework and sets up the basic server configuration.
    It currently routes to the register and login endpoints.


*************************************************************
    RESPONSIBILITIES:
        connectDB() - Establishes a connection to the MySQL database using the MySQL C++ Connector.
                      Populates the database connection parameters and returns a pointer to the connection object.     
                      
        crow::App<crow::CORSHandler>    - Defines the app as having middleware for handling CORS compliance.

        cors = app.get_middleware<>()   - Defines the global CORS settings.

        CROW_ROUTE(/login)        - Renders the static LoginPage.html

        CROW_ROUTE(/register)     - Renders the static createAccount.html
        
        CROW_ROUTE(/api/register) - Defines a route for handling user registration requests. It listens for POST
                                    requests at the specified endpoint. Extracts user profile details from the
                                    request body, saves them to the MySQL database, returns a JSON response
                                    indicating success or failure.

        CROW_ROUTE(/api/login)    - Defines a route for handling user login requests; It loads in the JSON data
                                    at the /api/login endpoint, declares a JSON write variable 'response',
                                    extracts the 'email' and 'password' from the JSON data, connects to the
                                    MySQL database, loads in the 'vibenest_db' schema, creates a statement,
                                    and executes a query to match the user login credentials from the 'user_profile' table.
                                    If it matches, return 'userID', else return 'invalid credentials'. Free up memory/pointers.
                                    Add HTTP headers for CORS compliance and return the response.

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
            -Built and tested code:
            -Status 200 OK upon LoginPage render.
            -Status 200 OK upon createAccount render.
            -CreateAccount information was successfully stored in vibenest_db
            -Status 200 OK upon 'submit'
            -Login successful with same input credentials.
            -Attempted duplicate registration with same input.
            -Status 400 Bad Request "Error saving profile details".
                -database found matching details

*************************************************************/

#include <crow.h>
#include "crow/middlewares/cors.h"
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <string>

sql::Connection* connectDB(){
    sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
    return driver->connect("tcp://db:3306", "root", "password123");
}

int main() {
    crow::App<crow::CORSHandler> app;
    crow::mustache::set_global_base("templates");

    CROW_ROUTE(app, "/")([](){
        auto page = crow::mustache::load("LoginPage.html");
        return page.render();
    });

    CROW_ROUTE(app, "/register")([](){
        auto page = crow::mustache::load("createAccount.html");
        return page.render();
    });

    //We might not need these CORS global settings, because we are serving the html files direct. ~ kris 10/25/26
    std::string const ALLOWED_ORIGIN = "http://127.0.0.1:3000";
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
            .origin(ALLOWED_ORIGIN)
            .headers("Content-Type", "Authorization")
            .methods(crow::HTTPMethod::GET, crow::HTTPMethod::POST);

    CROW_ROUTE(app, "/api/register").methods(crow::HTTPMethod::POST)([](const crow::request& req) {
        auto jsonData = crow::json::load(req.body);
        crow::json::wvalue response;

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();
        std::string givenName = jsonData["given_name"].s();
        std::string surname = jsonData["surname"].s();

        sql::Connection* con = nullptr;
        sql::Statement* stmt = nullptr;
        try {
            con = connectDB();
            con->setSchema("vibenest_db");
            stmt = con->createStatement();

            std::string query = "INSERT INTO user_profile (email_address, password_hash, given_name, surname)"
                                " VALUES ('" + email + "', '" + password + "', '" + givenName + "', '" + surname + "')";
            stmt->executeUpdate(query);

            delete stmt;
            delete con;
            stmt = nullptr;
            con = nullptr;

            response["success"] = true;
            response["message"] = "User registered successfully.";

            auto res = crow::response(201, response);
            return res;

        } catch (const sql::SQLException& e) {
            if (stmt) delete stmt;
            if (con) delete con;
            stmt = nullptr;
            con = nullptr;

            response["success"] = false;
            response["message"] = "Error saving profile details.";
            return crow::response(400, response);
        }
        
    });


    CROW_ROUTE(app, "/api/login").methods(crow::HTTPMethod::POST)([](const crow::request& req){
        auto jsonData = crow::json::load(req.body);
        crow::json::wvalue response;

        std::string email = jsonData["email_address"].s();
        std::string password = jsonData["password_hash"].s();

        sql::Connection* con = nullptr;
        sql::Statement* stmt = nullptr;
        sql::ResultSet* result = nullptr;
        try{
            con = connectDB();
            con->setSchema("vibenest_db");
            stmt = con->createStatement();

            std::string query = "SELECT userID from user_profile WHERE email_address = '"
                                + email + "' AND password_hash = '" + password + "'";
            result = stmt->executeQuery(query);

            if (result->next()){
                response["success"] = true;
                response["userID"] = result->getUInt("userID");
                response["message"] = "Logged in!";
            } else {
                response["success"] = false;
                response["message"] = "Invalid credentials.";
            }

            delete result;
            delete stmt;
            delete con;
            result = nullptr;
            stmt = nullptr;
            con = nullptr;

            auto res = crow::response(200, response);
            return res;
        } catch (const sql::SQLException& e){
            if (result) delete result;
            if (stmt) delete stmt;
            if (con) delete con;
            result = nullptr;
            stmt = nullptr;
            con = nullptr;

            response["success"] = false;
            return crow::response(500, response);
        }

    });

    app.bindaddr("0.0.0.0").port(18080).multithreaded().run();
}