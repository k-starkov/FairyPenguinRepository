/************************************************************
    ABSTRACT: Media.hpp

    DESCRIPTION:

    This header file declares the functions for media model.

        Media()                                 - Default constructor.

        Media(mediaType, mediaURL)              - Used for creating a new media object.

        Media(mediaID, parentID, mediaType,     - Used for retrieving media from the database.
                mediaURL, createdAt)
        
        Getters and Setters:                    - Standard mutators for media fields

        Database Interactions
        getMediaForParentTable(conn, tableName, - Gets media from the database table by parent (post || message).
                        parentColumn, parentID)
        
        syncMediaForParentTable(conn,           - Performs CRUD operations on media for parent (post || message).
                            tableName,
                            parentColumn,
                            parentID,
                            currentMedia)

        toJSON()

*************************************************************
    RESPONSIBILITIES:
        A class which handles post and message media.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
20NOV2026:  Created the initial Media.hpp

**************************************************************/
#pragma once
#include <string>
#include <vector>
#include <crow.h>
#include <cppconn/connection.h>

class Media {
    private:
        unsigned int mediaID;
        unsigned int parentID;
        std::string mediaType;
        std::string mediaURL;
        std::string createdAt;

    public:
        //constructors
        Media();

        Media(const std::string& mediaType, const std::string& mediaURL);

        Media(unsigned int mediaID, unsigned int parentID, const std::string& mediaType,
                const std::string& mediaURL, const std::string& createdAt = "");
        
        //getters and setters
        unsigned int getMediaID() const;

        unsigned int getParentID() const;

        void setParentID(unsigned int parentID);

        std::string getMediaType() const;
        void setMediaType(const std::string& mediaType);

        std::string getMediaURL() const;
        void setMediaURL(const std::string& mediaURL);

        std::string getCreatedAt() const;

        //database interactions
        static std::vector<Media> getMediaForParentTable(sql::Connection* conn, const std::string& tableName,
                                                    const std::string& parentColumn, unsigned int parentID);
        
        static bool syncMediaForParentTable(sql::Connection* conn, const std::string& tableName,
                                        const std::string& parentColumn, unsigned int parentID,
                                        const std::vector<Media>& currentMedia);

        crow::json::wvalue toJSON() const;
};