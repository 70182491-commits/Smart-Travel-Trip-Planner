#ifndef SMART_TRAVEL_DATABASE_H
#define SMART_TRAVEL_DATABASE_H

#include "config.h"

#include <mysql.h>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

// Represents a typed parameter bound to a MySQL prepared statement.
struct DbParam {
    enum class Type { Null, Int, Double, String };

    Type type = Type::Null;
    long long int_val = 0;
    double double_val = 0.0;
    std::string str_val;

    static DbParam null() { return DbParam{}; }
    static DbParam fromInt(long long v) {
        DbParam p;
        p.type = Type::Int;
        p.int_val = v;
        return p;
    }
    static DbParam fromDouble(double v) {
        DbParam p;
        p.type = Type::Double;
        p.double_val = v;
        return p;
    }
    static DbParam fromString(const std::string& v) {
        DbParam p;
        p.type = Type::String;
        p.str_val = v;
        return p;
    }
};

// Represents one row returned by a SELECT query.
struct DbRow {
    std::unordered_map<std::string, std::string> fields;
    std::unordered_map<std::string, bool> nulls;

    bool has(const std::string& col) const;
    bool isNull(const std::string& col) const;
    std::string getString(const std::string& col, const std::string& fallback = "") const;
    long long getInt(const std::string& col, long long fallback = 0) const;
    double getDouble(const std::string& col, double fallback = 0.0) const;
};

struct QueryResult {
    bool success = false;
    std::string error;
    std::vector<DbRow> rows;
};

struct ExecResult {
    bool success = false;
    std::string error;
    unsigned long long affected_rows = 0;
    unsigned long long last_insert_id = 0;
};

// Thread-safe MySQL 8.4 database connection wrapper using prepared statements.
class Database {
public:
    explicit Database(const AppConfig& config);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool connect();
    void disconnect();
    bool isConnected();
    std::string lastError() const;

    // Prepared SQL statement operations (prevents SQL injection).
    QueryResult executeSelect(const std::string& sql, const std::vector<DbParam>& params = {});
    ExecResult executeModify(const std::string& sql, const std::vector<DbParam>& params = {});

    // Transaction helpers.
    bool beginTransaction();
    bool commit();
    bool rollback();

private:
    bool ensureConnectedLocked();
    bool prepareAndBindLocked(MYSQL_STMT* stmt,
                              const std::string& sql,
                              const std::vector<DbParam>& params,
                              std::vector<MYSQL_BIND>& out_binds,
                              std::vector<unsigned long>& out_lengths,
                              std::string& out_error);

    AppConfig config_;
    MYSQL* conn_ = nullptr;
    mutable std::mutex mutex_;
    std::string last_error_;
};

#endif // SMART_TRAVEL_DATABASE_H
