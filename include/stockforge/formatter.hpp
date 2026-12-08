#pragma once

#include "stockforge/models.hpp"

#include <iosfwd>
#include <string>
#include <vector>

namespace stockforge {

/**
 * @brief Lightweight formatted terminal table & reporting renderer.
 */
class TableFormatter {
public:
    explicit TableFormatter(std::vector<std::string> headers,
                            std::vector<bool> right_align = {});

    void addRow(std::vector<std::string> cells);
    void render(std::ostream& os) const;

private:
    std::vector<std::string> headers_;
    std::vector<bool> right_align_;
    std::vector<std::vector<std::string>> rows_;
};

std::string formatCurrency(double amount);
std::string truncateText(const std::string& text, std::size_t max_len);

class ConsoleTheme {
public:
    explicit ConsoleTheme(bool enabled = true) : enabled_(enabled) {}

    std::string bold(const std::string& s) const;
    std::string cyan(const std::string& s) const;
    std::string green(const std::string& s) const;
    std::string yellow(const std::string& s) const;
    std::string red(const std::string& s) const;
    std::string dim(const std::string& s) const;

private:
    bool enabled_;
};

void renderProductsTable(std::ostream& os, const std::vector<Product>& products, const ConsoleTheme& theme);
void renderCategoriesTable(std::ostream& os, const std::vector<Category>& categories);
void renderSuppliersTable(std::ostream& os, const std::vector<Supplier>& suppliers);
void renderProductSupplierLinks(std::ostream& os, const std::vector<ProductSupplierLink>& links);
void renderLowStockTable(std::ostream& os, const std::vector<LowStockAlert>& alerts, const ConsoleTheme& theme);
void renderReorderTable(std::ostream& os, const std::vector<ReorderRecommendation>& recs, const ConsoleTheme& theme);
void renderSaleReceipt(std::ostream& os, const SaleRecord& sale, const ConsoleTheme& theme);
void renderSalesHistory(std::ostream& os, const std::vector<SaleRecord>& sales);
void renderPurchaseHistory(std::ostream& os, const std::vector<PurchaseRecord>& purchases);
void renderFullReport(std::ostream& os,
                      const InventoryValuation& valuation,
                      const SalesSummaryReport& summary,
                      const std::vector<CategoryRevenueReport>& by_category,
                      const std::vector<TopProductReport>& top_products,
                      const std::vector<DailySalesReport>& daily,
                      const std::vector<SupplierSpendReport>& supplier_spend,
                      const ConsoleTheme& theme);

}  // namespace stockforge
