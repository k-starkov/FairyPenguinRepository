/************************************************************
    ABSTRACT: Comment.cpp

    DESCRIPTION:

    This file contains the Constructors Function definitions for
    creating, saving, retrieving, and deleting comments.

*************************************************************
    RESPONSIBILITIES:
        Comment()                       - Default constructor.

        Comment(postID, userID,         - Used for creating a new comment.
                content)

        Comment(commentID, postID,      - Used for retrieving comments from the database.
                userID, content,
                created_at,
                givenName, surname,
                profilePicture)

        Getters and Setters:            - Standard accessors and mutators for comment fields.

        saveToDatabase()                - Save the comment to the `comments` database table.
                                          Exits if comment not null and foreign keys are valid..
                                          If commentID == 0 -> insert new comment, store commentID.
                                          Else -> update existing comment content.

        deleteFromDatabase()            - Delete the comment from the database.

        likeComment()                   - Inserts a like into `comment_likes`.
        unlikeComment()                 - Deletes a like from `comment_likes`.
        getCommentLikeCount()           - Counts total likes for a given commentID.


        getCommentByID(commentID)       - Used to get a single comment by commentID.
                                          If found, return the comment object.
                                          Else, return an empty comment.

        getCommentsByPostID(postID)     - Used to get all comments for a given postID.
                                          Joins `user_profile` to fetch author name and avatar.
                                          Orders oldest -> newest (ASC) for chronological reading.

        toJSON()                        - Used to format into JSON to send to frontend.


**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
24NOV2026:  Created initial Comment.cpp class

PROGRAMMER: Kristofer Starkov
25NOV2026:  Added likeCount, isLiked, and like/unlike methods.

*************************************************************/

#include "Comment.hpp"
#include "database/Database.hpp"
#include <iostream>
#include <cppconn/statement.h>
#include <cppconn/resultset.h>
#include <cppconn/prepared_statement.h>

// constructors
Comment::Comment()
    : commentID(0), postID(0), userID(0), content(""), created_at(""),
    givenName(""), surname(""), profilePicture(""), likeCount(0), isLiked(false) {}

Comment::Comment(unsigned int postID, unsigned int userID, std::string content)
    : commentID(0), postID(postID), userID(userID), content(content),
    likeCount(0), isLiked(false) {}

Comment::Comment(unsigned int commentID, unsigned int postID, unsigned int userID,
                 std::string content, std::string created_at,
                 std::string givenName, std::string surname,
                 std::string profilePicture,
                 unsigned int likeCount, bool isLiked)
    : commentID(commentID), postID(postID), userID(userID), content(content),
      created_at(created_at), givenName(givenName), surname(surname),
      profilePicture(profilePicture), likeCount(likeCount), isLiked(isLiked) {}

// getters and setters
unsigned int Comment::getCommentID() const { return commentID; }

unsigned int Comment::getPostID() const { return postID; }
void Comment::setPostID(unsigned int postID) {
    this->postID = postID;
}

unsigned int Comment::getUserID() const { return userID; }
void Comment::setUserID(unsigned int userID) {
    this->userID = userID;
}

std::string Comment::getContent() const { return content; }
void Comment::setContent(const std::string& content) {
    this->content = content;
}

std::string Comment::getCreatedAt() const { return created_at; }

std::string Comment::getGivenName() const { return givenName; }
std::string Comment::getSurname() const { return surname; }
std::string Comment::getProfilePicture() const { return profilePicture; }

unsigned int Comment::getLikeCount() const { return likeCount; }
bool Comment::getIsLiked() const { return isLiked; }

