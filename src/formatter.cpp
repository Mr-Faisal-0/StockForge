#include "stockforge/formatter.hpp"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace stockforge {

namespace {

std::size_t displayWidth(const std::string& s) {
    // Strip ANSI CSI sequences when measuring column alignment width
    std::size_t width = 0;
    bool in_escape = false;
    for (unsigned char c : s) {
        if (c == '\x1b') {
            in_escape = true;
            continue;
        }
        if (in_escape) {
            if (c == 'm') {
                in_escape = false;
            }
            continue;
        }
        if ((c & 0xC0u) != 0x80u) {
            ++width;
        }
    }
    return width;
}

void writePadded(std::ostream& os, const std::string& text, std::size_t target_width, bool right) {
    std::size_t w = displayWidth(text);
    std::size_t pad = (target_width > w) ? (target_width - w) : 0;
    if (right) {
        os << std::string(pad, ' ') << text;
    } else {
        os << text << std::string(pad, ' ');
    }
}

void writeRule(std::ostream& os, const std::vector<std::size_t>& widths) {
    os << '+';
    for (std::size_t w : widths) {
        os << std::string(w + 2, '-') << '+';
    }
    os << '\n';
}

}  // namespace

TableFormatter::TableFormatter(std::vector<std::string> headers, std::vector<bool> right_align)
    : headers_(std::move(headers)), right_align_(std::move(right_align)) {
    right_align_.resize(headers_.size(), false);
}

void TableFormatter::addRow(std::vector<std::string> cells) {
    cells.resize(headers_.size(), "");
    rows_.push_back(std::move(cells));
}

void TableFormatter::render(std::ostream& os) const {
    if (headers_.empty()) {
        return;
    }

    std::vector<std::size_t> widths(headers_.size(), 0);
    for (std::size_t i = 0; i < headers_.size(); ++i) {
        widths[i] = displayWidth(headers_[i]);
    }
    for (const auto& row : rows_) {
        for (std::size_t i = 0; i < headers_.size(); ++i) {
            widths[i] = std::max(widths[i], displayWidth(row[i]));
        }
    }

    writeRule(os, widths);
    os << '|';
    for (std::size_t i = 0; i < headers_.size(); ++i) {
        os << ' ';
        writePadded(os, headers_[i], widths[i], false);
        os << ' ' << '|';
    }
    os << '\n';
    writeRule(os, widths);

    for (const auto& row : rows_) {
        os << '|';
        for (std::size_t i = 0; i < headers_.size(); ++i) {
            os << ' ';
            writePadded(os, row[i], widths[i], right_align_[i]);
            os << ' ' << '|';
        }
        os << '\n';
    }
    writeRule(os, widths);
}

std::string formatCurrency(double amount) {
    std::ostringstream oss;
    oss << '$' << std::fixed << std::setprecision(2) << amount;
    return oss.str();
}

std::string truncateText(const std::string& text, std::size_t max_len) {
    if (text.size() <= max_len) {
        return text;
    }
    if (max_len <= 3) {
        return text.substr(0, max_len);
    }
    return text.substr(0, max_len - 3) + "...";
}

std::string ConsoleTheme::bold(const std::string& s) const {
    return enabled_ ? ("\x1b[1m" + s + "\x1b[0m") : s;
}

std::string ConsoleTheme::cyan(const std::string& s) const {
    return enabled_ ? ("\x1b[36m" + s + "\x1b[0m") : s;
}

std::string ConsoleTheme::green(const std::string& s) const {
    return enabled_ ? ("\x1b[32m" + s + "\x1b[0m") : s;
}

std::string ConsoleTheme::yellow(const std::string& s) const {
    return enabled_ ? ("\x1b[33m" + s + "\x1b[0m") : s;
}

std::string ConsoleTheme::red(const std::string& s) const {
    return enabled_ ? ("\x1b[31m" + s + "\x1b[0m") : s;
}

std::string ConsoleTheme::dim(const std::string& s) const {
    return enabled_ ? ("\x1b[2m" + s + "\x1b[0m") : s;
}

