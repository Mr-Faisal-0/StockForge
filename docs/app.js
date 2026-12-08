(() => {
  const INITIAL_STATE = () => ({
    categories: [
      { id: 1, name: "Beverages" },
      { id: 2, name: "Bakery & Snacks" },
      { id: 3, name: "Dairy & Chilled" },
      { id: 4, name: "Pantry Staples" },
      { id: 5, name: "Electronics" },
      { id: 6, name: "Stationery" }
    ],
    suppliers: [
      { id: 1, name: "Roast & Leaf Wholesale", lead: 2 },
      { id: 2, name: "FreshHarvest Dairy Co.", lead: 1 },
      { id: 3, name: "Metro Pantry Distributors", lead: 3 },
      { id: 4, name: "VoltEdge Accessories", lead: 4 },
      { id: 5, name: "PaperCraft Supplies", lead: 3 }
    ],
    products: [
      { id: 1,  sku: "BEV-001", name: "Arabica Espresso Beans 500g",  categoryId: 1, price: 14.50, cost:  9.20, stock: 32, reorder: 10 },
      { id: 2,  sku: "BEV-002", name: "Matcha Green Tea Tin 100g",    categoryId: 1, price: 18.00, cost: 11.50, stock:  5, reorder: 10 },
      { id: 3,  sku: "BEV-003", name: "Cold Brew Bottle 330ml",       categoryId: 1, price:  3.75, cost:  2.10, stock: 48, reorder: 15 },
      { id: 4,  sku: "BAK-001", name: "Sourdough Boule Loaf",         categoryId: 2, price:  5.50, cost:  2.80, stock:  4, reorder:  8 },
      { id: 5,  sku: "BAK-002", name: "Sea Salt Kettle Chips 150g",   categoryId: 2, price:  2.99, cost:  1.45, stock: 55, reorder: 15 },
      { id: 6,  sku: "DAI-001", name: "Organic Whole Milk 1L",        categoryId: 3, price:  3.20, cost:  2.05, stock:  9, reorder: 12 },
      { id: 7,  sku: "DAI-002", name: "Greek Yogurt Plain 400g",      categoryId: 3, price:  4.40, cost:  2.60, stock: 24, reorder: 10 },
      { id: 8,  sku: "PAN-001", name: "Extra Virgin Olive Oil 750ml", categoryId: 4, price: 16.90, cost: 10.80, stock: 18, reorder:  8 },
      { id: 9,  sku: "PAN-002", name: "Basmati Aged Rice 5kg",        categoryId: 4, price: 12.50, cost:  8.10, stock:  7, reorder: 10 },
      { id: 10, sku: "ELC-001", name: "Braided USB-C Cable 2m",       categoryId: 5, price: 11.99, cost:  5.40, stock: 40, reorder: 12 },
      { id: 11, sku: "ELC-002", name: "20W GaN Fast Wall Charger",    categoryId: 5, price: 22.50, cost: 12.00, stock:  3, reorder:  8 },
      { id: 12, sku: "STN-001", name: "Hardcover Dotted Notebook A5", categoryId: 6, price:  9.50, cost:  4.30, stock: 27, reorder: 10 }
    ],
    productSuppliers: [
      { productId: 1,  supplierId: 1, supSku: "RL-ARB-500", cost:  9.20, preferred: true },
      { productId: 1,  supplierId: 3, supSku: "MP-COF-500", cost:  9.85, preferred: false },
      { productId: 2,  supplierId: 1, supSku: "RL-MAT-100", cost: 11.50, preferred: true },
      { productId: 3,  supplierId: 1, supSku: "RL-CB-330",  cost:  2.10, preferred: true },
      { productId: 4,  supplierId: 3, supSku: "MP-SRD-01",  cost:  2.80, preferred: true },
      { productId: 5,  supplierId: 3, supSku: "MP-CHP-150", cost:  1.45, preferred: true },
      { productId: 5,  supplierId: 1, supSku: "RL-SNK-150", cost:  1.60, preferred: false },
      { productId: 6,  supplierId: 2, supSku: "FH-MLK-1L",  cost:  2.05, preferred: true },
      { productId: 7,  supplierId: 2, supSku: "FH-YOG-400", cost:  2.60, preferred: true },
      { productId: 8,  supplierId: 3, supSku: "MP-OIL-750", cost: 10.80, preferred: true },
      { productId: 9,  supplierId: 3, supSku: "MP-RIC-5K",  cost:  8.10, preferred: true },
      { productId: 10, supplierId: 4, supSku: "VE-USBC-2M", cost:  5.40, preferred: true },
      { productId: 11, supplierId: 4, supSku: "VE-GAN-20W", cost: 12.00, preferred: true },
      { productId: 12, supplierId: 5, supSku: "PC-NB-A5",   cost:  4.30, preferred: true },
      { productId: 12, supplierId: 3, supSku: "MP-STN-A5",  cost:  4.75, preferred: false }
    ],
    sales: [
      { id: 1, receipt: "RCP-2026-0001", date: "2026-12-02", customer: "Ananya Sharma",   method: "upi",  status: "completed", items: [{ productId: 1, qty: 2, price: 14.50 }, { productId: 2, qty: 1, price: 18.00 }] },
      { id: 2, receipt: "RCP-2026-0002", date: "2026-12-04", customer: "Karan Malhotra",  method: "card", status: "completed", items: [{ productId: 10, qty: 2, price: 11.99 }, { productId: 11, qty: 1, price: 22.50 }, { productId: 5, qty: 4, price: 2.99 }] },
      { id: 3, receipt: "RCP-2026-0003", date: "2026-12-06", customer: "Walk-in Customer",method: "cash", status: "completed", items: [{ productId: 6, qty: 3, price: 3.20 }, { productId: 7, qty: 3, price: 4.40 }, { productId: 8, qty: 1, price: 16.90 }] },
      { id: 4, receipt: "RCP-2026-0004", date: "2026-12-07", customer: "Meera Iyer",      method: "upi",  status: "completed", items: [{ productId: 9, qty: 2, price: 12.50 }, { productId: 12, qty: 2, price: 9.50 }, { productId: 3, qty: 2, price: 3.75 }] }
    ],
    basket: [{ productId: 1, qty: 2 }],
    selectedProductId: 1
  });

  const SCHEMA_TABLES = [
    { name: "users", rel: "Auth & RBAC", cols: [["user_id", "PK AUTO_INCREMENT"], ["username", "UNIQUE VARCHAR(50)"], ["password_hash", "SHA-256 HEX"], ["role", "ENUM(admin,manager,cashier)"]] },
    { name: "categories", rel: "1:N Parent", cols: [["category_id", "PK AUTO_INCREMENT"], ["name", "UNIQUE VARCHAR(80)"], ["description", "VARCHAR(255)"]] },
    { name: "products", rel: "Core + Indexes", cols: [["product_id", "PK AUTO_INCREMENT"], ["sku", "UNIQUE VARCHAR(40)"], ["category_id", "FK -> categories"], ["unit_price / cost_price", "DECIMAL(10,2)"], ["stock_quantity", "INT CHECK >= 0"]] },
    { name: "suppliers", rel: "Vendor Master", cols: [["supplier_id", "PK AUTO_INCREMENT"], ["name", "INDEX VARCHAR(120)"], ["email", "UNIQUE VARCHAR(120)"], ["lead_time_days", "INT CHECK >= 0"]] },
    { name: "product_suppliers", rel: "M:N Bridge", cols: [["(product_id, supplier_id)", "COMPOSITE PK + FKs"], ["supplier_sku", "VARCHAR(50)"], ["supply_cost", "DECIMAL(10,2)"], ["is_preferred", "BOOLEAN"]] },
    { name: "purchases", rel: "Restock Header", cols: [["purchase_id", "PK AUTO_INCREMENT"], ["invoice_number", "UNIQUE"], ["supplier_id", "FK -> suppliers"], ["user_id", "FK -> users"], ["total_cost", "DECIMAL(12,2)"]] },
    { name: "purchase_items", rel: "3NF Lines", cols: [["purchase_item_id", "PK AUTO_INCREMENT"], ["purchase_id", "FK -> purchases"], ["product_id", "FK -> products"], ["line_total", "GENERATED STORED"]] },
    { name: "sales", rel: "POS Header", cols: [["sale_id", "PK AUTO_INCREMENT"], ["receipt_number", "UNIQUE"], ["user_id", "FK -> users"], ["payment_method", "ENUM"], ["total_amount", "DECIMAL(12,2)"]] },
    { name: "sale_items", rel: "3NF Lines", cols: [["sale_item_id", "PK AUTO_INCREMENT"], ["sale_id", "FK -> sales"], ["product_id", "FK -> products"], ["quantity", "INT CHECK > 0"], ["line_total", "GENERATED STORED"]] }
  ];

  let state = INITIAL_STATE();
  const money = (n) => "$" + Number(n).toFixed(2);
  const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", "\"": "&quot;", "'": "&#39;" }[c]));

  function getCategoryName(id) {
    const c = state.categories.find((x) => x.id === id);
    return c ? c.name : "Unknown";
  }

  function getSupplier(id) {
    return state.suppliers.find((x) => x.id === id);
  }

  function saleTotal(sale) {
    return sale.items.reduce((acc, item) => acc + item.qty * item.price, 0);
  }

  function renderKpis() {
    const totalUnits = state.products.reduce((s, p) => s + p.stock, 0);
    const retailVal = state.products.reduce((s, p) => s + p.stock * p.price, 0);
    const lowCount = state.products.filter((p) => p.stock <= p.reorder).length;
    const completedSales = state.sales.filter((s) => s.status === "completed");
    const revenue = completedSales.reduce((s, sale) => s + saleTotal(sale), 0);

    document.getElementById("kpi-grid").innerHTML = `
      <div class="kpi-card"><div class="kpi-label">Active SKUs</div><div class="kpi-value">${state.products.length}</div><div class="kpi-sub">${totalUnits} units on hand</div></div>
      <div class="kpi-card"><div class="kpi-label">Retail Inventory Value</div><div class="kpi-value">${money(retailVal)}</div><div class="kpi-sub">Across ${state.categories.length} categories</div></div>
      <div class="kpi-card"><div class="kpi-label">Low-Stock Alerts</div><div class="kpi-value" style="color:${lowCount ? "var(--danger)" : "var(--success)"}">${lowCount}</div><div class="kpi-sub">At or below reorder level</div></div>
      <div class="kpi-card"><div class="kpi-label">Completed Sales</div><div class="kpi-value">${completedSales.length}</div><div class="kpi-sub">Gross revenue ${money(revenue)}</div></div>
      <div class="kpi-card"><div class="kpi-label">Suppliers (M:N)</div><div class="kpi-value">${state.suppliers.length}</div><div class="kpi-sub">${state.productSuppliers.length} catalog links</div></div>
    `;
  }

  function populateSelects() {
    const catFilter = document.getElementById("category-filter");
    const prevCat = catFilter.value;
    catFilter.innerHTML = `<option value="all">All Categories</option>` +
      state.categories.map((c) => `<option value="${c.id}">${esc(c.name)}</option>`).join("");
    catFilter.value = prevCat || "all";

    document.getElementById("new-category").innerHTML =
      state.categories.map((c) => `<option value="${c.id}">${esc(c.name)}</option>`).join("");

    const prodOpts = state.products.map((p) => `<option value="${p.id}">${esc(p.sku)} — ${esc(p.name)} (Stock: ${p.stock})</option>`).join("");
    document.getElementById("pos-product").innerHTML = prodOpts;
    document.getElementById("po-product").innerHTML = prodOpts;
    document.getElementById("po-supplier").innerHTML =
      state.suppliers.map((s) => `<option value="${s.id}">${esc(s.name)}</option>`).join("");
  }

  function renderProducts() {
    const kw = document.getElementById("search-input").value.trim().toLowerCase();
    const cat = document.getElementById("category-filter").value;
    const filtered = state.products.filter((p) => {
      const catOk = cat === "all" || String(p.categoryId) === cat;
      const textOk = !kw || p.sku.toLowerCase().includes(kw) || p.name.toLowerCase().includes(kw);
      return catOk && textOk;
    });

    document.getElementById("products-tbody").innerHTML = filtered.map((p) => {
      const status = p.stock === 0
        ? `<span class="pill pill-out">OUT</span>`
        : p.stock <= p.reorder
          ? `<span class="pill pill-low">LOW</span>`
          : `<span class="pill pill-ok">OK</span>`;
      return `
        <tr>
          <td class="mono">${esc(p.sku)}</td>
          <td><strong>${esc(p.name)}</strong></td>
          <td>${esc(getCategoryName(p.categoryId))}</td>
          <td class="num">${money(p.price)}</td>
          <td class="num">${p.stock} <span style="color:var(--ink-muted); font-size:0.75rem;">/ ${p.reorder}</span></td>
          <td>${status}</td>
          <td><button class="btn btn-sm" data-view-suppliers="${p.id}">Suppliers</button></td>
        </tr>
      `;
    }).join("") || `<tr><td colspan="7">No matching products found.</td></tr>`;

    renderProductSuppliers(state.selectedProductId);
  }

  function renderProductSuppliers(productId) {
    const product = state.products.find((p) => p.id === productId);
    const hint = document.getElementById("supplier-detail-hint");
    const tbody = document.getElementById("product-suppliers-tbody");
    if (!product) {
      tbody.innerHTML = "";
      return;
    }
    const links = state.productSuppliers.filter((l) => l.productId === productId);
    hint.innerHTML = `Showing suppliers linked to <strong>${esc(product.sku)} — ${esc(product.name)}</strong> (${links.length} supplier${links.length === 1 ? "" : "s"}):`;
    tbody.innerHTML = links.map((l) => {
      const sup = getSupplier(l.supplierId);
      return `
        <tr>
          <td>${esc(sup ? sup.name : "Unknown")}</td>
          <td class="mono">${esc(l.supSku)}</td>
          <td class="num">${money(l.cost)}</td>
          <td class="num">${sup ? sup.lead : "-"}</td>
          <td>${l.preferred ? `<span class="pill pill-ok">PREFERRED</span>` : `<span class="pill pill-info">ALT</span>`}</td>
        </tr>
      `;
    }).join("") || `<tr><td colspan="5">No suppliers mapped to this SKU yet.</td></tr>`;
  }

  function renderBasket() {
    document.getElementById("basket-tbody").innerHTML = state.basket.map((item, idx) => {
      const p = state.products.find((x) => x.id === item.productId);
      if (!p) return "";
      return `
        <tr>
          <td>${esc(p.sku)} — ${esc(p.name)} <span style="color:var(--ink-muted);">(avail: ${p.stock})</span></td>
          <td class="num">${item.qty}</td>
          <td class="num">${money(p.price)}</td>
          <td class="num">${money(p.price * item.qty)}</td>
          <td><button type="button" class="btn btn-sm" data-remove-basket="${idx}">Remove</button></td>
        </tr>
      `;
    }).join("") || `<tr><td colspan="5">Basket is empty. Add items above.</td></tr>`;
  }

  function logTrace(steps) {
    const box = document.getElementById("acid-trace");
    box.innerHTML = steps.map((s) => `<div class="trace-step ${s.cls}">${esc(s.msg)}</div>`).join("");
  }

  function executeAcidSale(items, customer, method, label) {
    const trace = [
      { cls: "sql", msg: `[${label}] START TRANSACTION; -- InnoDB row locking enabled` }
    ];

    // Deep clone stock snapshot to demonstrate true rollback
    const stockSnapshot = new Map(state.products.map((p) => [p.id, p.stock]));
    const receipt = "RCP-" + String(Date.now()).slice(-6);
    let total = 0;
    let rolledBack = false;

    // Sort deterministically by productId to avoid deadlocks
    const mergedMap = new Map();
    for (const it of items) {
      mergedMap.set(it.productId, (mergedMap.get(it.productId) || 0) + it.qty);
    }
    const sorted = Array.from(mergedMap.entries()).sort((a, b) => a[0] - b[0]);

    for (const [productId, reqQty] of sorted) {
      const prod = state.products.find((p) => p.id === productId);
      if (!prod) {
        trace.push({ cls: "err", msg: `ERROR: Product #${productId} missing -> ROLLBACK;` });
        rolledBack = true;
        break;
      }
      trace.push({ cls: "sql", msg: `SELECT stock_quantity, unit_price FROM products WHERE product_id = ${prod.id} FOR UPDATE; -- avail=${prod.stock}, req=${reqQty}` });
      if (prod.stock < reqQty) {
        trace.push({ cls: "err", msg: `InsufficientStockException: ${prod.sku} (${prod.name}) has stock=${prod.stock}, requested=${reqQty}` });
        trace.push({ cls: "err", msg: `ROLLBACK; -- Restoring all provisional writes to pre-transaction snapshot` });
        rolledBack = true;
        break;
      }
      total += prod.price * reqQty;
    }

    if (rolledBack) {
      // Restore snapshot explicitly (proving zero partial writes)
      state.products.forEach((p) => { p.stock = stockSnapshot.get(p.id); });
      trace.push({ cls: "ok", msg: `VERIFIED: Zero partial stock changes and zero orphan rows in \`sales\` / \`sale_items\`.` });
      logTrace(trace);
      return false;
    }

    trace.push({ cls: "sql", msg: `INSERT INTO sales (receipt_number, user_id, customer_name, payment_method, total_amount) VALUES ('${receipt}', 3, '${customer}', '${method}', ${total.toFixed(2)});` });
    const saleItems = [];
    for (const [productId, reqQty] of sorted) {
      const prod = state.products.find((p) => p.id === productId);
      trace.push({ cls: "sql", msg: `INSERT INTO sale_items (sale_id, product_id, quantity, unit_price) VALUES (LAST_INSERT_ID(), ${prod.id}, ${reqQty}, ${prod.price.toFixed(2)});` });
      trace.push({ cls: "sql", msg: `UPDATE products SET stock_quantity = stock_quantity - ${reqQty} WHERE product_id = ${prod.id} AND stock_quantity >= ${reqQty};` });
      prod.stock -= reqQty;
      saleItems.push({ productId: prod.id, qty: reqQty, price: prod.price });
    }

    state.sales.unshift({
      id: state.sales.length + 1,
      receipt,
      date: new Date().toISOString().slice(0, 10),
      customer,
      method,
      status: "completed",
      items: saleItems
    });
    trace.push({ cls: "ok", msg: `COMMIT; -- Sale ${receipt} persisted (${money(total)}) and stock updated atomically.` });
    logTrace(trace);
    return true;
  }

  function renderSalesHistory() {
    document.getElementById("sales-history-tbody").innerHTML = state.sales.map((s) => {
      const pill = s.status === "completed" ? `<span class="pill pill-ok">completed</span>` : `<span class="pill pill-out">voided</span>`;
      const action = s.status === "completed"
        ? `<button class="btn btn-sm" data-void-sale="${s.id}">Void (Restore Stock)</button>`
        : `<span style="color:var(--ink-muted); font-size:0.78rem;">Reversed</span>`;
      return `
        <tr>
          <td class="mono">${esc(s.receipt)}</td>
          <td>${esc(s.date)}</td>
          <td>${esc(s.customer)}</td>
          <td class="mono">${esc(s.method)}</td>
          <td class="num">${money(saleTotal(s))}</td>
          <td>${pill}</td>
          <td>${action}</td>
        </tr>
      `;
    }).join("");
  }

  function renderReports() {
    const alerts = state.products
      .filter((p) => p.stock <= p.reorder)
      .sort((a, b) => (b.reorder - b.stock) - (a.reorder - a.stock));

    document.getElementById("low-stock-tbody").innerHTML = alerts.map((p) => {
      const pref = state.productSuppliers.find((l) => l.productId === p.id && l.preferred);
      const sup = pref ? getSupplier(pref.supplierId) : null;
      return `
        <tr>
          <td class="mono">${esc(p.sku)}</td>
          <td>${esc(p.name)}</td>
          <td class="num" style="color:var(--danger); font-weight:700;">${p.stock}</td>
          <td class="num">${p.reorder}</td>
          <td class="num">${p.reorder - p.stock}</td>
          <td>${esc(sup ? sup.name : "Unassigned")}</td>
        </tr>
      `;
    }).join("") || `<tr><td colspan="6">All products are above reorder levels.</td></tr>`;

    // Category revenue rollup
    const catRev = state.categories.map((c) => {
      let rev = 0;
      for (const s of state.sales) {
        if (s.status !== "completed") continue;
        for (const it of s.items) {
          const p = state.products.find((x) => x.id === it.productId);
          if (p && p.categoryId === c.id) rev += it.qty * it.price;
        }
      }
      return { name: c.name, rev };
    }).sort((a, b) => b.rev - a.rev);

    const maxRev = Math.max(1, ...catRev.map((x) => x.rev));
    document.getElementById("category-bars").innerHTML = catRev.map((c) => `
      <div class="bar-row">
        <div class="bar-meta"><span>${esc(c.name)}</span><strong>${money(c.rev)}</strong></div>
        <div class="bar-track"><div class="bar-fill" style="width:${((c.rev / maxRev) * 100).toFixed(1)}%"></div></div>
      </div>
    `).join("");

    // Reorder advisor
    document.getElementById("reorder-tbody").innerHTML = state.products.map((p) => {
      let sold = 0;
      for (const s of state.sales) {
        if (s.status !== "completed") continue;
        for (const it of s.items) {
          if (it.productId === p.id) sold += it.qty;
        }
      }
      const pref = state.productSuppliers.find((l) => l.productId === p.id && l.preferred);
      const lead = pref && getSupplier(pref.supplierId) ? getSupplier(pref.supplierId).lead : 3;
      const target = Math.max(p.reorder * 2, Math.ceil((sold / 30) * (lead + 14)));
      const recQty = Math.max(0, target - p.stock);
      const badge = p.stock === 0
        ? `<span class="pill pill-out">OUT_OF_STOCK</span>`
        : p.stock <= p.reorder
          ? `<span class="pill pill-low">REORDER_NOW</span>`
          : `<span class="pill pill-ok">HEALTHY</span>`;
      return `
        <tr>
          <td class="mono">${esc(p.sku)}</td>
          <td>${esc(p.name)}</td>
          <td class="num">${p.stock}</td>
          <td class="num">${sold}</td>
          <td class="num">${lead}</td>
          <td class="num">${recQty}</td>
          <td>${badge}</td>
        </tr>
      `;
    }).join("");
  }

  function renderSchema() {
    document.getElementById("schema-grid").innerHTML = SCHEMA_TABLES.map((t) => `
      <div class="schema-card">
        <h4><span class="mono">${esc(t.name)}</span><span class="pill pill-info">${esc(t.rel)}</span></h4>
        <ul class="col-list">
          ${t.cols.map(([c, desc]) => `<li><span class="mono">${esc(c)}</span><span style="color:var(--ink-muted);">${esc(desc)}</span></li>`).join("")}
        </ul>
      </div>
    `).join("");
  }

  function refreshAll() {
    renderKpis();
    populateSelects();
    renderProducts();
    renderBasket();
    renderSalesHistory();
    renderReports();
  }

  // Tab switching
  document.querySelectorAll(".tab-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      document.querySelectorAll(".tab-btn").forEach((b) => b.classList.remove("active"));
      document.querySelectorAll(".tab-panel").forEach((p) => p.classList.remove("active"));
      btn.classList.add("active");
      document.getElementById("tab-" + btn.dataset.tab).classList.add("active");
    });
  });

  document.getElementById("search-input").addEventListener("input", renderProducts);
  document.getElementById("category-filter").addEventListener("change", renderProducts);

  document.getElementById("products-tbody").addEventListener("click", (e) => {
    const btn = e.target.closest("[data-view-suppliers]");
    if (!btn) return;
    state.selectedProductId = Number(btn.dataset.viewSuppliers);
    renderProductSuppliers(state.selectedProductId);
  });

  document.getElementById("add-product-form").addEventListener("submit", (e) => {
    e.preventDefault();
    const sku = document.getElementById("new-sku").value.trim().toUpperCase();
    const name = document.getElementById("new-name").value.trim();
    const categoryId = Number(document.getElementById("new-category").value);
    const price = Number(document.getElementById("new-price").value);
    const cost = Number(document.getElementById("new-cost").value);
    const stock = Number(document.getElementById("new-stock").value);
    const reorder = Number(document.getElementById("new-reorder").value);
    if (!sku || !name) return;
    const nextId = Math.max(0, ...state.products.map((p) => p.id)) + 1;
    state.products.push({ id: nextId, sku, name, categoryId, price, cost, stock, reorder });
    e.target.reset();
    document.getElementById("new-reorder").value = "10";
    refreshAll();
  });

  document.getElementById("btn-add-basket").addEventListener("click", () => {
    const productId = Number(document.getElementById("pos-product").value);
    const qty = Math.max(1, Number(document.getElementById("pos-qty").value) || 1);
    const existing = state.basket.find((b) => b.productId === productId);
    if (existing) existing.qty += qty;
    else state.basket.push({ productId, qty });
    renderBasket();
  });

  document.getElementById("basket-tbody").addEventListener("click", (e) => {
    const btn = e.target.closest("[data-remove-basket]");
    if (!btn) return;
    state.basket.splice(Number(btn.dataset.removeBasket), 1);
    renderBasket();
  });

  document.getElementById("btn-commit-sale").addEventListener("click", () => {
    if (!state.basket.length) {
      logTrace([{ cls: "err", msg: "Basket is empty. Add at least one product first." }]);
      return;
    }
    const customer = document.getElementById("pos-customer").value.trim() || "Walk-in Customer";
    const method = document.getElementById("pos-payment").value;
    if (executeAcidSale(state.basket, customer, method, "POS-CHECKOUT")) {
      state.basket = [];
    }
    refreshAll();
  });

  document.getElementById("btn-trigger-rollback").addEventListener("click", () => {
    const p1 = state.products[0];
    const p2 = state.products[1];
    executeAcidSale(
      [{ productId: p1.id, qty: 1 }, { productId: p2.id, qty: p2.stock + 100 }],
      "ACID Rollback Probe",
      "cash",
      "ACID-ROLLBACK-DEMO"
    );
    refreshAll();
  });

  document.getElementById("restock-form").addEventListener("submit", (e) => {
    e.preventDefault();
    const productId = Number(document.getElementById("po-product").value);
    const supplierId = Number(document.getElementById("po-supplier").value);
    const qty = Math.max(1, Number(document.getElementById("po-qty").value) || 1);
    const cost = Math.max(0, Number(document.getElementById("po-cost").value) || 0);
    const prod = state.products.find((p) => p.id === productId);
    const sup = getSupplier(supplierId);
    if (!prod || !sup) return;
    prod.stock += qty;
    prod.cost = cost;
    logTrace([
      { cls: "sql", msg: `[PURCHASE-RESTOCK] START TRANSACTION;` },
      { cls: "sql", msg: `INSERT INTO purchases (invoice_number, supplier_id, user_id, total_cost, status) VALUES ('PO-${String(Date.now()).slice(-6)}', ${sup.id}, 2, ${(qty * cost).toFixed(2)}, 'received');` },
      { cls: "sql", msg: `INSERT INTO purchase_items (purchase_id, product_id, quantity, unit_cost) VALUES (LAST_INSERT_ID(), ${prod.id}, ${qty}, ${cost.toFixed(2)});` },
      { cls: "sql", msg: `UPDATE products SET stock_quantity = stock_quantity + ${qty}, cost_price = ${cost.toFixed(2)} WHERE product_id = ${prod.id};` },
      { cls: "ok", msg: `COMMIT; -- Restocked +${qty} units of ${prod.sku} from ${sup.name}.` }
    ]);
    refreshAll();
  });

  document.getElementById("sales-history-tbody").addEventListener("click", (e) => {
    const btn = e.target.closest("[data-void-sale]");
    if (!btn) return;
    const saleId = Number(btn.dataset.voidSale);
    const sale = state.sales.find((s) => s.id === saleId && s.status === "completed");
    if (!sale) return;
    const steps = [{ cls: "sql", msg: `[VOID-SALE] START TRANSACTION;` }];
    for (const it of sale.items) {
      const prod = state.products.find((p) => p.id === it.productId);
      if (prod) {
        prod.stock += it.qty;
        steps.push({ cls: "sql", msg: `UPDATE products SET stock_quantity = stock_quantity + ${it.qty} WHERE product_id = ${prod.id};` });
      }
    }
    sale.status = "voided";
    steps.push({ cls: "sql", msg: `UPDATE sales SET status = 'voided' WHERE sale_id = ${sale.id};` });
    steps.push({ cls: "ok", msg: `COMMIT; -- Receipt ${sale.receipt} voided and inventory restored atomically.` });
    logTrace(steps);
    refreshAll();
  });

  document.getElementById("btn-reset-db").addEventListener("click", () => {
    state = INITIAL_STATE();
    logTrace([{ cls: "ok", msg: "Sandbox state reset to initial 12-product / 4-sale StockForge seed dataset." }]);
    refreshAll();
  });

  renderSchema();
  refreshAll();
})();
