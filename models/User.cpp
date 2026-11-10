
/************************************************************
    ABSTRACT: User.cpp

    DESCRIPTION:

    This implementation file contains the definitions for
    the User class methods. It handles user registration,
    login, profile information, and database operations.
    It also allows users to search for registered users
    by first name or last name.

*************************************************************
    RESPONSIBILITIES:
        Constructors:
            User() - Default constructor.

            User(email_address, password_hash,
                 given_name, surname)
                - Constructor for registration.

            User(userID, email_address, password_hash,
                 given_name, surname, registered_at,
                 user_bio, profile_picture, color_scheme)
                - Constructor for retrieving user data.

        Getters and Setters:
            Standard Getters and Setters for User fields.

        Primary Functions:
            isValidEmail()
                - Validates the email address format.

            isValidPassword()
                - Validates the password format.

            saveToDatabase()
                - Saves or updates user information.

            deleteFromDatabase()
                - Deletes a user from the database.

            createNewAccount()
                - Creates a new user account.

            authenticateUser()
                - Checks the user's email and password.

            getUserByID()
                - Retrieves a user by their ID.

            getUserByEmail()
                - Retrieves a user by their email address.

            searchUsers()
                - Searches registered users by first name
                  or last name using MySQL.

            toJSON()
                - Converts user information into JSON.

            getDisplayName()
                - Returns the user's display name.

        Helper Functions:
            sqlValue()
                - Handles empty values in SQL queries.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov

29OCT2026:  Created initial User.cpp implementation file.
            Added class definition and private User fields.

5NOV2026:   Added constructors, getters and setters.
            Implemented isValidEmail(), isValidPassword(),
            saveToDatabase(), deleteFromDatabase(),
            sqlValue(), and toJSON().

7NOV2026:   Implemented createNewAccount(),
            authenticateUser(), getUserByID(),
            getUserByEmail(), and getDisplayName().

PROGRAMMER: Rishi Kathram

10NOV2026:  Updated description and responsibilities.
            Added searchUsers() function to search
            registered users by first name or last name.
            Used a prepared SQL statement for searching.

*************************************************************/

#include "User.hpp"
#include "database/Database.hpp"

#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>

#include <memory>
#include <iostream>
#include <cctype>
#include <vector>


// Helper function for SQL/JSON parsing
std::string sqlValue(const std::string& value) {
    if (value.empty()) {
        return "NULL";
    } else {
        return "'" + value + "'";
    }
}


// Constructors
User::User()
    : userID(0), email_address(""), password_hash(""),
      given_name(""), surname(""), registered_at(""),
      user_bio(""), profile_picture(""), color_scheme("") {}


User::User(std::string email_address, std::string password_hash,
           std::string given_name, std::string surname)
    : userID(0),
      email_address(email_address),
      password_hash(password_hash),
      given_name(given_name),
      surname(surname),
      registered_at(""),
      user_bio(""),
      profile_picture(""),
      color_scheme("") {}


User::User(unsigned int userID, std::string email_address,
           std::string password_hash, std::string given_name,
           std::string surname, std::string registered_at,
           std::string user_bio, std::string profile_picture,
           std::string color_scheme)
    : userID(userID),
      email_address(email_address),
      password_hash(password_hash),
      given_name(given_name),
      surname(surname),
      registered_at(registered_at),
      user_bio(user_bio),
      profile_picture(profile_picture),
      color_scheme(color_scheme) {}


// Getters and Setters
unsigned int User::getUserID() const {
    return userID;
}

std::string User::getEmailAddress() const {
    return email_address;
}

void User::setEmailAddress(const std::string& email_address) {
    this->email_address = email_address;
}

std::string User::getPasswordHash() const {
    return password_hash;
}

void User::setPasswordHash(const std::string& password_hash) {
    this->password_hash = password_hash;
}

std::string User::getGivenName() const {
    return given_name;
}

void User::setGivenName(const std::string& given_name) {
    this->given_name = given_name;
}

std::string User::getSurname() const {
    return surname;
}

void User::setSurname(const std::string& surname) {
    this->surname = surname;
}

std::string User::getRegisteredAt() const {
    return registered_at;
}

