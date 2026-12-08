#include "stockforge/cli.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace stockforge {

namespace {

std::vector<std::string> splitCommaList(const std::string& input) {
    std::vector<std::string> parts;
    std::stringstream ss(input);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) {
            parts.push_back(item);
        }
    }
    return parts;
}

}  // namespace

void printUsage(std::ostream& os) {
    os << "StockForge v1.0.0 — Manage Inventory. Master Your Business.\n\n"
       << "Usage:\n"
       << "  stockforge [options] [command [args...]]\n\n"
       << "Connection Options (override STOCKFORGE_DB_* env vars):\n"
       << "  --host <host>        MySQL host (default: 127.0.0.1)\n"
       << "  --port <port>        MySQL X Protocol port (default: 33060)\n"
       << "  --user <user>        MySQL username (default: root)\n"
       << "  --password <pwd>     MySQL password (default: empty)\n"
       << "  --db <schema>        MySQL schema name (default: stockforge)\n"
       << "  --ssl / --no-ssl     Require or disable TLS (default: --ssl)\n"
       << "  --no-color           Disable ANSI terminal colors\n"
       << "  -h, --help           Show this help message\n"
       << "  -v, --version        Show version information\n\n"
       << "Commands (omit command to start interactive Console UI):\n"
       << "  status               Check MySQL connectivity & inventory KPIs\n"
       << "  init-db              Execute sql/schema.sql to create normalized tables & views\n"
       << "  seed                 Load realistic demo data from sql/seed.sql\n"
       << "  list-products        List all active products with category join\n"
       << "  search <keyword>     Search products by SKU, name, or description\n"
       << "  low-stock            Show low-stock alerts with preferred suppliers\n"
       << "  reorder-advisor      Show 30-day velocity & reorder quantity recommendations\n"
       << "  report               Print full sales, category revenue, and supplier spend report\n"
       << "  demo-acid            Run live ACID multi-item rollback demonstration\n"
       << "  sell <user_id> <payment_method> <prod_id:qty,...> [customer]\n"
       << "                       Execute an ACID point-of-sale transaction\n"
       << "  purchase <user_id> <supplier_id> <prod_id:qty:unit_cost,...> [notes]\n"
       << "                       Execute an ACID supplier restock transaction\n"
       << "  export-csv <path>    Export active product catalog to a CSV file\n";
}

StockForgeApp::StockForgeApp(const CliArgs& args,
                             std::istream& in,
                             std::ostream& out,
                             std::ostream& err)
    : args_(args),
      in_(in),
      out_(out),
      err_(err),
      theme_(!args.no_color),
      db_(args.db_config),
      users_(db_),
      categories_(db_),
      products_(db_),
      suppliers_(db_),
      transactions_(db_),
      reports_(db_) {}

std::string StockForgeApp::resolveSqlPath(const std::string& filename) const {
    namespace fs = std::filesystem;
    const std::vector<fs::path> candidates = {
        fs::current_path() / "sql" / filename,
        fs::current_path().parent_path() / "sql" / filename,
        fs::path(filename)
    };
    for (const auto& candidate : candidates) {
        if (fs::exists(candidate)) {
            return candidate.string();
        }
    }
    throw ValidationException("Could not locate SQL file: sql/" + filename);
}

int StockForgeApp::run() {
    if (args_.show_help) {
        printUsage(out_);
        return 0;
    }
    if (args_.show_version) {
        out_ << "StockForge 1.0.0 (C++17 + MySQL Connector/C++ X DevAPI)\n";
        return 0;
    }
    if (!args_.positional.empty()) {
        return runCommand(args_.positional.front());
    }
    return runInteractive();
}

int StockForgeApp::runCommand(const std::string& cmd) {
    if (cmd == "init-db") {
        return cmdInitDb();
    }
    if (cmd == "seed") {
        return cmdSeedDb();
    }

    db_.connect(true);
    if (cmd == "status") {
        return cmdStatus();
    }
    if (cmd == "list-products") {
        return cmdListProducts();
    }
    if (cmd == "search") {
        return cmdSearch();
    }
    if (cmd == "low-stock") {
        return cmdLowStock();
    }
    if (cmd == "reorder-advisor") {
        return cmdReorderAdvisor();
    }
    if (cmd == "report") {
        return cmdReport();
    }
    if (cmd == "demo-acid") {
        return cmdDemoAcid();
    }
    if (cmd == "sell") {
        return cmdSell();
    }
    if (cmd == "purchase") {
        return cmdPurchase();
    }
    if (cmd == "export-csv") {
        return cmdExportCsv();
    }

    err_ << "Unknown command: " << cmd << "\n\n";
    printUsage(err_);
    return 1;
}

