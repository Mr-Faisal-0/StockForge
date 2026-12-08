#include "stockforge/config.hpp"

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace stockforge {

namespace {

std::string envOrDefault(const char* name, const std::string& fallback) {
    if (const char* val = std::getenv(name)) {
        return std::string(val);
    }
    return fallback;
}

unsigned int parsePort(const std::string& raw) {
    unsigned long parsed = 0;
    try {
        parsed = std::stoul(raw);
    } catch (const std::exception&) {
        throw std::invalid_argument("Invalid port value: " + raw);
    }
    if (parsed == 0 || parsed > 65535) {
        throw std::invalid_argument("Port out of range (1-65535): " + raw);
    }
    return static_cast<unsigned int>(parsed);
}

bool parseBool(const std::string& raw) {
    return raw == "1" || raw == "true" || raw == "TRUE" || raw == "yes" || raw == "on";
}

}  // namespace

DbConfig DbConfig::fromEnvironment() {
    DbConfig cfg;
    cfg.host = envOrDefault("STOCKFORGE_DB_HOST", cfg.host);
    if (const char* port_env = std::getenv("STOCKFORGE_DB_PORT")) {
        cfg.port = parsePort(port_env);
    }
    cfg.user = envOrDefault("STOCKFORGE_DB_USER", cfg.user);
    cfg.password = envOrDefault("STOCKFORGE_DB_PASSWORD", cfg.password);
    cfg.database = envOrDefault("STOCKFORGE_DB_NAME", cfg.database);
    if (const char* ssl_env = std::getenv("STOCKFORGE_DB_SSL")) {
        cfg.use_ssl = parseBool(ssl_env);
    }
    return cfg;
}

void DbConfig::validate() const {
    if (host.empty()) {
        throw std::invalid_argument("Database host must not be empty");
    }
    if (port == 0 || port > 65535) {
        throw std::invalid_argument("Database port must be in 1..65535");
    }
    if (user.empty()) {
        throw std::invalid_argument("Database user must not be empty");
    }
    if (database.empty()) {
        throw std::invalid_argument("Database schema name must not be empty");
    }
}

CliArgs parseCliArgs(int argc, char* argv[]) {
    CliArgs args;
    args.db_config = DbConfig::fromEnvironment();

    auto requireValue = [&](int& idx, const std::string& flag) -> std::string {
        if (idx + 1 >= argc) {
            throw std::invalid_argument("Missing value for flag: " + flag);
        }
        return std::string(argv[++idx]);
    };

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            args.show_help = true;
        } else if (arg == "-v" || arg == "--version") {
            args.show_version = true;
        } else if (arg == "--no-color") {
            args.no_color = true;
        } else if (arg == "--host") {
            args.db_config.host = requireValue(i, arg);
        } else if (arg == "--port") {
            args.db_config.port = parsePort(requireValue(i, arg));
        } else if (arg == "--user") {
            args.db_config.user = requireValue(i, arg);
        } else if (arg == "--password") {
            args.db_config.password = requireValue(i, arg);
        } else if (arg == "--db") {
            args.db_config.database = requireValue(i, arg);
        } else if (arg == "--no-ssl") {
            args.db_config.use_ssl = false;
        } else if (arg == "--ssl") {
            args.db_config.use_ssl = true;
        } else {
            args.positional.push_back(std::move(arg));
        }
    }

    args.db_config.validate();
    return args;
}

}  // namespace stockforge
