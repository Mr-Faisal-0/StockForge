-- ============================================================================
-- StockForge - Seed Data (Realistic Retail Inventory Dataset)
-- ============================================================================

USE stockforge;

SET FOREIGN_KEY_CHECKS = 0;
TRUNCATE TABLE sale_items;
TRUNCATE TABLE sales;
TRUNCATE TABLE purchase_items;
TRUNCATE TABLE purchases;
TRUNCATE TABLE product_suppliers;
TRUNCATE TABLE products;
TRUNCATE TABLE suppliers;
TRUNCATE TABLE categories;
TRUNCATE TABLE users;
SET FOREIGN_KEY_CHECKS = 1;

-- 1. Users (SHA-256 demo hashes for admin123, manager123, cashier123)
INSERT INTO users (username, full_name, email, password_hash, role, is_active) VALUES
('admin',   'Mohammed Faisal', 'admin@stockforge.local',   '240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9', 'admin',   TRUE),
('manager', 'Aisha Khan',      'manager@stockforge.local', '866485796cfa8d7c0cf7111640205b83076433547577511d81f8030ae99ecea5', 'manager', TRUE),
('cashier', 'Rohan Verma',     'cashier@stockforge.local', 'b4c94003c562bb0d89535eca77f07284fe560fd48a7cc1ed99f0a56263d616ba', 'cashier', TRUE);

-- 2. Categories
INSERT INTO categories (name, description) VALUES
('Beverages',        'Coffee, tea, bottled juices, sparkling water, and energy drinks'),
('Bakery & Snacks',  'Artisan breads, croissants, chips, protein bars, and biscuits'),
('Dairy & Chilled',  'Milk, yogurt, butter, artisanal cheese, and cold-pressed items'),
('Pantry Staples',   'Rice, pasta, cooking oils, spices, flour, and condiments'),
('Electronics',      'USB-C cables, power banks, chargers, earphones, and adapters'),
('Stationery',       'Notebooks, pens, markers, sticky notes, and office organizers');

-- 3. Suppliers
INSERT INTO suppliers (name, contact_person, phone, email, address, lead_time_days) VALUES
('Roast & Leaf Wholesale',  'Priya Nair',     '+91-98450-11220', 'orders@roastleaf.example',     '14 Market Yard, Bengaluru',   2),
('FreshHarvest Dairy Co.',  'Vikram Patel',   '+91-98201-44556', 'supply@freshharvest.example',  '88 Dairy Estate, Anand',      1),
('Metro Pantry Distributors','Sana Siddiqui', '+91-99102-77889', 'sales@metropantry.example',    '210 Logistics Park, Mumbai',  3),
('VoltEdge Accessories',    'Arjun Mehta',    '+91-97390-33441', 'b2b@voltedge.example',         '42 Tech Hub, Hyderabad',      4),
('PaperCraft Supplies',     'Neha Kapoor',    '+91-98111-66778', 'hello@papercraft.example',     '19 Industrial Area, Delhi',   3);

-- 4. Products (with diverse stock levels including low-stock items)
INSERT INTO products (sku, name, description, category_id, unit_price, cost_price, stock_quantity, reorder_level) VALUES
('BEV-001', 'Arabica Espresso Beans 500g',  'Single-origin medium roast whole beans',          1, 14.50,  9.20, 32, 10),
('BEV-002', 'Matcha Green Tea Tin 100g',    'Ceremonial grade Japanese green tea powder',      1, 18.00, 11.50,  5, 10),
('BEV-003', 'Cold Brew Bottle 330ml',       'Ready-to-drink unsweetened cold brew coffee',     1,  3.75,  2.10, 48, 15),
('BAK-001', 'Sourdough Boule Loaf',         'Naturally leavened 24-hour fermented bread',      2,  5.50,  2.80,  4,  8),
('BAK-002', 'Sea Salt Kettle Chips 150g',   'Crisp hand-cooked potato chips with sea salt',    2,  2.99,  1.45, 55, 15),
('DAI-001', 'Organic Whole Milk 1L',        'Pasteurized A2 whole milk in glass bottle',       3,  3.20,  2.05,  9, 12),
('DAI-002', 'Greek Yogurt Plain 400g',      'Thick strained probiotic yogurt',                 3,  4.40,  2.60, 24, 10),
('PAN-001', 'Extra Virgin Olive Oil 750ml', 'Cold-pressed Mediterranean olive oil',            4, 16.90, 10.80, 18,  8),
('PAN-002', 'Basmati Aged Rice 5kg',        'Long-grain aromatic aged basmati rice',           4, 12.50,  8.10,  7, 10),
('ELC-001', 'Braided USB-C Cable 2m',       '100W PD fast-charging nylon braided cable',       5, 11.99,  5.40, 40, 12),
('ELC-002', '20W GaN Fast Wall Charger',    'Compact dual-port USB-C PD power adapter',        5, 22.50, 12.00,  3,  8),
('STN-001', 'Hardcover Dotted Notebook A5', '120gsm fountain-pen friendly dotted journal',     6,  9.50,  4.30, 27, 10);