int StockForgeApp::cmdInitDb() {
    std::string path = resolveSqlPath("schema.sql");
    db_.connect(false);
    db_.executeSqlFile(path, args_.db_config.database);
    out_ << theme_.green("Initialized database schema '" + args_.db_config.database +
                         "' from " + path) << "\n";
    return 0;
}

int StockForgeApp::cmdSeedDb() {
    std::string path = resolveSqlPath("seed.sql");
    db_.connect(false);
    db_.executeSqlFile(path, args_.db_config.database);
    out_ << theme_.green("Seeded database '" + args_.db_config.database +
                         "' from " + path) << "\n";
    return 0;
}

int StockForgeApp::cmdStatus() {
    bool ok = db_.ping();
    InventoryValuation val = reports_.getInventoryValuation();
    SalesSummaryReport sales = reports_.getSalesSummary();
    out_ << theme_.bold("StockForge Connection & Health Status") << "\n"
         << "  MySQL X Endpoint : " << args_.db_config.host << ":" << args_.db_config.port << "\n"
         << "  Schema           : " << args_.db_config.database << "\n"
         << "  Ping             : " << (ok ? theme_.green("CONNECTED") : theme_.red("FAILED")) << "\n"
         << "  Active SKUs      : " << val.active_skus << " (" << val.total_units << " total units)\n"
         << "  Low-Stock Alerts : " << val.low_stock_count << "\n"
         << "  Completed Sales  : " << sales.total_transactions << " ("
         << formatCurrency(sales.gross_revenue) << ")\n";
    return ok ? 0 : 1;
}

int StockForgeApp::cmdListProducts() {
    renderProductsTable(out_, products_.listAll(false), theme_);
    return 0;
}

int StockForgeApp::cmdSearch() {
    if (args_.positional.size() < 2) {
        err_ << "Usage: stockforge search <keyword>\n";
        return 1;
    }
    auto results = products_.search(args_.positional[1]);
    renderProductsTable(out_, results, theme_);
    return 0;
}

int StockForgeApp::cmdLowStock() {
    renderLowStockTable(out_, reports_.getLowStockAlerts(), theme_);
    return 0;
}

int StockForgeApp::cmdReorderAdvisor() {
    renderReorderTable(out_, reports_.getReorderRecommendations(), theme_);
    return 0;
}

int StockForgeApp::cmdReport() {
    renderFullReport(
        out_,
        reports_.getInventoryValuation(),
        reports_.getSalesSummary(),
        reports_.getRevenueByCategory(),
        reports_.getTopSellingProducts(10),
        reports_.getDailySalesSummary(30),
        reports_.getSupplierSpendSummary(),
        theme_);
    return 0;
}

int StockForgeApp::cmdDemoAcid() {
    auto all_users = users_.listAll();
    if (all_users.empty()) {
        err_ << "No users exist in database. Run 'stockforge seed' first.\n";
        return 1;
    }
    AcidDemoResult res = transactions_.demonstrateAcidRollback(all_users.front().user_id);
    out_ << "\n" << theme_.bold(theme_.cyan("=== StockForge ACID Transaction Rollback Demo ===")) << "\n";
    out_ << "1. Initial snapshot:\n"
         << "   - Product #1 (" << res.first_product_name << ") stock: " << res.first_stock_before << "\n"
         << "   - Product #2 (" << res.second_product_name << ") stock: " << res.second_stock_before << "\n"
         << "   - Total rows in `sales`: " << res.sales_count_before << "\n";
    out_ << "2. Inside uncommitted transaction:\n"
         << "   - Inserted probe `sales` header + `sale_items` for Product #1\n"
         << "   - Decremented Product #1 stock by 1\n"
         << "   - Attempted Product #2 purchase of " << res.attempted_excess_qty
         << " units (> available " << res.second_stock_before << ")\n";
    out_ << "3. Failure triggered automatic ROLLBACK:\n"
         << "   - Reason: " << theme_.yellow(res.rollback_reason) << "\n";
    out_ << "4. Post-rollback verification:\n"
         << "   - Product #1 stock after rollback: " << res.first_stock_after_rollback << "\n"
         << "   - Total rows in `sales` after rollback: " << res.sales_count_after_rollback << "\n"
         << "   - ACID Atomicity & Consistency: "
         << (res.rollback_verified ? theme_.green("VERIFIED (zero partial state)") : theme_.red("FAILED"))
         << "\n";
    return res.rollback_verified ? 0 : 1;
}

