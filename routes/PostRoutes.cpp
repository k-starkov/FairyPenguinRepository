/************************************************************
    ABSTRACT: PostRoutes.cpp
 
    DESCRIPTION:

    This file contains the function definitions for the Post related routes.

*************************************************************
    RESPONSIBILITIES:
        ROUTE(/create)              - Route for creating a post, and adding text/media.

        ROUTE("/update/<uint>")     - Route for updating a posts content, and media.

        ROUTE("/delete/<uint>")     - Route to delete posts
                                        NOTE: "on delete cascade" handles deleting
                                              the remaining table references that correlate.

        ROUTE("/feed/<uint>")       - Route for a users post feed, which contains
                                      only their friends posts.

        ROUTE("/like/<uint>")       - Route to allow a user to like a post

        ROUTE("/unlike/<uint>")     - Route to unlike a post

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
13NOV2026:  Created initial PostRoutes.cpp header file
            defined CROW_BP_ROUTE for post actions such as creating,
            updating, viewing posts and post feed from friends.

PROGRAMMER: Kristofer Starkov
18NOV2026:  Updated ROUTE("/create") to include SessionManage, and changed it to a multipart message.
            This allows a user to upload media to their posts.

PROGRAMMER: Kristofer Starkov
21NOV2026:  Updated "/create" to utilize Media List from post media functions.
            Added ROUTE("/update/<uint>"), and updated responsibilities section.

PROGRAMMER: Kristofer Starkov
26NOV2026:  Added routes to like and unlike posts.

*************************************************************/
#include "PostRoutes.hpp"
#include "models/Post.hpp"
#include "storage/MediaStorage.hpp"
#include "auth/SessionManager.hpp"

