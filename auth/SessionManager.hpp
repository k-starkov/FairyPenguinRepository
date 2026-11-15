
/************************************************************
    ABSTRACT: SessionManager.hpp

    DESCRIPTION:

    This header file declares the functions used to
    manage user login sessions.
    It provides functions to create, validate, and
    remove sessions for authenticated users.

*************************************************************
    RESPONSIBILITIES:
        createSession() - Creates a session for a user.

        getUserID() - Returns the user ID associated
        with a valid session token.

        removeSession() - Removes a session when
        the user logs out.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
11NOV2026:  Created initial SessionManager.hpp file.
            Added session management function declarations.

*************************************************************/

#pragma once

#include <string>
#include <crow.h>

class SessionManager {
public:
    static std::string createSession(unsigned int userID);

    static unsigned int getUserID(const std::string& token);

    static void removeSession(const std::string& token);

    static unsigned int getLoggedInUserID(const crow::request& req);
};
