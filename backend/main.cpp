// BookNow - C++ Backend Server
// Entry point

#include "http_server.h"
#include "api_controller.h"
#include "database.h"

int main(int argc, char* argv[]) {
    int port = (argc > 1) ? std::atoi(argv[1]) : 3847;
    
    // Initialize database and controller
    Database db("booknow.db");
    ApiController controller(db);
    
    // Create and configure HTTP server
    HttpServer server(port);
    server.setRequestHandler([&controller](const HttpRequest& req) {
        return controller.handleRequest(req);
    });
    
    // Start server
    server.start();
    
    return 0;
}