crow::Blueprint createPostBlueprint() {
    crow::Blueprint postBlueprint("posts");

    CROW_BP_ROUTE(postBlueprint, "/create").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        crow::multipart::message msg(req);
        std::string content;
        std::vector<crow::multipart::part> mediaParts;

        for(const auto& part : msg.parts) {
            auto fileInfoHeader = part.get_header_object("Content-Disposition");
            if(!fileInfoHeader.params.count("name")) {
                continue;
            }
            const std::string& fieldName = fileInfoHeader.params.at("name");
            if (fieldName == "content") {
                content = part.body;
            } else if (fieldName == "media" && !part.body.empty()) {
                mediaParts.push_back(part);
            }
        }

        if (content.empty() && mediaParts.empty()) {
            return crow::response(400, "Post must contain text or media." );
        }

        Post newPost(userID, content);

        for (const auto& part : mediaParts) {
            SavedMediaResult savedMedia = MediaStorage::saveFile(part, "posts", userID);
            if (!savedMedia.success) {
                for (const Media& media : newPost.getMediaList()) {
                    MediaStorage::deleteFile(media.getMediaURL());
                }
                return crow::response(400, savedMedia.errorMessage);
            }
            newPost.addMedia(savedMedia.contentType, savedMedia.mediaURL);
        }

        if (!newPost.saveToDatabase()) {
            for (const Media& media : newPost.getMediaList()) {
                MediaStorage::deleteFile(media.getMediaURL());
            }
            return crow::response(500, "Failed to save post to database.");
        }
        
        Post savedPost = Post::getPostByID(newPost.getPostID());
        return crow::response(201, savedPost.toJSON());
    });

    CROW_BP_ROUTE(postBlueprint, "/update/<uint>").methods(crow::HTTPMethod::POST, crow::HTTPMethod::PUT)
    ([](const crow::request& req, unsigned int postID){
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        if (postID == 0) {
            return crow::response(400, "Invalid post ID.");
        }

        Post post = Post::getPostByID(postID);
        if (post.getPostID() == 0) {
            return crow::response(404, "Post not found.");
        }

        if (post.getUserID() != userID) {
            return crow::response(403, "You are not authorized to edit this post.");
        }

        std::vector<Media> existingMedia = post.getMediaList();

        crow::multipart::message msg(req);
        std::string content;
        std::vector<std::string> keepMediaURLs;
        std::vector<crow::multipart::part> newMediaParts;

        for (const auto& part : msg.parts) {
            auto fileInfoHeader = part.get_header_object("Content-Disposition");
            if (!fileInfoHeader.params.count("name")) {
                continue;
            }
            const std::string& fieldName = fileInfoHeader.params.at("name");
            if (fieldName == "content") {
                content = part.body;
            } else if (fieldName == "keep_media" && !part.body.empty()) {
                keepMediaURLs.push_back(part.body);
            } else if (fieldName == "media" && !part.body.empty()) {
                newMediaParts.push_back(part);
            }
        }

        if (content.empty() && keepMediaURLs.empty() && newMediaParts.empty()) {
            return crow::response(400, "Post must contain text or media.");
        }

        post.setContent(content);
        post.clearMedia();

        //reattach any kept existing media from the original post
        for (const std::string& keepURL : keepMediaURLs) {
            for (const Media& oldMedia : existingMedia) {
                if (oldMedia.getMediaURL() == keepURL) {
                    post.addMedia(oldMedia);
                    break;
                }
            }
        }

        //save and attach any new media file/path
        std::vector<std::string> newUploadedURLs;
        for (const auto& part : newMediaParts) {
            SavedMediaResult savedMedia = MediaStorage::saveFile(part, "posts", userID);
            if (!savedMedia.success) {
                for (const std::string& url : newUploadedURLs) {
                    MediaStorage::deleteFile(url);
                }
                return crow::response(400, savedMedia.errorMessage);
            }
            newUploadedURLs.push_back(savedMedia.mediaURL);
            post.addMedia(savedMedia.contentType, savedMedia.mediaURL);
        }

        //update in database
        if (!post.saveToDatabase()) {
            for (const std::string& url : newUploadedURLs) {
                MediaStorage::deleteFile(url);
            }
            return crow::response(500, "Failed to update post in database.");
        }
         Post updatedPost = Post::getPostByID(post.getPostID());
         return crow::response(200, updatedPost.toJSON());
    });

    
    CROW_BP_ROUTE(postBlueprint, "/delete/<uint>").methods(crow::HTTPMethod::DELETE)
    ([](const crow::request& req, unsigned int postID) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        if (postID == 0) {
            return crow::response(400, "Invalid post ID.");
        }

        Post post = Post::getPostByID(postID);
        if (post.getPostID() == 0) {
            return crow::response(404, "Post not found.");
        }

        if (post.getUserID() != userID) {
            return crow::response(403, "You are not authorized to delete this post.");
        }

        if (!post.deleteFromDatabase()) {
            return crow::response(500, "Failed to delete post.");
        }

        return crow::response(200, "Post deleted successfully.");
    });


    CROW_BP_ROUTE(postBlueprint, "/feed/<uint>").methods(crow::HTTPMethod::GET)
    ([](const crow::request& req, unsigned int userID) {
        if (userID == 0) {
            return crow::response(400, "Invalid user ID.");
        }

        unsigned int limit = 20;
        unsigned int offset = 0;

        try {
            if (req.url_params.get("limit")) {
                limit = std::stoul(req.url_params.get("limit"));
            }
            if (req.url_params.get("offset")) {
                offset = std::stoul(req.url_params.get("offset"));
            }
        } catch (const std::exception&) {
            return crow::response(400, "Invalid limit or offset.");
        }

        std::vector<Post> posts = Post::getPostsFeed(userID, limit, offset);

        crow::json::wvalue responseJson = crow::json::wvalue::list();
        int i = 0;
        for (const Post& post : posts) {
            responseJson[i++] = post.toJSON();
        }

        return crow::response(200, responseJson);
    });

    CROW_BP_ROUTE(postBlueprint, "/like/<uint>").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, unsigned int postID) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if(userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        if (postID == 0 || Post::getPostByID(postID).getPostID() == 0) {
            return crow::response(404, "Post not found.");
        }

        if (!Post::likePost(postID, userID)) {
            return crow::response(500, "Failed to like post.");
        }

        crow::json::wvalue responseJson;
        responseJson["like_count"] = Post::getPostLikeCount(postID);
        responseJson["is_liked"] = true;
        return crow::response(200, responseJson);
    });

    CROW_BP_ROUTE(postBlueprint, "/unlike/<uint>").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, unsigned int postID) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if(userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        if (postID == 0 || Post::getPostByID(postID).getPostID() == 0) {
            return crow::response(404, "Post not found.");
        }

        if (!Post::unlikePost(postID, userID)) {
            return crow::response(500, "Failed to unlike post.");
        }

        crow::json::wvalue responseJson;
        responseJson["like_count"] = Post::getPostLikeCount(postID);
        responseJson["is_liked"] = false;
        return crow::response(200, responseJson);
    });

    return postBlueprint;
}