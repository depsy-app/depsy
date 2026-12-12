PRAGMA journal_mode=WAL;
PRAGMA foreign_keys=ON;
CREATE TABLE tenants(id INTEGER PRIMARY KEY, slug TEXT NOT NULL UNIQUE CHECK(slug NOT GLOB '*[^a-z0-9-]*' AND slug<>'assets'),
 name TEXT NOT NULL, short_name TEXT NOT NULL, html_lang TEXT NOT NULL DEFAULT 'es',
 currency_symbol TEXT NOT NULL DEFAULT '$', whatsapp_number TEXT NOT NULL);
CREATE TABLE categories(id INTEGER PRIMARY KEY, tenant_id INTEGER NOT NULL REFERENCES tenants, label TEXT NOT NULL, sort_order INTEGER NOT NULL DEFAULT 0);
CREATE TABLE products(id INTEGER PRIMARY KEY, tenant_id INTEGER NOT NULL REFERENCES tenants, category_id INTEGER REFERENCES categories,
 name TEXT NOT NULL, price_cents INTEGER NOT NULL CHECK(price_cents>=0), original_price_cents INTEGER,
 on_sale INTEGER NOT NULL DEFAULT 0, image_hash TEXT, image_ready INTEGER NOT NULL DEFAULT 0,
 available INTEGER NOT NULL DEFAULT 1, sort_order INTEGER NOT NULL DEFAULT 0);
CREATE TABLE build_queue(tenant_id INTEGER PRIMARY KEY REFERENCES tenants);
CREATE TRIGGER t_ins AFTER INSERT ON tenants BEGIN INSERT OR IGNORE INTO build_queue VALUES(new.id); END;
CREATE TRIGGER t_upd AFTER UPDATE ON tenants BEGIN INSERT OR IGNORE INTO build_queue VALUES(new.id); END;
CREATE TRIGGER p_ins AFTER INSERT ON products BEGIN INSERT OR IGNORE INTO build_queue VALUES(new.tenant_id); END;
CREATE TRIGGER p_upd AFTER UPDATE ON products BEGIN INSERT OR IGNORE INTO build_queue VALUES(new.tenant_id); END;
CREATE TRIGGER p_del AFTER DELETE ON products BEGIN INSERT OR IGNORE INTO build_queue VALUES(old.tenant_id); END;
CREATE TRIGGER c_upd AFTER UPDATE ON categories BEGIN INSERT OR IGNORE INTO build_queue VALUES(new.tenant_id); END;
