/************************************************************
    ABSTRACT: Post.cpp

    DESCRIPTION:

    This file contains the Constuctors and Function definitions
    for creating, saving, and getting posts.

*************************************************************
    RESPONSIBILITIES:
        Post()                          - Default constructor.

        Post(userID,                    - Used for creating a new post.
            content)

        Post(postID, userID,             - Used for retrieving posts from the database.
            content, created_at,
            given_name, surname,
            profilePicture, likeCount,
            commentCount, isLiked)

        Getters and Setters:            - Standard mutators for post properties and media management.

        saveToDatabase()                - Save the post to the `posts` database table.
                                          Exits if the post is completely empty.
                                          If post doesn't exist -> create/insert new post, store postID
                                          Else update an existing post.
                                            If the post contains media,
                                            Get those media urls, delete them from the table.
                                            Delete the file path to any unused old urls.
                                          Insert any new/saved media into the post_media table.

        deleteFromDatabase()            - Delete the post from the database.

        likePost()                      - Inserts a like into `post_likes`.
        unlikePost()                    - Deletes a like from `post_likes`.
        getPostLikeCount()              - Counts total likes for a given postID.

        getPostByID(postID)             - Used to get posts by postID.
                                          If there is is a post by that ID, return it.
                                          Else, return an empty post.

        getPostsByUserID(userID)        - Used to get posts by userID.
                                          Takes a userID as a parameter,
                                          Queries the DB for oldest-most recent creation order of posts by userID
                                          Loops through each ResultSet and stores/returns them in a vector of posts

        getPostsFeed(userID,            - Used to get recent posts by userID with pagination (limit, offset).
                       limit, offset)     Get all posts, names, profile pics of a users friends.
                                          Order them descending (newest -> oldest).
                                          While there are rows, populate posts with the given results.
                                          Get any media that belong to any posts, and add them to the post.
                                          Store them in a list.

        toJSON()                        - Used to format into JSON to send to frontend


**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
10NOV2026:  Created initial Posts.cpp file.

PROGRAMMER: Kristofer Starkov
13NOV2026:  Updated Posts database constructor to accept given_name, and surname 

PROGRAMMER: Kristofer Starkov
15NOV2026:  Updated 6 parameter constructor.
            Forgot to include the givenName and surnam initialization

PROGRAMMER: Kristofer Starkov
17NOV2026:  Added prepared statements to saveToDatabase();
            Updated post to include a users avatar.

PROGRAMMER: Kristofer Starkov
19NOV2026:  Updated to include media in posts.
            Added vectors for media information (type/url)
            Updated saveToDatabase(), getPostByID(), getPostByUserID(),
            getPostsFeed(), toJSON().

PROGRAMMER: Kristofer Starkov
20NOV2026:  Added edit/update media functionality to saveToDatabase()

PROGRAMMER: Kristofer Starkov
21NOV2026:  Updated all statements prepared statements for consistency

PROGRAMMER: Kristofer Starkov
26NOV2026:  Added likeCount, commentCount., isLiked, and like/unlike methods.
            
*************************************************************/
#include "Post.hpp"
#include "database/Database.hpp"
#include "storage/MediaStorage.hpp"
#include <iostream>
#include <cppconn/statement.h>
#include <cppconn/resultset.h>
#include <cppconn/prepared_statement.h>


Post::Post()
    : postID(0), userID(0), content(""), created_at(""),
    likeCount(0), commentCount(0), isLiked(false) {}

Post::Post(unsigned int userID, std::string content)
    : postID(0), userID(userID), content(content),
    likeCount(0), commentCount(0), isLiked(false) {}

Post::Post(unsigned int postID, unsigned int userID, std::string content,
    std::string created_at, std::string givenName, std::string surname,
    std::string profilePicture, unsigned int likeCount, unsigned int commentCount,
    bool isLiked)
    : postID(postID), userID(userID), content(content), created_at(created_at),
    givenName(givenName), surname(surname), profilePicture(profilePicture),
    likeCount(likeCount), commentCount(commentCount), isLiked(isLiked) {}

// getters and setters
unsigned int Post::getPostID() const { return postID; } // read only -> autogenerated postID from database

unsigned int Post::getUserID() const { return userID; }
void Post::setUserID(unsigned int userID) {
    this->userID = userID;
}

std::string Post::getContent() const { return content; }
void Post::setContent(const std::string& content) {
    this->content = content;
}

std::string Post::getCreatedAt() const { return created_at; }

unsigned int Post::getLikeCount() const { return likeCount; }
unsigned int Post::getCommentCount() const { return commentCount; }
bool Post::getIsLiked() const { return isLiked; }

