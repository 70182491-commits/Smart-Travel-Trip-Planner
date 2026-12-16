#include "config.h"

#include <crow/json.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

AppConfig loadAppConfig(const std::string& config_path) {
    AppConfig cfg;

    std::ifstream file(config_path);
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        auto parsed = crow::json::load(buffer.str());
        if (parsed) {
            if (parsed.has("host"))        cfg.db_host     = parsed["host"].s();
            if (parsed.has("port"))        cfg.db_port     = static_cast<unsigned int>(parsed["port"].i());
            if (parsed.has("user"))        cfg.db_user     = parsed["user"].s();
            if (parsed.has("password"))    cfg.db_password = parsed["password"].s();
            if (parsed.has("database"))    cfg.db_name     = parsed["database"].s();
            if (parsed.has("server_port")) cfg.server_port = static_cast<unsigned int>(parsed["server_port"].i());
        } else {
            std::cerr << "[Config] Warning: Could not parse JSON in " << config_path << "\n";
        }
    } else {
        std::cerr << "[Config] Warning: Could not open " << config_path << ", using defaults/env.\n";
    }

    // Allow environment variables to override config file values
    if (const char* v = std::getenv("STP_DB_HOST"))     cfg.db_host = v;
    if (const char* v = std::getenv("STP_DB_PORT"))     cfg.db_port = static_cast<unsigned int>(std::stoul(v));
    if (const char* v = std::getenv("STP_DB_USER"))     cfg.db_user = v;
    if (const char* v = std::getenv("STP_DB_PASSWORD")) cfg.db_password = v;
    if (const char* v = std::getenv("STP_DB_NAME"))     cfg.db_name = v;
    if (const char* v = std::getenv("STP_SERVER_PORT")) cfg.server_port = static_cast<unsigned int>(std::stoul(v));

    return cfg;
}
