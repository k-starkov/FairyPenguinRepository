/************************************************************
    ABSTRACT: PostRoutes.cpp
 
    DESCRIPTION:

    This header file contains the function definitions for the Post related routes.

*************************************************************
    RESPONSIBILITIES:
        ROUTE(/posts/feed/<uint>)       - Route blueprint for a users Post Feed,
                                          containing only their friends posts.
                                          Initialized 

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
13NOV2026:  Created initial PostRoutes.cpp header file
            defined CROW_BP_ROUTE for post actions such as creating,
            updating, viewing posts and post feed from friends.

*************************************************************/
#include "PostRoutes.hpp"
#include "models/Post.hpp"

crow::Blueprint createPostBlueprint() {
    crow::Blueprint postBlueprint("posts");

    CROW_BP_ROUTE(postBlueprint, "/create").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        auto jsonData = crow::json::load(req.body);
        if (!jsonData || !jsonData.has("userID") || !jsonData.has("content")) {
            return crow::response(400, "Missing required post fields.");
        }

        unsigned int userID = jsonData["userID"].u();
        std::string content = jsonData["content"].s();

        if (userID == 0 || content.empty()) {
            return crow::response(400, "Invalid user ID or empty post content.");
        }

        Post newPost(userID, content);
        if (!newPost.saveToDatabase()) {
            return crow::response(500, "Failed to save post to database.");
        }
        
        Post savedPost = Post::getPostByID(newPost.getPostID());
        return crow::response(201, savedPost.toJSON());
    });

    
    CROW_BP_ROUTE(postBlueprint, "/delete/<uint>").methods(crow::HTTPMethod::Delete)
    ([](unsigned int postID) {
        if (postID == 0) {
            return crow::response(400, "Invalid post ID.");
        }

        Post post = Post::getPostByID(postID);
        if (post.getPostID() == 0) {
            return crow::response(404, "Post not found.");
        }

        if (!post.deleteFromDatabase()) {
            return crow::response(500, "Failed to delete post.");
        }

        return crow::response(200, "Post deleted successfully.");
    });


    CROW_BP_ROUTE(postBlueprint, "/feed/<uint>").methods(crow::HTTPMethod::Get)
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

    return postBlueprint;
}