/************************************************************
    ABSTRACT: Media.cpp

    DESCRIPTION:

    This header file declares the functions for media model.

        Media()                                 - Default constructor.

        Media(mediaType, mediaURL)              - Used for creating a new media object.

        Media(mediaID, parentID, mediaType,    - Used for retrieving media from the database.
                mediaURL, createdAt)
        
        Getters and Setters:                    - Standard mutators for media fields

        Database Interactions
        getMediaForParentTable(conn, tableName, - Gets media from the database table by parent (post || message).
                        parentColumn, parentID)   Takes a database connections, parent table name,
                                                  The column in which connects the parent table, and the value in that column.
        
        updateMediaForParentTable(conn,         - Performs CRUD operations on media for parent (post || message).
                            tableName,            Gets existing media based on parent information, store in list of old urls.
                            parentColumn,         Deletes all media results in database connected to the parentID.
                            parentID,             Removes any media filepaths of old urls that don't match the new urls.
                            currentMedia)         Inserts new/old media that is still in currentMedia list.

        toJSON()                                - Serializes into JSON object.

*************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
20NOV2026:  Created the initial Media.cpp

**************************************************************/
#include "models/Media.hpp"
#include "storage/MediaStorage.hpp"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>

//constructors
Media::Media() : mediaID(0), parentID(0) {}

Media::Media(const std::string& mediaType, const std::string& mediaURL)
    : mediaID(0), parentID(0), mediaType(mediaType), mediaURL(mediaURL) {}

Media::Media(unsigned int mediaID, unsigned int parentID, const std::string& mediaType,
            const std::string& mediaURL, const std::string& createdAt)
    : mediaID(mediaID), parentID(parentID), mediaType(mediaType),
        mediaURL(mediaURL), createdAt(createdAt) {}

//getters and setters
unsigned int Media::getMediaID() const { return mediaID; }

unsigned int Media::getParentID() const { return parentID; }
void Media::setParentID(unsigned int parentID) {
    this->parentID = parentID;
}

std::string Media::getMediaType() const { return mediaType; }
void Media::setMediaType( const std::string& mediaType) {
    this->mediaType = mediaType;
}

std::string Media::getMediaURL() const { return mediaURL; }
void Media::setMediaURL(const std::string& mediaURL) {
    this->mediaURL = mediaURL;
}

std::string Media::getCreatedAt() const { return createdAt; }

std::vector<Media> Media::getMediaForParentTable(sql::Connection* conn, const std::string& tableName,
                                            const std::string& parentColumn, unsigned int parentID) {
    std::vector<Media> mediaList;
    std::string query = "SELECT mediaID, media_type, mediaURL, created_at FROM " + tableName +
                        " WHERE " + parentColumn + " = ? ORDER BY mediaID ASC";

    std::unique_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(query));
    stmt->setUInt(1, parentID);
    std::unique_ptr<sql::ResultSet> res(stmt->executeQuery());

    while (res->next()) {
        mediaList.emplace_back(
            res->getUInt("mediaID"),
            parentID,
            res->isNull("media_type") ? "" : res->getString("media_type"),
            res->isNull("mediaURL") ? "" : res->getString("mediaURL"),
            res->isNull("created_at") ? "" : res->getString("created_at")
        );
    }
    return mediaList;
}

bool Media::syncMediaForParentTable(sql::Connection* conn, const std::string& tableName,
                                        const std::string& parentColumn, unsigned int parentID,
                                        const std::vector<Media>& currentMedia) {
    if (parentID == 0) {
        return false;
    }

    //get existing media urls
    std::vector<std::string> oldURLs;
    std::string selectQuery = "SELECT mediaURL FROM " + tableName + " WHERE " + parentColumn + " = ?";
    std::unique_ptr<sql::PreparedStatement> selectStmt(conn->prepareStatement(selectQuery));
    selectStmt->setUInt(1, parentID);
    std::unique_ptr<sql::ResultSet> res(selectStmt->executeQuery());
    while (res->next()) {
        if (!res->isNull("mediaURL")) {
            oldURLs.push_back(res->getString("mediaURL"));
        }
    }

    //delete old rows
    std::string deleteQuery = "DELETE FROM " + tableName + " WHERE " + parentColumn + " = ?";
    std::unique_ptr<sql::PreparedStatement> deleteStmt(conn->prepareStatement(deleteQuery));
    deleteStmt->setUInt(1, parentID);
    deleteStmt->executeUpdate();

    //delete file/path of unused urls
    for (const std::string& oldURL : oldURLs) {
        bool stillExists = false;
        for (const Media& item : currentMedia) {
            if (item.getMediaURL() == oldURL) {
                stillExists = true;
                break;
            }
        }
        if (!stillExists) {
            MediaStorage::deleteFile(oldURL);
        }
    }

    //insert current media
    if (!currentMedia.empty()) {
        std::string insertQuery = "INSERT INTO " + tableName + " (" + parentColumn + 
                                    ", media_type, mediaURL) VALUES (?, ?, ?)";
        std::unique_ptr<sql::PreparedStatement> insertStmt(conn->prepareStatement(insertQuery));
        insertStmt->setUInt(1, parentID);

        for (const Media& item : currentMedia) {
            insertStmt->setString(2, item.getMediaType());
            insertStmt->setString(3, item.getMediaURL());
            insertStmt->executeUpdate();
        }
    }

    return true;
}

crow::json::wvalue Media::toJSON() const {
    crow::json::wvalue jsonObject;
    jsonObject["mediaID"] = mediaID;
    jsonObject["media_type"] = mediaType;
    jsonObject["mediaURL"] = mediaURL;
    return jsonObject;
}