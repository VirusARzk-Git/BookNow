#pragma once
#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <mutex>
#include "sqlite3.h"
#include "models.h"

class Database {
private:
    sqlite3* db;
    std::mutex dbMutex;

    void executeSQL(const std::string& sql) {
        char* errMsg = nullptr;
        int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (rc != SQLITE_OK) {
            std::cerr << "SQL error: " << errMsg << std::endl;
            sqlite3_free(errMsg);
        }
    }

public:
    Database(const std::string& dbPath = "booknow.db") {
        int rc = sqlite3_open(dbPath.c_str(), &db);
        if (rc) {
            std::cerr << "Can't open database: " << sqlite3_errmsg(db) << std::endl;
            return;
        }
        std::cout << "Database opened: " << dbPath << std::endl;
        
        // Enable WAL mode for better concurrency
        executeSQL("PRAGMA journal_mode=WAL;");
        
        createTables();
        seedDataIfEmpty();
    }

    ~Database() {
        if (db) sqlite3_close(db);
    }

    void createTables() {
        executeSQL(R"(
            CREATE TABLE IF NOT EXISTS movies (
                id INTEGER PRIMARY KEY,
                title TEXT NOT NULL,
                duration_mins INTEGER,
                genre TEXT
            );
        )");

        executeSQL(R"(
            CREATE TABLE IF NOT EXISTS theatres (
                id INTEGER PRIMARY KEY,
                name TEXT NOT NULL,
                location TEXT,
                total_screens INTEGER DEFAULT 1
            );
        )");

        executeSQL(R"(
            CREATE TABLE IF NOT EXISTS shows (
                id INTEGER PRIMARY KEY,
                movie_id INTEGER,
                theatre_id INTEGER,
                screen_number INTEGER DEFAULT 1,
                time TEXT,
                date TEXT,
                FOREIGN KEY (movie_id) REFERENCES movies(id),
                FOREIGN KEY (theatre_id) REFERENCES theatres(id)
            );
        )");

        executeSQL(R"(
            CREATE TABLE IF NOT EXISTS seats (
                id TEXT,
                show_id INTEGER,
                row INTEGER,
                col INTEGER,
                price INTEGER,
                status TEXT DEFAULT 'AVAILABLE',
                locked_by TEXT DEFAULT '',
                PRIMARY KEY (id, show_id),
                FOREIGN KEY (show_id) REFERENCES shows(id)
            );
        )");

        executeSQL(R"(
            CREATE TABLE IF NOT EXISTS bookings (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                show_id INTEGER,
                seat_ids TEXT,
                status TEXT,
                total_amount INTEGER,
                FOREIGN KEY (show_id) REFERENCES shows(id)
            );
        )");

        std::cout << "Tables created/verified" << std::endl;
    }

    void seedDataIfEmpty() {
        // Check if movies table is empty
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM movies", -1, &stmt, nullptr);
        sqlite3_step(stmt);
        int count = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);

        if (count > 0) {
            std::cout << "Database already has data, skipping seed" << std::endl;
            return;
        }

        std::cout << "Seeding initial data..." << std::endl;

        // Add movies
        executeSQL("INSERT INTO movies (id, title, duration_mins, genre) VALUES (1, 'Inception', 148, 'Sci-Fi');");
        executeSQL("INSERT INTO movies (id, title, duration_mins, genre) VALUES (2, 'The Dark Knight', 152, 'Action');");
        executeSQL("INSERT INTO movies (id, title, duration_mins, genre) VALUES (3, 'Interstellar', 169, 'Sci-Fi');");
        executeSQL("INSERT INTO movies (id, title, duration_mins, genre) VALUES (4, 'Tenet', 150, 'Sci-Fi');");

        // Add theatres
        executeSQL("INSERT INTO theatres (id, name, location, total_screens) VALUES (1, 'PVR Cinemas', 'Downtown Mall', 4);");
        executeSQL("INSERT INTO theatres (id, name, location, total_screens) VALUES (2, 'INOX', 'City Center', 3);");

        // Add shows
        executeSQL("INSERT INTO shows (id, movie_id, theatre_id, screen_number, time, date) VALUES (1, 1, 1, 1, '10:00', '2026-03-06');");
        executeSQL("INSERT INTO shows (id, movie_id, theatre_id, screen_number, time, date) VALUES (2, 1, 1, 2, '14:30', '2026-03-06');");
        executeSQL("INSERT INTO shows (id, movie_id, theatre_id, screen_number, time, date) VALUES (3, 2, 2, 1, '18:00', '2026-03-06');");

        // Add seats for each show
        createSeatsForShow(1, 5, 8);   // Show 1: 5 rows, 8 cols
        createSeatsForShow(2, 5, 8);   // Show 2: 5 rows, 8 cols
        createSeatsForShow(3, 6, 10);  // Show 3: 6 rows, 10 cols

