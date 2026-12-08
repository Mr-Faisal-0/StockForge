#include "stockforge/config.hpp"
#include "stockforge/database.hpp"
#include "stockforge/repositories.hpp"

#include <gtest/gtest.h>
#include <filesystem>
#include <memory>
#include <string>

using namespace stockforge;

namespace {

std::string findRepoSql(const std::string& filename) {
    namespace fs = std::filesystem;
    for (const auto& base : {fs::current_path(), fs::current_path().parent_path()}) {
        auto p = base / "sql" / filename;
        if (fs::exists(p)) {
            return p.string();
        }
    }
    throw std::runtime_error("Unable to locate sql/" + filename);
}

class StockForgeMySqlTest : public ::testing::Test {
protected:
    void SetUp() override {
        cfg_ = DbConfig::fromEnvironment();
        cfg_.database = "stockforge_test";

        db_ = std::make_unique<DatabaseManager>(cfg_);
        db_->connect(false);
        db_->executeSqlFile(findRepoSql("schema.sql"), cfg_.database);
        db_->executeSqlFile(findRepoSql("seed.sql"), cfg_.database);
        db_->connect(true);

        users_ = std::make_unique<UserRepository>(*db_);
        categories_ = std::make_unique<CategoryRepository>(*db_);
        products_ = std::make_unique<ProductRepository>(*db_);
        suppliers_ = std::make_unique<SupplierRepository>(*db_);
        tx_ = std::make_unique<TransactionService>(*db_);
        reports_ = std::make_unique<ReportService>(*db_);
    }

    void TearDown() override {
        if (db_) {
            try {
                db_->query("DROP DATABASE IF EXISTS stockforge_test");
            } catch (...) {
            }
        }
    }

    DbConfig cfg_;
    std::unique_ptr<DatabaseManager> db_;
    std::unique_ptr<UserRepository> users_;
    std::unique_ptr<CategoryRepository> categories_;
    std::unique_ptr<ProductRepository> products_;
    std::unique_ptr<SupplierRepository> suppliers_;
    std::unique_ptr<TransactionService> tx_;
    std::unique_ptr<ReportService> reports_;
};

}  // namespace

TEST_F(StockForgeMySqlTest, UserAuthenticationAndCrud) {
    auto authed = users_->authenticate("admin", "admin123");
    ASSERT_TRUE(authed.has_value());
    EXPECT_EQ(authed->role, "admin");

    EXPECT_FALSE(users_->authenticate("admin", "wrongpass").has_value());

    int64_t uid = users_->createUser("clerk1", "Clerk One", "clerk1@test.local", "pw123", "cashier");
    EXPECT_GT(uid, 0);
    EXPECT_TRUE(users_->authenticate("clerk1", "pw123").has_value());
    EXPECT_TRUE(users_->updateUserRole(uid, "manager"));
    EXPECT_EQ(users_->getById(uid)->role, "manager");
    EXPECT_TRUE(users_->setUserActive(uid, false));
    EXPECT_FALSE(users_->authenticate("clerk1", "pw123").has_value());
}

TEST_F(StockForgeMySqlTest, CategoryAndProductFullCrudAndForeignKeys) {
    int64_t cat_id = categories_->createCategory("Frozen Foods", "Ice cream and frozen snacks");
    ASSERT_GT(cat_id, 0);
    EXPECT_TRUE(categories_->updateCategory(cat_id, "Frozen & Ice Cream", "Updated desc"));
    EXPECT_EQ(categories_->getById(cat_id)->name, "Frozen & Ice Cream");

    Product p;
    p.sku = "FRZ-001";
    p.name = "Vanilla Gelato 500ml";
    p.description = "Artisanal Madagascar vanilla";
    p.category_id = cat_id;
    p.unit_price = 7.50;
    p.cost_price = 3.80;
    p.stock_quantity = 20;
    p.reorder_level = 5;

    int64_t prod_id = products_->createProduct(p);
    ASSERT_GT(prod_id, 0);

    // Foreign key restricts deleting a category with products
    EXPECT_THROW(categories_->deleteCategory(cat_id), DatabaseException);

    auto loaded = products_->getBySku("FRZ-001");
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->category_name, "Frozen & Ice Cream");
    EXPECT_DOUBLE_EQ(loaded->unit_price, 7.50);

    loaded->unit_price = 8.25;
    loaded->name = "Madagascar Vanilla Gelato";
    EXPECT_TRUE(products_->updateProduct(*loaded));
    EXPECT_DOUBLE_EQ(products_->getById(prod_id)->unit_price, 8.25);

    auto matches = products_->search("Gelato");
    ASSERT_EQ(matches.size(), 1u);
    EXPECT_EQ(matches[0].sku, "FRZ-001");

    EXPECT_TRUE(products_->deleteProduct(prod_id));
    EXPECT_TRUE(categories_->deleteCategory(cat_id));
}

TEST_F(StockForgeMySqlTest, ManyToManyProductSuppliersAndPreferredSwitch) {
    Supplier s;
    s.name = "Global Test Supply";
    s.contact_person = "Sam";
    s.phone = "555-0100";
    s.email = "sam@globaltest.local";
    s.address = "100 Harbor Way";
    s.lead_time_days = 2;

    int64_t sup_id = suppliers_->createSupplier(s);
    ASSERT_GT(sup_id, 0);

    // Product #1 already has 2 suppliers in seed data; link a 3rd as preferred
    suppliers_->linkProductSupplier(1, sup_id, "GTS-ARB-500", 8.75, true);

    auto product_links = suppliers_->getSuppliersForProduct(1);
    ASSERT_GE(product_links.size(), 3u);
    EXPECT_EQ(product_links[0].supplier_id, sup_id);
    EXPECT_TRUE(product_links[0].is_preferred);
    EXPECT_DOUBLE_EQ(product_links[0].supply_cost, 8.75);

    auto supplier_links = suppliers_->getProductsForSupplier(sup_id);
    ASSERT_EQ(supplier_links.size(), 1u);
    EXPECT_EQ(supplier_links[0].product_id, 1);

    EXPECT_TRUE(suppliers_->unlinkProductSupplier(1, sup_id));
    EXPECT_TRUE(suppliers_->deleteSupplier(sup_id));
}

