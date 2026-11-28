/************************************************************
    ABSTRACT: Comment.hpp

    DESCRIPTION:

    This header file contains the class declaration for
    creating, saving, retrieving, and deleting comments on posts.

*************************************************************
    RESPONSIBILITIES:
        Constructors:
            Comment()                   - Default constructor.
            Comment(postID, userID,     - Used for creating a new comment.
                    content)
            Comment(commentID, postID,  - Used for retrieving comments from the database.
                    userID, content,
                    created_at,
                    givenName, surname,
                    profilePicture,
                    likeCount, isLiked)

        Getters and Setters:            - Standard accessors and mutators for comment fields.

        Database Functions:
            saveToDatabase()            - Inserts a new comment or updates an existing one.
            deleteFromDatabase()        - Deletes the comment from the database.
            likeComment()               - Adds a like to a comment from a user.
            unlikeComment()             - Removes a users like from a comment.
            getCommentLikeCount()       - Gets the total like count for a comment.
            getCommentByID(commentID)   - Gets a single comment by its commentID.
            getCommentsByPostID(postID) - Gets all comments attached to a specific post.

        Serialization:
            toJSON()                    - Formats comment data into JSON for the frontend.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
24NOV2026:  Created initial Comment.hpp file.

PROGRAMMER: Kristofer Starkov
25NOV2026:  Added likeCount, isLiked fields, and like/unlike functions.

*************************************************************/
#pragma once
#include <string>
#include <vector>
#include <crow.h>

class Comment {
    private:
        unsigned int commentID;
        unsigned int postID;
        unsigned int userID;
        std::string content;
        std::string created_at;
        std::string givenName;
        std::string surname;
        std::string profilePicture;
        unsigned int likeCount;
        bool isLiked;

    public:
        // constructors
        Comment();

        Comment(unsigned int postID, unsigned int userID, std::string content);

        Comment(unsigned int commentID, unsigned int postID, unsigned int userID,
            std::string content, std::string created_at,
            std::string givenName = "", std::string surname = "",
            std::string profilePicture = "",
            unsigned int likeCount = 0, bool isLiked = false);

        // getters and setters
        unsigned int getCommentID() const;

        unsigned int getPostID() const;
        void setPostID(unsigned int postID);

        unsigned int getUserID() const;
        void setUserID(unsigned int userID);

        std::string getContent() const;
        void setContent(const std::string& content);

        std::string getCreatedAt() const;

        std::string getGivenName() const;
        std::string getSurname() const;
        std::string getProfilePicture() const;

        unsigned int getLikeCount() const;
        bool getIsLiked() const;

        // database interactions
        bool saveToDatabase();
        bool deleteFromDatabase();

        static bool likeComment(unsigned int commentID, unsigned int userID);
        static bool unlikeComment(unsigned int commentID, unsigned int userID);
        static unsigned int getCommentLikeCount(unsigned int commentID);

        static Comment getCommentByID(unsigned int commentID, unsigned int currentUserID = 0);
        static std::vector<Comment> getCommentsByPostID(unsigned int postID, unsigned int currentUserID = 0);

        crow::json::wvalue toJSON() const;
};