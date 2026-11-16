/************************************************************
    ABSTRACT: User.cpp

    DESCRIPTION:

    This header file is the blueprint for our User class.


*************************************************************
    RESPONSIBILITIES:
        Getters and Setters:    - Standard Getters and Setters for the User class attributes.

        Constructors:
            User()              - Default constructor with uninitialized values.

            User(email_address, - Constructor for registration form (createAccount.html).
                password_hash,
                given_name,
                surname)

            User(userID,        - Constructor for retrieving user data from the database.
                email_address,
                password_hash,
                given_name,
                surname,
                registered_at,
                user_bio,
                profile_picture,
                color_scheme)

        Functions:
            isValidEmail()          - Used to validate the email address format.
            isValidPassword()       - Used to validate the password format.

            saveToDatabase()        - Used to save the user data to the database (INSERT).
            deleteFromDatabase()    - Used to delete the user data from the database (DELETE).

            createNewAccount()      - Used to creates a new user account in the database calls saveToDatabase().
            authenticateUser()      - Used to authenticate a user by checking the provided email and password against the database.

            getUserByID()           - Used to retrieve a user from the database by their userID.
            getUserByEmail()        - Used to retrieve a user from the database by their email address.

            updateProfilePicture()  - Updates the user's profile picture path in the database.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
28OCT2026:  Created initial User.hpp header file
            Added class definition, and private User fields.

5NOV2026:   Added constructors, and Getter and Setter prototypes
            for the User class fields.
            Declared the following function prototypes:
            isValidEmail(), isValidPassword(), saveToDatabase(), deleteFromDatabase(),
            createNewAccount(), authenticateUser(), getUserByID(), getUserByEmail().

PROGRAMMER: Rishi Kathram
15NOV2026:  Added updateProfilePicture() function prototype.

PROGRAMMER: Rishi Kathram
16NOV2026: Added searchUsers() function prototype to search
           registered users by name using MySQL.

**************************************************************/

#pragma once
#include <string>
#include "crow.h"
#include <vector>

class User {
    private:
        unsigned int userID;
        std::string email_address;
        std::string password_hash;
        std::string given_name;
        std::string surname;
        std::string registered_at;
        std::string user_bio;
        std::string profile_picture;
        std::string color_scheme;

    public:
        User();

        // for registration form
        User(std::string email_address, std::string password_hash,
                std::string given_name, std::string surname);

        // for retrieving user data from the database
        User(unsigned int userID, std::string email_address, std::string password_hash,
                std::string given_name, std::string surname, std::string registered_at,
                std::string user_bio, std::string profile_picture, std::string color_scheme);

        // Getters and Setters
        unsigned int getUserID() const;

        std::string getEmailAddress() const;
        void setEmailAddress(const std::string& email_address);

        std::string getPasswordHash() const;
        void setPasswordHash(const std::string& password_hash);

        std::string getGivenName() const;
        void setGivenName(const std::string& given_name);

        std::string getSurname() const;
        void setSurname(const std::string& surname);

        std::string getRegisteredAt() const;

        std::string getUserBio() const;
        void setUserBio(const std::string& user_bio);

        std::string getProfilePicture() const;
        void setProfilePicture(const std::string& profile_picture);

        std::string getColorScheme() const;
        void setColorScheme(const std::string& color_scheme);

        std::string getDisplayName() const;
        crow::json::wvalue toJSON() const;

        static bool isValidEmail(const std::string& email_address);
        static bool isValidPassword(const std::string& password_hash);

        bool saveToDatabase();
        bool updateProfilePicture();
        bool deleteFromDatabase();

        bool createNewAccount();
        static User authenticateUser(const std::string& email_address, const std::string& password_hash);

        static User getUserByID(unsigned int userID);
        static User getUserByEmail(const std::string& email_address);
        static std::vector<User> searchUsers(const std::string& name);
};