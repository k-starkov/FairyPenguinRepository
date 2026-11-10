
/************************************************************
    ABSTRACT: FriendshipRoutes.cpp

    DESCRIPTION:

    This implementation file contains the definitions for
    the friendship-related API routes.
    It also provides APIs to view and decline pending
    friend requests.

*************************************************************
    RESPONSIBILITIES:
        registerFriendshipRoutes() - Registers friendship routes.

        ROUTE(/api/friends/request/<int>):
            Sends a friend request to another user.

        ROUTE(/api/friends/accept/<int>):
            Accepts a pending friend request.

        ROUTE(/api/friends/decline/<int>):
            Declines a pending friend request.

        ROUTE(/api/friends/remove/<int>):
            Removes an accepted friendship.

        ROUTE(/api/friends/requests):
            Gets pending friend requests for the logged-in user.

        All routes use the logged-in user's session.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
9NOV2026:   Created initial FriendshipRoutes.cpp file.
            Added send, accept, and remove friendship routes.

10NOV2026:  Added GET /api/friends/requests route to
            retrieve incoming pending friend requests.

10NOV2026:  Added POST /api/friends/decline/<int> route
            to decline incoming pending friend requests.

*************************************************************/

#include "FriendshipRoutes.hpp"
#include "models/Friendship.hpp"
#include "models/User.hpp"

#include "crow/middlewares/cors.h"
#include "crow/middlewares/cookie_parser.h"
#include "crow/middlewares/session.h"

void registerFriendshipRoutes(crow::App<
    crow::CORSHandler,
    crow::CookieParser,
    crow::SessionMiddleware<crow::InMemoryStore>
>& app) {

    // Send a friend request
    CROW_ROUTE(app, "/api/friends/request/<int>")
    .methods(crow::HTTPMethod::POST)
    ([&app](const crow::request& req, int receiverID) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int senderID = session.get("userID", 0);

        if (senderID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (receiverID <= 0 || senderID == receiverID) {
            return crow::response(400, "Invalid user.");
        }

        User receiver = User::getUserByID(receiverID);

        if (receiver.getUserID() == 0) {
            return crow::response(404, "User not found.");
        }

        if (!Friendship::sendFriendRequest(senderID, receiverID)) {
            return crow::response(
                400, "Friend request could not be sent."
            );
        }

        return crow::response(201, "Friend request sent.");
    });

    // Accept a friend request
    CROW_ROUTE(app, "/api/friends/accept/<int>")
    .methods(crow::HTTPMethod::POST)
    ([&app](const crow::request& req, int senderID) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int receiverID = session.get("userID", 0);

        if (receiverID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (senderID <= 0 || senderID == receiverID) {
            return crow::response(400, "Invalid user.");
        }

        if (!Friendship::acceptFriendRequest(senderID, receiverID)) {
            return crow::response(
                400, "Friend request could not be accepted."
            );
        }

        return crow::response(200, "Friend request accepted.");
    });

    // Decline a pending friend request
    CROW_ROUTE(app, "/api/friends/decline/<int>")
    .methods(crow::HTTPMethod::POST)
    ([&app](const crow::request& req, int senderID) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int receiverID = session.get("userID", 0);

        if (receiverID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (senderID <= 0 || senderID == receiverID) {
            return crow::response(400, "Invalid user.");
        }

        if (!Friendship::declineFriendRequest(
                senderID, receiverID)) {
            return crow::response(
                400, "Friend request could not be declined."
            );
        }

        return crow::response(200, "Friend request declined.");
    });

    // Remove an accepted friendship
    CROW_ROUTE(app, "/api/friends/remove/<int>")
    .methods(crow::HTTPMethod::POST)
    ([&app](const crow::request& req, int friendID) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int userID = session.get("userID", 0);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        if (friendID <= 0 || friendID == userID) {
            return crow::response(400, "Invalid friend.");
        }

        if (!Friendship::removeFriendship(userID, friendID)) {
            return crow::response(
                400, "Friendship could not be removed."
            );
        }

        return crow::response(200, "Friend removed.");
    });

    // Get pending friend requests
    CROW_ROUTE(app, "/api/friends/requests")
    .methods(crow::HTTPMethod::GET)
    ([&app](const crow::request& req) {

        auto& session = app.get_context<
            crow::SessionMiddleware<crow::InMemoryStore>
        >(req);

        int userID = session.get("userID", 0);

        if (userID <= 0) {
            return crow::response(401, "Please log in first.");
        }

        std::vector<PendingFriendRequest> requests =
            Friendship::getPendingRequests(
                static_cast<unsigned int>(userID)
            );

        crow::json::wvalue response;
        response = crow::json::wvalue::list();

        for (size_t i = 0; i < requests.size(); i++) {
            response[i]["senderID"] = requests[i].senderID;
            response[i]["given_name"] = requests[i].givenName;
            response[i]["surname"] = requests[i].surname;
        }

        return crow::response(200, response);
    });
}
