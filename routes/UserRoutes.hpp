/************************************************************
    ABSTRACT: UserRoutes.hpp
 
    DESCRIPTION:

    This header file contains the prototype for the user-related route blueprint function.


*************************************************************
    RESPONSIBILITIES:
        declares the createUserBlueprint() function that returns a Crow Blueprint for user-related routes.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial UserRoutes.hpp header file
            Declared CROW_BP_ROUTE for user registration and login.

*************************************************************/
#pragma once
#include <crow.h>

crow::Blueprint createUserBlueprint();