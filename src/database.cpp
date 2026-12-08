#include "stockforge/database.hpp"

#include <cctype>
#include <fstream>
#include <sstream>

namespace stockforge {

namespace {

std::string trimWhitespace(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string replaceAll(std::string text, const std::string& from, const std::string& to) {
    if (from.empty()) {
        return text;
    }
    std::size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.length(), to);
        pos += to.length();
    }
    return text;
}

}  // namespace

bool isValidSqlIdentifier(const std::string& name) {
    if (name.empty() || name.size() > 64) {
        return false;
    }
    for (char ch : name) {
        if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '_') {
            return false;
        }
    }
    return true;
}

std::vector<std::string> splitSqlStatements(const std::string& sql_script) {
    std::vector<std::string> statements;
    std::string current;
    bool in_single_quote = false;
    bool in_double_quote = false;
    bool in_backtick = false;
    bool in_line_comment = false;
    bool in_block_comment = false;

    for (std::size_t i = 0; i < sql_script.size(); ++i) {
        char ch = sql_script[i];
        char next = (i + 1 < sql_script.size()) ? sql_script[i + 1] : '\0';

        if (in_line_comment) {
            if (ch == '\n') {
                in_line_comment = false;
                current.push_back(ch);
            }
            continue;
        }
        if (in_block_comment) {
            if (ch == '*' && next == '/') {
                in_block_comment = false;
                ++i;
            }
            continue;
        }

        if (!in_single_quote && !in_double_quote && !in_backtick) {
            if (ch == '-' && next == '-') {
                in_line_comment = true;
                ++i;
                continue;
            }
            if (ch == '/' && next == '*') {
                in_block_comment = true;
                ++i;
                continue;
            }
        }

        if (ch == '\'' && !in_double_quote && !in_backtick) {
            if (in_single_quote && next == '\'') {
                current.push_back(ch);
                current.push_back(next);
                ++i;
                continue;
            }
            if (i == 0 || sql_script[i - 1] != '\\') {
                in_single_quote = !in_single_quote;
            }
        } else if (ch == '"' && !in_single_quote && !in_backtick) {
            if (i == 0 || sql_script[i - 1] != '\\') {
                in_double_quote = !in_double_quote;
            }
        } else if (ch == '`' && !in_single_quote && !in_double_quote) {
            in_backtick = !in_backtick;
        }

        if (ch == ';' && !in_single_quote && !in_double_quote && !in_backtick) {
            std::string trimmed = trimWhitespace(current);
            if (!trimmed.empty()) {
                statements.push_back(std::move(trimmed));
            }
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    std::string trailing = trimWhitespace(current);
    if (!trailing.empty()) {
        statements.push_back(std::move(trailing));
    }
    return statements;
}

DatabaseManager::DatabaseManager(DbConfig config) : config_(std::move(config)) {
    config_.validate();
}

DatabaseManager::~DatabaseManager() {
    if (in_transaction_) {
        rollback();
    }
}

void DatabaseManager::connect(bool select_db) {
    try {
        mysqlx::SessionSettings settings(
            mysqlx::SessionOption::HOST, config_.host,
            mysqlx::SessionOption::PORT, config_.port,
            mysqlx::SessionOption::USER, config_.user,
            mysqlx::SessionOption::PWD, config_.password,
            mysqlx::SessionOption::SSL_MODE,
            config_.use_ssl ? mysqlx::SSLMode::REQUIRED : mysqlx::SSLMode::DISABLED
        );
        if (select_db && !config_.database.empty()) {
            settings.set(mysqlx::SessionOption::DB, config_.database);
        }
        session_ = std::make_unique<mysqlx::Session>(settings);
        in_transaction_ = false;
    } catch (const mysqlx::Error& err) {
        session_.reset();
        throw DatabaseException(std::string("Failed to connect to MySQL X Protocol (") +
                                config_.host + ":" + std::to_string(config_.port) + "): " + err.what());
    }
}

void DatabaseManager::ensureConnected() {
    if (!session_) {
        connect(true);
    }
}

bool DatabaseManager::ping() {
    try {
        ensureConnected();
        auto res = session_->sql("SELECT 1").execute();
        auto row = res.fetchOne();
        return row && colInt(row, 0) == 1;
    } catch (const std::exception&) {
        return false;
    }
}

mysqlx::SqlResult DatabaseManager::query(const std::string& sql) {
    ensureConnected();
    try {
        return session_->sql(sql).execute();
    } catch (const mysqlx::Error& err) {
        throw DatabaseException(std::string("MySQL error: ") + err.what());
    }
}

void DatabaseManager::executeSqlFile(const std::string& file_path,
                                     const std::string& target_database_override) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        throw DatabaseException("Cannot open SQL file: " + file_path);
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string script = buffer.str();

    if (!target_database_override.empty()) {
        if (!isValidSqlIdentifier(target_database_override)) {
            throw ValidationException("Invalid SQL database identifier: " + target_database_override);
        }
        script = replaceAll(script, "CREATE DATABASE IF NOT EXISTS stockforge",
                            "CREATE DATABASE IF NOT EXISTS " + target_database_override);
        script = replaceAll(script, "USE stockforge;", "USE " + target_database_override + ";");
    }

    if (!session_) {
        connect(false);
    }

    for (const std::string& stmt : splitSqlStatements(script)) {
        try {
            session_->sql(stmt).execute();
        } catch (const mysqlx::Error& err) {
            throw DatabaseException("Failed executing SQL statement [" + stmt.substr(0, 80) +
                                    "...]: " + err.what());
        }
    }
}

void DatabaseManager::beginTransaction() {
    ensureConnected();
    try {
        session_->startTransaction();
        in_transaction_ = true;
    } catch (const mysqlx::Error& err) {
        throw DatabaseException(std::string("Failed to start transaction: ") + err.what());
    }
}

void DatabaseManager::commit() {
    ensureConnected();
    try {
        session_->commit();
        in_transaction_ = false;
    } catch (const mysqlx::Error& err) {
        throw DatabaseException(std::string("Failed to commit transaction: ") + err.what());
    }
}

void DatabaseManager::rollback() noexcept {
    if (!session_ || !in_transaction_) {
        in_transaction_ = false;
        return;
    }
    try {
        session_->rollback();
    } catch (...) {
        // Destructors and error paths must never throw during rollback
    }
    in_transaction_ = false;
}

std::string DatabaseManager::colString(const mysqlx::Row& row, mysqlx::col_count_t idx, const std::string& fallback) {
    const auto& val = row[idx];
    if (val.isNull()) {
        return fallback;
    }
    switch (val.getType()) {
        case mysqlx::Value::STRING:
            return val.get<std::string>();
        case mysqlx::Value::INT64:
            return std::to_string(val.get<int64_t>());
        case mysqlx::Value::UINT64:
            return std::to_string(val.get<uint64_t>());
        case mysqlx::Value::DOUBLE:
            return std::to_string(val.get<double>());
        case mysqlx::Value::FLOAT:
            return std::to_string(val.get<float>());
        case mysqlx::Value::BOOL:
            return val.get<bool>() ? "1" : "0";
        default: {
            std::ostringstream oss;
            oss << val;
            return oss.str();
        }
    }
}

int64_t DatabaseManager::colInt64(const mysqlx::Row& row, mysqlx::col_count_t idx, int64_t fallback) {
    const auto& val = row[idx];
    if (val.isNull()) {
        return fallback;
    }
    switch (val.getType()) {
        case mysqlx::Value::INT64:
            return val.get<int64_t>();
        case mysqlx::Value::UINT64:
            return static_cast<int64_t>(val.get<uint64_t>());
        case mysqlx::Value::BOOL:
            return val.get<bool>() ? 1 : 0;
        case mysqlx::Value::DOUBLE:
            return static_cast<int64_t>(val.get<double>());
        case mysqlx::Value::STRING:
            return std::stoll(val.get<std::string>());
        default:
            return val.get<int64_t>();
    }
}

int DatabaseManager::colInt(const mysqlx::Row& row, mysqlx::col_count_t idx, int fallback) {
    return static_cast<int>(colInt64(row, idx, fallback));
}

double DatabaseManager::colDouble(const mysqlx::Row& row, mysqlx::col_count_t idx, double fallback) {
    const auto& val = row[idx];
    if (val.isNull()) {
        return fallback;
    }
    switch (val.getType()) {
        case mysqlx::Value::DOUBLE:
            return val.get<double>();
        case mysqlx::Value::FLOAT:
            return static_cast<double>(val.get<float>());
        case mysqlx::Value::INT64:
            return static_cast<double>(val.get<int64_t>());
        case mysqlx::Value::UINT64:
            return static_cast<double>(val.get<uint64_t>());
        case mysqlx::Value::STRING:
            return std::stod(val.get<std::string>());
        default:
            return val.get<double>();
    }
}

bool DatabaseManager::colBool(const mysqlx::Row& row, mysqlx::col_count_t idx, bool fallback) {
    const auto& val = row[idx];
    if (val.isNull()) {
        return fallback;
    }
    switch (val.getType()) {
        case mysqlx::Value::BOOL:
            return val.get<bool>();
        case mysqlx::Value::INT64:
            return val.get<int64_t>() != 0;
        case mysqlx::Value::UINT64:
            return val.get<uint64_t>() != 0;
        case mysqlx::Value::STRING: {
            std::string s = val.get<std::string>();
            return s == "1" || s == "true" || s == "TRUE";
        }
        default:
            return colInt64(row, idx, fallback ? 1 : 0) != 0;
    }
}

TransactionGuard::TransactionGuard(DatabaseManager& db) : db_(db) {
    db_.beginTransaction();
    active_ = true;
}

TransactionGuard::~TransactionGuard() noexcept {
    if (active_) {
        db_.rollback();
        active_ = false;
    }
}

void TransactionGuard::commit() {
    if (active_) {
        db_.commit();
        active_ = false;
    }
}

void TransactionGuard::rollback() noexcept {
    if (active_) {
        db_.rollback();
        active_ = false;
    }
}

}  // namespace stockforge
