-- ============================================================================
-- StockForge - DBMS Showcase Queries
-- Demonstrates Joins, Indexes, Aggregations, Subqueries & ACID Transactions
-- ============================================================================

USE stockforge;

-- 1. One-to-Many Join: Products with their Categories & Margin Calculation
SELECT
    p.product_id,
    p.sku,
    p.name AS product_name,
    c.name AS category_name,
    p.stock_quantity,
    p.unit_price,
    p.cost_price,
    ROUND(p.unit_price - p.cost_price, 2) AS unit_margin
FROM products p
INNER JOIN categories c ON p.category_id = c.category_id
WHERE p.is_active = TRUE
ORDER BY c.name, p.name;

-- 2. Many-to-Many Join: Products with Multiple Suppliers (product_suppliers bridge)
SELECT
    p.sku,
    p.name AS product_name,
    COUNT(ps.supplier_id) AS supplier_count,
    GROUP_CONCAT(
        CONCAT(s.name, ' ($', ps.supply_cost, IF(ps.is_preferred, ', PREFERRED', ''), ')')
        ORDER BY ps.is_preferred DESC, ps.supply_cost ASC
        SEPARATOR ' | '
    ) AS suppliers
FROM products p
INNER JOIN product_suppliers ps ON p.product_id = ps.product_id
INNER JOIN suppliers s ON ps.supplier_id = s.supplier_id
GROUP BY p.product_id, p.sku, p.name
HAVING supplier_count >= 1
ORDER BY supplier_count DESC, p.name;

-- 3. Low-Stock Alert Join with Preferred Supplier Recommendation
SELECT * FROM v_low_stock_products;

-- 4. Aggregate Sales Revenue & Profit by Category
SELECT
    c.name AS category_name,
    COUNT(DISTINCT s.sale_id) AS orders_containing_category,
    COALESCE(SUM(si.quantity), 0) AS units_sold,
    COALESCE(SUM(si.line_total), 0.00) AS total_revenue,
    COALESCE(SUM(si.line_total) - SUM(si.quantity * p.cost_price), 0.00) AS gross_profit
FROM categories c
LEFT JOIN products p ON c.category_id = p.category_id
LEFT JOIN sale_items si ON p.product_id = si.product_id
LEFT JOIN sales s ON si.sale_id = s.sale_id AND s.status = 'completed'
GROUP BY c.category_id, c.name
ORDER BY total_revenue DESC;

-- 5. Indexed Search Plan Inspection
EXPLAIN SELECT product_id, sku, name, stock_quantity
FROM products
WHERE name LIKE 'Arabica%';

-- 6. ACID Sale Transaction Pattern (with Row-Level Locking)
-- START TRANSACTION;
-- SELECT stock_quantity, unit_price FROM products WHERE product_id = 1 FOR UPDATE;
-- INSERT INTO sales (receipt_number, user_id, customer_name, payment_method, total_amount, status)
-- VALUES ('RCP-MANUAL-001', 3, 'Walk-in Customer', 'cash', 29.00, 'completed');
-- INSERT INTO sale_items (sale_id, product_id, quantity, unit_price)
-- VALUES (LAST_INSERT_ID(), 1, 2, 14.50);
-- UPDATE products SET stock_quantity = stock_quantity - 2
-- WHERE product_id = 1 AND stock_quantity >= 2;
-- COMMIT;
