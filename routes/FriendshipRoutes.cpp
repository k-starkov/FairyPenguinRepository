

/************************************************************
    ABSTRACT: FriendshipRoutes.cpp

    DESCRIPTION:

    This implementation file contains the friendship
    API routes using Crow Blueprints.
    It allows users to send, accept, decline, and
    remove friend requests.
    It also provides an API to view pending requests.

*************************************************************
    RESPONSIBILITIES:
        createFriendshipBlueprint() - Creates the
            Blueprint for friendship API routes.

        ROUTE(/friends/request/<int>):
            Sends a friend request to another user.

        ROUTE(/friends/accept/<int>):
            Accepts a pending friend request.

        ROUTE(/friends/decline/<int>):
            Declines a pending friend request.

        ROUTE(/friends/remove/<int>):
            Removes an accepted friendship.

        ROUTE(/friends/requests):
            Gets pending friend requests for the
            logged-in user.

        Authentication uses the shared
        SessionManager to identify logged-in users
        from their session cookies.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
9NOV2026:   Created initial FriendshipRoutes.cpp file.
            Added send, accept, and remove friendship routes.

10NOV2026:  Added GET /api/friends/requests route to
            retrieve incoming pending friend requests.

10NOV2026:  Added POST /api/friends/decline/<int> route
            to decline incoming pending friend requests.

11NOV2026:  Converted friendship routes to Crow
            Blueprints to match the backend structure.
            Added SessionManager header for future
            authentication integration.


11NOV2026:  Integrated SessionManager authentication
            into all five friendship routes.
            Added session cookie validation to
            identify the logged-in user.

16NOV2026: Added the /list endpoint to retrieve
           accepted friends of the logged-in user
           and return their IDs and names as JSON.

*************************************************************/


#include "FriendshipRoutes.hpp"
#include "models/Friendship.hpp"
#include "models/User.hpp"
#include "auth/SessionManager.hpp"

crow::Blueprint createFriendshipBlueprint() {
    crow::Blueprint friendshipBlueprint("friends");

    // Send a friend request
   CROW_BP_ROUTE(friendshipBlueprint, "/request/<int>")
.methods(crow::HTTPMethod::POST)
([](const crow::request& req, int receiverID) {

        unsigned int senderID = SessionManager::getLoggedInUserID(req);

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
    CROW_BP_ROUTE(friendshipBlueprint, "/accept/<int>")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, int senderID) {

        unsigned int receiverID = SessionManager::getLoggedInUserID(req);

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
    CROW_BP_ROUTE(friendshipBlueprint, "/decline/<int>")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, int senderID) {

        unsigned int receiverID = SessionManager::getLoggedInUserID(req);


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
    CROW_BP_ROUTE(friendshipBlueprint, "/remove/<int>")
    .methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, int friendID) {

        unsigned int userID = SessionManager::getLoggedInUserID(req);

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
    CROW_BP_ROUTE(friendshipBlueprint, "/requests")
    .methods(crow::HTTPMethod::GET)
    ([](const crow::request& req) {

        unsigned int userID = SessionManager::getLoggedInUserID(req);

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


    // Get all accepted friends of the logged-in user
    CROW_BP_ROUTE(friendshipBlueprint, "/list")
    .methods(crow::HTTPMethod::GET)
    ([](const crow::request& req) {

        unsigned int userID =
            SessionManager::getLoggedInUserID(req);

        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        std::vector<AcceptedFriend> friends =
            Friendship::getAcceptedFriends(userID);

        crow::json::wvalue response;
        response = crow::json::wvalue::list();

        for (size_t i = 0; i < friends.size(); i++) {
            response[i]["friendID"] = friends[i].friendID;
            response[i]["given_name"] = friends[i].givenName;
            response[i]["surname"] = friends[i].surname;
        }

        return crow::response(200, response);
    });


    return friendshipBlueprint;
}
