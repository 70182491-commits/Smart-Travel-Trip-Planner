#include "database.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <memory>

// ----------------------------------------------------------------------------
// DbRow helper implementations
// ----------------------------------------------------------------------------
bool DbRow::has(const std::string& col) const {
    return fields.find(col) != fields.end();
}

bool DbRow::isNull(const std::string& col) const {
    auto it = nulls.find(col);
    return it == nulls.end() || it->second;
}

std::string DbRow::getString(const std::string& col, const std::string& fallback) const {
    if (isNull(col)) return fallback;
    auto it = fields.find(col);
    return (it != fields.end()) ? it->second : fallback;
}

long long DbRow::getInt(const std::string& col, long long fallback) const {
    if (isNull(col)) return fallback;
    auto it = fields.find(col);
    if (it == fields.end() || it->second.empty()) return fallback;
    try {
        return std::stoll(it->second);
    } catch (...) {
        return fallback;
    }
}

double DbRow::getDouble(const std::string& col, double fallback) const {
    if (isNull(col)) return fallback;
    auto it = fields.find(col);
    if (it == fields.end() || it->second.empty()) return fallback;
    try {
        return std::stod(it->second);
    } catch (...) {
        return fallback;
    }
}

// ----------------------------------------------------------------------------
// Database lifecycle
// ----------------------------------------------------------------------------
Database::Database(const AppConfig& config) : config_(config) {}

Database::~Database() {
    disconnect();
}

bool Database::connect() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (conn_ != nullptr) {
        mysql_close(conn_);
        conn_ = nullptr;
    }

    conn_ = mysql_init(nullptr);
    if (conn_ == nullptr) {
        last_error_ = "mysql_init() failed (out of memory).";
        return false;
    }

    unsigned int timeout = 5;
    mysql_options(conn_, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
    mysql_options(conn_, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    MYSQL* connected = mysql_real_connect(
        conn_,
        config_.db_host.c_str(),
        config_.db_user.c_str(),
        config_.db_password.c_str(),
        config_.db_name.c_str(),
        config_.db_port,
        nullptr,
        0
    );

    if (connected == nullptr) {
        last_error_ = mysql_error(conn_);
        mysql_close(conn_);
        conn_ = nullptr;
        return false;
    }

    last_error_.clear();
    return true;
}

void Database::disconnect() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (conn_ != nullptr) {
        mysql_close(conn_);
        conn_ = nullptr;
    }
}

bool Database::isConnected() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (conn_ == nullptr) return false;
    if (mysql_ping(conn_) != 0) {
        last_error_ = mysql_error(conn_);
        return false;
    }
    return true;
}

std::string Database::lastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return last_error_;
}

