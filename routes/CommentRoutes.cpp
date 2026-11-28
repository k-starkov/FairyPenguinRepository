/************************************************************
    ABSTRACT: CommentRoutes.cpp
 
    DESCRIPTION:

    This file contains the function definitions for the Comment related routes.

*************************************************************
    RESPONSIBILITIES:
        ROUTE("/create")            - Route for creating a new comment.

        ROUTE("/post/<uint>")       - Route for getting all comments for a post.

        ROUTE("/update/<uint>")     - Route for updating a commment.

        ROUTE("/delete/<uint>")     - Route to delete a comment (author OR post owner).

        ROUTE("/like/<uint>")       - Route to like a comment

        ROUTE("/unlike/<uint>")     - Route to unlike a comment.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
26NOV2026:  Created initial CommentRoutes.cpp header file

*************************************************************/
#include "CommentRoutes.hpp"
#include "models/Comment.hpp"
#include "models/Post.hpp"
#include "auth/SessionManager.hpp"

crow::Blueprint createCommentBlueprint() {
    crow::Blueprint commentBlueprint("comments");

    CROW_BP_ROUTE(commentBlueprint, "/create").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        auto body = crow::json::load(req.body);
        if (!body || !body.has("postID") || !body.has("content")) {
            return crow::response(400, "Missing postID or content.");
        }

        unsigned int postID = static_cast<unsigned int>(body["postID"].i());
        std::string content = body["content"].s();

        if (postID == 0 || content.empty()) {
            return crow::response(400, "Post ID and content cannot be empty.");
        }

        if (Post::getPostByID(postID).getPostID() == 0) {
            return crow::response(404, "Post not found.");
        }

        Comment newComment(postID, userID, content);
        if (!newComment.saveToDatabase()) {
            return crow::response(500, "Failed to save comment to database.");
        }

        Comment savedComment = Comment::getCommentByID(newComment.getCommentID(), userID);
        return crow::response(201, savedComment.toJSON());
    });

    CROW_BP_ROUTE(commentBlueprint, "/post/<uint>").methods(crow::HTTPMethod::Get)
    ([](const crow::request& req, unsigned int postID) {
        if (postID == 0) {
            return crow::response(400, "Invalid post ID.");
        }

        unsigned int currentUserID = SessionManager::getLoggedInUserID(req);
        std::vector<Comment> comments = Comment::getCommentsByPostID(postID, currentUserID);

        crow::json::wvalue responseJson = crow::json::wvalue::list();
        int i = 0;
        for (const Comment& comment : comments) {
            responseJson[i++] = comment.toJSON();
        }

        return crow::response(200, responseJson);
    });

    CROW_BP_ROUTE(commentBlueprint, "/update/<uint>").methods(crow::HTTPMethod::POST, crow::HTTPMethod::PUT)
    ([](const crow::request& req, unsigned int commentID) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        Comment comment = Comment::getCommentByID(commentID);
        if (comment.getCommentID() == 0) {
            return crow::response(404, "Comment not found.");
        }

        if (comment.getUserID() != userID) {
            return crow::response(403, "You are not authorized to edit this comment.");
        }

        auto body = crow::json::load(req.body);
        if (!body || !body.has("content")) {
            return crow::response(400, "Missing content.");
        }

        std::string content = body["content"].s();
        if (content.empty()) {
            return crow::response(400, "Comment content cannot be empty.");
        }

        comment.setContent(content);
        if (!comment.saveToDatabase()) {
            return crow::response(500, "Failed to update comment.");
        }

        Comment updatedComment = Comment::getCommentByID(commentID, userID);
        return crow::response(200, updatedComment.toJSON());
    });

    CROW_BP_ROUTE(commentBlueprint, "/delete/<uint>").methods(crow::HTTPMethod::Delete)
    ([](const crow::request& req, unsigned int commentID) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        Comment comment = Comment::getCommentByID(commentID);
        if (comment.getCommentID() == 0) {
            return crow::response(404, "Comment not found.");
        }

        Post parentPost = Post::getPostByID(comment.getPostID());
        if (comment.getUserID() != userID && parentPost.getUserID() != userID) {
            return crow::response(403, "You are not authorized to delete this comment.");
        }

        if (!comment.deleteFromDatabase()) {
            return crow::response(500, "Failed to delete comment.");
        }

        return crow::response(200, "Comment deleted successfully.");
    });

    CROW_BP_ROUTE(commentBlueprint, "/like/<uint>").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req, unsigned int commentID) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        if (commentID == 0 || Comment::getCommentByID(commentID).getCommentID() == 0) {
            return crow::response(404, "Comment not found.");
        }

        if (!Comment::likeComment(commentID, userID)) {
            return crow::response(500, "Failed to like comment.");
        }

        crow::json::wvalue responseJson;
        responseJson["like_count"] = Comment::getCommentLikeCount(commentID);
        responseJson["is_liked"] = true;
        return crow::response(200, responseJson);
    });
    CROW_BP_ROUTE(commentBlueprint, "/unlike/<uint>").methods(crow::HTTPMethod::POST, crow::HTTPMethod::Delete)
    ([](const crow::request& req, unsigned int commentID) {
        unsigned int userID = SessionManager::getLoggedInUserID(req);
        if (userID == 0) {
            return crow::response(401, "Please log in first.");
        }

        if (commentID == 0 || Comment::getCommentByID(commentID).getCommentID() == 0) {
            return crow::response(404, "Comment not found.");
        }

        if (!Comment::unlikeComment(commentID, userID)) {
            return crow::response(500, "Failed to unlike comment.");
        }

        crow::json::wvalue responseJson;
        responseJson["like_count"] = Comment::getCommentLikeCount(commentID);
        responseJson["is_liked"] = false;
        return crow::response(200, responseJson);
    });

    return commentBlueprint;
}