void renderProductsTable(std::ostream& os, const std::vector<Product>& products, const ConsoleTheme& theme) {
    if (products.empty()) {
        os << "No products found.\n";
        return;
    }
    TableFormatter tbl(
        {"ID", "SKU", "Product", "Category", "Price", "Cost", "Stock", "Reorder", "Status"},
        {true, false, false, false, true, true, true, true, false});
    for (const auto& p : products) {
        std::string status = !p.is_active ? theme.dim("INACTIVE")
                           : (p.stock_quantity == 0) ? theme.red("OUT")
                           : (p.stock_quantity <= p.reorder_level) ? theme.yellow("LOW")
                           : theme.green("OK");
        tbl.addRow({
            std::to_string(p.product_id),
            p.sku,
            truncateText(p.name, 28),
            truncateText(p.category_name, 16),
            formatCurrency(p.unit_price),
            formatCurrency(p.cost_price),
            std::to_string(p.stock_quantity),
            std::to_string(p.reorder_level),
            status
        });
    }
    tbl.render(os);
}

void renderCategoriesTable(std::ostream& os, const std::vector<Category>& categories) {
    if (categories.empty()) {
        os << "No categories found.\n";
        return;
    }
    TableFormatter tbl({"ID", "Category", "Description"}, {true, false, false});
    for (const auto& c : categories) {
        tbl.addRow({std::to_string(c.category_id), c.name, truncateText(c.description, 48)});
    }
    tbl.render(os);
}

void renderSuppliersTable(std::ostream& os, const std::vector<Supplier>& suppliers) {
    if (suppliers.empty()) {
        os << "No suppliers found.\n";
        return;
    }
    TableFormatter tbl(
        {"ID", "Supplier", "Contact", "Phone", "Email", "Lead (d)"},
        {true, false, false, false, false, true});
    for (const auto& s : suppliers) {
        tbl.addRow({
            std::to_string(s.supplier_id),
            truncateText(s.name, 24),
            truncateText(s.contact_person, 16),
            s.phone,
            s.email,
            std::to_string(s.lead_time_days)
        });
    }
    tbl.render(os);
}

void renderProductSupplierLinks(std::ostream& os, const std::vector<ProductSupplierLink>& links) {
    if (links.empty()) {
        os << "No product-supplier mappings found.\n";
        return;
    }
    TableFormatter tbl(
        {"Prod ID", "SKU", "Product", "Sup ID", "Supplier", "Sup SKU", "Supply Cost", "Preferred", "Lead (d)"},
        {true, false, false, true, false, false, true, false, true});
    for (const auto& l : links) {
        tbl.addRow({
            std::to_string(l.product_id),
            l.product_sku,
            truncateText(l.product_name, 24),
            std::to_string(l.supplier_id),
            truncateText(l.supplier_name, 22),
            l.supplier_sku,
            formatCurrency(l.supply_cost),
            l.is_preferred ? "YES" : "no",
            std::to_string(l.lead_time_days)
        });
    }
    tbl.render(os);
}

void renderLowStockTable(std::ostream& os, const std::vector<LowStockAlert>& alerts, const ConsoleTheme& theme) {
    if (alerts.empty()) {
        os << theme.green("All active products are above reorder levels.") << "\n";
        return;
    }
    TableFormatter tbl(
        {"ID", "SKU", "Product", "Category", "Stock", "Reorder", "Deficit", "Preferred Supplier", "Supply Cost"},
        {true, false, false, false, true, true, true, false, true});
    for (const auto& a : alerts) {
        tbl.addRow({
            std::to_string(a.product_id),
            a.sku,
            truncateText(a.product_name, 26),
            truncateText(a.category_name, 16),
            theme.red(std::to_string(a.stock_quantity)),
            std::to_string(a.reorder_level),
            std::to_string(a.deficit),
            truncateText(a.preferred_supplier, 22),
            formatCurrency(a.preferred_supply_cost)
        });
    }
    tbl.render(os);
}