bool Database::ensureConnectedLocked() {
    if (conn_ != nullptr && mysql_ping(conn_) == 0) {
        return true;
    }

    if (conn_ != nullptr) {
        mysql_close(conn_);
        conn_ = nullptr;
    }

    conn_ = mysql_init(nullptr);
    if (conn_ == nullptr) {
        last_error_ = "mysql_init() failed during reconnect.";
        return false;
    }

    unsigned int timeout = 5;
    mysql_options(conn_, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
    mysql_options(conn_, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    if (mysql_real_connect(
            conn_,
            config_.db_host.c_str(),
            config_.db_user.c_str(),
            config_.db_password.c_str(),
            config_.db_name.c_str(),
            config_.db_port,
            nullptr,
            0) == nullptr) {
        last_error_ = mysql_error(conn_);
        mysql_close(conn_);
        conn_ = nullptr;
        return false;
    }

    return true;
}

bool Database::prepareAndBindLocked(MYSQL_STMT* stmt,
                                    const std::string& sql,
                                    const std::vector<DbParam>& params,
                                    std::vector<MYSQL_BIND>& out_binds,
                                    std::vector<unsigned long>& out_lengths,
                                    std::string& out_error) {
    if (mysql_stmt_prepare(stmt, sql.c_str(), static_cast<unsigned long>(sql.size())) != 0) {
        out_error = mysql_stmt_error(stmt);
        return false;
    }

    unsigned long expected_params = mysql_stmt_param_count(stmt);
    if (expected_params != params.size()) {
        out_error = "Prepared statement parameter count mismatch.";
        return false;
    }

    if (params.empty()) {
        return true;
    }

    out_binds.assign(params.size(), MYSQL_BIND{});
    out_lengths.assign(params.size(), 0);

    for (size_t i = 0; i < params.size(); ++i) {
        MYSQL_BIND& b = out_binds[i];
        const DbParam& p = params[i];

        switch (p.type) {
            case DbParam::Type::Null:
                b.buffer_type = MYSQL_TYPE_NULL;
                break;
            case DbParam::Type::Int:
                b.buffer_type = MYSQL_TYPE_LONGLONG;
                b.buffer = const_cast<long long*>(&p.int_val);
                b.is_unsigned = false;
                break;
            case DbParam::Type::Double:
                b.buffer_type = MYSQL_TYPE_DOUBLE;
                b.buffer = const_cast<double*>(&p.double_val);
                break;
            case DbParam::Type::String:
                b.buffer_type = MYSQL_TYPE_STRING;
                b.buffer = const_cast<char*>(p.str_val.data());
                b.buffer_length = static_cast<unsigned long>(p.str_val.size());
                out_lengths[i] = static_cast<unsigned long>(p.str_val.size());
                b.length = &out_lengths[i];
                break;
        }
    }

    if (mysql_stmt_bind_param(stmt, out_binds.data()) != 0) {
        out_error = mysql_stmt_error(stmt);
        return false;
    }

    return true;
}

QueryResult Database::executeSelect(const std::string& sql, const std::vector<DbParam>& params) {
    std::lock_guard<std::mutex> lock(mutex_);
    QueryResult result;

    if (!ensureConnectedLocked()) {
        result.error = last_error_;
        return result;
    }

    MYSQL_STMT* stmt = mysql_stmt_init(conn_);
    if (stmt == nullptr) {
        result.error = mysql_error(conn_);
        last_error_ = result.error;
        return result;
    }

    // RAII cleanup for statement and metadata
    auto cleanup_stmt = [](MYSQL_STMT* s) { if (s) mysql_stmt_close(s); };
    std::unique_ptr<MYSQL_STMT, decltype(cleanup_stmt)> stmt_guard(stmt, cleanup_stmt);

    std::vector<MYSQL_BIND> param_binds;
    std::vector<unsigned long> param_lengths;
    if (!prepareAndBindLocked(stmt, sql, params, param_binds, param_lengths, result.error)) {
        last_error_ = result.error;
        return result;
    }

    // Update field->max_length during mysql_stmt_store_result so TEXT/VARCHAR columns fit cleanly
    bool update_max_len = true;
    mysql_stmt_attr_set(stmt, STMT_ATTR_UPDATE_MAX_LENGTH, &update_max_len);

    if (mysql_stmt_execute(stmt) != 0) {
        result.error = mysql_stmt_error(stmt);
        last_error_ = result.error;
        return result;
    }

    MYSQL_RES* meta = mysql_stmt_result_metadata(stmt);
    if (meta == nullptr) {
        result.error = "Query did not return a result set.";
        last_error_ = result.error;
        return result;
    }
    auto cleanup_meta = [](MYSQL_RES* r) { if (r) mysql_free_result(r); };
    std::unique_ptr<MYSQL_RES, decltype(cleanup_meta)> meta_guard(meta, cleanup_meta);

    if (mysql_stmt_store_result(stmt) != 0) {
        result.error = mysql_stmt_error(stmt);
        last_error_ = result.error;
        return result;
    }

    unsigned int col_count = mysql_num_fields(meta);
    MYSQL_FIELD* fields = mysql_fetch_fields(meta);

    std::vector<MYSQL_BIND> res_binds(col_count);
    std::vector<std::vector<char>> buffers(col_count);
    std::unique_ptr<unsigned long[]> lengths(new unsigned long[col_count]());
    std::unique_ptr<bool[]> is_nulls(new bool[col_count]());
    std::unique_ptr<bool[]> errors(new bool[col_count]());

    for (unsigned int i = 0; i < col_count; ++i) {
        unsigned long buf_size = std::max<unsigned long>(fields[i].max_length + 1, 64);
        buffers[i].assign(buf_size, '\0');

        std::memset(&res_binds[i], 0, sizeof(MYSQL_BIND));
        res_binds[i].buffer_type = MYSQL_TYPE_STRING;
        res_binds[i].buffer = buffers[i].data();
        res_binds[i].buffer_length = buf_size;
        res_binds[i].length = &lengths[i];
        res_binds[i].is_null = &is_nulls[i];
        res_binds[i].error = &errors[i];
    }

    if (mysql_stmt_bind_result(stmt, res_binds.data()) != 0) {
        result.error = mysql_stmt_error(stmt);
        last_error_ = result.error;
        return result;
    }

    while (true) {
        int fetch_status = mysql_stmt_fetch(stmt);
        if (fetch_status == MYSQL_NO_DATA) {
            break;
        }
        if (fetch_status == 1) {
            result.error = mysql_stmt_error(stmt);
            last_error_ = result.error;
            return result;
        }

        DbRow row;
        for (unsigned int i = 0; i < col_count; ++i) {
            // Use alias name if present, else column name
            std::string col_name = fields[i].name ? fields[i].name : ("col_" + std::to_string(i));
            if (is_nulls[i]) {
                row.nulls[col_name] = true;
                row.fields[col_name] = "";
            } else {
                row.nulls[col_name] = false;
                unsigned long actual_len = std::min<unsigned long>(
                    lengths[i],
                    static_cast<unsigned long>(buffers[i].size() - 1)
                );
                row.fields[col_name] = std::string(buffers[i].data(), actual_len);
            }
        }
        result.rows.push_back(std::move(row));
    }

    result.success = true;
    last_error_.clear();
    return result;
}

ExecResult Database::executeModify(const std::string& sql, const std::vector<DbParam>& params) {
    std::lock_guard<std::mutex> lock(mutex_);
    ExecResult result;

    if (!ensureConnectedLocked()) {
        result.error = last_error_;
        return result;
    }

    MYSQL_STMT* stmt = mysql_stmt_init(conn_);
    if (stmt == nullptr) {
        result.error = mysql_error(conn_);
        last_error_ = result.error;
        return result;
    }

    auto cleanup_stmt = [](MYSQL_STMT* s) { if (s) mysql_stmt_close(s); };
    std::unique_ptr<MYSQL_STMT, decltype(cleanup_stmt)> stmt_guard(stmt, cleanup_stmt);

    std::vector<MYSQL_BIND> param_binds;
    std::vector<unsigned long> param_lengths;
    if (!prepareAndBindLocked(stmt, sql, params, param_binds, param_lengths, result.error)) {
        last_error_ = result.error;
        return result;
    }

    if (mysql_stmt_execute(stmt) != 0) {
        result.error = mysql_stmt_error(stmt);
        last_error_ = result.error;
        return result;
    }

    result.affected_rows = mysql_stmt_affected_rows(stmt);
    result.last_insert_id = mysql_stmt_insert_id(stmt);
    result.success = true;
    last_error_.clear();
    return result;
}

bool Database::beginTransaction() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ensureConnectedLocked()) return false;
    if (mysql_query(conn_, "START TRANSACTION") != 0) {
        last_error_ = mysql_error(conn_);
        return false;
    }
    return true;
}

bool Database::commit() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!conn_) return false;
    if (mysql_query(conn_, "COMMIT") != 0) {
        last_error_ = mysql_error(conn_);
        return false;
    }
    return true;
}

bool Database::rollback() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!conn_) return false;
    if (mysql_query(conn_, "ROLLBACK") != 0) {
        last_error_ = mysql_error(conn_);
        return false;
    }
    return true;
}