        std::cout << "Seed data inserted" << std::endl;
    }

    void createSeatsForShow(int showId, int rows, int cols) {
        for (int r = 0; r < rows; r++) {
            char rowChar = 'A' + r;
            for (int c = 0; c < cols; c++) {
                std::string seatId = std::string(1, rowChar) + std::to_string(c + 1);
                int price = (r < 2) ? 300 : 200;  // First 2 rows premium
                
                std::string sql = "INSERT INTO seats (id, show_id, row, col, price, status, locked_by) VALUES ('" +
                    seatId + "', " + std::to_string(showId) + ", " + std::to_string(r) + ", " + 
                    std::to_string(c) + ", " + std::to_string(price) + ", 'AVAILABLE', '');";
                executeSQL(sql);
            }
        }
    }

    // ============== Movie Operations ==============
    std::vector<Movie> getAllMovies() {
        std::vector<Movie> movies;
        sqlite3_stmt* stmt;
        
        sqlite3_prepare_v2(db, "SELECT id, title, duration_mins, genre FROM movies", -1, &stmt, nullptr);
        
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Movie m;
            m.id = sqlite3_column_int(stmt, 0);
            m.title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            m.durationMins = sqlite3_column_int(stmt, 2);
            m.genre = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            movies.push_back(m);
        }
        sqlite3_finalize(stmt);
        return movies;
    }

    // ============== Theatre Operations ==============
    std::vector<Theatre> getAllTheatres() {
        std::vector<Theatre> theatres;
        sqlite3_stmt* stmt;
        
        sqlite3_prepare_v2(db, "SELECT id, name, location, total_screens FROM theatres", -1, &stmt, nullptr);
        
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Theatre t;
            t.id = sqlite3_column_int(stmt, 0);
            t.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            t.location = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            t.totalScreens = sqlite3_column_int(stmt, 3);
            theatres.push_back(t);
        }
        sqlite3_finalize(stmt);
        return theatres;
    }

    Theatre getTheatreById(int theatreId) {
        Theatre t;
        sqlite3_stmt* stmt;
        
        std::string sql = "SELECT id, name, location, total_screens FROM theatres WHERE id = " + std::to_string(theatreId);
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            t.id = sqlite3_column_int(stmt, 0);
            t.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            t.location = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            t.totalScreens = sqlite3_column_int(stmt, 3);
        }
        sqlite3_finalize(stmt);
        return t;
    }

    std::string getTheatreNameById(int theatreId) {
        Theatre t = getTheatreById(theatreId);
        return t.name;
    }

    // ============== Show Operations ==============
    std::vector<Show> getShowsByMovie(int movieId) {
        std::vector<Show> shows;
        sqlite3_stmt* stmt;
        
        std::string sql = "SELECT id, movie_id, theatre_id, screen_number, time, date FROM shows";
        if (movieId > 0) {
            sql += " WHERE movie_id = " + std::to_string(movieId);
        }
        
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Show s;
            s.id = sqlite3_column_int(stmt, 0);
            s.movieId = sqlite3_column_int(stmt, 1);
            s.theatreId = sqlite3_column_int(stmt, 2);
            s.screenNumber = sqlite3_column_int(stmt, 3);
            s.time = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            s.date = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
            shows.push_back(s);
        }
        sqlite3_finalize(stmt);
        return shows;
    }

    Show getShowWithSeats(int showId) {
        Show show;
        sqlite3_stmt* stmt;
        
        // Get show info
        std::string sql = "SELECT id, movie_id, theatre_id, screen_number, time, date FROM shows WHERE id = " + std::to_string(showId);
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            show.id = sqlite3_column_int(stmt, 0);
            show.movieId = sqlite3_column_int(stmt, 1);
            show.theatreId = sqlite3_column_int(stmt, 2);
            show.screenNumber = sqlite3_column_int(stmt, 3);
            show.time = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            show.date = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        }
        sqlite3_finalize(stmt);
        
        // Get seats grouped by row
        sql = "SELECT id, row, col, price, status, locked_by FROM seats WHERE show_id = " + 
              std::to_string(showId) + " ORDER BY row, col";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        
        std::map<int, std::vector<Seat>> rowMap;
        int maxRow = -1;
        
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Seat seat;
            seat.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            seat.row = sqlite3_column_int(stmt, 1);
            seat.col = sqlite3_column_int(stmt, 2);
            seat.price = sqlite3_column_int(stmt, 3);
            
            std::string statusStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            if (statusStr == "AVAILABLE") seat.status = SeatStatus::AVAILABLE;
            else if (statusStr == "LOCKED") seat.status = SeatStatus::LOCKED;
            else seat.status = SeatStatus::BOOKED;
            
            const char* lockedBy = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
            seat.lockedBy = lockedBy ? lockedBy : "";
            
            rowMap[seat.row].push_back(seat);
            if (seat.row > maxRow) maxRow = seat.row;
        }
        sqlite3_finalize(stmt);
        
        // Convert map to vector of rows
        for (int r = 0; r <= maxRow; r++) {
            if (rowMap.count(r)) {
                show.seats.push_back(rowMap[r]);
            }
        }
        
        return show;
    }

    // ============== Seat Locking ==============
    bool lockSeats(int showId, const std::vector<std::string>& seatIds, const std::string& sessionId) {
        std::lock_guard<std::mutex> lock(dbMutex);
        
        // Begin transaction
        executeSQL("BEGIN TRANSACTION;");
        
        // Check if all seats are available
        for (const auto& seatId : seatIds) {
            sqlite3_stmt* stmt;
            std::string sql = "SELECT status FROM seats WHERE show_id = " + std::to_string(showId) + 
                            " AND id = '" + seatId + "'";
            sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                std::string status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
                sqlite3_finalize(stmt);
                
                if (status != "AVAILABLE") {
                    executeSQL("ROLLBACK;");
                    std::cout << "  [Lock] CONFLICT: Seat " << seatId << " is " << status << std::endl;
                    return false;
                }
            } else {
                sqlite3_finalize(stmt);
                executeSQL("ROLLBACK;");
                return false;
            }
        }
        
        // Lock all seats
        for (const auto& seatId : seatIds) {
            std::string sql = "UPDATE seats SET status = 'LOCKED', locked_by = '" + sessionId + 
                            "' WHERE show_id = " + std::to_string(showId) + " AND id = '" + seatId + "'";
            executeSQL(sql);
            std::cout << "  [Lock] SUCCESS: Seat " << seatId << " locked by " << sessionId << std::endl;
        }
        
        executeSQL("COMMIT;");
        return true;
    }

    void unlockSeats(int showId, const std::vector<std::string>& seatIds, const std::string& sessionId) {
        std::lock_guard<std::mutex> lock(dbMutex);
        
        for (const auto& seatId : seatIds) {
            std::string sql = "UPDATE seats SET status = 'AVAILABLE', locked_by = '' WHERE show_id = " + 
                            std::to_string(showId) + " AND id = '" + seatId + "' AND locked_by = '" + sessionId + "'";
            executeSQL(sql);
            std::cout << "  [Unlock] Seat " << seatId << " released" << std::endl;
        }
    }

    // ============== Booking ==============
    int bookSeats(int showId, const std::vector<std::string>& seatIds, const std::string& sessionId, int& totalAmount) {
        std::lock_guard<std::mutex> lock(dbMutex);
        
        executeSQL("BEGIN TRANSACTION;");
        
        totalAmount = 0;
        
        // Verify seats are locked by this session and calculate total
        for (const auto& seatId : seatIds) {
            sqlite3_stmt* stmt;
            std::string sql = "SELECT status, locked_by, price FROM seats WHERE show_id = " + 
                            std::to_string(showId) + " AND id = '" + seatId + "'";
            sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                std::string status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
                std::string lockedBy = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
                int price = sqlite3_column_int(stmt, 2);
                sqlite3_finalize(stmt);
                
                if (status != "LOCKED" || lockedBy != sessionId) {
                    executeSQL("ROLLBACK;");
                    std::cout << "  [Book] INVALID: Seat " << seatId << " not locked by session" << std::endl;
                    return -1;
                }
                totalAmount += price;
            } else {
                sqlite3_finalize(stmt);
                executeSQL("ROLLBACK;");
                return -1;
            }
        }
        
        // Mark seats as booked
        for (const auto& seatId : seatIds) {
            std::string sql = "UPDATE seats SET status = 'BOOKED' WHERE show_id = " + 
                            std::to_string(showId) + " AND id = '" + seatId + "'";
            executeSQL(sql);
            std::cout << "  [Book] CONFIRMED: Seat " << seatId << std::endl;
        }
        
        // Create booking record
        std::string seatIdsList;
        for (size_t i = 0; i < seatIds.size(); i++) {
            if (i > 0) seatIdsList += ",";
            seatIdsList += seatIds[i];
        }
        
        std::string sql = "INSERT INTO bookings (show_id, seat_ids, status, total_amount) VALUES (" +
                        std::to_string(showId) + ", '" + seatIdsList + "', 'CONFIRMED', " + 
                        std::to_string(totalAmount) + ")";
        executeSQL(sql);
        
        // Get the booking ID
        int bookingId = static_cast<int>(sqlite3_last_insert_rowid(db));
        
        executeSQL("COMMIT;");
        return bookingId;
    }

    int getSeatPrice(int showId, const std::string& seatId) {
        sqlite3_stmt* stmt;
        std::string sql = "SELECT price FROM seats WHERE show_id = " + std::to_string(showId) + 
                        " AND id = '" + seatId + "'";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        
        int price = 0;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            price = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
        return price;
    }
};
