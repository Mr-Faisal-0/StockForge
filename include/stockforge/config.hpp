#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace stockforge {

/**
 * @brief Connection settings for MySQL X Protocol (Connector/C++ X DevAPI).
 */
struct DbConfig {
    std::string host = "127.0.0.1";
    unsigned int port = 33060;
    std::string user = "root";
    std::string password = "";
    std::string database = "stockforge";
    bool use_ssl = true;

    /**
     * @brief Loads connection configuration from STOCKFORGE_DB_* environment variables
     *        and overrides them with any explicit CLI flags.
     */
    static DbConfig fromEnvironment();

    /**
     * @brief Validates configuration parameters and throws std::invalid_argument on errors.
     */
    void validate() const;
};

/**
 * @brief Parses command-line arguments to extract DbConfig overrides and command tokens.
 */
struct CliArgs {
    DbConfig db_config;
    std::vector<std::string> positional;
    bool show_help = false;
    bool show_version = false;
    bool no_color = false;
};

CliArgs parseCliArgs(int argc, char* argv[]);

}  // namespace stockforge