std::string User::getUserBio() const {
    return user_bio;
}

void User::setUserBio(const std::string& user_bio) {
    this->user_bio = user_bio;
}

std::string User::getProfilePicture() const {
    return profile_picture;
}

void User::setProfilePicture(const std::string& profile_picture) {
    this->profile_picture = profile_picture;
}

std::string User::getColorScheme() const {
    return color_scheme;
}

void User::setColorScheme(const std::string& color_scheme) {
    this->color_scheme = color_scheme;
}


// Validation Functions
bool User::isValidEmail(const std::string& email_address) {

    std::string validEmails[] = {
        "@gmail.com",
        "@yahoo.com",
        "@outlook.com",
        "@hotmail.com",
        "@aol.com",
        "@asrcfederal.com",
        "@rowan.edu"
    };

    for (const auto& domain : validEmails) {
        if (email_address.find(domain) != std::string::npos
            && email_address.find(domain) != 0) {
            return true;
        }
    }

    return false;
}


bool User::isValidPassword(const std::string& password_hash) {

    bool hasUppercase = false;
    bool hasLowercase = false;
    bool hasDigit = false;
    bool hasSpecialChar = false;
    bool hasMinLength = password_hash.length() >= 8;

    for (char ch : password_hash) {
        if (std::isupper(ch)) hasUppercase = true;
        else if (std::islower(ch)) hasLowercase = true;
        else if (std::isdigit(ch)) hasDigit = true;
        else if (std::ispunct(ch)) hasSpecialChar = true;
    }

    return hasUppercase && hasLowercase &&
           hasDigit && hasSpecialChar && hasMinLength;
}


// Database Interaction Functions
bool User::saveToDatabase() {

    if (!isValidEmail(this->email_address) ||
        !isValidPassword(this->password_hash)) {
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::Statement> stmt(
            conn->createStatement()
        );

        if (this->userID == 0) {

            std::string query =
                "INSERT INTO user_profile "
                "(email_address, password_hash, given_name, surname, "
                "user_bio, profile_picture, color_scheme) VALUES ("
                "'" + this->email_address + "', "
                "'" + this->password_hash + "', "
                + sqlValue(given_name) + ", "
                + sqlValue(surname) + ", "
                + sqlValue(user_bio) + ", "
                + sqlValue(profile_picture) + ", "
                + sqlValue(color_scheme) + ")";

            stmt->executeUpdate(query);

            std::unique_ptr<sql::ResultSet> res(
                stmt->executeQuery(
                    "SELECT LAST_INSERT_ID() AS userID"
                )
            );

            if (res->next()) {
                this->userID = res->getUInt("userID");
            }

        } else {

            std::string query =
                "UPDATE user_profile SET "
                "email_address = '" + this->email_address + "', "
                "password_hash = '" + this->password_hash + "', "
                "given_name = " + sqlValue(this->given_name) + ", "
                "surname = " + sqlValue(this->surname) + ", "
                "user_bio = " + sqlValue(this->user_bio) + ", "
                "profile_picture = " + sqlValue(this->profile_picture) + ", "
                "color_scheme = " + sqlValue(this->color_scheme) + " "
                "WHERE userID = " + std::to_string(this->userID);

            stmt->executeUpdate(query);
        }

        return true;

    } catch (sql::SQLException &e) {
        return false;
    }
}


bool User::deleteFromDatabase() {

    try {
        if (this->userID == 0) {
            return false;
        }

        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::Statement> stmt(
            conn->createStatement()
        );

        std::string query =
            "DELETE FROM user_profile WHERE userID = " +
            std::to_string(this->userID);

        stmt->executeUpdate(query);

        return true;

    } catch (sql::SQLException &e) {
        return false;
    }
}


// Account Management Functions
bool User::createNewAccount() {

    User userAlreadyExists =
        User::getUserByEmail(this->email_address);

    if (userAlreadyExists.getUserID() != 0) {
        return false;
    }

    return this->saveToDatabase();
}


User User::authenticateUser(
    const std::string& email_address,
    const std::string& password_hash) {

    User user = User::getUserByEmail(email_address);

    if (user.getUserID() != 0 &&
        user.getPasswordHash() == password_hash) {
        return user;
    }

    return User();
}