TEST_F(StockForgeMySqlTest, AcidSaleCommitAndVoidRestoration) {
    auto before_p1 = products_->getById(1);
    auto before_p3 = products_->getById(3);
    ASSERT_TRUE(before_p1 && before_p3);

    SaleRequest req;
    req.user_id = 3;
    req.customer_name = "Test Buyer";
    req.payment_method = "card";
    req.items = {{1, 3}, {3, 2}, {1, 2}};  // Product 1 merged to 5 units!

    SaleRecord sale = tx_->recordSale(req);
    EXPECT_EQ(sale.status, "completed");
    EXPECT_EQ(sale.items.size(), 2u);

    double expected_total = 5 * before_p1->unit_price + 2 * before_p3->unit_price;
    EXPECT_NEAR(sale.total_amount, expected_total, 0.01);

    EXPECT_EQ(products_->getById(1)->stock_quantity, before_p1->stock_quantity - 5);
    EXPECT_EQ(products_->getById(3)->stock_quantity, before_p3->stock_quantity - 2);

    // Atomic voiding restores exact stock
    EXPECT_TRUE(tx_->voidSale(sale.sale_id));
    EXPECT_EQ(products_->getById(1)->stock_quantity, before_p1->stock_quantity);
    EXPECT_EQ(products_->getById(3)->stock_quantity, before_p3->stock_quantity);
    EXPECT_EQ(tx_->getSaleById(sale.sale_id)->status, "voided");
}

TEST_F(StockForgeMySqlTest, AcidSaleRollbackOnInsufficientStockPreventsPartialUpdate) {
    auto p1_before = products_->getById(1);
    auto p2_before = products_->getById(2);
    ASSERT_TRUE(p1_before && p2_before);
    auto sales_before = reports_->getSalesSummary().total_transactions;

    SaleRequest bad_req;
    bad_req.user_id = 3;
    bad_req.payment_method = "cash";
    // First item is valid (1 unit), second item exceeds stock!
    bad_req.items = {{1, 1}, {2, p2_before->stock_quantity + 50}};

    EXPECT_THROW(tx_->recordSale(bad_req), InsufficientStockException);

    // Neither product 1 nor product 2 nor sales table was modified
    EXPECT_EQ(products_->getById(1)->stock_quantity, p1_before->stock_quantity);
    EXPECT_EQ(products_->getById(2)->stock_quantity, p2_before->stock_quantity);
    EXPECT_EQ(reports_->getSalesSummary().total_transactions, sales_before);

    // Also verify the built-in ACID probe demonstration
    AcidDemoResult demo = tx_->demonstrateAcidRollback(1);
    EXPECT_TRUE(demo.rollback_verified);
    EXPECT_EQ(demo.first_stock_before, demo.first_stock_after_rollback);
    EXPECT_EQ(demo.sales_count_before, demo.sales_count_after_rollback);
}

TEST_F(StockForgeMySqlTest, AcidPurchaseRestocksInventoryAndUpdatesCost) {
    auto p2_before = products_->getById(2);
    ASSERT_TRUE(p2_before);

    PurchaseRequest po_req;
    po_req.supplier_id = 1;
    po_req.user_id = 2;
    po_req.notes = "Emergency matcha restock";
    po_req.items = {{2, 15, 11.00}};

    PurchaseRecord po = tx_->recordPurchase(po_req);
    EXPECT_NEAR(po.total_cost, 165.00, 0.01);
    EXPECT_EQ(po.status, "received");

    auto p2_after = products_->getById(2);
    EXPECT_EQ(p2_after->stock_quantity, p2_before->stock_quantity + 15);
    EXPECT_DOUBLE_EQ(p2_after->cost_price, 11.00);
}

TEST_F(StockForgeMySqlTest, ReportsViewsLowStockAndAggregations) {
    auto alerts = reports_->getLowStockAlerts();
    ASSERT_FALSE(alerts.empty());
    for (const auto& a : alerts) {
        EXPECT_LE(a.stock_quantity, a.reorder_level);
    }

    auto summary = reports_->getSalesSummary();
    EXPECT_EQ(summary.total_transactions, 4);
    EXPECT_NEAR(summary.gross_revenue, 196.64, 0.01);  // 47.00 + 58.44 + 39.70 + 51.50
    EXPECT_GT(summary.estimated_profit, 0.0);

    auto by_cat = reports_->getRevenueByCategory();
    EXPECT_FALSE(by_cat.empty());

    auto top = reports_->getTopSellingProducts(5);
    EXPECT_FALSE(top.empty());

    auto daily = reports_->getDailySalesSummary(30);
    EXPECT_EQ(daily.size(), 4u);

    auto sup_spend = reports_->getSupplierSpendSummary();
    EXPECT_FALSE(sup_spend.empty());

    auto recs = reports_->getReorderRecommendations();
    EXPECT_EQ(recs.size(), 12u);
}