const std::vector<Media>& Post::getMediaList() const {
    return mediaList;
}

void Post::setMediaList(const std::vector<Media>& mediaList) {
    this->mediaList = mediaList;
}

void Post::addMedia(const std::string& mediaType, const std::string& mediaURL) {
    this->mediaList.emplace_back(mediaType, mediaURL);
}

void Post::addMedia(const Media& media) {
    this->mediaList.push_back(media);
}

void Post::clearMedia() {
    this->mediaList.clear();
}

bool Post::saveToDatabase() {
    // avoid blank/empty posts
    if (this->content.empty() && this->mediaList.empty()){
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        // creates a new post
        if (this->postID == 0) {
            std::unique_ptr<sql::PreparedStatement> stmt(
                conn->prepareStatement(
                    "INSERT INTO posts (userID, content, created_at) VALUES (?, ?, CURRENT_TIMESTAMP)"
                )
            );
            stmt->setUInt(1, this->userID);
            stmt->setString(2, this->content);
            stmt->executeUpdate();

            std::unique_ptr<sql::Statement> idStmt(conn->createStatement());
            std::unique_ptr<sql::ResultSet> res(idStmt->executeQuery("SELECT LAST_INSERT_ID() AS postID"));
            if (res->next()) {
                this->postID = res->getUInt("postID");
            }
            
        } else {    // update an existing post
            std::unique_ptr<sql::PreparedStatement> stmt(
                conn->prepareStatement(
                    "UPDATE posts SET content = ? WHERE postID = ?"
                )
            );
            stmt->setString(1, this->content);
            stmt->setUInt(2, this->postID);
            stmt->executeUpdate();
        }

        // synchronize media in post_media (inserts, updates, deletes)
        if (this->postID > 0) {
            Media::syncMediaForParentTable(conn.get(), "post_media", "postID", this->postID, this->mediaList);
        }

        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Error saving post to database: " << e.what() << std::endl;
        return false;
    }
}

bool Post::deleteFromDatabase() {
    if (this->postID == 0) {
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement("DELETE FROM posts WHERE postID = ?")
        );
        stmt->setUInt(1, this->postID);
        
        if (stmt->executeUpdate() == 0) {
            return false;
        }

        for (const Media& media : this->mediaList) {
            MediaStorage::deleteFile(media.getMediaURL());
        }

        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Database error: " << e.what() << std::endl;
        return false;
    }
}

bool Post::likePost(unsigned int postID, unsigned int userID) {
    if (postID == 0 || userID == 0) {
        return false;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "INSERT IGNORE INTO post_likes (postID, userID) VALUES (?, ?)"  //IGNORE prevents double clicking and saving double likes

            )
        );
        stmt->setUInt(1, postID);
        stmt->setUInt(2, userID);
        stmt->executeUpdate();
        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Error liking post: " << e.what() << std::endl;
        return false;
    }
}

bool Post::unlikePost(unsigned int postID, unsigned int userID) {
    if (postID == 0 || userID == 0) {
        return false;
    }
    
    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "DELETE FROM post_likes WHERE postID = ? AND userID = ?"
            )
        );
        stmt->setUInt(1, postID);
        stmt->setUInt(2, userID);
        stmt->executeUpdate();
        return true;
    } catch (sql::SQLException &e) {
        std::cerr << "Error unliking post: " << e.what() << std::endl;
        return false;
    }
}

unsigned int Post::getPostLikeCount(unsigned int postID) {
    if (postID == 0) {
        return 0;
    }

    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT COUNT(*) AS like_count from post_likes WHERE postID = ?"
            )
        );
        stmt->setUInt(1, postID);
        std::unique_ptr<sql::ResultSet> res(stmt->executeQuery());
        
        if (res->next()) {
            return res->getUInt("like_count");
        }
    } catch (sql::SQLException &e) {
        std::cerr << "Error counting post likes: " << e.what() << std::endl;
    }
    return 0;
}


