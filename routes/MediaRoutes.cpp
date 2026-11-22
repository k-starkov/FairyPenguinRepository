/************************************************************
    ABSTRACT: MediaRoutes.cpp
 
    DESCRIPTION:

    This header file contains the media related route blueprint function.

*************************************************************
    RESPONSIBILITIES:
        Defines the createMediaBlueprint() function that returns a Crow Blueprint for Media Upload routes.
        Validates the file path.

        - Checks if it's targeting the correct file path
        - Checks if there isn't any malicious file names
        - Validates the user folder and if the file exists
        - Returns a static file from the directory passed into /<string>/<string>/<string>
          (/parentFolder/userFolder/fileName = /uploads/user_?/[timestring]?[filename])

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
18NOV2026:  Created initial MediaRoutes.cpp header file
            Defined CROW_BP_ROUTE for media uploads.

*************************************************************/
#include "MediaRoutes.hpp"
#include <string>

crow::Blueprint createMediaBlueprint() {
    crow::Blueprint mediaBlueprint("uploads");

    CROW_BP_ROUTE(mediaBlueprint, "/<string>/<string>/<string>")
    ([](const std::string& parentFolder, const std::string& userFolder, const std::string& filename) {
        if (parentFolder != "posts" && parentFolder != "messages") {
            return crow::response(400, "Invalid media folder.");
        }

        if (parentFolder == "messages") {
            return crow::response(403, "Private message media.");
        }

        if (userFolder.find("..") != std::string::npos ||
            filename.find("..") != std::string::npos ||
            userFolder.find('/') != std::string::npos ||
            filename.find('/') != std::string::npos ||
            userFolder.find('\\') != std::string::npos ||
            filename.find('\\') != std::string::npos) {
            return crow::response(400, "Invalid media path.");
        }

        if (userFolder.rfind("user_", 0) != 0) {
            return crow::response(400, "Invalid user folder.");
        }

        std::string filePath = "uploads/" + parentFolder + "/" + userFolder + "/" + filename;
        if (!std::filesystem::exists(filePath)) {
            return crow::response(404, "Media not found.");
        }

        crow::response res;
        res.set_static_file_info("uploads/" + parentFolder + "/" + userFolder + "/" + filename);
        return res;
    });

    return mediaBlueprint;
}