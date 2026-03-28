#pragma once
#include <string>
#include <sstream>
#include <vector>
#include "models.h"

namespace JsonUtils
{

    // ============== String Escaping ==============
    inline std::string escapeJson(const std::string &s)
    {
        std::string result;
        for (char c : s)
        {
            if (c == '"')
                result += "\\\"";
            else if (c == '\\')
                result += "\\\\";
            else
                result += c;
        }
        return result;
    }

    inline std::string seatStatusToString(SeatStatus s)
    {
        switch (s)
        {
        case SeatStatus::AVAILABLE:
            return "AVAILABLE";
        case SeatStatus::LOCKED:
            return "LOCKED";
        case SeatStatus::BOOKED:
            return "BOOKED";
        default:
            return "UNKNOWN";
        }
    }

    // ============== Serialization ==============
    inline std::string movieToJson(const Movie &m)
    {
        std::ostringstream json;
        json << "{\"id\":" << m.id
             << ",\"title\":\"" << escapeJson(m.title) << "\""
             << ",\"durationMins\":" << m.durationMins
             << ",\"genre\":\"" << escapeJson(m.genre) << "\"}";
        return json.str();
    }

    inline std::string seatToJson(const Seat &s)
    {
        std::ostringstream json;
        json << "{\"id\":\"" << s.id << "\""
             << ",\"row\":" << s.row
             << ",\"col\":" << s.col
             << ",\"status\":\"" << seatStatusToString(s.status) << "\""
             << ",\"price\":" << s.price << "}";
        return json.str();
    }

    inline std::string theatreToJson(const Theatre &t)
    {
        std::ostringstream json;
        json << "{\"id\":" << t.id
             << ",\"name\":\"" << escapeJson(t.name) << "\""
             << ",\"location\":\"" << escapeJson(t.location) << "\""
             << ",\"totalScreens\":" << t.totalScreens << "}";
        return json.str();
    }

    inline std::string showToJson(const Show &s, bool includeSeats = false, const std::string &theatreName = "")
    {
        std::ostringstream json;
        json << "{\"id\":" << s.id
             << ",\"movieId\":" << s.movieId
             << ",\"theatreId\":" << s.theatreId
             << ",\"screenNumber\":" << s.screenNumber
             << ",\"theatreName\":\"" << escapeJson(theatreName) << "\""
             << ",\"time\":\"" << s.time << "\""
             << ",\"date\":\"" << s.date << "\"";

        if (includeSeats)
        {
            json << ",\"seats\":[";
            for (size_t r = 0; r < s.seats.size(); r++)
            {
                if (r > 0)
                    json << ",";
                json << "[";
                for (size_t c = 0; c < s.seats[r].size(); c++)
                {
                    if (c > 0)
                        json << ",";
                    json << seatToJson(s.seats[r][c]);
                }
                json << "]";
            }
            json << "]";
        }
        json << "}";
        return json.str();
    }

    // ============== Parsing ==============
    inline std::string getRequestBody(const std::string &request)
    {
        size_t pos = request.find("\r\n\r\n");
        if (pos != std::string::npos)
        {
            return request.substr(pos + 4);
        }
        return "";
    }

    inline std::string parseJsonValue(const std::string &json, const std::string &key)
    {
        std::string search = "\"" + key + "\":";
        size_t pos = json.find(search);
        if (pos == std::string::npos)
            return "";

        pos += search.length();
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t'))
            pos++;

        if (json[pos] == '"')
        {
            pos++;
            size_t end = json.find('"', pos);
            return json.substr(pos, end - pos);
        }
        else if (json[pos] == '[')
        {
            int depth = 1;
            size_t start = pos + 1;
            pos++;
            while (pos < json.length() && depth > 0)
            {
                if (json[pos] == '[')
                    depth++;
                else if (json[pos] == ']')
                    depth--;
                pos++;
            }
            return json.substr(start, pos - start - 1);
        }
        else
        {
            size_t end = pos;
            while (end < json.length() && json[end] != ',' && json[end] != '}')
                end++;
            return json.substr(pos, end - pos);
        }
    }

    inline std::vector<std::string> parseJsonArray(const std::string &arr)
    {
        std::vector<std::string> result;
        std::string current;
        bool inQuotes = false;

        for (char c : arr)
        {
            if (c == '"')
                inQuotes = !inQuotes;
            else if (c == ',' && !inQuotes)
            {
                if (!current.empty())
                    result.push_back(current);
                current.clear();
            }
            else if (!std::isspace(c) || inQuotes)
            {
                current += c;
            }
        }
        if (!current.empty())
            result.push_back(current);
        return result;
    }

} // namespace JsonUtils