Post Post::getPostByID(unsigned int postID, unsigned int currentUserID) {
    try {
        Database db;
        auto conn = db.getConnection();
        
        // get post and author
        std::unique_ptr<sql::PreparedStatement> postStmt(
            conn->prepareStatement(
                "SELECT p.*, u.given_name, u.surname, u.profile_picture "
                "FROM posts p "
                "JOIN user_profile u ON p.userID = u.userID "
                "WHERE p.postID = ? LIMIT 1"
            )
        );
        postStmt->setUInt(1, postID);
        std::unique_ptr<sql::ResultSet> postRes(postStmt->executeQuery());
        if (!postRes->next()) {
            return Post();
        }

        // get total likes count
        unsigned int likeCount = 0;
        std::unique_ptr<sql::PreparedStatement> likeStmt(
            conn->prepareStatement(
                "SELECT COUNT(*) AS total FROM post_likes WHERE postID = ?"
            )
        );
        likeStmt->setUInt(1, postID);
        std::unique_ptr<sql::ResultSet> likeRes(likeStmt->executeQuery());
        if (likeRes->next()) {
            likeCount = likeRes->getUInt("total");
        }

        // get total comments count
        unsigned int commentCount = 0;
        std::unique_ptr<sql::PreparedStatement> commentStmt(
            conn->prepareStatement("SELECT COUNT(*) AS total FROM comments WHERE postID = ?")
        );
        commentStmt->setUInt(1, postID);
        std::unique_ptr<sql::ResultSet> commentRes(commentStmt->executeQuery());
        if (commentRes->next()) {
            commentCount = commentRes->getUInt("total");
        }

        // check if current user liked this comment
        bool isLiked = false;
        if (currentUserID > 0) {
            std::unique_ptr<sql::PreparedStatement> likedStmt(
                conn->prepareStatement(
                    "SELECT 1 FROM post_likes WHERE postID = ? AND userID = ? LIMIT 1"
                )
            );
            likedStmt->setUInt(1, postID);
            likedStmt->setUInt(2, currentUserID);
            std::unique_ptr<sql::ResultSet> likedRes(likedStmt->executeQuery());
            if (likedRes->next()) {
                isLiked = true;
            }
        }

        Post post(postRes->getUInt("postID"),
            postRes->getUInt("userID"),
            postRes->isNull("content") ? "" : postRes->getString("content"),
            postRes->getString("created_at"),
            postRes->isNull("given_name") ? "" : postRes->getString("given_name"),
            postRes->isNull("surname") ? "" : postRes->getString("surname"),
            postRes->isNull("profile_picture") ? "" : postRes->getString("profile_picture"),
            likeCount,
            commentCount,
            isLiked
        );
        postRes.reset();

        // get any media that may be attached
        post.setMediaList(
            Media::getMediaForParentTable(conn.get(), "post_media", "postID", post.getPostID())
        );
        return post;

    } catch (sql::SQLException &e) {
        std::cerr << "Database error: " << e.what() << std::endl;
    }
    return Post();
}

std::vector<Post> Post::getPostsByUserID(unsigned int userID, unsigned int currentUserID) {
    std::vector<Post> posts;
    try {
        Database db;
        auto conn = db.getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement("SELECT * FROM posts WHERE userID = ? ORDER BY created_at DESC")
        );
        stmt->setUInt(1, userID);
        std::unique_ptr<sql::ResultSet> postRes(stmt->executeQuery());

        while (postRes->next()) {
            unsigned int postID = postRes->getUInt("postID");

            //get total like count
            unsigned int likeCount = 0;
            std::unique_ptr<sql::PreparedStatement> likeStmt(
                conn->prepareStatement("SELECT COUNT(*) AS total FROM post_likes WHERE postID = ?")
            );
            likeStmt->setUInt(1, postID);
            std::unique_ptr<sql::ResultSet> likeRes(likeStmt->executeQuery());
            if (likeRes->next()) {
                likeCount = likeRes->getUInt("total");
            }

            //get total comments count
            unsigned int commentCount = 0;
            std::unique_ptr<sql::PreparedStatement> commentStmt(
                conn->prepareStatement("SELECT COUNT(*) AS total FROM comments WHERE postID = ?")
            );
            commentStmt->setUInt(1, postID);
            std::unique_ptr<sql::ResultSet> commentRes(commentStmt->executeQuery());
            if (commentRes->next()) {
                commentCount = commentRes->getUInt("total");
            }

            //checkj if current user liked this post
            bool isLiked = false;
            if (currentUserID > 0) {
                std::unique_ptr<sql::PreparedStatement> likedStmt(
                    conn->prepareStatement("SELECT 1 FROM post_likes WHERE postID = ? AND userID = ? LIMIT 1")
                );
                likedStmt->setUInt(1, postID);
                likedStmt->setUInt(2, currentUserID);
                std::unique_ptr<sql::ResultSet> likedRes(likedStmt->executeQuery());
                if (likedRes->next()) {
                    isLiked = true;
                }
            }

            Post post(postID,
                postRes->getUInt("userID"),
                postRes->isNull("content")  ? "" : postRes->getString("content"),
                postRes->getString("created_at"),
                "", "", "",
                likeCount,
                commentCount,
                isLiked
            );

            post.setMediaList(
                Media::getMediaForParentTable(conn.get(), "post_media", "postID", post.getPostID())
            );
            posts.push_back(post);
        }
    } catch (sql::SQLException &e) {
        std::cerr << "Database error: " << e.what() << std::endl;
    }
    return posts;
}

