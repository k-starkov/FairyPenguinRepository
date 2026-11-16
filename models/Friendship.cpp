
/************************************************************
    ABSTRACT: Friendship.cpp

    DESCRIPTION:

    This implementation file contains the definitions for
    the Friendship class.
    It handles sending, accepting, declining, checking, and
    removing friendships. It also retrieves pending friend
    requests from the MySQL database.

*************************************************************
    RESPONSIBILITIES:
        Friendship()           - Default constructor.

        sendFriendRequest()    - Creates a pending friendship
                                 request between two users.

        acceptFriendRequest()  - Accepts a pending friend
                                 request from another user.

        declineFriendRequest() - Deletes a pending friend request
                                 received by a user.

        areFriends()           - Checks whether two users
                                 have an accepted friendship.

        removeFriendship()     - Removes an accepted friendship.

        getPendingRequests()   - Retrieves incoming pending friend
                                 requests with the sender's name.

        getAcceptedFriends()   - Retrieves all accepted friends
                                 with their names from MySQL.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
9NOV2026:   Created initial Friendship.cpp implementation file.
            Added functions to send, accept, check, and
            remove friendships.

10NOV2026:  Added getPendingRequests() function to retrieve
            incoming pending friend requests from MySQL.

10NOV2026:  Added declineFriendRequest() function to delete
            pending friend requests from MySQL.

15NOV2026:  Added getAcceptedFriends() function to
            retrieve accepted friends from MySQL.

*************************************************************/

#include "Friendship.hpp"
#include "database/Database.hpp"

#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <algorithm>
#include <memory>
#include <exception>
#include <iostream>

Friendship::Friendship() {
}

// Send a friend request
bool Friendship::sendFriendRequest(unsigned int senderID,
                                   unsigned int receiverID) {

    if (senderID == 0 || receiverID == 0 ||
        senderID == receiverID) {
        return false;
    }

    try {
        Database db;
        auto connection = db.getConnection();

        unsigned int lowerID = std::min(senderID, receiverID);
        unsigned int higherID = std::max(senderID, receiverID);

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "INSERT INTO friendships "
                "(userID_lower, userID_higher, status, requested_by) "
                "VALUES (?, ?, 'pending', ?)"
            )
        );

        statement->setUInt(1, lowerID);
        statement->setUInt(2, higherID);
        statement->setUInt(3, senderID);

        return statement->executeUpdate() == 1;

    } catch (const std::exception&) {
        return false;
    }
}

// Accept a friend request
bool Friendship::acceptFriendRequest(unsigned int senderID,
                                     unsigned int receiverID) {

    if (senderID == 0 || receiverID == 0 ||
        senderID == receiverID) {
        return false;
    }

    try {
        Database db;
        auto connection = db.getConnection();

        unsigned int lowerID = std::min(senderID, receiverID);
        unsigned int higherID = std::max(senderID, receiverID);

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "UPDATE friendships "
                "SET status = 'accepted' "
                "WHERE userID_lower = ? "
                "AND userID_higher = ? "
                "AND status = 'pending' "
                "AND requested_by = ?"
            )
        );

        statement->setUInt(1, lowerID);
        statement->setUInt(2, higherID);
        statement->setUInt(3, senderID);

        return statement->executeUpdate() == 1;

    } catch (const std::exception&) {
        return false;
    }
}

// Decline a pending friend request
bool Friendship::declineFriendRequest(unsigned int senderID,
                                      unsigned int receiverID) {

    if (senderID == 0 || receiverID == 0 ||
        senderID == receiverID) {
        return false;
    }

    try {
        Database db;
        auto connection = db.getConnection();

        unsigned int lowerID = std::min(senderID, receiverID);
        unsigned int higherID = std::max(senderID, receiverID);

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "DELETE FROM friendships "
                "WHERE userID_lower = ? "
                "AND userID_higher = ? "
                "AND status = 'pending' "
                "AND requested_by = ?"
            )
        );

        statement->setUInt(1, lowerID);
        statement->setUInt(2, higherID);
        statement->setUInt(3, senderID);

        return statement->executeUpdate() == 1;

    } catch (const std::exception&) {
        return false;
    }
}

