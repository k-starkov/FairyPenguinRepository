
/************************************************************
    ABSTRACT: Friendship.hpp

    DESCRIPTION:

    This header file is the blueprint for our Friendship class.
    It handles friendships and pending friend requests.
    It allows users to send, accept, decline, and remove
    friend requests. It also retrieves pending requests
    and accepted friends from the database.

*************************************************************
    RESPONSIBILITIES:
        Constructor:
            Friendship()           - Default constructor.

        Functions:
            sendFriendRequest()    - Creates a pending friendship request.

            acceptFriendRequest()  - Accepts a pending friendship request.

            declineFriendRequest() - Declines a pending friend request.

            areFriends()           - Checks if two users are friends.

            removeFriendship()     - Removes a friendship.

            getPendingRequests()   - Gets pending friend requests
                                     received by a user.

            getAcceptedFriends()   - Gets all accepted friends of a user.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
9NOV2026:   Created initial Friendship.hpp header file.
            Added Friendship class and function declarations.

9NOV2026:   Added getPendingRequests() function declaration
            to retrieve incoming friend requests.

10NOV2026:  Added declineFriendRequest() function declaration
            to allow users to decline pending friend requests.

15NOV2026:  Added getAcceptedFriends() function declaration
            to retrieve a user's accepted friends.

*************************************************************/

#pragma once

#include <string>
#include <vector>

// Stores information about one pending request
struct PendingFriendRequest {
    unsigned int senderID;
    std::string givenName;
    std::string surname;
};


// Stores information about one accepted friend
struct AcceptedFriend {
    unsigned int friendID;
    std::string givenName;
    std::string surname;
};

class Friendship {
    public:
        Friendship();

        static bool sendFriendRequest(unsigned int senderID,
                                      unsigned int receiverID);

        static bool acceptFriendRequest(unsigned int senderID,
                                        unsigned int receiverID);

        static bool declineFriendRequest(unsigned int senderID,
                                         unsigned int receiverID);

        static bool areFriends(unsigned int userID1,
                               unsigned int userID2);

        static bool removeFriendship(unsigned int userID1,
                                     unsigned int userID2);

        static std::vector<PendingFriendRequest> getPendingRequests(
            unsigned int receiverID);

        static std::vector<AcceptedFriend> getAcceptedFriends(
            unsigned int userID);
};
