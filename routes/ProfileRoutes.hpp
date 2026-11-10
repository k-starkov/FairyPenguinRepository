/************************************************************
    ABSTRACT: ProfileRoutes.hpp
 
    DESCRIPTION:

    This header file contains the prototype for the user profile related route blueprint function.

*************************************************************
    RESPONSIBILITIES:
        declares the createProfileBlueprint() function that returns a Crow Blueprint for profile related routes.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
9NOV2026:   Created initial ProfileRoutes.hpp header file
            Declared CROW_BP_ROUTE for user profile actions such as displaying profile,
            updating bio, uploading profile picture.

*************************************************************/
#pragma once
#include <crow.h>

crow::Blueprint createProfileBlueprint();