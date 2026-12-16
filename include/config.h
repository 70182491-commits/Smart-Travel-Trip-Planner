#ifndef SMART_TRAVEL_CONFIG_H
#define SMART_TRAVEL_CONFIG_H

#include <string>

// Holds database and HTTP server configuration loaded from config/db_config.json
// or environment variables (STP_DB_HOST, STP_DB_PORT, STP_DB_USER, STP_DB_PASSWORD, STP_DB_NAME).
struct AppConfig {
    std::string db_host = "127.0.0.1";
    unsigned int db_port = 3306;
    std::string db_user = "root";
    std::string db_password = "";
    std::string db_name = "smart_travel_planner";
    unsigned int server_port = 8080;
};

AppConfig loadAppConfig(const std::string& config_path);

#endif // SMART_TRAVEL_CONFIG_H
