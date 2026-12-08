# StockForge

**Manage Inventory. Master Your Business.**

[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus)](https://isocpp.org/)
[![MySQL](https://img.shields.io/badge/MySQL-Connector%2FC%2B%2B%20X%20DevAPI-4479A1?style=flat-square&logo=mysql&logoColor=white)](https://dev.mysql.com/)
[![CMake](https://img.shields.io/badge/Build-CMake%203.20%2B-064F8C?style=flat-square&logo=cmake)](https://cmake.org/)
[![GoogleTest](https://img.shields.io/badge/Tests-GoogleTest%2015%2F15%20Passing-2EA44F?style=flat-square)](tests/)
[![GitHub Pages](https://img.shields.io/badge/Live%20Sandbox-GitHub%20Pages-059669?style=flat-square)](https://mr-faisal-0.github.io/StockForge/)

> **Live Interactive DBMS & Inventory Sandbox:** [https://mr-faisal-0.github.io/StockForge/](https://mr-faisal-0.github.io/StockForge/)

---

## Problem Statement

Small shops often struggle with tracking products, stock availability, suppliers, and sales. Manual inventory tracking quickly leads to inaccurate stock records, stockouts of popular items, and unnecessary duplicate purchases.

**StockForge** is a C++17 retail inventory and database management system powered by MySQL (InnoDB + MySQL Connector/C++ X DevAPI) that enforces relational integrity, normalized schema design, indexed fast search, aggregate reporting, and ACID-compliant sales and restock transactions.

---

## Key Features

| Feature | Implementation |
|---|---|
| **Product Management** | Full CRUD (`createProduct`, `getById`, `getBySku`, `updateProduct`, `adjustStock`, soft archive & hard delete) |
| **Category Management** | Normalized categories with `ON DELETE RESTRICT` foreign keys and category revenue rollup |
| **Stock Tracking** | Real-time quantity updates inside `FOR UPDATE` row-locked InnoDB transactions |
| **Sales Management (POS)** | Multi-item checkout with automatic line-total computation, receipt codes, and atomic sale voiding |
| **Supplier Management** | Vendor records with lead times and **Many-to-Many** `product_suppliers` catalog + preferred supplier flagging |
| **Low-Stock Alerts** | `v_low_stock_products` view highlighting items at or below `reorder_level` with preferred supplier & supply cost |
| **Reorder Advisor** | 30-day sales velocity analysis computing estimated days of stock left and recommended order quantity |
| **Sales & Financial Reports** | Executive KPI valuation, revenue by category, top-selling products, daily P&L summary (`v_daily_sales_summary`), and supplier spend |
| **Product Search** | Fast indexed search across `sku`, `name`, and `description` with optional category filtering |
| **Transaction History** | Complete normalized audit trail across `sales`, `sale_items`, `purchases`, and `purchase_items` |

---

## DBMS Concepts Implementation

| Concept | Practical Implementation in StockForge |
|---|---|
| **Primary Key** | Auto-increment surrogate PKs (`product_id`, `supplier_id`, `sale_id`, etc.) + composite PK `(product_id, supplier_id)` in `product_suppliers` |
| **Foreign Key** | Referential integrity across all 9 tables (`fk_products_category`, `fk_ps_product`, `fk_ps_supplier`, `fk_si_sale`, `fk_si_product`, etc.) |
| **One-to-Many (1:N)** | `categories` (1) → `products` (N); `sales` (1) → `sale_items` (N); `purchases` (1) → `purchase_items` (N) |
| **Many-to-Many (M:N)** | `products` ↔ `product_suppliers` ↔ `suppliers` storing vendor-specific `supplier_sku`, `supply_cost`, and `is_preferred` |
| **Normalization (3NF)** | Eliminates repeating groups and transitive dependencies by separating users, categories, products, suppliers, headers, and line items |
| **SQL Joins** | `INNER JOIN` and `LEFT JOIN` across product-category, product-supplier, low-stock alerts, and sales/COGS reporting views |
| **Indexing** | Unique indexes on `sku`, `username`, `email`, `receipt_number`; B-tree indexes on `products(name)`, `products(stock_quantity, reorder_level)`, `sales(sale_date)`; `FULLTEXT` index on `(name, description)` |
| **Transactions & ACID** | RAII `TransactionGuard` + `SELECT ... FOR UPDATE` deterministic row locking; automatic `ROLLBACK` on insufficient stock or constraint failures |

---

## Database Schema (9 Normalized Tables + 3 Reporting Views)

```mermaid
erDiagram
    users ||--o{ sales : "processes"
    users ||--o{ purchases : "records"
    categories ||--o{ products : "organizes (1:N)"
    products ||--o{ product_suppliers : "sourced via"
    suppliers ||--o{ product_suppliers : "supplies (M:N)"
    suppliers ||--o{ purchases : "fulfills"
    purchases ||--o{ purchase_items : "contains"
    products ||--o{ purchase_items : "restocked by"
    sales ||--o{ sale_items : "contains"
    products ||--o{ sale_items : "sold in"
```

### Included Tables & Views (`sql/schema.sql`)
- `users`, `categories`, `products`, `suppliers`, `product_suppliers`, `purchases`, `purchase_items`, `sales`, `sale_items`
- Reporting Views: `v_low_stock_products`, `v_product_supplier_catalog`, `v_daily_sales_summary`

---

## ACID Sale Transaction Flow

When StockForge processes a sale via `TransactionService::recordSale` (and showcased live via `stockforge demo-acid`):

1. **Begin Transaction** (`TransactionGuard` starts an InnoDB transaction; any unhandled throw triggers automatic `ROLLBACK`).
2. **Verify & Lock Stock**: Products are locked in ascending `product_id` order via `SELECT ... FOR UPDATE` to prevent race conditions and deadlocks, verifying `is_active = TRUE` and `stock_quantity >= requested_quantity`.
3. **Create Sale Header**: Insert a single row in `sales` with total computed server-side from locked catalog prices.
4. **Insert Sale Line Items & Deduct Stock**: Insert normalized rows in `sale_items` and decrement `products.stock_quantity` with a guarded `WHERE stock_quantity >= ?` update.
5. **Commit or Rollback**: `COMMIT` persists all writes atomically. If any item fails validation or stock checks (even after earlier line items were processed), `ROLLBACK` leaves zero partial stock changes and zero orphan sale rows.

---

## Technology Stack

| Layer | Technology |
|---|---|
| **Language** | C++17 |
| **Database** | MySQL (InnoDB, UTF8MB4) |
| **DB Connector** | MySQL Connector/C++ (`mysql::concpp` X DevAPI) |
| **UI** | Interactive Console Menu + Scriptable CLI (+ Interactive GitHub Pages Sandbox) |
| **Build System** | CMake 3.20+ |
| **Testing** | GoogleTest (Unit + Live MySQL Integration Tests) |

---

## Quick Start (macOS / Linux)

### 1. Prerequisites
On macOS with Homebrew:
```bash
brew install cmake mysql mysql-connector-c++ googletest openssl@3
brew services start mysql
```
*(Ensure the MySQL X Plugin is active on port `33060` — enabled by default in MySQL 8+/9+.)*

### 2. Build & Run Tests
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
ctest --test-dir build --output-on-failure
```
*(Integration tests execute against an isolated `stockforge_test` database and drop it on teardown.)*

### 3. Initialize & Seed Database
Using the C++ binary directly:
```bash
./build/stockforge init-db
./build/stockforge seed
```
Or using the shell helper:
```bash
./scripts/setup_db.sh
```

### 4. Run Interactive Console UI or CLI Commands
Start the interactive menu-driven console app:
```bash
./build/stockforge
```
*(Seeded demo credentials: `admin / admin123`, `manager / manager123`, `cashier / cashier123`)*

Or run direct CLI commands:
```bash
./build/stockforge status
./build/stockforge list-products
./build/stockforge search Espresso
./build/stockforge low-stock
./build/stockforge reorder-advisor
./build/stockforge report
./build/stockforge demo-acid
./build/stockforge sell 3 upi 1:2,3:1 "Walk-in Customer"
./build/stockforge purchase 2 1 2:10:11.25 "Weekly Matcha restock"
./build/stockforge export-csv catalog.csv
```

Connection options can also be passed via flags (`--host`, `--port`, `--user`, `--password`, `--db`, `--no-ssl`) or environment variables (`STOCKFORGE_DB_HOST`, `STOCKFORGE_DB_PORT`, `STOCKFORGE_DB_USER`, `STOCKFORGE_DB_PASSWORD`, `STOCKFORGE_DB_NAME`, `STOCKFORGE_DB_SSL`).

---

## Database Backup & Restore

### Automated Scripts
Create a consistent, non-blocking InnoDB snapshot (`--single-transaction --set-gtid-purged=OFF`):
```bash
./scripts/backup_db.sh
# Creates backups/stockforge_YYYYMMDD_HHMMSS.sql (or pass a custom path)
```

Restore from any backup file:
```bash
./scripts/restore_db.sh backups/stockforge_20261208_190000.sql
```

### Manual `mysqldump` / `mysql` Commands
```bash
# Backup
mysqldump -h 127.0.0.1 -P 3306 -u root --single-transaction --set-gtid-purged=OFF \
  --routines --triggers --events --databases stockforge > stockforge_backup.sql

# Restore
mysql -h 127.0.0.1 -P 3306 -u root < stockforge_backup.sql
```

---

## Project Structure

```text
StockForge/
├── CMakeLists.txt
├── LICENSE
├── README.md
├── docs/                       # GitHub Pages interactive showcase & ACID sandbox
│   ├── index.html
│   ├── styles.css
│   └── app.js
├── include/stockforge/
│   ├── cli.hpp
│   ├── config.hpp
│   ├── crypto.hpp
│   ├── database.hpp
│   ├── formatter.hpp
│   ├── models.hpp
│   └── repositories.hpp
├── src/
│   ├── cli.cpp
│   ├── config.cpp
│   ├── crypto.cpp
│   ├── database.cpp
│   ├── formatter.cpp
│   ├── main.cpp
│   └── repositories.cpp
├── sql/
│   ├── schema.sql              # 9 normalized tables, indexes, constraints & 3 views
│   ├── seed.sql                # Realistic retail inventory dataset
│   └── sample_queries.sql      # Curated DBMS showcase queries
├── scripts/
│   ├── setup_db.sh
│   ├── backup_db.sh
│   └── restore_db.sh
└── tests/
    ├── test_unit.cpp
    └── test_integration_mysql.cpp
```

---

## CV-Ready Project Description

> **StockForge – Retail Inventory & Database Management System**
> Built a C++ inventory management application integrated with MySQL to manage products, suppliers, stock levels, and sales transactions. Designed a relational database with normalized tables, foreign-key relationships, SQL joins, indexes, and ACID-compliant transactions to maintain data integrity and consistency.