// Retrieve User by ID
User User::getUserByID(unsigned int userID) {

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::Statement> stmt(
            conn->createStatement()
        );

        std::string query =
            "SELECT * FROM user_profile WHERE userID = " +
            std::to_string(userID);

        std::unique_ptr<sql::ResultSet> res(
            stmt->executeQuery(query)
        );

        if (res->next()) {
            return User(
                res->getUInt("userID"),
                res->getString("email_address"),
                res->getString("password_hash"),
                res->isNull("given_name") ? "" :
                    res->getString("given_name"),
                res->isNull("surname") ? "" :
                    res->getString("surname"),
                res->getString("registered_at"),
                res->isNull("user_bio") ? "" :
                    res->getString("user_bio"),
                res->isNull("profile_picture") ? "" :
                    res->getString("profile_picture"),
                res->isNull("color_scheme") ? "" :
                    res->getString("color_scheme")
            );
        }

    } catch (sql::SQLException &e) {
        std::cerr << "Database error: "
                  << e.what() << std::endl;
    }

    return User();
}


// Retrieve User by Email
User User::getUserByEmail(const std::string& email_address) {

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::Statement> stmt(
            conn->createStatement()
        );

        std::string query =
            "SELECT * FROM user_profile WHERE email_address = '" +
            email_address + "'";

        std::unique_ptr<sql::ResultSet> res(
            stmt->executeQuery(query)
        );

        if (res->next()) {
            return User(
                res->getUInt("userID"),
                res->getString("email_address"),
                res->getString("password_hash"),
                res->isNull("given_name") ? "" :
                    res->getString("given_name"),
                res->isNull("surname") ? "" :
                    res->getString("surname"),
                res->getString("registered_at"),
                res->isNull("user_bio") ? "" :
                    res->getString("user_bio"),
                res->isNull("profile_picture") ? "" :
                    res->getString("profile_picture"),
                res->isNull("color_scheme") ? "" :
                    res->getString("color_scheme")
            );
        }

    } catch (sql::SQLException &e) {
        std::cerr << "Database error: "
                  << e.what() << std::endl;
    }

    return User();
}


// Search registered users by first name or last name
std::vector<User> User::searchUsers(
    const std::string& searchText) {

    std::vector<User> users;

    if (searchText.empty()) {
        return users;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT userID, given_name, surname "
                "FROM user_profile "
                "WHERE given_name LIKE ? OR surname LIKE ? "
                "ORDER BY given_name, surname "
                "LIMIT 50"
            )
        );

        std::string searchPattern = "%" + searchText + "%";

        stmt->setString(1, searchPattern);
        stmt->setString(2, searchPattern);

        std::unique_ptr<sql::ResultSet> res(
            stmt->executeQuery()
        );

        while (res->next()) {

            unsigned int id = res->getUInt("userID");

            std::string firstName =
                res->isNull("given_name") ? "" :
                res->getString("given_name");

            std::string lastName =
                res->isNull("surname") ? "" :
                res->getString("surname");

            User user;

            user.userID = id;
            user.given_name = firstName;
            user.surname = lastName;

            users.push_back(user);
        }

    } catch (sql::SQLException &e) {
        std::cerr << "Error searching users: "
                  << e.what() << std::endl;
    }

    return users;
}


// Convert User to JSON
crow::json::wvalue User::toJSON() const {

    crow::json::wvalue jsonObject;

    jsonObject["userID"] = userID;
    jsonObject["email_address"] = email_address;
    jsonObject["display_name"] = getDisplayName();
    jsonObject["given_name"] = given_name;
    jsonObject["surname"] = surname;
    jsonObject["registered_at"] = registered_at;
    jsonObject["user_bio"] = user_bio;
    jsonObject["profile_picture"] = profile_picture;
    jsonObject["color_scheme"] = color_scheme;

    return jsonObject;
}


// Get User Display Name
std::string User::getDisplayName() const {

    if (!given_name.empty() && !surname.empty()) {
        return given_name + " " + surname;

    } else if (!given_name.empty()) {
        return given_name;

    } else if (!surname.empty()) {
        return surname;

    } else {
        return email_address;
    }
}
