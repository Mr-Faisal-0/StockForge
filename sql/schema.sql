-- ============================================================================
-- StockForge - Retail Inventory & Database Management System
-- Tagline: Manage Inventory. Master Your Business.
-- Normalized 3NF Relational Schema for MySQL 8+ (InnoDB / UTF8MB4)
-- ============================================================================

CREATE DATABASE IF NOT EXISTS stockforge
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE stockforge;

-- Drop views first if re-initializing
DROP VIEW IF EXISTS v_daily_sales_summary;
DROP VIEW IF EXISTS v_product_supplier_catalog;
DROP VIEW IF EXISTS v_low_stock_products;

-- Drop tables in reverse foreign-key dependency order
DROP TABLE IF EXISTS sale_items;
DROP TABLE IF EXISTS sales;
DROP TABLE IF EXISTS purchase_items;
DROP TABLE IF EXISTS purchases;
DROP TABLE IF EXISTS product_suppliers;
DROP TABLE IF EXISTS products;
DROP TABLE IF EXISTS suppliers;
DROP TABLE IF EXISTS categories;
DROP TABLE IF EXISTS users;

-- 1. Users (Staff / Cashiers / Managers / Admins)
CREATE TABLE users (
    user_id       INT AUTO_INCREMENT PRIMARY KEY,
    username      VARCHAR(50)  NOT NULL,
    full_name     VARCHAR(100) NOT NULL,
    email         VARCHAR(120) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    role          ENUM('admin', 'manager', 'cashier') NOT NULL DEFAULT 'cashier',
    is_active     BOOLEAN      NOT NULL DEFAULT TRUE,
    created_at    TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at    TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT uq_users_username UNIQUE (username),
    CONSTRAINT uq_users_email    UNIQUE (email)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 2. Categories (One-to-Many parent of products)
CREATE TABLE categories (
    category_id INT AUTO_INCREMENT PRIMARY KEY,
    name        VARCHAR(80)  NOT NULL,
    description VARCHAR(255) NULL,
    created_at  TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT uq_categories_name UNIQUE (name)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 3. Products (Core Inventory Catalog)
CREATE TABLE products (
    product_id     INT AUTO_INCREMENT PRIMARY KEY,
    sku            VARCHAR(40)    NOT NULL,
    name           VARCHAR(120)   NOT NULL,
    description    TEXT           NULL,
    category_id    INT            NOT NULL,
    unit_price     DECIMAL(10, 2) NOT NULL,
    cost_price     DECIMAL(10, 2) NOT NULL,
    stock_quantity INT            NOT NULL DEFAULT 0,
    reorder_level  INT            NOT NULL DEFAULT 10,
    is_active      BOOLEAN        NOT NULL DEFAULT TRUE,
    created_at     TIMESTAMP      NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at     TIMESTAMP      NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT uq_products_sku        UNIQUE (sku),
    CONSTRAINT fk_products_category   FOREIGN KEY (category_id)
        REFERENCES categories (category_id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT,
    CONSTRAINT chk_products_unit_price CHECK (unit_price >= 0.00),
    CONSTRAINT chk_products_cost_price CHECK (cost_price >= 0.00),
    CONSTRAINT chk_products_stock      CHECK (stock_quantity >= 0),
    CONSTRAINT chk_products_reorder    CHECK (reorder_level >= 0),
    INDEX idx_products_name          (name),
    INDEX idx_products_category      (category_id),
    INDEX idx_products_stock_reorder (stock_quantity, reorder_level),
    FULLTEXT INDEX ftx_products_search (name, description)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 4. Suppliers (Vendors supplying inventory)
CREATE TABLE suppliers (
    supplier_id    INT AUTO_INCREMENT PRIMARY KEY,
    name           VARCHAR(120) NOT NULL,
    contact_person VARCHAR(100) NULL,
    phone          VARCHAR(30)  NULL,
    email          VARCHAR(120) NOT NULL,
    address        VARCHAR(255) NULL,
    lead_time_days INT          NOT NULL DEFAULT 3,
    created_at     TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT uq_suppliers_email    UNIQUE (email),
    CONSTRAINT chk_suppliers_lead    CHECK (lead_time_days >= 0),
    INDEX idx_suppliers_name (name)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Product-Suppliers (Many-to-Many bridge between products and suppliers)
CREATE TABLE product_suppliers (
    product_id   INT            NOT NULL,
    supplier_id  INT            NOT NULL,
    supplier_sku VARCHAR(50)    NULL,
    supply_cost  DECIMAL(10, 2) NOT NULL,
    is_preferred BOOLEAN        NOT NULL DEFAULT FALSE,
    created_at   TIMESTAMP      NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (product_id, supplier_id),
    CONSTRAINT fk_ps_product FOREIGN KEY (product_id)
        REFERENCES products (product_id)
        ON UPDATE CASCADE
        ON DELETE CASCADE,
    CONSTRAINT fk_ps_supplier FOREIGN KEY (supplier_id)
        REFERENCES suppliers (supplier_id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT,
    CONSTRAINT chk_ps_supply_cost CHECK (supply_cost >= 0.00),
    INDEX idx_ps_supplier (supplier_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 6. Purchases (Supplier restocking headers)
CREATE TABLE purchases (
    purchase_id    INT AUTO_INCREMENT PRIMARY KEY,
    invoice_number VARCHAR(50)    NOT NULL,
    supplier_id    INT            NOT NULL,
    user_id        INT            NOT NULL,
    purchase_date  DATETIME       NOT NULL DEFAULT CURRENT_TIMESTAMP,
    total_cost     DECIMAL(12, 2) NOT NULL DEFAULT 0.00,
    status         ENUM('pending', 'received', 'cancelled') NOT NULL DEFAULT 'received',
    notes          VARCHAR(255)   NULL,
    CONSTRAINT uq_purchases_invoice  UNIQUE (invoice_number),
    CONSTRAINT fk_purchases_supplier FOREIGN KEY (supplier_id)
        REFERENCES suppliers (supplier_id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT,
    CONSTRAINT fk_purchases_user FOREIGN KEY (user_id)
        REFERENCES users (user_id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT,
    CONSTRAINT chk_purchases_total CHECK (total_cost >= 0.00),
    INDEX idx_purchases_supplier (supplier_id),
    INDEX idx_purchases_date     (purchase_date)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 7. Purchase Items (Normalized line items for purchases)
CREATE TABLE purchase_items (
    purchase_item_id INT AUTO_INCREMENT PRIMARY KEY,
    purchase_id      INT            NOT NULL,
    product_id       INT            NOT NULL,
    quantity         INT            NOT NULL,
    unit_cost        DECIMAL(10, 2) NOT NULL,
    line_total       DECIMAL(12, 2) GENERATED ALWAYS AS (quantity * unit_cost) STORED,
    CONSTRAINT uq_pi_purchase_product UNIQUE (purchase_id, product_id),
    CONSTRAINT fk_pi_purchase FOREIGN KEY (purchase_id)
        REFERENCES purchases (purchase_id)
        ON UPDATE CASCADE
        ON DELETE CASCADE,
    CONSTRAINT fk_pi_product FOREIGN KEY (product_id)
        REFERENCES products (product_id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT,
    CONSTRAINT chk_pi_quantity  CHECK (quantity > 0),
    CONSTRAINT chk_pi_unit_cost CHECK (unit_cost >= 0.00),
    INDEX idx_pi_product (product_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 8. Sales (Customer sales transaction headers)
CREATE TABLE sales (
    sale_id        INT AUTO_INCREMENT PRIMARY KEY,
    receipt_number VARCHAR(50)    NOT NULL,
    user_id        INT            NOT NULL,
    customer_name  VARCHAR(100)   NOT NULL DEFAULT 'Walk-in Customer',
    payment_method ENUM('cash', 'card', 'upi', 'bank_transfer') NOT NULL DEFAULT 'cash',
    sale_date      DATETIME       NOT NULL DEFAULT CURRENT_TIMESTAMP,
    total_amount   DECIMAL(12, 2) NOT NULL DEFAULT 0.00,
    status         ENUM('completed', 'voided', 'refunded') NOT NULL DEFAULT 'completed',
    CONSTRAINT uq_sales_receipt UNIQUE (receipt_number),
    CONSTRAINT fk_sales_user FOREIGN KEY (user_id)
        REFERENCES users (user_id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT,
    CONSTRAINT chk_sales_total CHECK (total_amount >= 0.00),
    INDEX idx_sales_date (sale_date),
    INDEX idx_sales_user (user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 9. Sale Items (Normalized line items for sales)
CREATE TABLE sale_items (
    sale_item_id INT AUTO_INCREMENT PRIMARY KEY,
    sale_id      INT            NOT NULL,
    product_id   INT            NOT NULL,
    quantity     INT            NOT NULL,
    unit_price   DECIMAL(10, 2) NOT NULL,
    line_total   DECIMAL(12, 2) GENERATED ALWAYS AS (quantity * unit_price) STORED,
    CONSTRAINT uq_si_sale_product UNIQUE (sale_id, product_id),
    CONSTRAINT fk_si_sale FOREIGN KEY (sale_id)
        REFERENCES sales (sale_id)
        ON UPDATE CASCADE
        ON DELETE CASCADE,
    CONSTRAINT fk_si_product FOREIGN KEY (product_id)
        REFERENCES products (product_id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT,
    CONSTRAINT chk_si_quantity   CHECK (quantity > 0),
    CONSTRAINT chk_si_unit_price CHECK (unit_price >= 0.00),
    INDEX idx_si_product (product_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ============================================================================
-- Reporting Views (SQL Joins & Aggregations)
-- ============================================================================

CREATE VIEW v_low_stock_products AS
SELECT
    p.product_id,
    p.sku,
    p.name AS product_name,
    c.name AS category_name,
    p.stock_quantity,
    p.reorder_level,
    (p.reorder_level - p.stock_quantity) AS deficit,
    s.name AS preferred_supplier,
    ps.supply_cost AS preferred_supply_cost
FROM products p
INNER JOIN categories c ON p.category_id = c.category_id
LEFT JOIN product_suppliers ps ON p.product_id = ps.product_id AND ps.is_preferred = TRUE
LEFT JOIN suppliers s ON ps.supplier_id = s.supplier_id
WHERE p.is_active = TRUE
  AND p.stock_quantity <= p.reorder_level
ORDER BY deficit DESC, p.stock_quantity ASC;

CREATE VIEW v_product_supplier_catalog AS
SELECT
    p.product_id,
    p.sku,
    p.name AS product_name,
    c.name AS category_name,
    p.stock_quantity,
    p.unit_price,
    s.supplier_id,
    s.name AS supplier_name,
    ps.supplier_sku,
    ps.supply_cost,
    ps.is_preferred,
    s.lead_time_days
FROM products p
INNER JOIN categories c ON p.category_id = c.category_id
INNER JOIN product_suppliers ps ON p.product_id = ps.product_id
INNER JOIN suppliers s ON ps.supplier_id = s.supplier_id;

CREATE VIEW v_daily_sales_summary AS
SELECT
    DATE(s.sale_date) AS sale_day,
    COUNT(DISTINCT s.sale_id) AS transaction_count,
    COALESCE(SUM(si.quantity), 0) AS total_units_sold,
    COALESCE(SUM(si.line_total), 0.00) AS gross_revenue,
    COALESCE(SUM(si.quantity * p.cost_price), 0.00) AS estimated_cogs,
    COALESCE(SUM(si.line_total) - SUM(si.quantity * p.cost_price), 0.00) AS estimated_profit
FROM sales s
INNER JOIN sale_items si ON s.sale_id = si.sale_id
INNER JOIN products p ON si.product_id = p.product_id
WHERE s.status = 'completed'
GROUP BY DATE(s.sale_date)
ORDER BY sale_day DESC;