void renderReorderTable(std::ostream& os, const std::vector<ReorderRecommendation>& recs, const ConsoleTheme& theme) {
    if (recs.empty()) {
        os << "No active products available for reorder analysis.\n";
        return;
    }
    TableFormatter tbl(
        {"SKU", "Product", "Stock", "30d Sold", "Vel/day", "Days Left", "Lead(d)", "Rec Order", "Urgency"},
        {false, false, true, true, true, true, true, true, false});
    for (const auto& r : recs) {
        std::ostringstream vel;
        vel << std::fixed << std::setprecision(2) << r.avg_daily_velocity;
        std::string urg = (r.urgency == "OUT_OF_STOCK" || r.urgency == "REORDER_NOW")
                              ? theme.red(r.urgency)
                              : (r.urgency == "WATCH") ? theme.yellow(r.urgency) : theme.green(r.urgency);
        tbl.addRow({
            r.sku,
            truncateText(r.product_name, 26),
            std::to_string(r.stock_quantity),
            std::to_string(r.units_sold_30d),
            vel.str(),
            r.estimated_days_left >= 999 ? "999+" : std::to_string(r.estimated_days_left),
            std::to_string(r.lead_time_days),
            std::to_string(r.recommended_order_qty),
            urg
        });
    }
    tbl.render(os);
}

void renderSaleReceipt(std::ostream& os, const SaleRecord& sale, const ConsoleTheme& theme) {
    os << "\n" << theme.bold("=== StockForge Sale Receipt ===") << "\n";
    os << "Receipt #  : " << sale.receipt_number << " (Sale ID: " << sale.sale_id << ")\n";
    os << "Date       : " << sale.sale_date << "\n";
    os << "Cashier    : " << sale.cashier_username << "\n";
    os << "Customer   : " << sale.customer_name << "\n";
    os << "Payment    : " << sale.payment_method << "   Status: " << sale.status << "\n";

    TableFormatter tbl({"SKU", "Product", "Qty", "Unit Price", "Line Total"}, {false, false, true, true, true});
    for (const auto& item : sale.items) {
        tbl.addRow({
            item.sku,
            truncateText(item.product_name, 28),
            std::to_string(item.quantity),
            formatCurrency(item.unit_price),
            formatCurrency(item.line_total)
        });
    }
    tbl.render(os);
    os << theme.bold("TOTAL AMOUNT: " + formatCurrency(sale.total_amount)) << "\n";
}

void renderSalesHistory(std::ostream& os, const std::vector<SaleRecord>& sales) {
    if (sales.empty()) {
        os << "No sales recorded.\n";
        return;
    }
    TableFormatter tbl(
        {"Sale ID", "Receipt #", "Date", "Customer", "Cashier", "Method", "Total", "Status"},
        {true, false, false, false, false, false, true, false});
    for (const auto& s : sales) {
        tbl.addRow({
            std::to_string(s.sale_id),
            s.receipt_number,
            s.sale_date,
            truncateText(s.customer_name, 18),
            s.cashier_username,
            s.payment_method,
            formatCurrency(s.total_amount),
            s.status
        });
    }
    tbl.render(os);
}

void renderPurchaseHistory(std::ostream& os, const std::vector<PurchaseRecord>& purchases) {
    if (purchases.empty()) {
        os << "No purchase orders recorded.\n";
        return;
    }
    TableFormatter tbl(
        {"PO ID", "Invoice #", "Date", "Supplier", "Buyer", "Total Cost", "Status"},
        {true, false, false, false, false, true, false});
    for (const auto& p : purchases) {
        tbl.addRow({
            std::to_string(p.purchase_id),
            p.invoice_number,
            p.purchase_date,
            truncateText(p.supplier_name, 22),
            p.buyer_username,
            formatCurrency(p.total_cost),
            p.status
        });
    }
    tbl.render(os);
}

