/************************************************************
    ABSTRACT: Post.hpp

    DESCRIPTION:

    This header file contains the class declaration for the Post,
    representing the posts database table.

*************************************************************
    RESPONSIBILITIES:
        Post();                         - Default constructor.

        Post(unsigned int userID,       - Used for creating a new post.
            std::string content)

        Post(unsigned int postID,       - Used for retrieving posts from the database.
            unsigned int userID,
            std::string content,
            std::string created_at)

        Getters and Setters:            - Standard mutators for post properties.

        saveToDatabase()                - Save the post to the `posts` database table.

        deleteFromDatabase()            - Delete the post from the database.

        getPostByID(                    - Used to get posts by postID.
            unsigned int postID)

        getPostsByUserID(               - Used to get posts by userID.
            unsigned int userID)

        getAllFeedPosts();              - Used to get all recent posts.

        toJSON()                        - Used to format into JSON to send to frontend


**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial Posts.hpp header file with private fields
            and function prototypes.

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

    public:
        // constructors
        Post();

        // for post creation
        Post(unsigned int userID, std::string content);

        // for retrieving from the database
        Post(unsigned int postID, unsigned int userID,
            std::string content, std::string created_at);

        // getters and setters
        unsigned int getPostID() const;

        unsigned int getUserID() const;
        void setUserID(unsigned int userID);

        std::string getContent() const;
        void setContent(const std::string& content);

        std::string getCreatedAt() const;

        bool saveToDatabase();
        bool deleteFromDatabase();

        static Post getPostByID(unsigned int postID);
        static std::vector<Post> getPostsByUserID(unsigned int userID);
        static std::vector<Post> getAllFeedPosts();

        crow::json::wvalue toJSON() const;
};