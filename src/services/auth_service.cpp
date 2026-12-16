#include "auth_service.h"

AuthService::AuthService(Database& db, SessionManager& sessions)
    : db_(db), sessions_(sessions) {}

AuthResult AuthService::registerCustomer(const std::string& full_name,
                                         const std::string& email,
                                         const std::string& password,
                                         const std::string& phone,
                                         const std::string& city,
                                         const std::string& country) {
    AuthResult res;
    std::string clean_name = Security::trim(full_name);
    std::string clean_email = Security::trim(email);

    if (clean_name.size() < 2 || clean_name.size() > 100) {
        res.status_code = 400;
        res.error = "Full name must be between 2 and 100 characters.";
        return res;
    }
    if (!Security::isValidEmail(clean_email)) {
        res.status_code = 400;
        res.error = "Please enter a valid email address.";
        return res;
    }
    if (password.size() < 6) {
        res.status_code = 400;
        res.error = "Password must be at least 6 characters long.";
        return res;
    }

    // Duplicate email check
    QueryResult existing = db_.executeSelect(
        "SELECT user_id FROM users WHERE LOWER(email) = LOWER(?)",
        { DbParam::fromString(clean_email) }
    );
    if (!existing.success) {
        res.status_code = 500;
        res.error = "Database error: " + existing.error;
        return res;
    }
    if (!existing.rows.empty()) {
        res.status_code = 409;
        res.error = "An account with this email already exists.";
        return res;
    }

    std::string hashed = Security::hashPasswordSalted(password);
    ExecResult ins = db_.executeModify(
        "INSERT INTO users (full_name, email, password_hash, role, phone, city, country) "
        "VALUES (?, ?, ?, 'customer', ?, ?, ?)",
        {
            DbParam::fromString(clean_name),
            DbParam::fromString(clean_email),
            DbParam::fromString(hashed),
            DbParam::fromString(Security::trim(phone)),
            DbParam::fromString(Security::trim(city)),
            DbParam::fromString(Security::trim(country))
        }
    );

    if (!ins.success) {
        res.status_code = 500;
        res.error = "Could not create account: " + ins.error;
        return res;
    }

    res.success = true;
    res.status_code = 201;
    res.user = { static_cast<int>(ins.last_insert_id), clean_name, clean_email, "customer" };
    res.token = sessions_.createSession(res.user);
    return res;
}

AuthResult AuthService::login(const std::string& email, const std::string& password) {
    AuthResult res;
    std::string clean_email = Security::trim(email);

    if (clean_email.empty() || password.empty()) {
        res.status_code = 400;
        res.error = "Email and password are required.";
        return res;
    }

    QueryResult q = db_.executeSelect(
        "SELECT user_id, full_name, email, password_hash, role, is_active "
        "FROM users WHERE LOWER(email) = LOWER(?)",
        { DbParam::fromString(clean_email) }
    );
    if (!q.success) {
        res.status_code = 500;
        res.error = "Database error: " + q.error;
        return res;
    }
    if (q.rows.empty()) {
        res.status_code = 401;
        res.error = "Invalid email or password.";
        return res;
    }

    const DbRow& row = q.rows[0];
    if (row.getInt("is_active", 1) == 0) {
        res.status_code = 403;
        res.error = "This account has been deactivated.";
        return res;
    }

    if (!Security::verifyPassword(password, row.getString("password_hash"))) {
        res.status_code = 401;
        res.error = "Invalid email or password.";
        return res;
    }

    res.success = true;
    res.status_code = 200;
    res.user = {
        static_cast<int>(row.getInt("user_id")),
        row.getString("full_name"),
        row.getString("email"),
        row.getString("role", "customer")
    };
    res.token = sessions_.createSession(res.user);
    return res;
}

void AuthService::logout(const std::string& token) {
    sessions_.removeSession(token);
}

QueryResult AuthService::getProfile(int user_id) {
    return db_.executeSelect(
        "SELECT u.user_id, u.full_name, u.email, u.role, u.phone, u.city, u.country, "
        "       u.preferred_currency, u.bio, u.created_at, "
        "       a.admin_title, a.department, a.access_level "
        "FROM users u "
        "LEFT JOIN admins a ON u.user_id = a.user_id "
        "WHERE u.user_id = ?",
        { DbParam::fromInt(user_id) }
    );
}

ExecResult AuthService::updateProfile(int user_id,
                                      const std::string& full_name,
                                      const std::string& phone,
                                      const std::string& city,
                                      const std::string& country,
                                      const std::string& preferred_currency,
                                      const std::string& bio) {
    ExecResult res;
    std::string clean_name = Security::trim(full_name);
    if (clean_name.size() < 2 || clean_name.size() > 100) {
        res.error = "Full name must be between 2 and 100 characters.";
        return res;
    }

    std::string currency = Security::trim(preferred_currency);
    if (currency.empty()) currency = "USD";

    res = db_.executeModify(
        "UPDATE users "
        "SET full_name = ?, phone = ?, city = ?, country = ?, preferred_currency = ?, bio = ? "
        "WHERE user_id = ?",
        {
            DbParam::fromString(clean_name),
            DbParam::fromString(Security::trim(phone)),
            DbParam::fromString(Security::trim(city)),
            DbParam::fromString(Security::trim(country)),
            DbParam::fromString(currency),
            DbParam::fromString(Security::trim(bio)),
            DbParam::fromInt(user_id)
        }
    );

    if (res.success) {
        sessions_.updateSessionUser(user_id, clean_name);
    }
    return res;
}