// Check whether two users are friends
bool Friendship::areFriends(unsigned int userID1,
                            unsigned int userID2) {

    if (userID1 == 0 || userID2 == 0 ||
        userID1 == userID2) {
        return false;
    }

    try {
        Database db;
        auto connection = db.getConnection();

        unsigned int lowerID = std::min(userID1, userID2);
        unsigned int higherID = std::max(userID1, userID2);

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "SELECT status FROM friendships "
                "WHERE userID_lower = ? "
                "AND userID_higher = ? "
                "AND status = 'accepted'"
            )
        );

        statement->setUInt(1, lowerID);
        statement->setUInt(2, higherID);

        std::unique_ptr<sql::ResultSet> result(
            statement->executeQuery()
        );

        return result->next();

    } catch (const std::exception&) {
        return false;
    }
}

// Remove an accepted friendship
bool Friendship::removeFriendship(unsigned int userID1,
                                  unsigned int userID2) {

    if (userID1 == 0 || userID2 == 0 ||
        userID1 == userID2) {
        return false;
    }

    try {
        Database db;
        auto connection = db.getConnection();

        unsigned int lowerID = std::min(userID1, userID2);
        unsigned int higherID = std::max(userID1, userID2);

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "DELETE FROM friendships "
                "WHERE userID_lower = ? "
                "AND userID_higher = ? "
                "AND status = 'accepted'"
            )
        );

        statement->setUInt(1, lowerID);
        statement->setUInt(2, higherID);

        return statement->executeUpdate() == 1;

    } catch (const std::exception&) {
        return false;
    }
}

// Get pending friend requests received by a user
std::vector<PendingFriendRequest> Friendship::getPendingRequests(
    unsigned int receiverID) {

    std::vector<PendingFriendRequest> requests;

    if (receiverID == 0) {
        return requests;
    }

    try {
        Database db;
        auto connection = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "SELECT f.requested_by, "
                "u.given_name, u.surname "
                "FROM friendships f "
                "JOIN user_profile u "
                "ON f.requested_by = u.userID "
                "WHERE f.status = 'pending' "
                "AND f.requested_by <> ? "
                "AND (f.userID_lower = ? "
                "OR f.userID_higher = ?) "
                "ORDER BY f.created_at DESC"
            )
        );

        statement->setUInt(1, receiverID);
        statement->setUInt(2, receiverID);
        statement->setUInt(3, receiverID);

        std::unique_ptr<sql::ResultSet> result(
            statement->executeQuery()
        );

        while (result->next()) {

            PendingFriendRequest request;

            request.senderID = result->getUInt("requested_by");
            request.givenName = result->getString("given_name");
            request.surname = result->getString("surname");

            requests.push_back(request);
        }

    } catch (const std::exception& error) {
        std::cerr << "Error loading pending requests: "
                  << error.what() << std::endl;
    }

    return requests;
}


/* Get all accepted friends of a user */
std::vector<AcceptedFriend> Friendship::getAcceptedFriends(
    unsigned int userID) {

    std::vector<AcceptedFriend> friends;

    if (userID == 0) {
        return friends;
    }

    try {
        Database db;
        auto connection = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> statement(
            connection->prepareStatement(
                "SELECT u.userID, u.given_name, u.surname "
                "FROM friendships f "
                "JOIN user_profile u "
                "ON u.userID = CASE "
                "WHEN f.userID_lower = ? THEN f.userID_higher "
                "ELSE f.userID_lower END "
                "WHERE f.status = 'accepted' "
                "AND (f.userID_lower = ? OR f.userID_higher = ?) "
                "ORDER BY u.given_name, u.surname"
            )
        );

        statement->setUInt(1, userID);
        statement->setUInt(2, userID);
        statement->setUInt(3, userID);

        std::unique_ptr<sql::ResultSet> result(
            statement->executeQuery()
        );

        while (result->next()) {
            AcceptedFriend friendInfo;

            friendInfo.friendID = result->getUInt("userID");
            friendInfo.givenName = result->getString("given_name");
            friendInfo.surname = result->getString("surname");

            friends.push_back(friendInfo);
        }

    } catch (const std::exception& error) {
        std::cerr << "Error loading accepted friends: "
                  << error.what() << std::endl;
    }

    return friends;
}
