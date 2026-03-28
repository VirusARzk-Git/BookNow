#pragma once
#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <functional>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
    
    int getPathId(const std::string& prefix, const std::string& suffix = "") const {
        size_t start = prefix.length();
        size_t end = suffix.empty() ? path.length() : path.find(suffix);
        if (end == std::string::npos) end = path.length();
        return std::stoi(path.substr(start, end - start));
    }
    
    std::string getQueryParam(const std::string& param) const {
        std::string search = param + "=";
        size_t pos = path.find(search);
        if (pos == std::string::npos) return "";
        pos += search.length();
        size_t end = path.find('&', pos);
        return path.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
    }
};

struct HttpResponse {
    int statusCode;
    std::string statusText;
    std::string body;
    std::string contentType;
    
    HttpResponse() : statusCode(200), statusText("OK"), contentType("application/json") {}
    
    static HttpResponse ok(const std::string& body) {
        HttpResponse r;
        r.body = body;
        return r;
    }
    
    static HttpResponse error(int code, const std::string& message) {
        HttpResponse r;
        r.statusCode = code;
        r.statusText = code == 404 ? "Not Found" : code == 409 ? "Conflict" : "Error";
        r.body = "{\"error\":\"" + message + "\"}";
        return r;
    }
    
    static HttpResponse conflict(const std::string& message) {
        HttpResponse r;
        r.statusCode = 409;
        r.statusText = "Conflict";
        r.body = "{\"success\":false,\"message\":\"" + message + "\"}";
        return r;
    }
};

using RequestHandler = std::function<HttpResponse(const HttpRequest&)>;

class HttpServer {
private:
    SOCKET serverSocket;
    int port;
    RequestHandler requestHandler;

    void sendResponse(SOCKET client, const HttpResponse& resp) {
        std::ostringstream response;
        response << "HTTP/1.1 " << resp.statusCode << " " << resp.statusText << "\r\n"
                 << "Content-Type: " << resp.contentType << "\r\n"
                 << "Content-Length: " << resp.body.length() << "\r\n"
                 << "Access-Control-Allow-Origin: *\r\n"
                 << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
                 << "Access-Control-Allow-Headers: Content-Type\r\n"
                 << "Connection: close\r\n\r\n"
                 << resp.body;
        
        std::string respStr = response.str();
        send(client, respStr.c_str(), (int)respStr.length(), 0);
    }

    void handleClient(SOCKET client) {
        char buffer[8192] = {0};
        recv(client, buffer, sizeof(buffer) - 1, 0);

        std::string request(buffer);
        HttpRequest req;
        std::istringstream iss(request);
        iss >> req.method >> req.path;
        
        // Extract body
        size_t pos = request.find("\r\n\r\n");
        if (pos != std::string::npos) {
            req.body = request.substr(pos + 4);
        }
        
        // Log request
        std::ostringstream tid;
        tid << std::this_thread::get_id();
        std::cout << "[Thread-" << tid.str().substr(0,4) << "] [" << req.method << "] " << req.path << std::endl;

        // Handle CORS preflight
        if (req.method == "OPTIONS") {
            sendResponse(client, HttpResponse::ok(""));
        } else {
            HttpResponse resp = requestHandler(req);
            sendResponse(client, resp);
        }

        closesocket(client);
    }

public:
    HttpServer(int p) : port(p), serverSocket(INVALID_SOCKET) {}

    void setRequestHandler(RequestHandler handler) {
        requestHandler = handler;
    }

    bool start() {
        #ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            std::cerr << "WSAStartup failed" << std::endl;
            return false;
        }
        #endif

        serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (serverSocket == INVALID_SOCKET) {
            std::cerr << "Socket creation failed" << std::endl;
            return false;
        }

        int opt = 1;
        setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(port);

        if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
            std::cerr << "Bind failed" << std::endl;
            return false;
        }

        if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
            std::cerr << "Listen failed" << std::endl;
            return false;
        }

        std::cout << "========================================" << std::endl;
        std::cout << "  BookNow API Server" << std::endl;
        std::cout << "  Running on http://localhost:" << port << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "\nEndpoints:" << std::endl;
        std::cout << "  GET  /api/movies           - List movies" << std::endl;
        std::cout << "  GET  /api/shows?movieId=X  - List shows" << std::endl;
        std::cout << "  GET  /api/shows/{id}/seats - Get seat map" << std::endl;
        std::cout << "  POST /api/shows/{id}/lock  - Lock seats" << std::endl;
        std::cout << "  POST /api/shows/{id}/book  - Confirm booking" << std::endl;
        std::cout << "  POST /api/shows/{id}/unlock- Release seats" << std::endl;
        std::cout << "\nWaiting for connections...\n" << std::endl;

        while (true) {
            sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            SOCKET client = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
            
            if (client != INVALID_SOCKET) {
                std::thread(&HttpServer::handleClient, this, client).detach();
            }
        }
        return true;
    }

    ~HttpServer() {
        if (serverSocket != INVALID_SOCKET) closesocket(serverSocket);
        #ifdef _WIN32
        WSACleanup();
        #endif
    }
};
