/************************************************************
    ABSTRACT: PostRoutes.hpp
 
    DESCRIPTION:

    This header file contains the prototype for the Post related routes blueprint function.

*************************************************************
    RESPONSIBILITIES:
        declares the createPostsBlueprint() function that returns a Crow Blueprint for posts related routes.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
13NOV2026:  Created initial PostRoutes.hpp header file
            Declared CROW_BP_ROUTE for post actions such as creating,
            updating, viewing posts and post feed from friends.

*************************************************************/
#pragma once
#include <crow.h>

crow::Blueprint createPostBlueprint();