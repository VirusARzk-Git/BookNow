#pragma once
#include <string>
#include <sstream>
#include <thread>
#include <chrono>
#include "http_server.h"
#include "json_utils.h"
#include "database.h"

class ApiController {
private:
    Database& db;

public:
    ApiController(Database& database) : db(database) {}

    HttpResponse handleRequest(const HttpRequest& req) {
        const std::string& method = req.method;
        const std::string& path = req.path;
        const std::string& body = req.body;

        // GET /api/movies
        if (method == "GET" && path == "/api/movies") {
            return getMovies();
        }
        // GET /api/shows/{id}/seats - MUST come before /api/shows
        else if (method == "GET" && path.find("/api/shows/") == 0 && path.find("/seats") != std::string::npos) {
            int showId = req.getPathId("/api/shows/", "/seats");
            return getShowSeats(showId);
        }
        // GET /api/shows?movieId=X
        else if (method == "GET" && path.find("/api/shows") == 0) {
            std::string movieIdStr = req.getQueryParam("movieId");
            int movieId = movieIdStr.empty() ? 0 : std::stoi(movieIdStr);
            return getShows(movieId);
        }
        // POST /api/shows/{id}/lock
        else if (method == "POST" && path.find("/api/shows/") == 0 && path.find("/lock") != std::string::npos) {
            int showId = req.getPathId("/api/shows/", "/lock");
            return lockSeats(showId, body);
        }
        // POST /api/shows/{id}/book
        else if (method == "POST" && path.find("/api/shows/") == 0 && path.find("/book") != std::string::npos) {
            int showId = req.getPathId("/api/shows/", "/book");
            return bookSeats(showId, body);
        }
        // POST /api/shows/{id}/unlock
        else if (method == "POST" && path.find("/api/shows/") == 0 && path.find("/unlock") != std::string::npos) {
            int showId = req.getPathId("/api/shows/", "/unlock");
            return unlockSeats(showId, body);
        }
        // GET /api/health
        else if (method == "GET" && path == "/api/health") {
            return HttpResponse::ok("{\"status\":\"healthy\"}");
        }
        
        return HttpResponse::error(404, "Endpoint not found");
    }

private:
    HttpResponse getMovies() {
        auto movies = db.getAllMovies();
        std::ostringstream json;
        json << "[";
        bool first = true;
        for (auto& movie : movies) {
            if (!first) json << ",";
            json << JsonUtils::movieToJson(movie);
            first = false;
        }
        json << "]";
        return HttpResponse::ok(json.str());
    }

    HttpResponse getShows(int movieId) {
        auto shows = db.getShowsByMovie(movieId);
        std::ostringstream json;
        json << "[";
        bool first = true;
        for (auto& show : shows) {
            if (!first) json << ",";
            std::string theatreName = db.getTheatreNameById(show.theatreId);
            json << JsonUtils::showToJson(show, false, theatreName);
            first = false;
        }
        json << "]";
        return HttpResponse::ok(json.str());
    }

    HttpResponse getShowSeats(int showId) {
        Show show = db.getShowWithSeats(showId);
        if (show.id == 0) {
            return HttpResponse::error(404, "Show not found");
        }
        std::string theatreName = db.getTheatreNameById(show.theatreId);
        return HttpResponse::ok(JsonUtils::showToJson(show, true, theatreName));
    }

    HttpResponse lockSeats(int showId, const std::string& body) {
        std::string seatIdsStr = JsonUtils::parseJsonValue(body, "seatIds");
        std::string sessionId = JsonUtils::parseJsonValue(body, "sessionId");
        std::vector<std::string> seatIds = JsonUtils::parseJsonArray(seatIdsStr);
        
        std::cout << "  [Lock] Thread attempting to lock seats: ";
        for (const auto& sid : seatIds) std::cout << sid << " ";
        std::cout << std::endl;
        
        bool success = db.lockSeats(showId, seatIds, sessionId);
        
        if (success) {
            return HttpResponse::ok("{\"success\":true,\"message\":\"Seats locked\"}");
        } else {
            return HttpResponse::conflict("Some seats are not available");
        }
    }

    HttpResponse bookSeats(int showId, const std::string& body) {
        std::string seatIdsStr = JsonUtils::parseJsonValue(body, "seatIds");
        std::string sessionId = JsonUtils::parseJsonValue(body, "sessionId");
        std::vector<std::string> seatIds = JsonUtils::parseJsonArray(seatIdsStr);
        
        // Simulate payment delay
        std::cout << "  [Book] Processing payment (2s delay)..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(2));
        
        int totalAmount = 0;
        int bookingId = db.bookSeats(showId, seatIds, sessionId, totalAmount);
        
        if (bookingId > 0) {
            std::ostringstream json;
            json << "{\"success\":true,\"bookingId\":" << bookingId 
                 << ",\"totalAmount\":" << totalAmount << "}";
            return HttpResponse::ok(json.str());
        } else {
            return HttpResponse::conflict("Seat lock expired or invalid");
        }
    }

    HttpResponse unlockSeats(int showId, const std::string& body) {
        std::string seatIdsStr = JsonUtils::parseJsonValue(body, "seatIds");
        std::string sessionId = JsonUtils::parseJsonValue(body, "sessionId");
        std::vector<std::string> seatIds = JsonUtils::parseJsonArray(seatIdsStr);
        
        db.unlockSeats(showId, seatIds, sessionId);
        return HttpResponse::ok("{\"success\":true}");
    }
};
