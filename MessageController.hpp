
/************************************************************
    ABSTRACT: MessageController.hpp

    DESCRIPTION:

    This header file declares the MessageController class.
    It handles the messaging routes for the application.

*************************************************************
    RESPONSIBILITIES:
        registerRoutes() - Registers the messaging routes
                           with the Crow application.

**************************************************************
REVISION HISTORY 

PROGRAMMER: Rishi Kathram
11NOV2026:  Created initial MessageController.hpp file.
            Added messaging route function declaration.


PROGRAMMER: Rishi Kathram
11NOV2026:  Created the MessageController header.
            Declared registerRoutes() to register
            Messaging routes with crow::SimpleApp.


*************************************************************/

#pragma once

#include <crow.h>

class MessageController {
public:
    static void registerRoutes(crow::SimpleApp& app);
};
