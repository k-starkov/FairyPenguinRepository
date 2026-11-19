/************************************************************
    ABSTRACT: Post.hpp

    DESCRIPTION:

    This header file contains the class declaration for the Post,
    representing the posts database table.

*************************************************************
    RESPONSIBILITIES:
        Post();                         - Default constructor.

        Post(userID, content)           - Used for creating a new post.

        Post(postID, userID,            - Used for retrieving posts from the database.
            content, created_at,
            givenName, surname,
            profilePicture,
            mediaType, mediaURL)

        Getters and Setters:            - Standard mutators for post properties.

        saveToDatabase()                - Save the post to the `posts` database table.

        deleteFromDatabase()            - Delete the post from the database.

        getPostByID(postID)             - Used to get posts by postID.

        getPostsByUserID(userID)        - Used to get posts by userID.

        getPostsFeed(userID,            - Used to get posts feed from friends.
            limit = 20, offset = 0)       Limit = 20, and offset = 0 are used for scrolling pagination,
                                          which will be received from the frontend to the backend route handler.

        toJSON()                        - Used to format into JSON to send to frontend


**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial Posts.hpp header file with private fields
            and function prototypes.

13NOV2026:  Updated this headerfile to reflect changes in Post.cpp

PROGRAMMER: Kristofer Starkov
17NOV2026:  Updated constructor to include a user profile picture for their post avatar.

PROGRAMMER: Kristofer Starkov
18NOV2026:  Updated fields to include media information stored in parallel vectors.
            added getMediaTypes(), getMediaURLs(), and addMedia().

*************************************************************/
#pragma once
#include <string>
#include <vector>
#include <crow.h>

class Post {
    private:
        unsigned int postID;
        unsigned int userID;
        std::string content;
        std::string created_at;
        std::string givenName;
        std::string surname;
        std::string profilePicture;
        std::vector<std::string> mediaTypes;
        std::vector<std::string> mediaURLs;

    public:
        // constructors
        Post();

        Post(unsigned int userID, std::string content);

        Post(unsigned int postID, unsigned int userID,
            std::string content, std::string created_at,
            std::string givenName = "", std::string surname = "",
            std::string profilePicture = "");

        // getters and setters
        unsigned int getPostID() const;

        unsigned int getUserID() const;
        void setUserID(unsigned int userID);

        std::string getContent() const;
        void setContent(const std::string& content);

        std::string getCreatedAt() const;

        const std::vector<std::string>& getMediaTypes() const;
        const std::vector<std::string>& getMediaURLs() const;
        void addMedia(const std::string& mediaType, const std::string& mediaURL);

        bool saveToDatabase();
        bool deleteFromDatabase();

        static Post getPostByID(unsigned int postID);
        static std::vector<Post> getPostsByUserID(unsigned int userID);
        static std::vector<Post> getPostsFeed(unsigned int userID, unsigned int limit = 50, unsigned int offset = 0);

        crow::json::wvalue toJSON() const;
};