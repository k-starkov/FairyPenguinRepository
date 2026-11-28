/************************************************************
    ABSTRACT: CommentRoutes.hpp
 
    DESCRIPTION:

    This header file contains the function prototypes for the Comment related routes.

*************************************************************
    RESPONSIBILITIES:
        declares the createCommentBlueprint() function that returns a Crow Blueprint for comment routes.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
26NOV2026:  Created initial CommentRoutes.hpp

*************************************************************/
#pragma once
#include <crow.h>

crow::Blueprint createCommentBlueprint();