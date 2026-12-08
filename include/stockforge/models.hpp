#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace stockforge {

struct User {
    int64_t user_id = 0;
    std::string username;
    std::string full_name;
    std::string email;
    std::string password_hash;
    std::string role = "cashier";
    bool is_active = true;
    std::string created_at;
};

struct Category {
    int64_t category_id = 0;
    std::string name;
    std::string description;
    std::string created_at;
};

struct Product {
    int64_t product_id = 0;
    std::string sku;
    std::string name;
    std::string description;
    int64_t category_id = 0;
    std::string category_name;
    double unit_price = 0.0;
    double cost_price = 0.0;
    int stock_quantity = 0;
    int reorder_level = 10;
    bool is_active = true;
    std::string created_at;
    std::string updated_at;
};

struct Supplier {
    int64_t supplier_id = 0;
    std::string name;
    std::string contact_person;
    std::string phone;
    std::string email;
    std::string address;
    int lead_time_days = 3;
    std::string created_at;
};

struct ProductSupplierLink {
    int64_t product_id = 0;
    std::string product_sku;
    std::string product_name;
    int64_t supplier_id = 0;
    std::string supplier_name;
    std::string supplier_sku;
    double supply_cost = 0.0;
    bool is_preferred = false;
    int lead_time_days = 0;
};

struct LowStockAlert {
    int64_t product_id = 0;
    std::string sku;
    std::string product_name;
    std::string category_name;
    int stock_quantity = 0;
    int reorder_level = 0;
    int deficit = 0;
    std::string preferred_supplier;
    double preferred_supply_cost = 0.0;
};

struct ReorderRecommendation {
    int64_t product_id = 0;
    std::string sku;
    std::string product_name;
    int stock_quantity = 0;
    int reorder_level = 0;
    int units_sold_30d = 0;
    double avg_daily_velocity = 0.0;
    int estimated_days_left = 0;
    int lead_time_days = 0;
    int recommended_order_qty = 0;
    std::string urgency;
};

struct SaleLineRequest {
    int64_t product_id = 0;
    int quantity = 0;
};

struct SaleRequest {
    int64_t user_id = 0;
    std::string customer_name = "Walk-in Customer";
    std::string payment_method = "cash";
    std::string receipt_number;
    std::vector<SaleLineRequest> items;
};

struct SaleItemRecord {
    int64_t sale_item_id = 0;
    int64_t sale_id = 0;
    int64_t product_id = 0;
    std::string sku;
    std::string product_name;
    int quantity = 0;
    double unit_price = 0.0;
    double line_total = 0.0;
};

struct SaleRecord {
    int64_t sale_id = 0;
    std::string receipt_number;
    int64_t user_id = 0;
    std::string cashier_username;
    std::string customer_name;
    std::string payment_method;
    std::string sale_date;
    double total_amount = 0.0;
    std::string status;
    std::vector<SaleItemRecord> items;
};

struct PurchaseLineRequest {
    int64_t product_id = 0;
    int quantity = 0;
    double unit_cost = 0.0;
};

struct PurchaseRequest {
    int64_t supplier_id = 0;
    int64_t user_id = 0;
    std::string invoice_number;
    std::string status = "received";
    std::string notes;
    std::vector<PurchaseLineRequest> items;
};

struct PurchaseItemRecord {
    int64_t purchase_item_id = 0;
    int64_t purchase_id = 0;
    int64_t product_id = 0;
    std::string sku;
    std::string product_name;
    int quantity = 0;
    double unit_cost = 0.0;
    double line_total = 0.0;
};

struct PurchaseRecord {
    int64_t purchase_id = 0;
    std::string invoice_number;
    int64_t supplier_id = 0;
    std::string supplier_name;
    int64_t user_id = 0;
    std::string buyer_username;
    std::string purchase_date;
    double total_cost = 0.0;
    std::string status;
    std::string notes;
    std::vector<PurchaseItemRecord> items;
};

struct SalesSummaryReport {
    int64_t total_transactions = 0;
    int64_t total_units_sold = 0;
    double gross_revenue = 0.0;
    double estimated_cogs = 0.0;
    double estimated_profit = 0.0;
    double margin_percent = 0.0;
};

struct CategoryRevenueReport {
    int64_t category_id = 0;
    std::string category_name;
    int64_t product_count = 0;
    int64_t units_sold = 0;
    double revenue = 0.0;
};

struct TopProductReport {
    int64_t product_id = 0;
    std::string sku;
    std::string product_name;
    std::string category_name;
    int64_t units_sold = 0;
    double revenue = 0.0;
    double profit = 0.0;
};

struct DailySalesReport {
    std::string sale_day;
    int64_t transaction_count = 0;
    int64_t total_units_sold = 0;
    double gross_revenue = 0.0;
    double estimated_cogs = 0.0;
    double estimated_profit = 0.0;
};

struct SupplierSpendReport {
    int64_t supplier_id = 0;
    std::string supplier_name;
    int64_t purchase_orders = 0;
    int64_t total_units_supplied = 0;
    double total_spend = 0.0;
};

struct InventoryValuation {
    int64_t active_skus = 0;
    int64_t total_units = 0;
    double total_cost_value = 0.0;
    double total_retail_value = 0.0;
    double potential_margin = 0.0;
    int64_t low_stock_count = 0;
};

struct AcidDemoResult {
    int64_t first_product_id = 0;
    std::string first_product_name;
    int first_stock_before = 0;
    int first_stock_after_rollback = 0;
    int64_t second_product_id = 0;
    std::string second_product_name;
    int second_stock_before = 0;
    int attempted_excess_qty = 0;
    int64_t sales_count_before = 0;
    int64_t sales_count_after_rollback = 0;
    std::string rollback_reason;
    bool rollback_verified = false;
};

}  // namespace stockforge
