/************************************************************
    ABSTRACT: Database.hpp
 
    DESCRIPTION:

    This header file is the blueprint for our Database class.


*************************************************************
    RESPONSIBILITIES:
        const char*     - The static constexpr chars are to easily swap compilation environments.
                            - Use:  "tcp://db:3306"          for Docker environment.
                            - Use:  "tcp://127.0.0.1:3306"   for AWS environment.

        Database()      - Constructor for initializing and establishing a connection
                          to our MySQL database.

        getConnection() - Getter to open up a connection to our database. Defined in Database.cpp.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
30OCT2026:  Created initial Database.hpp file

PROGRAMMER: Kristofer Starkov
2NOV2026:   Moved the constructor to public:, and set it to default
            Added the headers to this file, as they are needed for the unique_ptr and MySQL connection.

*************************************************************/

#pragma once
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/exception.h>
#include <memory>

class Database {
    private:
    static constexpr const char* DB_URL = "tcp://db:3306";          // Comment out in AWS environment
    //static constexpr const char* DB_URL = "tcp://127.0.0.1:3306";   // Comment out in Docker environment
    static constexpr const char* DB_USER = "root";
    static constexpr const char* DB_PASSWORD = "password123";
    static constexpr const char* DB_NAME = "vibenest_db";

    public:
    Database() = default;
    std::unique_ptr<sql::Connection> getConnection() const;
};