int StockForgeApp::cmdSell() {
    if (args_.positional.size() < 4) {
        err_ << "Usage: stockforge sell <user_id> <payment_method> <prod_id:qty,...> [customer_name]\n";
        return 1;
    }
    SaleRequest req;
    req.user_id = std::stoll(args_.positional[1]);
    req.payment_method = args_.positional[2];
    if (args_.positional.size() >= 5) {
        req.customer_name = args_.positional[4];
    }

    for (const std::string& token : splitCommaList(args_.positional[3])) {
        auto colon = token.find(':');
        if (colon == std::string::npos) {
            throw ValidationException("Invalid item token '" + token + "'; expected <product_id>:<qty>");
        }
        SaleLineRequest line;
        line.product_id = std::stoll(token.substr(0, colon));
        line.quantity = std::stoi(token.substr(colon + 1));
        req.items.push_back(line);
    }

    SaleRecord sale = transactions_.recordSale(req);
    renderSaleReceipt(out_, sale, theme_);
    return 0;
}

int StockForgeApp::cmdPurchase() {
    if (args_.positional.size() < 4) {
        err_ << "Usage: stockforge purchase <user_id> <supplier_id> <prod_id:qty:unit_cost,...> [notes]\n";
        return 1;
    }
    PurchaseRequest req;
    req.user_id = std::stoll(args_.positional[1]);
    req.supplier_id = std::stoll(args_.positional[2]);
    if (args_.positional.size() >= 5) {
        req.notes = args_.positional[4];
    }

    for (const std::string& token : splitCommaList(args_.positional[3])) {
        auto first = token.find(':');
        auto second = (first == std::string::npos) ? std::string::npos : token.find(':', first + 1);
        if (first == std::string::npos || second == std::string::npos) {
            throw ValidationException("Invalid purchase token '" + token + "'; expected <product_id>:<qty>:<unit_cost>");
        }
        PurchaseLineRequest line;
        line.product_id = std::stoll(token.substr(0, first));
        line.quantity = std::stoi(token.substr(first + 1, second - first - 1));
        line.unit_cost = std::stod(token.substr(second + 1));
        req.items.push_back(line);
    }

    PurchaseRecord rec = transactions_.recordPurchase(req);
    out_ << theme_.green("Recorded purchase order " + rec.invoice_number)
         << " (ID: " << rec.purchase_id << ", Total Cost: " << formatCurrency(rec.total_cost) << ")\n";
    return 0;
}

int StockForgeApp::cmdExportCsv() {
    if (args_.positional.size() < 2) {
        err_ << "Usage: stockforge export-csv <output_path>\n";
        return 1;
    }
    const std::string& out_path = args_.positional[1];
    std::ofstream file(out_path);
    if (!file.is_open()) {
        throw ValidationException("Cannot open export file for writing: " + out_path);
    }
    auto all = products_.listAll(true);
    file << "product_id,sku,name,category,unit_price,cost_price,stock_quantity,reorder_level,is_active\n";
    for (const auto& p : all) {
        auto csvEscape = [](const std::string& v) {
            std::string out = "\"";
            for (char c : v) {
                if (c == '"') {
                    out.push_back('"');
                }
                out.push_back(c);
            }
            out.push_back('"');
            return out;
        };
        file << p.product_id << ','
             << csvEscape(p.sku) << ','
             << csvEscape(p.name) << ','
             << csvEscape(p.category_name) << ','
             << std::fixed << std::setprecision(2) << p.unit_price << ','
             << std::fixed << std::setprecision(2) << p.cost_price << ','
             << p.stock_quantity << ','
             << p.reorder_level << ','
             << (p.is_active ? "true" : "false") << '\n';
    }
    out_ << theme_.green("Exported " + std::to_string(all.size()) + " products to " + out_path) << "\n";
    return 0;
}

// ============================================================================
// Interactive Console UI
// ============================================================================

