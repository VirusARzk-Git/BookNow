#pragma once
#include <string>
#include <vector>
enum class SeatStatus { AVAILABLE, LOCKED, BOOKED };

struct Seat {
    std::string id;        // e.g., "A1", "B5"
    int row;
    int col;
    SeatStatus status;
    int price;
    std::string lockedBy;  // session ID that locked it
    
    Seat() : row(0), col(0), status(SeatStatus::AVAILABLE), price(0) {}
    Seat(std::string i, int r, int c, int p = 0) 
        : id(i), row(r), col(c), status(SeatStatus::AVAILABLE), price(p) {}
};

struct Movie {
    int id;
    std::string title;
    int durationMins;
    std::string genre;
    std::string imageUrl;
    
    Movie() : id(0), durationMins(0) {}
    Movie(int i, std::string t, int d, std::string g, std::string img = "") 
        : id(i), title(t), durationMins(d), genre(g), imageUrl(img) {}
};

struct Theatre {
    int id;
    std::string name;
    std::string location;
    int totalScreens;
    
    Theatre() : id(0), totalScreens(1) {}
    Theatre(int i, std::string n, std::string loc, int screens = 1)
        : id(i), name(n), location(loc), totalScreens(screens) {}
};

struct Show {
    int id;
    int movieId;
    int theatreId;
    int screenNumber;
    std::string time;
    std::string date;
    std::vector<std::vector<Seat>> seats;  // 2D grid
    
    Show() : id(0), movieId(0), theatreId(0), screenNumber(1) {}
};

struct Booking {
    int id;
    int showId;
    std::vector<std::string> seatIds;
    std::string status;    // "CONFIRMED", "CANCELLED"
    int totalAmount;
    
    Booking() : id(0), showId(0), totalAmount(0) {}
};
