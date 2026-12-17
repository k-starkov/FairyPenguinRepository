/************************************************************
    ABSTRACT: Database.hpp
 
    DESCRIPTION:

        This header file is the interface for our Database class,
        which manages the MySQL connection using MySQL Connector/C++.
        It defines the methods and responsibilities of the Database class,
        including establishing a connection to the database and retrieving
        environment variables with fallback options.

*************************************************************
    RESPONSIBILITIES:
        getEnvOrDefault()   - Getter to retrieve the environment variable value for the given key.

        Database()          - Constructor for initializing and establishing a connection
                              to our MySQL database.

        getConnection()     - Getter to open up a connection to our database. Defined in Database.cpp.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
30OCT2026:  Created initial Database.hpp file

PROGRAMMER: Kristofer Starkov
2NOV2026:   Moved the constructor to public:, and set it to default
            Added the headers to this file, as they are needed for 
            the unique_ptr and MySQL connection.

PROGRAMMER: Kristofer Starkov
17DEC2026:  Added getEnvOrDefault() method to retrieve environment
            variables with a fallback option.

*************************************************************/

#pragma once
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/exception.h>
#include <memory>
#include <string>

class Database {
    private:
    static std::string getEnvOrDefault(const char* key, const char* fallback);

    public:
    Database() = default;
    std::unique_ptr<sql::Connection> getConnection() const;
};