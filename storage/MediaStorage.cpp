/************************************************************
    ABSTRACT: MediaStorage.cpp

    DESCRIPTION:

    This header file defines the functions for media uploads.


*************************************************************
    RESPONSIBILITIES:
        struct SavedMediaResult{}       - struct for storing information related to the media save process.

        saveFile(filePart,              - Checks if user exists
                subfolder, userID)        Checks if upload exists
                                          Validates the media type (image/png, image/jpeg, video/mp4),
                                          Writes the binary file to 'uploads/<subfolder>/'
                                          Returns its URL and media type.

        deleteFile(mediaURL)            - Deletes a media file from the directory.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
16NOV2026:  Created the initial MediaStorage.cpp

**************************************************************/
#include "MediaStorage.hpp"
#include <ctime>
#include <filesystem>
#include <fstream>

SavedMediaResult MediaStorage::saveFile(const crow::multipart::part& filePart,
                                        const std::string& subfolder,
                                        unsigned int userID) {

    SavedMediaResult uploadResult;

    if(userID == 0) {
        uploadResult.errorMessage = "Invalid user ID.";
        return uploadResult;
    }
    if (filePart.body.empty()) {
        uploadResult.errorMessage = "Uploaded file is empty.";
        return uploadResult;
    }

    // validate media type
    auto contentTypeHeader = filePart.get_header_object("Content-Type");
    std::string contentType = contentTypeHeader.value;

    if (contentType == "image/jpg") {
        contentType = "image/jpeg";
    }

    if (contentType != "image/png" && 
        contentType != "image/jpeg" &&
        contentType != "video/mp4") {
            uploadResult.errorMessage = "Unsupported media type. Only PNG, JPEG, and MP4 are supported.";
            return uploadResult;
    }

    // get the filename
    auto fileInfoHeader = filePart.get_header_object("Content-Disposition");
    std::string originalName = "upload";
    if (fileInfoHeader.params.count("filename") && !fileInfoHeader.params.at("filename").empty()) {
        originalName = std::filesystem::path(fileInfoHeader.params.at("filename")).filename().string();
    }

    // create the directory path
    for (char& c : originalName) {
        if (c == ' ') {
            c = '_';
        }
    }
    static unsigned int fileCounter = 0;
    std:: string timestampedName = std::to_string(std::time(nullptr)) + "_" +
                                    std::to_string(++fileCounter) + "_" + originalName;

    std::string userUploadDir = "uploads/" + subfolder + "/user_" + std::to_string(userID);
    std::filesystem::create_directories(userUploadDir);

    std::string localSavePath = userUploadDir + "/" + timestampedName;
    std::string mediaURL = "/" + localSavePath;

    // write the binary/save
    std::ofstream fileWriter(localSavePath, std::ios::binary);
    if (!fileWriter.is_open()){
        uploadResult.errorMessage = "Failed to save file on server.";
        return uploadResult;
    }

    fileWriter.write(filePart.body.data(), filePart.body.size());
    fileWriter.close();

    uploadResult.success = true;
    uploadResult.contentType = contentType;
    uploadResult.mediaURL = mediaURL;
    return uploadResult;
}


bool MediaStorage::deleteFile(const std::string& mediaURL) {
        if (mediaURL.empty()){
            return false;
        }

        // get rid of the leading '/'
        std::string localSavePath;
        if (mediaURL.front() == '/') {
            localSavePath = mediaURL.substr(1);
        } else {
            localSavePath = mediaURL;
        }

        // prevent deleting files outside of uploads folder
        if (localSavePath.rfind("uploads/", 0) != 0 || localSavePath.find("..") != std::string::npos) {
            return false;
        }

        std::error_code errorCode;
        return std::filesystem::remove(localSavePath, errorCode);
}