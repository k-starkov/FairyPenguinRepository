/************************************************************
    ABSTRACT: MediaStorage.hpp

    DESCRIPTION:

    This header file declares the functions for media uploads.


*************************************************************
    RESPONSIBILITIES:
        struct SavedMediaResult{}       - struct for storing information related to the media save process.

        saveFile(filePart,              - Validates the media type (image/png, image/jpeg, video/mp4),
                subfolder, userID)        Writes the binary file to 'uploads/<subfolder>/'
                                          Returns its URL and media type.

        deleteFile(mediaURL)            - Deletes a media file from the directory.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
16NOV2026:  Created the initial MediaStorage.hpp

**************************************************************/

#pragma once
#include <crow.h>
#include <string>

struct SavedMediaResult {
    bool success = false;
    std::string contentType;
    std::string mediaURL;
    std::string errorMessage;
};

class MediaStorage {
    public:
        static SavedMediaResult saveFile(const crow::multipart::part& filePart,
                                        const std::string& subfolder, unsigned int userID);

        static bool deleteFile(const std::string& mediaURL);
};