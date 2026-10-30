/************************************************************
    ABSTRACT: Database.hpp
 
    DESCRIPTION:

    This header file is the blueprint for our Database class.


*************************************************************
    RESPONSIBILITIES:
        const char*     - The static constexpr chars are to easily swap compilation environments.
                            - Use:  "tcp://db:3306"          for Docker environment.
                            - Use:  "tcp://127.0.0.1:3306"   for AWS environment.

        connection      - A unique_ptr to safely hold our database connection.
                          Safely deletes/manages memory when it goes out of scope.

        Database()      - Constructor for initializing and establishing a connection
                          to our MySQL database.

        getConnection() - Getter to open up a connection, where you can perform operations
                          on our database. The connection is automatically closed when it
                          goes out of scope (due to unique_ptr).

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
30OCT2026:  Created initial Database.hpp file

*************************************************************/

#pragma once
#include <memory>


class Database {
    private:
    static constexpr const char* DB_URL = "tcp://db:3306";          // Comment out in AWS environment
    //static constexpr const char* DB_URL = "tcp://127.0.0.1:3306";   // Comment out in Docker environment
    static constexpr const char* DB_USER = "root";
    static constexpr const char* DB_PASSWORD = "password123";
    static constexpr const char* DB_NAME = "vibenest_db";

    std::unique_ptr<sql::Connection> connection;

    public:
    Database();
    sql::Connection* getConnection() const;
};