// database interaction
bool Comment::saveToDatabase() {
    if (this->content.empty() || this->postID == 0 || this->userID == 0) {
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        if (this->commentID == 0) {
            std::unique_ptr<sql::PreparedStatement> stmt(
                conn->prepareStatement(
                    "INSERT INTO comments (postID, userID, content, created_at) "
                    "VALUES (?, ?, ?, CURRENT_TIMESTAMP)"
                )
            );
            stmt->setUInt(1, this->postID);
            stmt->setUInt(2, this->userID);
            stmt->setString(3, this->content);
            stmt->executeUpdate();

            std::unique_ptr<sql::Statement> idStmt(conn->createStatement());
            std::unique_ptr<sql::ResultSet> res(idStmt->executeQuery("SELECT LAST_INSERT_ID() AS commentID"));
            if (res->next()) {
                this->commentID = res->getUInt("commentID");
            }
        } else {
            std::unique_ptr<sql::PreparedStatement> stmt(
                conn->prepareStatement(
                    "UPDATE comments SET content = ? WHERE commentID = ?"
                )
            );
            stmt->setString(1, this->content);
            stmt->setUInt(2, this->commentID);
            stmt->executeUpdate();
        }

        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Error saving comment to database: " << e.what() << std::endl;
        return false;
    }
}

bool Comment::deleteFromDatabase() {
    if (this->commentID == 0) {
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement("DELETE FROM comments WHERE commentID = ?")
        );
        stmt->setUInt(1, this->commentID);

        if (stmt->executeUpdate() == 0) {
            return false;
        }

        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Error deleting comment from database: " << e.what() << std::endl;
        return false;
    }
}

bool Comment::likeComment(unsigned int commentID, unsigned int userID) {
    if (commentID == 0 || userID == 0){
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "INSERT IGNORE INTO comment_likes (commentID, userID) VALUES (?, ?)" //IGNORE prevents double clicking and saving double likes
            )
        );
        stmt->setUInt(1, commentID);
        stmt->setUInt(2, userID);
        stmt->executeUpdate();
        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Error liking comment: " << e.what() << std::endl;
        return false;
    }
}

bool Comment::unlikeComment(unsigned int commentID, unsigned int userID) {
    if (commentID == 0 || userID == 0) {
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "DELETE FROM comment_likes WHERE commentID = ? AND userID = ?"
            )
        );
        stmt->setUInt(1, commentID);
        stmt->setUInt(2, userID);
        stmt->executeUpdate();
        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Error unliking comment: " << e.what() << std::endl;
        return false;
    }
}

unsigned int Comment::getCommentLikeCount( unsigned int commentID) {
    if (commentID == 0) {
        return 0;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
            "SELECT COUNT(*) AS like_count FROM comment_likes WHERE commentID = ?"
            )
        );
        stmt->setUInt(1, commentID);
        std::unique_ptr<sql::ResultSet> res(stmt->executeQuery());

        if (res->next()) {
            return res->getUInt("like_count");
        }
    } catch (sql::SQLException &e) {
        std::cerr << "Error counting comment likes: " << e.what() << std::endl;
    }
    return 0;
}

Comment Comment::getCommentByID(unsigned int commentID, unsigned int currentUserID) {
    try {
        Database db;
        auto conn = db.getConnection();

        // get comment and author
        std::unique_ptr<sql::PreparedStatement> commentStmt(
            conn->prepareStatement(
                "SELECT c.*, u.given_name, u.surname, u.profile_picture "
                "FROM comments c "
                "JOIN user_profile u ON c.userID = u.userID "
                "WHERE c.commentID = ? LIMIT 1"
            )
        );
        commentStmt->setUInt(1, commentID);
        std::unique_ptr<sql::ResultSet> commentRes(commentStmt->executeQuery());

        if (!commentRes->next()) {
            return Comment();
        }

        // get total likes count
        unsigned int likeCount = 0;
        std::unique_ptr<sql::PreparedStatement> countStmt(
            conn->prepareStatement(
                "SELECT COUNT(*) AS total FROM comment_likes WHERE commentID = ?"
            )
        );
        countStmt->setUInt(1, commentID);
        std::unique_ptr<sql::ResultSet> countRes(countStmt->executeQuery());
        if (countRes->next()) {
            likeCount = countRes->getUInt("total");
        }

        // check if current user liked this comment
        bool isLiked = false;
        std::unique_ptr<sql::PreparedStatement> likedStmt(
            conn->prepareStatement(
                "SELECT 1 FROM comment_likes WHERE commentID = ? AND userID = ? LIMIT 1"
            )
        );
        likedStmt->setUInt(1, commentID);
        likedStmt->setUInt(2, currentUserID);
        std::unique_ptr<sql::ResultSet> likedRes(likedStmt->executeQuery());
        if (likedRes->next()) {
            isLiked = true;
        }

        return Comment(
            commentRes->getUInt("commentID"),
            commentRes->getUInt("postID"),
            commentRes->getUInt("userID"),
            commentRes->isNull("content")         ? "" : commentRes->getString("content"),
            commentRes->getString("created_at"),
            commentRes->isNull("given_name")      ? "" : commentRes->getString("given_name"),
            commentRes->isNull("surname")         ? "" : commentRes->getString("surname"),
            commentRes->isNull("profile_picture") ? "" : commentRes->getString("profile_picture"),
            likeCount,
            isLiked
        );
    } catch (sql::SQLException &e) {
        std::cerr << "Database error getting comment by ID: " << e.what() << std::endl;
    }
    return Comment();
}