std::vector<Post> Post::getPostsFeed(unsigned int userID, unsigned int limit, unsigned int offset) {
    std::vector<Post> postsFeed;
    if (userID == 0) {
        return postsFeed;
    }

    try {
        Database db;
        auto conn = db.getConnection();
       
        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT p.*, u.given_name, u.surname, u.profile_picture "
                "FROM posts p "
                "JOIN user_profile u ON p.userID = u.userID "
                "WHERE p.userID IN ("
                "   SELECT userID_higher FROM friendships WHERE userID_lower = ? AND status = 'accepted' "
                "   UNION ALL "
                "   SELECT userID_lower FROM friendships WHERE userID_higher = ? AND status = 'accepted' "
                "   UNION ALL "
                "   SELECT ? "
                ") "
                "ORDER BY p.created_at DESC "
                "LIMIT ? OFFSET ?"
            )
        );
        stmt->setUInt(1, userID);
        stmt->setUInt(2, userID);
        stmt->setUInt(3, userID);
        stmt->setUInt(4, limit);
        stmt->setUInt(5, offset);

        std::unique_ptr<sql::ResultSet> res(stmt->executeQuery());

        while (res->next()) {
            unsigned int postID = res->getUInt("postID");

            //get total likes count
            unsigned int likeCount = 0;
            std::unique_ptr<sql::PreparedStatement> likeStmt(
                conn->prepareStatement("SELECT COUNT(*) AS total FROM post_likes WHERE postID = ?")
            );
            likeStmt->setUInt(1, postID);
            std::unique_ptr<sql::ResultSet> likeRes(likeStmt->executeQuery());
            if (likeRes->next()) {
                likeCount = likeRes->getUInt("total");
            }

            //get total comments count
            unsigned int commentCount = 0;
            std::unique_ptr<sql::PreparedStatement> commentStmt(
                conn->prepareStatement("SELECT COUNT(*) AS total FROM comments WHERE postID = ?")
            );
            commentStmt->setUInt(1, postID);
            std::unique_ptr<sql::ResultSet> commentRes(commentStmt->executeQuery());
            if (commentRes->next()) {
                commentCount = commentRes->getUInt("total");
            }

            //check if viewer of feed like this post
            bool isLiked = false;
            std::unique_ptr<sql::PreparedStatement> likedStmt(
                conn->prepareStatement(
                    "SELECT 1 FROM post_likes WHERE postID = ? AND userID = ? LIMIT 1"
                )
            );
            likedStmt->setUInt(1, postID);
            likedStmt->setUInt(2, userID);
            std::unique_ptr<sql::ResultSet> likedRes(likedStmt->executeQuery());
            if (likedRes->next()) {
                isLiked = true;
            }

            Post post(postID,
                res->getUInt("userID"),
                res->isNull("content")          ? "" : res->getString("content"),
                res->getString("created_at"),
                res->isNull("given_name")       ? "" : res->getString("given_name"),
                res->isNull("surname")          ? "" : res->getString("surname"),
                res->isNull("profile_picture")  ? "" : res->getString("profile_picture"),
                likeCount,
                commentCount,
                isLiked
            );

            post.setMediaList(
                Media::getMediaForParentTable(conn.get(), "post_media", "postID", post.getPostID())
            );
            postsFeed.push_back(post);
        }
    } catch (sql::SQLException &e) {
        std::cerr << "Error loading feed: " << e.what() << std::endl;
    }
    return postsFeed;
}



crow::json::wvalue Post::toJSON() const {
    crow::json::wvalue jsonObject;
    jsonObject["postID"] = postID;
    jsonObject["userID"] = userID;
    jsonObject["content"] = content;
    jsonObject["created_at"] = created_at;
    jsonObject["given_name"] = givenName;
    jsonObject["surname"] = surname;
    jsonObject["profile_picture"] = profilePicture;
    jsonObject["like_count"] = likeCount;
    jsonObject["comment_count"] = commentCount;
    jsonObject["is_liked"] = isLiked;

    crow::json::wvalue mediaArray = crow::json::wvalue::list();
    for (size_t i = 0; i < mediaList.size(); ++i) {
        mediaArray[i] = mediaList[i].toJSON();
    }
    jsonObject["media"] = std::move(mediaArray);

    return jsonObject;
}