std::string StockForgeApp::promptLine(const std::string& label, const std::string& default_val) {
    out_ << label;
    if (!default_val.empty()) {
        out_ << " [" << default_val << "]";
    }
    out_ << ": ";
    out_.flush();

    std::string line;
    if (!std::getline(in_, line)) {
        return default_val;
    }
    if (line.empty()) {
        return default_val;
    }
    return line;
}

int StockForgeApp::promptInt(const std::string& label, int min_val, int max_val, std::optional<int> default_val) {
    while (true) {
        std::string def = default_val.has_value() ? std::to_string(*default_val) : "";
        std::string raw = promptLine(label, def);
        try {
            int val = std::stoi(raw);
            if (val >= min_val && val <= max_val) {
                return val;
            }
        } catch (const std::exception&) {
        }
        out_ << theme_.yellow("Please enter an integer between " + std::to_string(min_val) +
                               " and " + std::to_string(max_val) + ".") << "\n";
    }
}

int64_t StockForgeApp::promptInt64(const std::string& label, int64_t min_val) {
    while (true) {
        std::string raw = promptLine(label);
        try {
            int64_t val = std::stoll(raw);
            if (val >= min_val) {
                return val;
            }
        } catch (const std::exception&) {
        }
        out_ << theme_.yellow("Please enter an integer >= " + std::to_string(min_val) + ".") << "\n";
    }
}

double StockForgeApp::promptDouble(const std::string& label, double min_val, std::optional<double> default_val) {
    while (true) {
        std::string def;
        if (default_val.has_value()) {
            std::ostringstream oss;
            oss << *default_val;
            def = oss.str();
        }
        std::string raw = promptLine(label, def);
        try {
            double val = std::stod(raw);
            if (val >= min_val) {
                return val;
            }
        } catch (const std::exception&) {
        }
        out_ << theme_.yellow("Please enter a valid number >= 0.") << "\n";
    }
}

void StockForgeApp::printBanner() {
    out_ << "\n"
         << theme_.cyan("+--------------------------------------------------------------+") << "\n"
         << theme_.cyan("|") << "  " << theme_.bold("STOCKFORGE") << "  —  Manage Inventory. Master Your Business.       " << theme_.cyan("|") << "\n"
         << theme_.cyan("|") << "  C++17 + MySQL Connector/C++ X DevAPI Relational Inventory   " << theme_.cyan("|") << "\n"
         << theme_.cyan("+--------------------------------------------------------------+") << "\n";
}

bool StockForgeApp::ensureLoggedIn() {
    auto existing_users = users_.listAll();
    if (existing_users.empty()) {
        out_ << theme_.yellow("No user accounts found. Creating default admin user 'admin' (password: admin123)...") << "\n";
        int64_t id = users_.createUser("admin", "Store Administrator", "admin@stockforge.local", "admin123", "admin");
        current_user_ = users_.getById(id);
        return true;
    }

    out_ << "\nSign in (demo defaults: admin/admin123, manager/manager123, cashier/cashier123)\n";
    for (int attempt = 0; attempt < 3; ++attempt) {
        if (!in_.good()) {
            return false;
        }
        std::string uname = promptLine("Username", "admin");
        std::string pwd = promptLine("Password", "admin123");
        auto authed = users_.authenticate(uname, pwd);
        if (authed) {
            current_user_ = *authed;
            out_ << theme_.green("Signed in as " + authed->full_name + " (" + authed->role + ")") << "\n";
            return true;
        }
        out_ << theme_.red("Invalid credentials or inactive account.") << "\n";
    }
    return false;
}

void StockForgeApp::printMainMenu() {
    out_ << "\n" << theme_.bold("=== Main Menu ===")
         << " [User: " << current_user_->username << " / " << current_user_->role << "]\n"
         << "  1. Products & Search\n"
         << "  2. Categories\n"
         << "  3. Suppliers & Product-Supplier Links (M:N)\n"
         << "  4. Record Sale (POS - ACID Transaction)\n"
         << "  5. Record Supplier Purchase / Restock\n"
         << "  6. Alerts, Reports & Reorder Advisor\n"
         << "  7. ACID Rollback Demonstration\n"
         << "  8. Staff & User Management\n"
         << "  0. Exit\n";
}

