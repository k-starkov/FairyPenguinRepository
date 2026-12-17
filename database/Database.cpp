/************************************************************
    ABSTRACT: Database.cpp
 
    DESCRIPTION:

        This file establishes the Database class where we manage
        our MySQL connection using MySQL Connector/C++.
        It attempts to establish the connection and set the schema.
        It can be called from other parts of the application by
        instantiating a Database object and calling getConnection().


*************************************************************
    RESPONSIBILITIES:
        getEnvOrDefault()   - Getter to retrieve the environment variable value for the given key.
                              If the environment variable is not set, it returns the fallback value.
                              Useful for retrieving database connection parameters from environment variables.

        getConnection()     - Getter to open up a connection, where you can perform operations
                              on the database. The connection is automatically closed when it
                              goes out of scope (due to unique_ptr).

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
30OCT2026:  Created initial Database.cpp file

PROGRAMMER: Kristofer Starkov
2NOV2026:   Removed the constructor, as it's already in Database.hpp.
            Modified getConnection() method to return a unique_ptr to the database connection.
            Moved the #include headers to Database.hpp

PROGRAMMER: Kristofer Starkov
17DEC2026:  Added getEnvOrDefault() method to retrieve environment
            variables with a fallback option.

*************************************************************/

#include "Database.hpp"
#include <cstdlib>

std::string Database::getEnvOrDefault(const char* key, const char* fallback) {
    const char* val = std::getenv(key);
    return (val != nullptr) ? std::string(val) : std::string(fallback);
}

std::unique_ptr<sql::Connection> Database::getConnection() const {
    try {
        std::string url = getEnvOrDefault("DB_URL", "tcp://db:3306");
        std::string user = getEnvOrDefault("DB_USER", "root");
        std::string password = getEnvOrDefault("DB_PASSWORD", "");
        std::string dbName = getEnvOrDefault("DB_NAME", "vibenest_db");

        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        std::unique_ptr<sql::Connection> connection(driver->connect(url, user, password));
        connection->setSchema(dbName);
        return connection;
    } catch (sql::SQLException &e) {
        throw;
    }
}