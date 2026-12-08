#pragma once

#include "stockforge/config.hpp"
#include "stockforge/database.hpp"
#include "stockforge/formatter.hpp"
#include "stockforge/models.hpp"
#include "stockforge/repositories.hpp"

#include <iostream>
#include <optional>
#include <string>

namespace stockforge {

/**
 * @brief Runs interactive console UI and scriptable CLI commands for StockForge.
 */
class StockForgeApp {
public:
    StockForgeApp(const CliArgs& args,
                  std::istream& in = std::cin,
                  std::ostream& out = std::cout,
                  std::ostream& err = std::cerr);

    int run();

private:
    int runCommand(const std::string& cmd);
    int runInteractive();

    bool ensureLoggedIn();
    void printBanner();
    void printMainMenu();

    // Interactive menu workflows
    void handleProductMenu();
    void handleCategoryMenu();
    void handleSupplierMenu();
    void handleSalesMenu();
    void handlePurchaseMenu();
    void handleReportsMenu();
    void handleUserMenu();
    void handleAcidDemo();

    // Scriptable subcommands
    int cmdStatus();
    int cmdInitDb();
    int cmdSeedDb();
    int cmdListProducts();
    int cmdSearch();
    int cmdLowStock();
    int cmdReorderAdvisor();
    int cmdReport();
    int cmdDemoAcid();
    int cmdSell();
    int cmdPurchase();
    int cmdExportCsv();

    // Input helpers
    std::string promptLine(const std::string& label, const std::string& default_val = "");
    int promptInt(const std::string& label, int min_val, int max_val, std::optional<int> default_val = std::nullopt);
    int64_t promptInt64(const std::string& label, int64_t min_val);
    double promptDouble(const std::string& label, double min_val, std::optional<double> default_val = std::nullopt);

    std::string resolveSqlPath(const std::string& filename) const;

    CliArgs args_;
    std::istream& in_;
    std::ostream& out_;
    std::ostream& err_;
    ConsoleTheme theme_;

    DatabaseManager db_;
    UserRepository users_;
    CategoryRepository categories_;
    ProductRepository products_;
    SupplierRepository suppliers_;
    TransactionService transactions_;
    ReportService reports_;

    std::optional<User> current_user_;
};

void printUsage(std::ostream& os);

}  // namespace stockforge
