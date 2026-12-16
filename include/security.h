#ifndef SMART_TRAVEL_SECURITY_H
#define SMART_TRAVEL_SECURITY_H

#include <crow.h>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

struct SessionUser {
    int user_id = 0;
    std::string full_name;
    std::string email;
    std::string role; // "customer" or "admin"
};

namespace Security {

// Pure C++ SHA-256 hex digest (lowercase 64 chars)
std::string sha256Hex(const std::string& input);

// Creates a salted password hash formatted as "sha256$<salt>$<digest>"
std::string hashPasswordSalted(const std::string& plain_password);

// Verifies either salted ("sha256$salt$digest") or legacy raw 64-char SHA-256 hex
bool verifyPassword(const std::string& plain_password, const std::string& stored_hash);

// Random hex token generator for sessions and booking codes
std::string generateRandomHex(size_t byte_length);

// Input validation & string helpers
std::string trim(const std::string& s);
bool isValidEmail(const std::string& email);
bool isValidDateYYYYMMDD(const std::string& date_str);

// Extracts Bearer token or "stp_session" cookie from Crow request
std::string extractSessionToken(const crow::request& req);

} // namespace Security

// Thread-safe in-memory session store for logged-in users.
class SessionManager {
public:
    std::string createSession(const SessionUser& user);
    std::optional<SessionUser> getSession(const std::string& token) const;
    void removeSession(const std::string& token);
    void updateSessionUser(int user_id, const std::string& new_name);

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, SessionUser> sessions_;
};

#endif // SMART_TRAVEL_SECURITY_H