int StockForgeApp::runInteractive() {
    printBanner();
    db_.connect(true);

    if (!ensureLoggedIn()) {
        err_ << "Authentication failed.\n";
        return 1;
    }

    while (in_.good()) {
        printMainMenu();
        int choice = promptInt("Select option", 0, 8);
        try {
            switch (choice) {
                case 0:
                    out_ << "Goodbye from StockForge!\n";
                    return 0;
                case 1: handleProductMenu(); break;
                case 2: handleCategoryMenu(); break;
                case 3: handleSupplierMenu(); break;
                case 4: handleSalesMenu(); break;
                case 5: handlePurchaseMenu(); break;
                case 6: handleReportsMenu(); break;
                case 7: handleAcidDemo(); break;
                case 8: handleUserMenu(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            out_ << theme_.red(std::string("Operation error: ") + ex.what()) << "\n";
        }
    }
    return 0;
}

void StockForgeApp::handleProductMenu() {
    out_ << "\n" << theme_.bold("--- Products & Search ---") << "\n"
         << "  1. List active products\n"
         << "  2. Search products (keyword / category)\n"
         << "  3. Add new product\n"
         << "  4. Update product\n"
         << "  5. Adjust stock manually\n"
         << "  6. Deactivate / Delete product\n"
         << "  0. Back\n";
    int c = promptInt("Choice", 0, 6);
    if (c == 0) return;
    if (c == 1) {
        renderProductsTable(out_, products_.listAll(false), theme_);
    } else if (c == 2) {
        std::string kw = promptLine("Search keyword (SKU, name, description)");
        renderProductsTable(out_, products_.search(kw), theme_);
    } else if (c == 3) {
        renderCategoriesTable(out_, categories_.listAll());
        Product p;
        p.sku = promptLine("SKU (e.g. BEV-010)");
        p.name = promptLine("Product Name");
        p.description = promptLine("Description");
        p.category_id = promptInt64("Category ID", 1);
        p.unit_price = promptDouble("Unit Price", 0.0);
        p.cost_price = promptDouble("Cost Price", 0.0);
        p.stock_quantity = promptInt("Initial Stock", 0, 1000000, 0);
        p.reorder_level = promptInt("Reorder Level", 0, 100000, 10);
        int64_t new_id = products_.createProduct(p);
        out_ << theme_.green("Created product ID #" + std::to_string(new_id)) << "\n";
    } else if (c == 4) {
        int64_t id = promptInt64("Product ID to update", 1);
        auto existing = products_.getById(id);
        if (!existing) {
            out_ << theme_.yellow("Product not found.") << "\n";
            return;
        }
        Product p = *existing;
        p.sku = promptLine("SKU", p.sku);
        p.name = promptLine("Name", p.name);
        p.description = promptLine("Description", p.description);
        p.unit_price = promptDouble("Unit Price", 0.0, p.unit_price);
        p.cost_price = promptDouble("Cost Price", 0.0, p.cost_price);
        p.reorder_level = promptInt("Reorder Level", 0, 100000, p.reorder_level);
        products_.updateProduct(p);
        out_ << theme_.green("Updated product #" + std::to_string(id)) << "\n";
    } else if (c == 5) {
        int64_t id = promptInt64("Product ID", 1);
        int delta = promptInt("Stock delta (e.g. +10 or -2)", -100000, 100000);
        if (products_.adjustStock(id, delta)) {
            out_ << theme_.green("Stock adjusted.") << "\n";
        } else {
            out_ << theme_.red("Stock adjustment rejected (missing product or insufficient stock).") << "\n";
        }
    } else if (c == 6) {
        int64_t id = promptInt64("Product ID", 1);
        std::string mode = promptLine("Type 'delete' to hard-delete or 'deactivate' to archive", "deactivate");
        if (mode == "delete") {
            out_ << (products_.deleteProduct(id) ? theme_.green("Deleted.") : theme_.yellow("Not found.")) << "\n";
        } else {
            out_ << (products_.setActive(id, false) ? theme_.green("Deactivated.") : theme_.yellow("Not found.")) << "\n";
        }
    }
}

void StockForgeApp::handleCategoryMenu() {
    out_ << "\n" << theme_.bold("--- Categories ---") << "\n"
         << "  1. List categories\n"
         << "  2. Create category\n"
         << "  3. Update category\n"
         << "  4. Delete category\n"
         << "  0. Back\n";
    int c = promptInt("Choice", 0, 4);
    if (c == 1) {
        renderCategoriesTable(out_, categories_.listAll());
    } else if (c == 2) {
        std::string name = promptLine("Category Name");
        std::string desc = promptLine("Description");
        int64_t id = categories_.createCategory(name, desc);
        out_ << theme_.green("Created category #" + std::to_string(id)) << "\n";
    } else if (c == 3) {
        int64_t id = promptInt64("Category ID", 1);
        auto existing = categories_.getById(id);
        if (!existing) {
            out_ << theme_.yellow("Category not found.") << "\n";
            return;
        }
        std::string name = promptLine("Name", existing->name);
        std::string desc = promptLine("Description", existing->description);
        categories_.updateCategory(id, name, desc);
        out_ << theme_.green("Updated category.") << "\n";
    } else if (c == 4) {
        int64_t id = promptInt64("Category ID", 1);
        out_ << (categories_.deleteCategory(id) ? theme_.green("Deleted.") : theme_.yellow("Not found.")) << "\n";
    }
}

void StockForgeApp::handleSupplierMenu() {
    out_ << "\n" << theme_.bold("--- Suppliers & M:N Catalog ---") << "\n"
         << "  1. List suppliers\n"
         << "  2. Add supplier\n"
         << "  3. Update supplier\n"
         << "  4. Link product <-> supplier (M:N)\n"
         << "  5. View suppliers for a product\n"
         << "  6. View products for a supplier\n"
         << "  0. Back\n";
    int c = promptInt("Choice", 0, 6);
    if (c == 1) {
        renderSuppliersTable(out_, suppliers_.listAll());
    } else if (c == 2) {
        Supplier s;
        s.name = promptLine("Supplier Name");
        s.contact_person = promptLine("Contact Person");
        s.phone = promptLine("Phone");
        s.email = promptLine("Email");
        s.address = promptLine("Address");
        s.lead_time_days = promptInt("Lead time (days)", 0, 365, 3);
        int64_t id = suppliers_.createSupplier(s);
        out_ << theme_.green("Created supplier #" + std::to_string(id)) << "\n";
    } else if (c == 3) {
        int64_t id = promptInt64("Supplier ID", 1);
        auto existing = suppliers_.getById(id);
        if (!existing) {
            out_ << theme_.yellow("Supplier not found.") << "\n";
            return;
        }
        Supplier s = *existing;
        s.name = promptLine("Name", s.name);
        s.contact_person = promptLine("Contact Person", s.contact_person);
        s.phone = promptLine("Phone", s.phone);
        s.email = promptLine("Email", s.email);
        s.address = promptLine("Address", s.address);
        s.lead_time_days = promptInt("Lead time (days)", 0, 365, s.lead_time_days);
        suppliers_.updateSupplier(s);
        out_ << theme_.green("Updated supplier.") << "\n";
    } else if (c == 4) {
        int64_t pid = promptInt64("Product ID", 1);
        int64_t sid = promptInt64("Supplier ID", 1);
        std::string sup_sku = promptLine("Supplier SKU");
        double cost = promptDouble("Supply Cost", 0.0);
        std::string pref = promptLine("Preferred supplier? (y/n)", "y");
        suppliers_.linkProductSupplier(pid, sid, sup_sku, cost, pref == "y" || pref == "Y");
        out_ << theme_.green("Linked product and supplier.") << "\n";
    } else if (c == 5) {
        int64_t pid = promptInt64("Product ID", 1);
        renderProductSupplierLinks(out_, suppliers_.getSuppliersForProduct(pid));
    } else if (c == 6) {
        int64_t sid = promptInt64("Supplier ID", 1);
        renderProductSupplierLinks(out_, suppliers_.getProductsForSupplier(sid));
    }
}

void StockForgeApp::handleSalesMenu() {
    out_ << "\n" << theme_.bold("--- Sales & POS (ACID) ---") << "\n"
         << "  1. Record new sale\n"
         << "  2. View recent sales\n"
         << "  3. View sale receipt\n"
         << "  4. Void sale (restores stock atomically)\n"
         << "  0. Back\n";
    int c = promptInt("Choice", 0, 4);
    if (c == 1) {
        renderProductsTable(out_, products_.listAll(false), theme_);
        SaleRequest req;
        req.user_id = current_user_->user_id;
        req.customer_name = promptLine("Customer Name", "Walk-in Customer");
        req.payment_method = promptLine("Payment Method (cash/card/upi/bank_transfer)", "cash");
        while (true) {
            int64_t pid = promptInt64("Product ID (0 to checkout)", 0);
            if (pid == 0) break;
            int qty = promptInt("Quantity", 1, 100000);
            req.items.push_back({pid, qty});
        }
        if (req.items.empty()) {
            out_ << theme_.yellow("Sale cancelled (empty basket).") << "\n";
            return;
        }
        SaleRecord sale = transactions_.recordSale(req);
        renderSaleReceipt(out_, sale, theme_);
    } else if (c == 2) {
        renderSalesHistory(out_, transactions_.listSales(25));
    } else if (c == 3) {
        int64_t sid = promptInt64("Sale ID", 1);
        auto sale = transactions_.getSaleById(sid);
        if (!sale) {
            out_ << theme_.yellow("Sale not found.") << "\n";
        } else {
            renderSaleReceipt(out_, *sale, theme_);
        }
    } else if (c == 4) {
        int64_t sid = promptInt64("Sale ID to void", 1);
        if (transactions_.voidSale(sid)) {
            out_ << theme_.green("Sale #" + std::to_string(sid) + " voided and stock restored.") << "\n";
        } else {
            out_ << theme_.yellow("Sale not found.") << "\n";
        }
    }
}

void StockForgeApp::handlePurchaseMenu() {
    out_ << "\n" << theme_.bold("--- Purchases & Restocking ---") << "\n"
         << "  1. Record supplier restock purchase\n"
         << "  2. View purchase history\n"
         << "  0. Back\n";
    int c = promptInt("Choice", 0, 2);
    if (c == 1) {
        renderSuppliersTable(out_, suppliers_.listAll());
        PurchaseRequest req;
        req.user_id = current_user_->user_id;
        req.supplier_id = promptInt64("Supplier ID", 1);
        req.notes = promptLine("Notes", "Store restock");
        renderProductsTable(out_, products_.listAll(false), theme_);
        while (true) {
            int64_t pid = promptInt64("Product ID (0 to submit PO)", 0);
            if (pid == 0) break;
            int qty = promptInt("Quantity", 1, 100000);
            double cost = promptDouble("Unit Cost", 0.0);
            req.items.push_back({pid, qty, cost});
        }
        if (req.items.empty()) {
            out_ << theme_.yellow("Purchase cancelled.") << "\n";
            return;
        }
        PurchaseRecord po = transactions_.recordPurchase(req);
        out_ << theme_.green("Purchase " + po.invoice_number + " recorded. Total Cost: " +
                             formatCurrency(po.total_cost)) << "\n";
    } else if (c == 2) {
        renderPurchaseHistory(out_, transactions_.listPurchases(25));
    }
}

void StockForgeApp::handleReportsMenu() {
    out_ << "\n" << theme_.bold("--- Alerts, Reports & Analytics ---") << "\n"
         << "  1. Low-stock alerts\n"
         << "  2. Reorder advisor (30-day velocity & lead time)\n"
         << "  3. Full executive sales & inventory report\n"
         << "  0. Back\n";
    int c = promptInt("Choice", 0, 3);
    if (c == 1) {
        renderLowStockTable(out_, reports_.getLowStockAlerts(), theme_);
    } else if (c == 2) {
        renderReorderTable(out_, reports_.getReorderRecommendations(), theme_);
    } else if (c == 3) {
        cmdReport();
    }
}

void StockForgeApp::handleAcidDemo() {
    cmdDemoAcid();
}

void StockForgeApp::handleUserMenu() {
    out_ << "\n" << theme_.bold("--- Staff & Users ---") << "\n"
         << "  1. List users\n"
         << "  2. Add user\n"
         << "  3. Switch active user\n"
         << "  0. Back\n";
    int c = promptInt("Choice", 0, 3);
    if (c == 1) {
        TableFormatter tbl({"ID", "Username", "Full Name", "Email", "Role", "Active"}, {true, false, false, false, false, false});
        for (const auto& u : users_.listAll()) {
            tbl.addRow({std::to_string(u.user_id), u.username, u.full_name, u.email, u.role, u.is_active ? "YES" : "NO"});
        }
        tbl.render(out_);
    } else if (c == 2) {
        std::string uname = promptLine("Username");
        std::string full = promptLine("Full Name");
        std::string email = promptLine("Email");
        std::string pwd = promptLine("Password");
        std::string role = promptLine("Role (admin/manager/cashier)", "cashier");
        int64_t id = users_.createUser(uname, full, email, pwd, role);
        out_ << theme_.green("Created user #" + std::to_string(id)) << "\n";
    } else if (c == 3) {
        ensureLoggedIn();
    }
}

}  // namespace stockforge
