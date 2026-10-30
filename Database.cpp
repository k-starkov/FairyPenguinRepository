/************************************************************
    ABSTRACT: Database.cpp
 
    DESCRIPTION:

        This header file is to establish the This Class is where we manage
        our MySQL connection using MySQL Connector/C++.
        It attempts to establish the connection and set the schema.
        It can be called from other parts of the application using getConnection().


*************************************************************
    RESPONSIBILITIES:
        Database()      - Constructor which initializes and establishes a connection
                          to our MySQL database.

        getConnection() - Getter to open up a connection, where you can perform operations
                          on the database. The connection is automatically closed when it
                          goes out of scope (due to unique_ptr).

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
30OCT2026:  Created initial Database.cpp file

*************************************************************/

#include "Database.hpp"
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/exception.h>


Database::Database() {
    try {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        connection.reset(driver->connect(DB_URL, DB_USER, DB_PASSWORD));
        connection->setSchema(DB_NAME);

    } catch (sql::SQLException &e) {
        connection.reset();
    }
}

sql::Connection* Database::getConnection() const {
    return connection.get();
}