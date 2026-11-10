/************************************************************
    ABSTRACT: AuthRoutes.hpp
 
    DESCRIPTION:

    This header file contains the prototype for the user authentication related route blueprint function.

*************************************************************
    RESPONSIBILITIES:
        declares the createAuthBlueprint() function that returns a Crow Blueprint for authentication related routes.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial AuthRoutes.hpp header file
            Declared CROW_BP_ROUTE for user registration and login.

PROGRAMMER: Kristofer Starkov
9NOV2026:   Refactored/renamed from UserRoutes.hpp to AuthRoutes.hpp.
            Renamed createUserBlueprint() to createAuthBlueprint().

*************************************************************/
#pragma once
#include <crow.h>

crow::Blueprint createAuthBlueprint();