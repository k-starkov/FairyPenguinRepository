
/************************************************************
    ABSTRACT: SessionManager.cpp

    DESCRIPTION:

    This file manages login sessions for users.
    It creates session tokens, checks logged-in users,
    and removes sessions when users log out.

*************************************************************
    RESPONSIBILITIES:
        createSession() - Creates a session for a user.

        getUserID() - Finds the user ID from a session token.

        removeSession() - Deletes a session.

        getLoggedInUserID() - Gets the logged-in user
                      from the request cookie.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
11NOV2026:  Created initial SessionManager.cpp file.
            Added functions to manage user sessions.

11NOV2026:  Added cookie-based session lookup
            for authenticated requests.

*************************************************************/

#include "SessionManager.hpp"

#include <unordered_map>
#include <mutex>
#include <string>
#include <ctime>
#include <stdexcept>
#include <openssl/rand.h>

struct Session {
    unsigned int userID;
    time_t expiration;
};

std::unordered_map<std::string, Session> sessions;
std::mutex sessionMutex;

std::string SessionManager::createSession(unsigned int userID) {
    if (userID == 0) {
        return "";
    }

    unsigned char randomBytes[32];

    if (RAND_bytes(randomBytes, 32) != 1) {
        return "";
    }

    std::string token = "";
    std::string letters = "0123456789abcdef";

    for (int i = 0; i < 32; i++) {
        token += letters[randomBytes[i] / 16];
        token += letters[randomBytes[i] % 16];
    }

    Session newSession;
    newSession.userID = userID;
    newSession.expiration = time(nullptr) + 86400;

    std::lock_guard<std::mutex> lock(sessionMutex);
    sessions[token] = newSession;

    return token;
}

unsigned int SessionManager::getUserID(const std::string& token) {
    std::lock_guard<std::mutex> lock(sessionMutex);

    if (sessions.find(token) == sessions.end()) {
        return 0;
    }

    if (time(nullptr) >= sessions[token].expiration) {
        sessions.erase(token);
        return 0;
    }

    return sessions[token].userID;
}

void SessionManager::removeSession(const std::string& token) {
    std::lock_guard<std::mutex> lock(sessionMutex);
    sessions.erase(token);
}


unsigned int SessionManager::getLoggedInUserID(const crow::request& req) {
    std::string cookies = req.get_header_value("Cookie");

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
            std::string token = cookie.substr(name.size());
            return getUserID(token);
        }

        start = end + 1;
    }

    return 0;
}