-- 5. Product-Suppliers (Demonstrates Many-to-Many: products can have multiple suppliers)
INSERT INTO product_suppliers (product_id, supplier_id, supplier_sku, supply_cost, is_preferred) VALUES
(1,  1, 'RL-ARB-500',  9.20, TRUE),
(1,  3, 'MP-COF-500',  9.85, FALSE),
(2,  1, 'RL-MAT-100', 11.50, TRUE),
(3,  1, 'RL-CB-330',   2.10, TRUE),
(4,  3, 'MP-SRD-01',   2.80, TRUE),
(5,  3, 'MP-CHP-150',  1.45, TRUE),
(5,  1, 'RL-SNK-150',  1.60, FALSE),
(6,  2, 'FH-MLK-1L',   2.05, TRUE),
(7,  2, 'FH-YOG-400',  2.60, TRUE),
(8,  3, 'MP-OIL-750', 10.80, TRUE),
(9,  3, 'MP-RIC-5K',   8.10, TRUE),
(10, 4, 'VE-USBC-2M',  5.40, TRUE),
(11, 4, 'VE-GAN-20W', 12.00, TRUE),
(12, 5, 'PC-NB-A5',    4.30, TRUE),
(12, 3, 'MP-STN-A5',   4.75, FALSE);

-- 6. Historical Purchases
INSERT INTO purchases (invoice_number, supplier_id, user_id, purchase_date, total_cost, status, notes) VALUES
('PO-2026-0001', 1, 2, DATE_SUB(NOW(), INTERVAL 12 DAY), 408.00, 'received', 'Weekly coffee & tea restock'),
('PO-2026-0002', 4, 1, DATE_SUB(NOW(), INTERVAL 9 DAY),  336.00, 'received', 'Electronics accessory replenishment'),
('PO-2026-0003', 3, 2, DATE_SUB(NOW(), INTERVAL 5 DAY),  281.40, 'received', 'Pantry & snack restock');

INSERT INTO purchase_items (purchase_id, product_id, quantity, unit_cost) VALUES
(1, 1, 25,  9.20),
(1, 2, 10, 11.50),
(1, 3, 30,  2.10),
(2, 10, 40, 5.40),
(2, 11, 10, 12.00),
(3, 5, 60,  1.45),
(3, 8, 12, 10.80),
(3, 9,  8,  8.10);

-- 7. Historical Sales
INSERT INTO sales (receipt_number, user_id, customer_name, payment_method, sale_date, total_amount, status) VALUES
('RCP-2026-0001', 3, 'Ananya Sharma',   'upi',  DATE_SUB(NOW(), INTERVAL 6 DAY), 47.00, 'completed'),
('RCP-2026-0002', 3, 'Karan Malhotra',  'card', DATE_SUB(NOW(), INTERVAL 4 DAY), 58.44, 'completed'),
('RCP-2026-0003', 2, 'Walk-in Customer','cash', DATE_SUB(NOW(), INTERVAL 2 DAY), 39.70, 'completed'),
('RCP-2026-0004', 3, 'Meera Iyer',      'upi',  DATE_SUB(NOW(), INTERVAL 1 DAY), 51.50, 'completed');

INSERT INTO sale_items (sale_id, product_id, quantity, unit_price) VALUES
(1, 1, 2, 14.50),
(1, 2, 1, 18.00),
(2, 10, 2, 11.99),
(2, 11, 1, 22.50),
(2, 5, 4,  2.99),
(3, 6, 3,  3.20),
(3, 7, 3,  4.40),
(3, 8, 1, 16.90),
(4, 9, 2, 12.50),
(4, 12, 2, 9.50),
(4, 3, 2,  3.75);
