/************************************************************
    ABSTRACT: Database.cpp
 
    DESCRIPTION:

        This file is to establish the This Class is where we manage
        our MySQL connection using MySQL Connector/C++.
        It attempts to establish the connection and set the schema.
        It can be called from other parts of the application by
        instantiating a Database object and calling getConnection().


*************************************************************
    RESPONSIBILITIES:
        getConnection() - Getter to open up a connection, where you can perform operations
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

*************************************************************/

#include "Database.hpp"

std::unique_ptr<sql::Connection> Database::getConnection() const {
    try {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        std::unique_ptr<sql::Connection> connection(driver->connect(DB_URL, DB_USER, DB_PASSWORD));
        connection->setSchema(DB_NAME);
        return connection;
    } catch (sql::SQLException &e) {
        throw;
    }
}