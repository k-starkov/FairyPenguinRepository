#include <crow.h>

int main()
{
    /*
        This is just a test application to make sure our
        crow server is working, and the docker development environment
        is set up correctly.
        You can delete this file and replace it with your own code.
    */

    crow::SimpleApp app;

    CROW_ROUTE(app, "/")([](){
        return "Hello, World!";
    });

    app.bindaddr("0.0.0.0").port(18080).multithreaded().run();
}