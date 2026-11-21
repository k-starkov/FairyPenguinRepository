/************************************************************
    ABSTRACT: MediaRoutes.hpp
 
    DESCRIPTION:

    This header file contains the prototype for the media related route blueprint function.

*************************************************************
    RESPONSIBILITIES:
        declares the createMediaBlueprint() function that returns a Crow Blueprint for Media Upload routes.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
18NOV2026:  Created initial MediaRoutes.hpp header file
            Declared CROW_BP_ROUTE for media uploads.

*************************************************************/
#pragma once
#include <crow.h>

crow::Blueprint createMediaBlueprint();