void renderFullReport(std::ostream& os,
                      const InventoryValuation& valuation,
                      const SalesSummaryReport& summary,
                      const std::vector<CategoryRevenueReport>& by_category,
                      const std::vector<TopProductReport>& top_products,
                      const std::vector<DailySalesReport>& daily,
                      const std::vector<SupplierSpendReport>& supplier_spend,
                      const ConsoleTheme& theme) {
    os << "\n" << theme.bold(theme.cyan("=== StockForge Executive Analytics Report ===")) << "\n\n";

    TableFormatter kpi({"Metric", "Value"}, {false, true});
    kpi.addRow({"Active SKUs", std::to_string(valuation.active_skus)});
    kpi.addRow({"Total Inventory Units", std::to_string(valuation.total_units)});
    kpi.addRow({"Inventory Cost Valuation", formatCurrency(valuation.total_cost_value)});
    kpi.addRow({"Inventory Retail Valuation", formatCurrency(valuation.total_retail_value)});
    kpi.addRow({"Potential Stock Margin", formatCurrency(valuation.potential_margin)});
    kpi.addRow({"Low-Stock SKUs", std::to_string(valuation.low_stock_count)});
    kpi.addRow({"Completed Sales", std::to_string(summary.total_transactions)});
    kpi.addRow({"Total Units Sold", std::to_string(summary.total_units_sold)});
    kpi.addRow({"Gross Sales Revenue", formatCurrency(summary.gross_revenue)});
    kpi.addRow({"Estimated COGS", formatCurrency(summary.estimated_cogs)});
    kpi.addRow({"Estimated Gross Profit", formatCurrency(summary.estimated_profit)});
    std::ostringstream margin_oss;
    margin_oss << std::fixed << std::setprecision(2) << summary.margin_percent << "%";
    kpi.addRow({"Gross Margin %", margin_oss.str()});
    kpi.render(os);

    os << "\n" << theme.bold("--- Revenue by Category (SQL JOIN + GROUP BY) ---") << "\n";
    TableFormatter cat_tbl({"ID", "Category", "Active SKUs", "Units Sold", "Revenue"}, {true, false, true, true, true});
    for (const auto& c : by_category) {
        cat_tbl.addRow({
            std::to_string(c.category_id),
            c.category_name,
            std::to_string(c.product_count),
            std::to_string(c.units_sold),
            formatCurrency(c.revenue)
        });
    }
    cat_tbl.render(os);

    os << "\n" << theme.bold("--- Top Selling Products ---") << "\n";
    TableFormatter top_tbl({"SKU", "Product", "Category", "Units", "Revenue", "Profit"}, {false, false, false, true, true, true});
    for (const auto& t : top_products) {
        top_tbl.addRow({
            t.sku,
            truncateText(t.product_name, 26),
            truncateText(t.category_name, 16),
            std::to_string(t.units_sold),
            formatCurrency(t.revenue),
            formatCurrency(t.profit)
        });
    }
    top_tbl.render(os);

    os << "\n" << theme.bold("--- Daily Sales Trend (View: v_daily_sales_summary) ---") << "\n";
    TableFormatter day_tbl({"Date", "Orders", "Units", "Revenue", "COGS", "Profit"}, {false, true, true, true, true, true});
    for (const auto& d : daily) {
        day_tbl.addRow({
            d.sale_day,
            std::to_string(d.transaction_count),
            std::to_string(d.total_units_sold),
            formatCurrency(d.gross_revenue),
            formatCurrency(d.estimated_cogs),
            formatCurrency(d.estimated_profit)
        });
    }
    day_tbl.render(os);

    os << "\n" << theme.bold("--- Supplier Procurement Spend ---") << "\n";
    TableFormatter sup_tbl({"ID", "Supplier", "Orders", "Units Supplied", "Total Spend"}, {true, false, true, true, true});
    for (const auto& s : supplier_spend) {
        sup_tbl.addRow({
            std::to_string(s.supplier_id),
            truncateText(s.supplier_name, 26),
            std::to_string(s.purchase_orders),
            std::to_string(s.total_units_supplied),
            formatCurrency(s.total_spend)
        });
    }
    sup_tbl.render(os);
}

}  // namespace stockforge
