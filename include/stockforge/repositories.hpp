#pragma once

#include "stockforge/database.hpp"
#include "stockforge/models.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace stockforge {

class UserRepository {
public:
    explicit UserRepository(DatabaseManager& db) : db_(db) {}

    int64_t createUser(const std::string& username,
                       const std::string& full_name,
                       const std::string& email,
                       const std::string& raw_password,
                       const std::string& role);
    std::optional<User> getById(int64_t user_id);
    std::optional<User> getByUsername(const std::string& username);
    std::vector<User> listAll();
    bool updateUserRole(int64_t user_id, const std::string& role);
    bool setUserActive(int64_t user_id, bool active);
    std::optional<User> authenticate(const std::string& username, const std::string& raw_password);

private:
    static User mapRow(const mysqlx::Row& row);
    DatabaseManager& db_;
};

class CategoryRepository {
public:
    explicit CategoryRepository(DatabaseManager& db) : db_(db) {}

    int64_t createCategory(const std::string& name, const std::string& description);
    std::optional<Category> getById(int64_t category_id);
    std::vector<Category> listAll();
    bool updateCategory(int64_t category_id, const std::string& name, const std::string& description);
    bool deleteCategory(int64_t category_id);

private:
    static Category mapRow(const mysqlx::Row& row);
    DatabaseManager& db_;
};

class ProductRepository {
public:
    explicit ProductRepository(DatabaseManager& db) : db_(db) {}

    int64_t createProduct(const Product& product);
    std::optional<Product> getById(int64_t product_id);
    std::optional<Product> getBySku(const std::string& sku);
    std::vector<Product> listAll(bool include_inactive = false);
    std::vector<Product> search(const std::string& keyword, std::optional<int64_t> category_id = std::nullopt);
    bool updateProduct(const Product& product);
    bool adjustStock(int64_t product_id, int delta);
    bool setActive(int64_t product_id, bool active);
    bool deleteProduct(int64_t product_id);

private:
    static Product mapRow(const mysqlx::Row& row);
    static void validateProductFields(const Product& product);
    DatabaseManager& db_;
};

class SupplierRepository {
public:
    explicit SupplierRepository(DatabaseManager& db) : db_(db) {}

    int64_t createSupplier(const Supplier& supplier);
    std::optional<Supplier> getById(int64_t supplier_id);
    std::vector<Supplier> listAll();
    bool updateSupplier(const Supplier& supplier);
    bool deleteSupplier(int64_t supplier_id);

    // Many-to-Many product_suppliers relationships
    void linkProductSupplier(int64_t product_id,
                             int64_t supplier_id,
                             const std::string& supplier_sku,
                             double supply_cost,
                             bool is_preferred);
    bool unlinkProductSupplier(int64_t product_id, int64_t supplier_id);
    std::vector<ProductSupplierLink> getSuppliersForProduct(int64_t product_id);
    std::vector<ProductSupplierLink> getProductsForSupplier(int64_t supplier_id);

private:
    static Supplier mapSupplierRow(const mysqlx::Row& row);
    static ProductSupplierLink mapLinkRow(const mysqlx::Row& row);
    DatabaseManager& db_;
};

class TransactionService {
public:
    explicit TransactionService(DatabaseManager& db) : db_(db) {}

    /**
     * @brief Executes an ACID sale transaction:
     *        1. Lock product row(s) FOR UPDATE and verify active & sufficient stock
     *        2. Insert sales header
     *        3. Insert normalized sale_items rows
     *        4. Decrement products.stock_quantity
     *        5. Commit (or automatically roll back on any failure)
     */
    SaleRecord recordSale(const SaleRequest& request);

    /**
     * @brief Atomically voids a completed sale and restores product stock quantities.
     */
    bool voidSale(int64_t sale_id);

    /**
     * @brief Executes an ACID supplier purchase/restock transaction.
     */
    PurchaseRecord recordPurchase(const PurchaseRequest& request);

    std::optional<SaleRecord> getSaleById(int64_t sale_id);
    std::vector<SaleRecord> listSales(int limit = 25);

    std::optional<PurchaseRecord> getPurchaseById(int64_t purchase_id);
    std::vector<PurchaseRecord> listPurchases(int limit = 25);

    /**
     * @brief Runs an observable ACID rollback & verification workflow on real DB rows
     *        (verifying no partial stock changes or orphan sales headers survive rollback).
     */
    AcidDemoResult demonstrateAcidRollback(int64_t user_id);

private:
    static std::string generateDocumentCode(const std::string& prefix);
    DatabaseManager& db_;
};

class ReportService {
public:
    explicit ReportService(DatabaseManager& db) : db_(db) {}

    std::vector<LowStockAlert> getLowStockAlerts();
    std::vector<ReorderRecommendation> getReorderRecommendations();
    SalesSummaryReport getSalesSummary();
    std::vector<CategoryRevenueReport> getRevenueByCategory();
    std::vector<TopProductReport> getTopSellingProducts(int limit = 10);
    std::vector<DailySalesReport> getDailySalesSummary(int days = 30);
    std::vector<SupplierSpendReport> getSupplierSpendSummary();
    InventoryValuation getInventoryValuation();

    /**
     * @brief Computes recommended order quantity from 30-day velocity and supplier lead time.
     */
    static int computeRecommendedOrderQty(int current_stock,
                                          int reorder_level,
                                          double avg_daily_velocity,
                                          int lead_time_days);

private:
    DatabaseManager& db_;
};

}  // namespace stockforge
