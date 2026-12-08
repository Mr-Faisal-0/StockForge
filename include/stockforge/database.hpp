#pragma once

#include "stockforge/config.hpp"

#include <mysqlx/xdevapi.h>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace stockforge {

class DatabaseException : public std::runtime_error {
public:
    explicit DatabaseException(const std::string& message)
        : std::runtime_error(message) {}
};

class ValidationException : public std::runtime_error {
public:
    explicit ValidationException(const std::string& message)
        : std::runtime_error(message) {}
};

class InsufficientStockException : public std::runtime_error {
public:
    InsufficientStockException(int64_t product_id,
                               const std::string& product_name,
                               int available_qty,
                               int requested_qty)
        : std::runtime_error(
              "Insufficient stock for product #" + std::to_string(product_id) +
              " (" + product_name + "): available=" + std::to_string(available_qty) +
              ", requested=" + std::to_string(requested_qty)),
          product_id_(product_id),
          available_qty_(available_qty),
          requested_qty_(requested_qty) {}

    int64_t productId() const noexcept { return product_id_; }
    int availableQty() const noexcept { return available_qty_; }
    int requestedQty() const noexcept { return requested_qty_; }

private:
    int64_t product_id_;
    int available_qty_;
    int requested_qty_;
};

/**
 * @brief Splits a multi-statement SQL script into individual SQL statements,
 *        ignoring `--` line comments and respecting single-quoted string literals.
 */
std::vector<std::string> splitSqlStatements(const std::string& sql_script);

/**
 * @brief Validates that a SQL identifier (schema/database name) contains only
 *        alphanumeric characters and underscores.
 */
bool isValidSqlIdentifier(const std::string& name);

/**
 * @brief Manages MySQL Connector/C++ X DevAPI sessions, parameterized SQL execution,
 *        schema bootstrapping, and transaction lifecycle.
 */
class DatabaseManager {
public:
    explicit DatabaseManager(DbConfig config);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    /**
     * @brief Opens a session connected to the configured schema (or server-only if select_db=false).
     */
    void connect(bool select_db = true);

    /**
     * @brief Returns true if a session is currently open and responds to SELECT 1.
     */
    bool ping();

    /**
     * @brief Executes a parameterized SQL query and returns the SqlResult.
     */
    mysqlx::SqlResult query(const std::string& sql);

    template <typename... Args>
    mysqlx::SqlResult query(const std::string& sql, Args&&... args) {
        ensureConnected();
        try {
            auto stmt = session_->sql(sql);
            stmt.bind(std::forward<Args>(args)...);
            return stmt.execute();
        } catch (const mysqlx::Error& err) {
            throw DatabaseException(std::string("MySQL error: ") + err.what());
        }
    }

    /**
     * @brief Executes an arbitrary SQL script file against the server (optionally rewriting
     *        the default `stockforge` schema name when targeting an isolated test database).
     */
    void executeSqlFile(const std::string& file_path,
                        const std::string& target_database_override = "");

    void beginTransaction();
    void commit();
    void rollback() noexcept;
    bool inTransaction() const noexcept { return in_transaction_; }

    const DbConfig& config() const noexcept { return config_; }

    // Safe typed getters for mysqlx::Row values (handles NULL and numeric widening cleanly)
    static std::string colString(const mysqlx::Row& row, mysqlx::col_count_t idx, const std::string& fallback = "");
    static int64_t colInt64(const mysqlx::Row& row, mysqlx::col_count_t idx, int64_t fallback = 0);
    static int colInt(const mysqlx::Row& row, mysqlx::col_count_t idx, int fallback = 0);
    static double colDouble(const mysqlx::Row& row, mysqlx::col_count_t idx, double fallback = 0.0);
    static bool colBool(const mysqlx::Row& row, mysqlx::col_count_t idx, bool fallback = false);

private:
    void ensureConnected();

    DbConfig config_;
    std::unique_ptr<mysqlx::Session> session_;
    bool in_transaction_ = false;
};

/**
 * @brief RAII transaction guard guaranteeing automatic rollback if commit() is not invoked.
 */
class TransactionGuard {
public:
    explicit TransactionGuard(DatabaseManager& db);
    ~TransactionGuard() noexcept;

    TransactionGuard(const TransactionGuard&) = delete;
    TransactionGuard& operator=(const TransactionGuard&) = delete;

    void commit();
    void rollback() noexcept;

private:
    DatabaseManager& db_;
    bool active_ = false;
};

}  // namespace stockforge
