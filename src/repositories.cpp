#include "stockforge/repositories.hpp"
#include "stockforge/crypto.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>

namespace stockforge {

namespace {

double roundMoney(double val) {
    return std::round(val * 100.0) / 100.0;
}

bool isAllowedRole(const std::string& role) {
    return role == "admin" || role == "manager" || role == "cashier";
}

bool isAllowedPaymentMethod(const std::string& method) {
    return method == "cash" || method == "card" || method == "upi" || method == "bank_transfer";
}

bool isAllowedPurchaseStatus(const std::string& status) {
    return status == "pending" || status == "received" || status == "cancelled";
}

std::string sanitizeSearchLike(const std::string& keyword) {
    std::string escaped;
    escaped.reserve(keyword.size() + 4);
    for (char c : keyword) {
        if (c == '%' || c == '_' || c == '\\') {
            escaped.push_back('\\');
        }
        escaped.push_back(c);
    }
    return "%" + escaped + "%";
}

}  // namespace

// ============================================================================
// UserRepository
// ============================================================================

User UserRepository::mapRow(const mysqlx::Row& row) {
    User u;
    u.user_id = DatabaseManager::colInt64(row, 0);
    u.username = DatabaseManager::colString(row, 1);
    u.full_name = DatabaseManager::colString(row, 2);
    u.email = DatabaseManager::colString(row, 3);
    u.password_hash = DatabaseManager::colString(row, 4);
    u.role = DatabaseManager::colString(row, 5);
    u.is_active = DatabaseManager::colBool(row, 6);
    u.created_at = DatabaseManager::colString(row, 7);
    return u;
}

int64_t UserRepository::createUser(const std::string& username,
                                   const std::string& full_name,
                                   const std::string& email,
                                   const std::string& raw_password,
                                   const std::string& role) {
    if (username.empty() || full_name.empty() || email.empty() || raw_password.empty()) {
        throw ValidationException("Username, full name, email, and password are required");
    }
    if (!isAllowedRole(role)) {
        throw ValidationException("Invalid role '" + role + "'; expected admin, manager, or cashier");
    }
    std::string hash = sha256Hex(raw_password);
    auto res = db_.query(
        "INSERT INTO users (username, full_name, email, password_hash, role, is_active) "
        "VALUES (?, ?, ?, ?, ?, TRUE)",
        username, full_name, email, hash, role);
    return static_cast<int64_t>(res.getAutoIncrementValue());
}

std::optional<User> UserRepository::getById(int64_t user_id) {
    auto res = db_.query(
        "SELECT user_id, username, full_name, email, password_hash, role, "
        "CAST(is_active AS UNSIGNED), DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s') "
        "FROM users WHERE user_id = ?",
        user_id);
    if (auto row = res.fetchOne()) {
        return mapRow(row);
    }
    return std::nullopt;
}

std::optional<User> UserRepository::getByUsername(const std::string& username) {
    auto res = db_.query(
        "SELECT user_id, username, full_name, email, password_hash, role, "
        "CAST(is_active AS UNSIGNED), DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s') "
        "FROM users WHERE username = ?",
        username);
    if (auto row = res.fetchOne()) {
        return mapRow(row);
    }
    return std::nullopt;
}

std::vector<User> UserRepository::listAll() {
    auto res = db_.query(
        "SELECT user_id, username, full_name, email, password_hash, role, "
        "CAST(is_active AS UNSIGNED), DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s') "
        "FROM users ORDER BY user_id ASC");
    std::vector<User> out;
    while (auto row = res.fetchOne()) {
        out.push_back(mapRow(row));
    }
    return out;
}

bool UserRepository::updateUserRole(int64_t user_id, const std::string& role) {
    if (!isAllowedRole(role)) {
        throw ValidationException("Invalid role: " + role);
    }
    auto res = db_.query("UPDATE users SET role = ? WHERE user_id = ?", role, user_id);
    return res.getAffectedItemsCount() > 0;
}

bool UserRepository::setUserActive(int64_t user_id, bool active) {
    auto res = db_.query("UPDATE users SET is_active = ? WHERE user_id = ?", active, user_id);
    return res.getAffectedItemsCount() > 0;
}

std::optional<User> UserRepository::authenticate(const std::string& username,
                                                 const std::string& raw_password) {
    auto user = getByUsername(username);
    if (!user || !user->is_active) {
        return std::nullopt;
    }
    if (!verifyPasswordHash(raw_password, user->password_hash)) {
        return std::nullopt;
    }
    return user;
}

// ============================================================================
// CategoryRepository
// ============================================================================

Category CategoryRepository::mapRow(const mysqlx::Row& row) {
    Category c;
    c.category_id = DatabaseManager::colInt64(row, 0);
    c.name = DatabaseManager::colString(row, 1);
    c.description = DatabaseManager::colString(row, 2);
    c.created_at = DatabaseManager::colString(row, 3);
    return c;
}

int64_t CategoryRepository::createCategory(const std::string& name, const std::string& description) {
    if (name.empty()) {
        throw ValidationException("Category name must not be empty");
    }
    auto res = db_.query("INSERT INTO categories (name, description) VALUES (?, ?)", name, description);
    return static_cast<int64_t>(res.getAutoIncrementValue());
}

std::optional<Category> CategoryRepository::getById(int64_t category_id) {
    auto res = db_.query(
        "SELECT category_id, name, COALESCE(description, ''), "
        "DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s') "
        "FROM categories WHERE category_id = ?",
        category_id);
    if (auto row = res.fetchOne()) {
        return mapRow(row);
    }
    return std::nullopt;
}

std::vector<Category> CategoryRepository::listAll() {
    auto res = db_.query(
        "SELECT category_id, name, COALESCE(description, ''), "
        "DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s') "
        "FROM categories ORDER BY category_id ASC");
    std::vector<Category> out;
    while (auto row = res.fetchOne()) {
        out.push_back(mapRow(row));
    }
    return out;
}

bool CategoryRepository::updateCategory(int64_t category_id,
                                        const std::string& name,
                                        const std::string& description) {
    if (name.empty()) {
        throw ValidationException("Category name must not be empty");
    }
    auto res = db_.query(
        "UPDATE categories SET name = ?, description = ? WHERE category_id = ?",
        name, description, category_id);
    return res.getAffectedItemsCount() > 0;
}

bool CategoryRepository::deleteCategory(int64_t category_id) {
    auto res = db_.query("DELETE FROM categories WHERE category_id = ?", category_id);
    return res.getAffectedItemsCount() > 0;
}

// ============================================================================
// ProductRepository
// ============================================================================

void ProductRepository::validateProductFields(const Product& product) {
    if (product.sku.empty() || product.name.empty()) {
        throw ValidationException("Product SKU and name must not be empty");
    }
    if (product.category_id <= 0) {
        throw ValidationException("Valid category_id is required");
    }
    if (product.unit_price < 0.0 || product.cost_price < 0.0) {
        throw ValidationException("Unit price and cost price must be non-negative");
    }
    if (product.stock_quantity < 0 || product.reorder_level < 0) {
        throw ValidationException("Stock quantity and reorder level must be non-negative");
    }
}

Product ProductRepository::mapRow(const mysqlx::Row& row) {
    Product p;
    p.product_id = DatabaseManager::colInt64(row, 0);
    p.sku = DatabaseManager::colString(row, 1);
    p.name = DatabaseManager::colString(row, 2);
    p.description = DatabaseManager::colString(row, 3);
    p.category_id = DatabaseManager::colInt64(row, 4);
    p.category_name = DatabaseManager::colString(row, 5);
    p.unit_price = DatabaseManager::colDouble(row, 6);
    p.cost_price = DatabaseManager::colDouble(row, 7);
    p.stock_quantity = DatabaseManager::colInt(row, 8);
    p.reorder_level = DatabaseManager::colInt(row, 9);
    p.is_active = DatabaseManager::colBool(row, 10);
    p.created_at = DatabaseManager::colString(row, 11);
    p.updated_at = DatabaseManager::colString(row, 12);
    return p;
}

namespace {

const char* kProductSelectBase =
    "SELECT p.product_id, p.sku, p.name, COALESCE(p.description, ''), "
    "p.category_id, c.name AS category_name, "
    "CAST(p.unit_price AS DOUBLE), CAST(p.cost_price AS DOUBLE), "
    "p.stock_quantity, p.reorder_level, CAST(p.is_active AS UNSIGNED), "
    "DATE_FORMAT(p.created_at, '%Y-%m-%d %H:%i:%s'), "
    "DATE_FORMAT(p.updated_at, '%Y-%m-%d %H:%i:%s') "
    "FROM products p "
    "INNER JOIN categories c ON p.category_id = c.category_id ";

}  // namespace

int64_t ProductRepository::createProduct(const Product& product) {
    validateProductFields(product);
    auto res = db_.query(
        "INSERT INTO products (sku, name, description, category_id, unit_price, "
        "cost_price, stock_quantity, reorder_level, is_active) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
        product.sku,
        product.name,
        product.description,
        product.category_id,
        roundMoney(product.unit_price),
        roundMoney(product.cost_price),
        product.stock_quantity,
        product.reorder_level,
        product.is_active);
    return static_cast<int64_t>(res.getAutoIncrementValue());
}

std::optional<Product> ProductRepository::getById(int64_t product_id) {
    auto res = db_.query(std::string(kProductSelectBase) + "WHERE p.product_id = ?", product_id);
    if (auto row = res.fetchOne()) {
        return mapRow(row);
    }
    return std::nullopt;
}

std::optional<Product> ProductRepository::getBySku(const std::string& sku) {
    auto res = db_.query(std::string(kProductSelectBase) + "WHERE p.sku = ?", sku);
    if (auto row = res.fetchOne()) {
        return mapRow(row);
    }
    return std::nullopt;
}

std::vector<Product> ProductRepository::listAll(bool include_inactive) {
    std::string sql = std::string(kProductSelectBase);
    if (!include_inactive) {
        sql += "WHERE p.is_active = TRUE ";
    }
    sql += "ORDER BY p.product_id ASC";

    auto res = db_.query(sql);
    std::vector<Product> out;
    while (auto row = res.fetchOne()) {
        out.push_back(mapRow(row));
    }
    return out;
}

std::vector<Product> ProductRepository::search(const std::string& keyword,
                                               std::optional<int64_t> category_id) {
    std::string like_pattern = sanitizeSearchLike(keyword);
    std::vector<Product> out;
    if (category_id.has_value()) {
        auto res = db_.query(
            std::string(kProductSelectBase) +
            "WHERE p.is_active = TRUE AND p.category_id = ? "
            "AND (p.sku LIKE ? OR p.name LIKE ? OR COALESCE(p.description, '') LIKE ?) "
            "ORDER BY p.name ASC",
            *category_id, like_pattern, like_pattern, like_pattern);
        while (auto row = res.fetchOne()) {
            out.push_back(mapRow(row));
        }
    } else {
        auto res = db_.query(
            std::string(kProductSelectBase) +
            "WHERE p.is_active = TRUE "
            "AND (p.sku LIKE ? OR p.name LIKE ? OR COALESCE(p.description, '') LIKE ?) "
            "ORDER BY p.name ASC",
            like_pattern, like_pattern, like_pattern);
        while (auto row = res.fetchOne()) {
            out.push_back(mapRow(row));
        }
    }
    return out;
}

bool ProductRepository::updateProduct(const Product& product) {
    if (product.product_id <= 0) {
        throw ValidationException("Valid product_id is required for update");
    }
    validateProductFields(product);
    auto res = db_.query(
        "UPDATE products SET sku = ?, name = ?, description = ?, category_id = ?, "
        "unit_price = ?, cost_price = ?, stock_quantity = ?, reorder_level = ?, is_active = ? "
        "WHERE product_id = ?",
        product.sku,
        product.name,
        product.description,
        product.category_id,
        roundMoney(product.unit_price),
        roundMoney(product.cost_price),
        product.stock_quantity,
        product.reorder_level,
        product.is_active,
        product.product_id);
    return res.getAffectedItemsCount() > 0;
}

bool ProductRepository::adjustStock(int64_t product_id, int delta) {
    if (delta == 0) {
        return true;
    }
    if (delta < 0) {
        int abs_delta = -delta;
        auto res = db_.query(
            "UPDATE products SET stock_quantity = stock_quantity - ? "
            "WHERE product_id = ? AND stock_quantity >= ?",
            abs_delta, product_id, abs_delta);
        return res.getAffectedItemsCount() > 0;
    }
    auto res = db_.query(
        "UPDATE products SET stock_quantity = stock_quantity + ? WHERE product_id = ?",
        delta, product_id);
    return res.getAffectedItemsCount() > 0;
}

bool ProductRepository::setActive(int64_t product_id, bool active) {
    auto res = db_.query("UPDATE products SET is_active = ? WHERE product_id = ?", active, product_id);
    return res.getAffectedItemsCount() > 0;
}

bool ProductRepository::deleteProduct(int64_t product_id) {
    auto res = db_.query("DELETE FROM products WHERE product_id = ?", product_id);
    return res.getAffectedItemsCount() > 0;
}

// ============================================================================
// SupplierRepository
// ============================================================================

Supplier SupplierRepository::mapSupplierRow(const mysqlx::Row& row) {
    Supplier s;
    s.supplier_id = DatabaseManager::colInt64(row, 0);
    s.name = DatabaseManager::colString(row, 1);
    s.contact_person = DatabaseManager::colString(row, 2);
    s.phone = DatabaseManager::colString(row, 3);
    s.email = DatabaseManager::colString(row, 4);
    s.address = DatabaseManager::colString(row, 5);
    s.lead_time_days = DatabaseManager::colInt(row, 6);
    s.created_at = DatabaseManager::colString(row, 7);
    return s;
}

ProductSupplierLink SupplierRepository::mapLinkRow(const mysqlx::Row& row) {
    ProductSupplierLink link;
    link.product_id = DatabaseManager::colInt64(row, 0);
    link.product_sku = DatabaseManager::colString(row, 1);
    link.product_name = DatabaseManager::colString(row, 2);
    link.supplier_id = DatabaseManager::colInt64(row, 3);
    link.supplier_name = DatabaseManager::colString(row, 4);
    link.supplier_sku = DatabaseManager::colString(row, 5);
    link.supply_cost = DatabaseManager::colDouble(row, 6);
    link.is_preferred = DatabaseManager::colBool(row, 7);
    link.lead_time_days = DatabaseManager::colInt(row, 8);
    return link;
}

int64_t SupplierRepository::createSupplier(const Supplier& supplier) {
    if (supplier.name.empty() || supplier.email.empty()) {
        throw ValidationException("Supplier name and email must not be empty");
    }
    if (supplier.lead_time_days < 0) {
        throw ValidationException("Lead time days must be non-negative");
    }
    auto res = db_.query(
        "INSERT INTO suppliers (name, contact_person, phone, email, address, lead_time_days) "
        "VALUES (?, ?, ?, ?, ?, ?)",
        supplier.name,
        supplier.contact_person,
        supplier.phone,
        supplier.email,
        supplier.address,
        supplier.lead_time_days);
    return static_cast<int64_t>(res.getAutoIncrementValue());
}

std::optional<Supplier> SupplierRepository::getById(int64_t supplier_id) {
    auto res = db_.query(
        "SELECT supplier_id, name, COALESCE(contact_person, ''), COALESCE(phone, ''), "
        "email, COALESCE(address, ''), lead_time_days, "
        "DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s') "
        "FROM suppliers WHERE supplier_id = ?",
        supplier_id);
    if (auto row = res.fetchOne()) {
        return mapSupplierRow(row);
    }
    return std::nullopt;
}

std::vector<Supplier> SupplierRepository::listAll() {
    auto res = db_.query(
        "SELECT supplier_id, name, COALESCE(contact_person, ''), COALESCE(phone, ''), "
        "email, COALESCE(address, ''), lead_time_days, "
        "DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s') "
        "FROM suppliers ORDER BY supplier_id ASC");
    std::vector<Supplier> out;
    while (auto row = res.fetchOne()) {
        out.push_back(mapSupplierRow(row));
    }
    return out;
}

bool SupplierRepository::updateSupplier(const Supplier& supplier) {
    if (supplier.supplier_id <= 0 || supplier.name.empty() || supplier.email.empty()) {
        throw ValidationException("Valid supplier_id, name, and email are required");
    }
    if (supplier.lead_time_days < 0) {
        throw ValidationException("Lead time days must be non-negative");
    }
    auto res = db_.query(
        "UPDATE suppliers SET name = ?, contact_person = ?, phone = ?, email = ?, "
        "address = ?, lead_time_days = ? WHERE supplier_id = ?",
        supplier.name,
        supplier.contact_person,
        supplier.phone,
        supplier.email,
        supplier.address,
        supplier.lead_time_days,
        supplier.supplier_id);
    return res.getAffectedItemsCount() > 0;
}

bool SupplierRepository::deleteSupplier(int64_t supplier_id) {
    auto res = db_.query("DELETE FROM suppliers WHERE supplier_id = ?", supplier_id);
    return res.getAffectedItemsCount() > 0;
}

void SupplierRepository::linkProductSupplier(int64_t product_id,
                                             int64_t supplier_id,
                                             const std::string& supplier_sku,
                                             double supply_cost,
                                             bool is_preferred) {
    if (product_id <= 0 || supplier_id <= 0 || supply_cost < 0.0) {
        throw ValidationException("Invalid product_id, supplier_id, or supply_cost");
    }
    TransactionGuard tx(db_);
    if (is_preferred) {
        db_.query("UPDATE product_suppliers SET is_preferred = FALSE WHERE product_id = ?", product_id);
    }
    db_.query(
        "INSERT INTO product_suppliers (product_id, supplier_id, supplier_sku, supply_cost, is_preferred) "
        "VALUES (?, ?, ?, ?, ?) "
        "ON DUPLICATE KEY UPDATE supplier_sku = VALUES(supplier_sku), "
        "supply_cost = VALUES(supply_cost), is_preferred = VALUES(is_preferred)",
        product_id, supplier_id, supplier_sku, roundMoney(supply_cost), is_preferred);
    tx.commit();
}

bool SupplierRepository::unlinkProductSupplier(int64_t product_id, int64_t supplier_id) {
    auto res = db_.query(
        "DELETE FROM product_suppliers WHERE product_id = ? AND supplier_id = ?",
        product_id, supplier_id);
    return res.getAffectedItemsCount() > 0;
}

std::vector<ProductSupplierLink> SupplierRepository::getSuppliersForProduct(int64_t product_id) {
    auto res = db_.query(
        "SELECT p.product_id, p.sku, p.name, s.supplier_id, s.name, "
        "COALESCE(ps.supplier_sku, ''), CAST(ps.supply_cost AS DOUBLE), "
        "CAST(ps.is_preferred AS UNSIGNED), s.lead_time_days "
        "FROM product_suppliers ps "
        "INNER JOIN products p ON ps.product_id = p.product_id "
        "INNER JOIN suppliers s ON ps.supplier_id = s.supplier_id "
        "WHERE ps.product_id = ? "
        "ORDER BY ps.is_preferred DESC, ps.supply_cost ASC",
        product_id);
    std::vector<ProductSupplierLink> out;
    while (auto row = res.fetchOne()) {
        out.push_back(mapLinkRow(row));
    }
    return out;
}

std::vector<ProductSupplierLink> SupplierRepository::getProductsForSupplier(int64_t supplier_id) {
    auto res = db_.query(
        "SELECT p.product_id, p.sku, p.name, s.supplier_id, s.name, "
        "COALESCE(ps.supplier_sku, ''), CAST(ps.supply_cost AS DOUBLE), "
        "CAST(ps.is_preferred AS UNSIGNED), s.lead_time_days "
        "FROM product_suppliers ps "
        "INNER JOIN products p ON ps.product_id = p.product_id "
        "INNER JOIN suppliers s ON ps.supplier_id = s.supplier_id "
        "WHERE ps.supplier_id = ? "
        "ORDER BY p.name ASC",
        supplier_id);
    std::vector<ProductSupplierLink> out;
    while (auto row = res.fetchOne()) {
        out.push_back(mapLinkRow(row));
    }
    return out;
}

// ============================================================================
// TransactionService
// ============================================================================

std::string TransactionService::generateDocumentCode(const std::string& prefix) {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    std::ostringstream oss;
    oss << prefix << "-" << ms;
    return oss.str();
}

SaleRecord TransactionService::recordSale(const SaleRequest& request) {
    if (request.user_id <= 0) {
        throw ValidationException("Valid cashier/user_id is required");
    }
    if (request.items.empty()) {
        throw ValidationException("Sale must contain at least one line item");
    }
    if (!isAllowedPaymentMethod(request.payment_method)) {
        throw ValidationException("Invalid payment method: " + request.payment_method);
    }

    // Aggregate quantities by product_id and sort deterministically to prevent lock deadlocks
    std::map<int64_t, int> merged_qty;
    for (const auto& item : request.items) {
        if (item.product_id <= 0 || item.quantity <= 0) {
            throw ValidationException("Each sale item requires positive product_id and quantity");
        }
        merged_qty[item.product_id] += item.quantity;
    }

    struct LockedLine {
        int64_t product_id;
        std::string name;
        int quantity;
        double unit_price;
    };

    TransactionGuard tx(db_);

    // Verify cashier exists and is active
    auto user_res = db_.query(
        "SELECT CAST(is_active AS UNSIGNED) FROM users WHERE user_id = ?",
        request.user_id);
    auto user_row = user_res.fetchOne();
    if (!user_row || !DatabaseManager::colBool(user_row, 0)) {
        throw ValidationException("User #" + std::to_string(request.user_id) + " not found or inactive");
    }

    // Step 1: Lock product rows FOR UPDATE & verify stock availability
    std::vector<LockedLine> lines;
    lines.reserve(merged_qty.size());
    double total_amount = 0.0;

    for (const auto& [product_id, req_qty] : merged_qty) {
        auto prod_res = db_.query(
            "SELECT name, stock_quantity, CAST(unit_price AS DOUBLE), CAST(is_active AS UNSIGNED) "
            "FROM products WHERE product_id = ? FOR UPDATE",
            product_id);
        auto row = prod_res.fetchOne();
        if (!row) {
            throw ValidationException("Product #" + std::to_string(product_id) + " does not exist");
        }
        std::string name = DatabaseManager::colString(row, 0);
        int available = DatabaseManager::colInt(row, 1);
        double unit_price = DatabaseManager::colDouble(row, 2);
        bool is_active = DatabaseManager::colBool(row, 3);

        if (!is_active) {
            throw ValidationException("Product #" + std::to_string(product_id) + " (" + name + ") is inactive");
        }
        if (available < req_qty) {
            throw InsufficientStockException(product_id, name, available, req_qty);
        }

        total_amount = roundMoney(total_amount + roundMoney(unit_price * req_qty));
        lines.push_back({product_id, name, req_qty, unit_price});
    }

    // Step 2: Create sales header
    std::string receipt = request.receipt_number.empty()
                              ? generateDocumentCode("RCP")
                              : request.receipt_number;
    std::string customer = request.customer_name.empty() ? "Walk-in Customer" : request.customer_name;

    auto sale_res = db_.query(
        "INSERT INTO sales (receipt_number, user_id, customer_name, payment_method, total_amount, status) "
        "VALUES (?, ?, ?, ?, ?, 'completed')",
        receipt, request.user_id, customer, request.payment_method, total_amount);
    int64_t sale_id = static_cast<int64_t>(sale_res.getAutoIncrementValue());

    // Step 3 & 4: Insert sale_items and reduce product quantity atomically
    for (const auto& line : lines) {
        db_.query(
            "INSERT INTO sale_items (sale_id, product_id, quantity, unit_price) VALUES (?, ?, ?, ?)",
            sale_id, line.product_id, line.quantity, line.unit_price);

        auto upd = db_.query(
            "UPDATE products SET stock_quantity = stock_quantity - ? "
            "WHERE product_id = ? AND stock_quantity >= ?",
            line.quantity, line.product_id, line.quantity);
        if (upd.getAffectedItemsCount() != 1) {
            throw DatabaseException("Unexpected stock update conflict for product #" +
                                    std::to_string(line.product_id));
        }
    }

    // Step 5: Commit ACID transaction
    tx.commit();

    auto created = getSaleById(sale_id);
    if (!created) {
        throw DatabaseException("Sale committed but could not be reloaded");
    }
    return *created;
}

bool TransactionService::voidSale(int64_t sale_id) {
    TransactionGuard tx(db_);

    auto res = db_.query(
        "SELECT status FROM sales WHERE sale_id = ? FOR UPDATE",
        sale_id);
    auto row = res.fetchOne();
    if (!row) {
        return false;
    }
    std::string status = DatabaseManager::colString(row, 0);
    if (status != "completed") {
        throw ValidationException("Only completed sales can be voided (current status: " + status + ")");
    }

    auto items_res = db_.query(
        "SELECT product_id, quantity FROM sale_items WHERE sale_id = ? ORDER BY product_id ASC",
        sale_id);
    while (auto item_row = items_res.fetchOne()) {
        int64_t product_id = DatabaseManager::colInt64(item_row, 0);
        int qty = DatabaseManager::colInt(item_row, 1);
        db_.query(
            "UPDATE products SET stock_quantity = stock_quantity + ? WHERE product_id = ?",
            qty, product_id);
    }

    db_.query("UPDATE sales SET status = 'voided' WHERE sale_id = ?", sale_id);
    tx.commit();
    return true;
}

PurchaseRecord TransactionService::recordPurchase(const PurchaseRequest& request) {
    if (request.supplier_id <= 0 || request.user_id <= 0) {
        throw ValidationException("Valid supplier_id and user_id are required");
    }
    if (request.items.empty()) {
        throw ValidationException("Purchase order must contain at least one item");
    }
    if (!isAllowedPurchaseStatus(request.status)) {
        throw ValidationException("Invalid purchase status: " + request.status);
    }

    // Merge duplicate products in deterministic order
    struct MergedPurchaseLine {
        int quantity = 0;
        double unit_cost = 0.0;
    };
    std::map<int64_t, MergedPurchaseLine> merged;
    for (const auto& item : request.items) {
        if (item.product_id <= 0 || item.quantity <= 0 || item.unit_cost < 0.0) {
            throw ValidationException("Purchase item requires positive product_id, quantity, and non-negative unit_cost");
        }
        auto& entry = merged[item.product_id];
        entry.quantity += item.quantity;
        entry.unit_cost = roundMoney(item.unit_cost);
    }

    TransactionGuard tx(db_);

    auto sup_res = db_.query("SELECT supplier_id FROM suppliers WHERE supplier_id = ?", request.supplier_id);
    if (!sup_res.fetchOne()) {
        throw ValidationException("Supplier #" + std::to_string(request.supplier_id) + " does not exist");
    }
    auto usr_res = db_.query("SELECT user_id FROM users WHERE user_id = ?", request.user_id);
    if (!usr_res.fetchOne()) {
        throw ValidationException("User #" + std::to_string(request.user_id) + " does not exist");
    }

    double total_cost = 0.0;
    for (const auto& [product_id, line] : merged) {
        auto prod_res = db_.query(
            "SELECT product_id FROM products WHERE product_id = ? FOR UPDATE",
            product_id);
        if (!prod_res.fetchOne()) {
            throw ValidationException("Product #" + std::to_string(product_id) + " does not exist");
        }
        total_cost = roundMoney(total_cost + roundMoney(line.unit_cost * line.quantity));
    }

    std::string invoice = request.invoice_number.empty()
                              ? generateDocumentCode("PO")
                              : request.invoice_number;

    auto po_res = db_.query(
        "INSERT INTO purchases (invoice_number, supplier_id, user_id, total_cost, status, notes) "
        "VALUES (?, ?, ?, ?, ?, ?)",
        invoice, request.supplier_id, request.user_id, total_cost, request.status, request.notes);
    int64_t purchase_id = static_cast<int64_t>(po_res.getAutoIncrementValue());

    for (const auto& [product_id, line] : merged) {
        db_.query(
            "INSERT INTO purchase_items (purchase_id, product_id, quantity, unit_cost) "
            "VALUES (?, ?, ?, ?)",
            purchase_id, product_id, line.quantity, line.unit_cost);

        if (request.status == "received") {
            db_.query(
                "UPDATE products SET stock_quantity = stock_quantity + ?, cost_price = ? "
                "WHERE product_id = ?",
                line.quantity, line.unit_cost, product_id);
        }
    }

    tx.commit();

    auto created = getPurchaseById(purchase_id);
    if (!created) {
        throw DatabaseException("Purchase committed but could not be reloaded");
    }
    return *created;
}

std::optional<SaleRecord> TransactionService::getSaleById(int64_t sale_id) {
    auto res = db_.query(
        "SELECT s.sale_id, s.receipt_number, s.user_id, u.username, s.customer_name, "
        "s.payment_method, DATE_FORMAT(s.sale_date, '%Y-%m-%d %H:%i:%s'), "
        "CAST(s.total_amount AS DOUBLE), s.status "
        "FROM sales s "
        "INNER JOIN users u ON s.user_id = u.user_id "
        "WHERE s.sale_id = ?",
        sale_id);
    auto row = res.fetchOne();
    if (!row) {
        return std::nullopt;
    }

    SaleRecord sale;
    sale.sale_id = DatabaseManager::colInt64(row, 0);
    sale.receipt_number = DatabaseManager::colString(row, 1);
    sale.user_id = DatabaseManager::colInt64(row, 2);
    sale.cashier_username = DatabaseManager::colString(row, 3);
    sale.customer_name = DatabaseManager::colString(row, 4);
    sale.payment_method = DatabaseManager::colString(row, 5);
    sale.sale_date = DatabaseManager::colString(row, 6);
    sale.total_amount = DatabaseManager::colDouble(row, 7);
    sale.status = DatabaseManager::colString(row, 8);

    auto items_res = db_.query(
        "SELECT si.sale_item_id, si.sale_id, si.product_id, p.sku, p.name, "
        "si.quantity, CAST(si.unit_price AS DOUBLE), CAST(si.line_total AS DOUBLE) "
        "FROM sale_items si "
        "INNER JOIN products p ON si.product_id = p.product_id "
        "WHERE si.sale_id = ? "
        "ORDER BY si.sale_item_id ASC",
        sale_id);
    while (auto item_row = items_res.fetchOne()) {
        SaleItemRecord item;
        item.sale_item_id = DatabaseManager::colInt64(item_row, 0);
        item.sale_id = DatabaseManager::colInt64(item_row, 1);
        item.product_id = DatabaseManager::colInt64(item_row, 2);
        item.sku = DatabaseManager::colString(item_row, 3);
        item.product_name = DatabaseManager::colString(item_row, 4);
        item.quantity = DatabaseManager::colInt(item_row, 5);
        item.unit_price = DatabaseManager::colDouble(item_row, 6);
        item.line_total = DatabaseManager::colDouble(item_row, 7);
        sale.items.push_back(std::move(item));
    }
    return sale;
}

std::vector<SaleRecord> TransactionService::listSales(int limit) {
    int safe_limit = std::max(1, limit);
    auto res = db_.query(
        "SELECT s.sale_id, s.receipt_number, s.user_id, u.username, s.customer_name, "
        "s.payment_method, DATE_FORMAT(s.sale_date, '%Y-%m-%d %H:%i:%s'), "
        "CAST(s.total_amount AS DOUBLE), s.status "
        "FROM sales s "
        "INNER JOIN users u ON s.user_id = u.user_id "
        "ORDER BY s.sale_date DESC, s.sale_id DESC "
        "LIMIT ?",
        safe_limit);
    std::vector<SaleRecord> out;
    while (auto row = res.fetchOne()) {
        SaleRecord sale;
        sale.sale_id = DatabaseManager::colInt64(row, 0);
        sale.receipt_number = DatabaseManager::colString(row, 1);
        sale.user_id = DatabaseManager::colInt64(row, 2);
        sale.cashier_username = DatabaseManager::colString(row, 3);
        sale.customer_name = DatabaseManager::colString(row, 4);
        sale.payment_method = DatabaseManager::colString(row, 5);
        sale.sale_date = DatabaseManager::colString(row, 6);
        sale.total_amount = DatabaseManager::colDouble(row, 7);
        sale.status = DatabaseManager::colString(row, 8);
        out.push_back(std::move(sale));
    }
    return out;
}

std::optional<PurchaseRecord> TransactionService::getPurchaseById(int64_t purchase_id) {
    auto res = db_.query(
        "SELECT p.purchase_id, p.invoice_number, p.supplier_id, s.name, "
        "p.user_id, u.username, DATE_FORMAT(p.purchase_date, '%Y-%m-%d %H:%i:%s'), "
        "CAST(p.total_cost AS DOUBLE), p.status, COALESCE(p.notes, '') "
        "FROM purchases p "
        "INNER JOIN suppliers s ON p.supplier_id = s.supplier_id "
        "INNER JOIN users u ON p.user_id = u.user_id "
        "WHERE p.purchase_id = ?",
        purchase_id);
    auto row = res.fetchOne();
    if (!row) {
        return std::nullopt;
    }

    PurchaseRecord rec;
    rec.purchase_id = DatabaseManager::colInt64(row, 0);
    rec.invoice_number = DatabaseManager::colString(row, 1);
    rec.supplier_id = DatabaseManager::colInt64(row, 2);
    rec.supplier_name = DatabaseManager::colString(row, 3);
    rec.user_id = DatabaseManager::colInt64(row, 4);
    rec.buyer_username = DatabaseManager::colString(row, 5);
    rec.purchase_date = DatabaseManager::colString(row, 6);
    rec.total_cost = DatabaseManager::colDouble(row, 7);
    rec.status = DatabaseManager::colString(row, 8);
    rec.notes = DatabaseManager::colString(row, 9);

    auto items_res = db_.query(
        "SELECT pi.purchase_item_id, pi.purchase_id, pi.product_id, pr.sku, pr.name, "
        "pi.quantity, CAST(pi.unit_cost AS DOUBLE), CAST(pi.line_total AS DOUBLE) "
        "FROM purchase_items pi "
        "INNER JOIN products pr ON pi.product_id = pr.product_id "
        "WHERE pi.purchase_id = ? "
        "ORDER BY pi.purchase_item_id ASC",
        purchase_id);
    while (auto item_row = items_res.fetchOne()) {
        PurchaseItemRecord item;
        item.purchase_item_id = DatabaseManager::colInt64(item_row, 0);
        item.purchase_id = DatabaseManager::colInt64(item_row, 1);
        item.product_id = DatabaseManager::colInt64(item_row, 2);
        item.sku = DatabaseManager::colString(item_row, 3);
        item.product_name = DatabaseManager::colString(item_row, 4);
        item.quantity = DatabaseManager::colInt(item_row, 5);
        item.unit_cost = DatabaseManager::colDouble(item_row, 6);
        item.line_total = DatabaseManager::colDouble(item_row, 7);
        rec.items.push_back(std::move(item));
    }
    return rec;
}

std::vector<PurchaseRecord> TransactionService::listPurchases(int limit) {
    int safe_limit = std::max(1, limit);
    auto res = db_.query(
        "SELECT p.purchase_id, p.invoice_number, p.supplier_id, s.name, "
        "p.user_id, u.username, DATE_FORMAT(p.purchase_date, '%Y-%m-%d %H:%i:%s'), "
        "CAST(p.total_cost AS DOUBLE), p.status, COALESCE(p.notes, '') "
        "FROM purchases p "
        "INNER JOIN suppliers s ON p.supplier_id = s.supplier_id "
        "INNER JOIN users u ON p.user_id = u.user_id "
        "ORDER BY p.purchase_date DESC, p.purchase_id DESC "
        "LIMIT ?",
        safe_limit);
    std::vector<PurchaseRecord> out;
    while (auto row = res.fetchOne()) {
        PurchaseRecord rec;
        rec.purchase_id = DatabaseManager::colInt64(row, 0);
        rec.invoice_number = DatabaseManager::colString(row, 1);
        rec.supplier_id = DatabaseManager::colInt64(row, 2);
        rec.supplier_name = DatabaseManager::colString(row, 3);
        rec.user_id = DatabaseManager::colInt64(row, 4);
        rec.buyer_username = DatabaseManager::colString(row, 5);
        rec.purchase_date = DatabaseManager::colString(row, 6);
        rec.total_cost = DatabaseManager::colDouble(row, 7);
        rec.status = DatabaseManager::colString(row, 8);
        rec.notes = DatabaseManager::colString(row, 9);
        out.push_back(std::move(rec));
    }
    return out;
}

AcidDemoResult TransactionService::demonstrateAcidRollback(int64_t user_id) {
    auto prods_res = db_.query(
        "SELECT product_id, name, stock_quantity, CAST(unit_price AS DOUBLE) "
        "FROM products WHERE is_active = TRUE AND stock_quantity >= 1 "
        "ORDER BY product_id ASC LIMIT 2");

    auto row1 = prods_res.fetchOne();
    auto row2 = prods_res.fetchOne();
    if (!row1 || !row2) {
        throw ValidationException("At least two active in-stock products are required for ACID demonstration");
    }

    AcidDemoResult demo;
    demo.first_product_id = DatabaseManager::colInt64(row1, 0);
    demo.first_product_name = DatabaseManager::colString(row1, 1);
    demo.first_stock_before = DatabaseManager::colInt(row1, 2);
    double first_price = DatabaseManager::colDouble(row1, 3);

    demo.second_product_id = DatabaseManager::colInt64(row2, 0);
    demo.second_product_name = DatabaseManager::colString(row2, 1);
    demo.second_stock_before = DatabaseManager::colInt(row2, 2);
    demo.attempted_excess_qty = demo.second_stock_before + 100;

    auto cnt_before_row = db_.query("SELECT COUNT(*) FROM sales").fetchOne();
    demo.sales_count_before = DatabaseManager::colInt64(cnt_before_row, 0);

    try {
        TransactionGuard tx(db_);

        // Provisional write inside transaction: insert sale header + first item + decrement first stock
        std::string probe_rcp = generateDocumentCode("ACID-PROBE");
        auto sale_res = db_.query(
            "INSERT INTO sales (receipt_number, user_id, customer_name, payment_method, total_amount, status) "
            "VALUES (?, ?, 'ACID Rollback Probe', 'cash', ?, 'completed')",
            probe_rcp, user_id, first_price);
        int64_t probe_sale_id = static_cast<int64_t>(sale_res.getAutoIncrementValue());

        db_.query(
            "INSERT INTO sale_items (sale_id, product_id, quantity, unit_price) VALUES (?, ?, 1, ?)",
            probe_sale_id, demo.first_product_id, first_price);

        db_.query(
            "UPDATE products SET stock_quantity = stock_quantity - 1 WHERE product_id = ?",
            demo.first_product_id);

        // Now verify second item with row lock -> fails due to insufficient stock
        auto second_lock = db_.query(
            "SELECT stock_quantity FROM products WHERE product_id = ? FOR UPDATE",
            demo.second_product_id).fetchOne();
        int available_second = DatabaseManager::colInt(second_lock, 0);
        if (available_second < demo.attempted_excess_qty) {
            throw InsufficientStockException(
                demo.second_product_id,
                demo.second_product_name,
                available_second,
                demo.attempted_excess_qty);
        }

        tx.commit();
    } catch (const InsufficientStockException& ex) {
        // TransactionGuard destructor automatically rolled back the provisional writes!
        demo.rollback_reason = ex.what();
    }

    auto after_row = db_.query(
        "SELECT stock_quantity FROM products WHERE product_id = ?",
        demo.first_product_id).fetchOne();
    demo.first_stock_after_rollback = DatabaseManager::colInt(after_row, 0);

    auto cnt_after_row = db_.query("SELECT COUNT(*) FROM sales").fetchOne();
    demo.sales_count_after_rollback = DatabaseManager::colInt64(cnt_after_row, 0);

    demo.rollback_verified =
        (demo.first_stock_after_rollback == demo.first_stock_before) &&
        (demo.sales_count_after_rollback == demo.sales_count_before);
    return demo;
}

// ============================================================================
// ReportService
// ============================================================================

std::vector<LowStockAlert> ReportService::getLowStockAlerts() {
    auto res = db_.query(
        "SELECT product_id, sku, product_name, category_name, stock_quantity, "
        "reorder_level, deficit, COALESCE(preferred_supplier, 'Unassigned'), "
        "CAST(COALESCE(preferred_supply_cost, 0.00) AS DOUBLE) "
        "FROM v_low_stock_products");
    std::vector<LowStockAlert> out;
    while (auto row = res.fetchOne()) {
        LowStockAlert a;
        a.product_id = DatabaseManager::colInt64(row, 0);
        a.sku = DatabaseManager::colString(row, 1);
        a.product_name = DatabaseManager::colString(row, 2);
        a.category_name = DatabaseManager::colString(row, 3);
        a.stock_quantity = DatabaseManager::colInt(row, 4);
        a.reorder_level = DatabaseManager::colInt(row, 5);
        a.deficit = DatabaseManager::colInt(row, 6);
        a.preferred_supplier = DatabaseManager::colString(row, 7);
        a.preferred_supply_cost = DatabaseManager::colDouble(row, 8);
        out.push_back(std::move(a));
    }
    return out;
}

int ReportService::computeRecommendedOrderQty(int current_stock,
                                              int reorder_level,
                                              double avg_daily_velocity,
                                              int lead_time_days) {
    int safe_lead = std::max(1, lead_time_days);
    // Cover lead time + 14 days safety buffer, or at least 2x reorder_level
    double target_from_velocity = avg_daily_velocity * static_cast<double>(safe_lead + 14);
    int target_stock = std::max(reorder_level * 2, static_cast<int>(std::ceil(target_from_velocity)));
    return std::max(0, target_stock - current_stock);
}

std::vector<ReorderRecommendation> ReportService::getReorderRecommendations() {
    auto res = db_.query(
        "SELECT p.product_id, p.sku, p.name, p.stock_quantity, p.reorder_level, "
        "COALESCE(SUM(CASE WHEN s.status = 'completed' AND s.sale_date >= DATE_SUB(NOW(), INTERVAL 30 DAY) "
        "THEN si.quantity ELSE 0 END), 0) AS units_30d, "
        "COALESCE(MIN(sup.lead_time_days), 3) AS lead_days "
        "FROM products p "
        "LEFT JOIN sale_items si ON p.product_id = si.product_id "
        "LEFT JOIN sales s ON si.sale_id = s.sale_id "
        "LEFT JOIN product_suppliers ps ON p.product_id = ps.product_id AND ps.is_preferred = TRUE "
        "LEFT JOIN suppliers sup ON ps.supplier_id = sup.supplier_id "
        "WHERE p.is_active = TRUE "
        "GROUP BY p.product_id, p.sku, p.name, p.stock_quantity, p.reorder_level "
        "ORDER BY (p.stock_quantity - p.reorder_level) ASC, units_30d DESC");

    std::vector<ReorderRecommendation> out;
    while (auto row = res.fetchOne()) {
        ReorderRecommendation r;
        r.product_id = DatabaseManager::colInt64(row, 0);
        r.sku = DatabaseManager::colString(row, 1);
        r.product_name = DatabaseManager::colString(row, 2);
        r.stock_quantity = DatabaseManager::colInt(row, 3);
        r.reorder_level = DatabaseManager::colInt(row, 4);
        r.units_sold_30d = DatabaseManager::colInt(row, 5);
        r.lead_time_days = DatabaseManager::colInt(row, 6);
        r.avg_daily_velocity = static_cast<double>(r.units_sold_30d) / 30.0;
        r.estimated_days_left = (r.avg_daily_velocity > 0.001)
                                    ? static_cast<int>(std::floor(r.stock_quantity / r.avg_daily_velocity))
                                    : 999;
        r.recommended_order_qty = computeRecommendedOrderQty(
            r.stock_quantity, r.reorder_level, r.avg_daily_velocity, r.lead_time_days);

        if (r.stock_quantity == 0) {
            r.urgency = "OUT_OF_STOCK";
        } else if (r.stock_quantity <= r.reorder_level) {
            r.urgency = "REORDER_NOW";
        } else if (r.estimated_days_left <= r.lead_time_days + 7) {
            r.urgency = "WATCH";
        } else {
            r.urgency = "HEALTHY";
        }
        out.push_back(std::move(r));
    }
    return out;
}

SalesSummaryReport ReportService::getSalesSummary() {
    auto res = db_.query(
        "SELECT COUNT(DISTINCT s.sale_id), "
        "COALESCE(SUM(si.quantity), 0), "
        "CAST(COALESCE(SUM(si.line_total), 0.00) AS DOUBLE), "
        "CAST(COALESCE(SUM(si.quantity * p.cost_price), 0.00) AS DOUBLE) "
        "FROM sales s "
        "INNER JOIN sale_items si ON s.sale_id = si.sale_id "
        "INNER JOIN products p ON si.product_id = p.product_id "
        "WHERE s.status = 'completed'");
    SalesSummaryReport rep;
    if (auto row = res.fetchOne()) {
        rep.total_transactions = DatabaseManager::colInt64(row, 0);
        rep.total_units_sold = DatabaseManager::colInt64(row, 1);
        rep.gross_revenue = DatabaseManager::colDouble(row, 2);
        rep.estimated_cogs = DatabaseManager::colDouble(row, 3);
        rep.estimated_profit = roundMoney(rep.gross_revenue - rep.estimated_cogs);
        rep.margin_percent = (rep.gross_revenue > 0.0)
                                 ? roundMoney((rep.estimated_profit / rep.gross_revenue) * 100.0)
                                 : 0.0;
    }
    return rep;
}

std::vector<CategoryRevenueReport> ReportService::getRevenueByCategory() {
    auto res = db_.query(
        "SELECT c.category_id, c.name, "
        "COUNT(DISTINCT p.product_id) AS product_count, "
        "COALESCE(SUM(CASE WHEN s.status = 'completed' THEN si.quantity ELSE 0 END), 0) AS units_sold, "
        "CAST(COALESCE(SUM(CASE WHEN s.status = 'completed' THEN si.line_total ELSE 0.00 END), 0.00) AS DOUBLE) AS revenue "
        "FROM categories c "
        "LEFT JOIN products p ON c.category_id = p.category_id AND p.is_active = TRUE "
        "LEFT JOIN sale_items si ON p.product_id = si.product_id "
        "LEFT JOIN sales s ON si.sale_id = s.sale_id "
        "GROUP BY c.category_id, c.name "
        "ORDER BY revenue DESC, c.name ASC");
    std::vector<CategoryRevenueReport> out;
    while (auto row = res.fetchOne()) {
        CategoryRevenueReport r;
        r.category_id = DatabaseManager::colInt64(row, 0);
        r.category_name = DatabaseManager::colString(row, 1);
        r.product_count = DatabaseManager::colInt64(row, 2);
        r.units_sold = DatabaseManager::colInt64(row, 3);
        r.revenue = DatabaseManager::colDouble(row, 4);
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<TopProductReport> ReportService::getTopSellingProducts(int limit) {
    int safe_limit = std::max(1, limit);
    auto res = db_.query(
        "SELECT p.product_id, p.sku, p.name, c.name, "
        "SUM(si.quantity) AS units_sold, "
        "CAST(SUM(si.line_total) AS DOUBLE) AS revenue, "
        "CAST(SUM(si.line_total) - SUM(si.quantity * p.cost_price) AS DOUBLE) AS profit "
        "FROM sale_items si "
        "INNER JOIN sales s ON si.sale_id = s.sale_id "
        "INNER JOIN products p ON si.product_id = p.product_id "
        "INNER JOIN categories c ON p.category_id = c.category_id "
        "WHERE s.status = 'completed' "
        "GROUP BY p.product_id, p.sku, p.name, c.name "
        "ORDER BY revenue DESC, units_sold DESC "
        "LIMIT ?",
        safe_limit);
    std::vector<TopProductReport> out;
    while (auto row = res.fetchOne()) {
        TopProductReport r;
        r.product_id = DatabaseManager::colInt64(row, 0);
        r.sku = DatabaseManager::colString(row, 1);
        r.product_name = DatabaseManager::colString(row, 2);
        r.category_name = DatabaseManager::colString(row, 3);
        r.units_sold = DatabaseManager::colInt64(row, 4);
        r.revenue = DatabaseManager::colDouble(row, 5);
        r.profit = DatabaseManager::colDouble(row, 6);
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<DailySalesReport> ReportService::getDailySalesSummary(int days) {
    int safe_days = std::max(1, days);
    auto res = db_.query(
        "SELECT DATE_FORMAT(sale_day, '%Y-%m-%d'), transaction_count, total_units_sold, "
        "CAST(gross_revenue AS DOUBLE), CAST(estimated_cogs AS DOUBLE), CAST(estimated_profit AS DOUBLE) "
        "FROM v_daily_sales_summary "
        "LIMIT ?",
        safe_days);
    std::vector<DailySalesReport> out;
    while (auto row = res.fetchOne()) {
        DailySalesReport r;
        r.sale_day = DatabaseManager::colString(row, 0);
        r.transaction_count = DatabaseManager::colInt64(row, 1);
        r.total_units_sold = DatabaseManager::colInt64(row, 2);
        r.gross_revenue = DatabaseManager::colDouble(row, 3);
        r.estimated_cogs = DatabaseManager::colDouble(row, 4);
        r.estimated_profit = DatabaseManager::colDouble(row, 5);
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<SupplierSpendReport> ReportService::getSupplierSpendSummary() {
    auto res = db_.query(
        "SELECT sup.supplier_id, sup.name, "
        "COUNT(DISTINCT p.purchase_id) AS purchase_orders, "
        "COALESCE(SUM(CASE WHEN p.status = 'received' THEN pi.quantity ELSE 0 END), 0) AS total_units, "
        "CAST(COALESCE(SUM(CASE WHEN p.status = 'received' THEN pi.line_total ELSE 0.00 END), 0.00) AS DOUBLE) AS spend "
        "FROM suppliers sup "
        "LEFT JOIN purchases p ON sup.supplier_id = p.supplier_id "
        "LEFT JOIN purchase_items pi ON p.purchase_id = pi.purchase_id "
        "GROUP BY sup.supplier_id, sup.name "
        "ORDER BY spend DESC, sup.name ASC");
    std::vector<SupplierSpendReport> out;
    while (auto row = res.fetchOne()) {
        SupplierSpendReport r;
        r.supplier_id = DatabaseManager::colInt64(row, 0);
        r.supplier_name = DatabaseManager::colString(row, 1);
        r.purchase_orders = DatabaseManager::colInt64(row, 2);
        r.total_units_supplied = DatabaseManager::colInt64(row, 3);
        r.total_spend = DatabaseManager::colDouble(row, 4);
        out.push_back(std::move(r));
    }
    return out;
}

InventoryValuation ReportService::getInventoryValuation() {
    auto res = db_.query(
        "SELECT COUNT(*), "
        "COALESCE(SUM(stock_quantity), 0), "
        "CAST(COALESCE(SUM(stock_quantity * cost_price), 0.00) AS DOUBLE), "
        "CAST(COALESCE(SUM(stock_quantity * unit_price), 0.00) AS DOUBLE), "
        "COALESCE(SUM(CASE WHEN stock_quantity <= reorder_level THEN 1 ELSE 0 END), 0) "
        "FROM products WHERE is_active = TRUE");
    InventoryValuation v;
    if (auto row = res.fetchOne()) {
        v.active_skus = DatabaseManager::colInt64(row, 0);
        v.total_units = DatabaseManager::colInt64(row, 1);
        v.total_cost_value = DatabaseManager::colDouble(row, 2);
        v.total_retail_value = DatabaseManager::colDouble(row, 3);
        v.potential_margin = roundMoney(v.total_retail_value - v.total_cost_value);
        v.low_stock_count = DatabaseManager::colInt64(row, 4);
    }
    return v;
}

}  // namespace stockforge
