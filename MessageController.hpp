
#pragma once

#include <crow.h>
#include "crow/middlewares/cors.h"
#include "crow/middlewares/cookie_parser.h"
#include "crow/middlewares/session.h"

class MessageController {
public:
    static void registerRoutes(crow::App<
        crow::CORSHandler,
        crow::CookieParser,
        crow::SessionMiddleware<crow::InMemoryStore>
    >& app);
};
