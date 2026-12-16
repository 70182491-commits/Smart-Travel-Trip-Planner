#ifndef SMART_TRAVEL_AUTH_SERVICE_H
#define SMART_TRAVEL_AUTH_SERVICE_H

#include "database.h"
#include "security.h"

#include <string>

struct AuthResult {
    bool success = false;
    int status_code = 200;
    std::string error;
    std::string token;
    SessionUser user;
};

class AuthService {
public:
    AuthService(Database& db, SessionManager& sessions);

    AuthResult registerCustomer(const std::string& full_name,
                                const std::string& email,
                                const std::string& password,
                                const std::string& phone,
                                const std::string& city,
                                const std::string& country);

    AuthResult login(const std::string& email, const std::string& password);
    void logout(const std::string& token);

    QueryResult getProfile(int user_id);
    ExecResult updateProfile(int user_id,
                             const std::string& full_name,
                             const std::string& phone,
                             const std::string& city,
                             const std::string& country,
                             const std::string& preferred_currency,
                             const std::string& bio);

private:
    Database& db_;
    SessionManager& sessions_;
};

#endif // SMART_TRAVEL_AUTH_SERVICE_H