std::vector<Comment> Comment::getCommentsByPostID(unsigned int postID, unsigned int currentUserID) {
    std::vector<Comment> comments;
    if (postID == 0) {
        return comments;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT c.*, u.given_name, u.surname, u.profile_picture "
                "FROM comments c "
                "JOIN user_profile u ON c.userID = u.userID "
                "WHERE c.postID = ? "
                "ORDER BY c.created_at ASC"
            )
        );
        stmt->setUInt(1, postID);
        std::unique_ptr<sql::ResultSet> res(stmt->executeQuery());

        while (res->next()) {
            unsigned int commentID = res->getUInt("commentID");

            //get like count for this comment
            unsigned int likeCount = 0;
            std::unique_ptr<sql::PreparedStatement> countStmt(
                conn->prepareStatement("SELECT COUNT(*) AS total FROM comment_likes WHERE commentID = ?")
            );
            countStmt->setUInt(1, commentID);
            std::unique_ptr<sql::ResultSet> countRes(countStmt->executeQuery());
            if (countRes->next()) {
                likeCount = countRes->getUInt("total");
            }

            //check if the currentUserID liked this comment
            bool isLiked = false;
            if (currentUserID > 0) {
                std::unique_ptr<sql::PreparedStatement> likedStmt(
                    conn->prepareStatement("SELECT 1 FROM comment_likes WHERE commentID = ? AND userID = ? LIMIT 1")
                );
                likedStmt->setUInt(1, commentID);
                likedStmt->setUInt(2, currentUserID);
                std::unique_ptr<sql::ResultSet> likedRes(likedStmt->executeQuery());
                if (likedRes->next()) {
                    isLiked = true;
                }
            }

            Comment comment(
                commentID,
                res->getUInt("postID"),
                res->getUInt("userID"),
                res->isNull("content")         ? "" : res->getString("content"),
                res->getString("created_at"),
                res->isNull("given_name")      ? "" : res->getString("given_name"),
                res->isNull("surname")         ? "" : res->getString("surname"),
                res->isNull("profile_picture") ? "" : res->getString("profile_picture"),
                likeCount,
                isLiked
            );
            comments.push_back(comment);
        }
    } catch (sql::SQLException &e) {
        std::cerr << "Database error loading comments for post: " << e.what() << std::endl;
    }
    return comments;
}

crow::json::wvalue Comment::toJSON() const {
    crow::json::wvalue jsonObject;
    jsonObject["commentID"] = commentID;
    jsonObject["postID"] = postID;
    jsonObject["userID"] = userID;
    jsonObject["content"] = content;
    jsonObject["created_at"] = created_at;
    jsonObject["given_name"] = givenName;
    jsonObject["surname"] = surname;
    jsonObject["profile_picture"] = profilePicture;
    jsonObject["like_count"] = likeCount;
    jsonObject["is_liked"] = isLiked;
    return jsonObject;
}