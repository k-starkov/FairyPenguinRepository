
/************************************************************
    ABSTRACT: FriendshipRoutes.hpp

    DESCRIPTION:

    This header file contains the prototype for the
    friendship-related route blueprint function.


*************************************************************
    RESPONSIBILITIES:
        Declares the createFriendshipBlueprint() function
        that returns a Crow Blueprint for friendship routes.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
9NOV2026:   Created initial FriendshipRoutes.hpp header file.
            Declared the friendship route blueprint function.

*************************************************************/

#pragma once

#include <crow.h>

crow::Blueprint createFriendshipBlueprint();
