// Admin de catalogo. Uso: admin            (sirve en 127.0.0.1:8081)
//                         admin adduser SLUG EMAIL   (clave por stdin)
#include "vendor/httplib.h"
#include <crypt.h>
#include <openssl/sha.h>
#include <sqlite3.h>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <regex>
using std::string;
using Req = httplib::Request;
using Res = httplib::Response;
using Row = std::vector<string>;
static const string ROOT = std::getenv("APP_ROOT") ? std::getenv("APP_ROOT") : "/var/app";

// ---- base de datos: una conexion por llamada, siempre con parametros ----
static std::vector<Row> query(const string& sql, const Row& args = {}) {
  sqlite3* db = nullptr;
  int rc = sqlite3_open((ROOT + "/db/app.db").c_str(), &db);
  std::unique_ptr<sqlite3, int (*)(sqlite3*)> guard(db, sqlite3_close);
  if (rc != SQLITE_OK) throw std::runtime_error("no abre la base");
  sqlite3_busy_timeout(db, 5000);
  sqlite3_exec(db, "PRAGMA foreign_keys=ON", nullptr, nullptr, nullptr);
  sqlite3_stmt* st = nullptr;
  if (sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr) != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
  std::unique_ptr<sqlite3_stmt, int (*)(sqlite3_stmt*)> sg(st, sqlite3_finalize);
  for (size_t i = 0; i < args.size(); ++i) sqlite3_bind_text(st, i + 1, args[i].c_str(), -1, SQLITE_TRANSIENT);
  std::vector<Row> rows;
  while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
    Row r;
    for (int i = 0; i < sqlite3_column_count(st); ++i) {
      auto p = sqlite3_column_text(st, i);
      r.push_back(p ? reinterpret_cast<const char*>(p) : "");
    }
    rows.push_back(r);
  }
  if (rc != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
  return rows;
}

// ---- utilidades ----
static string hex(const unsigned char* p, size_t n) {
  string o; char b[3];
  for (size_t i = 0; i < n; ++i) { std::snprintf(b, 3, "%02x", p[i]); o += b; }
  return o;
}
static string token() {
  unsigned char b[32];
  std::ifstream f("/dev/urandom", std::ios::binary);
  if (!f.read(reinterpret_cast<char*>(b), sizeof b)) throw std::runtime_error("urandom");
  return hex(b, sizeof b);
}
static string sha256(const string& s) {
  unsigned char d[SHA256_DIGEST_LENGTH];
  SHA256(reinterpret_cast<const unsigned char*>(s.data()), s.size(), d);
  return hex(d, sizeof d);
}
static string hashpw(const string& pw, const string& setting) {
  auto data = std::make_unique<crypt_data>();
  const char* h = crypt_r(pw.c_str(), setting.c_str(), data.get());
  return h && h[0] != '*' ? h : "";
}
static string esc(const string& s) {
  string o;
  for (char c : s)
    if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;"; else o += c;
  return o;
}
static string field(const Req& q, const string& k) {
  return q.has_file(k) ? q.get_file_value(k).content : q.get_param_value(k);
}
// "12", "12,5", "12.50" -> centavos; vacio si es invalido
static string cents(const string& s) {
  std::smatch m;
  if (!std::regex_match(s, m, std::regex(R"((\d{1,9})(?:[.,](\d{1,2}))?)"))) return "";
  string d = m[2].str(); d.resize(2, '0');
  return std::to_string(std::stoll(m[1].str()) * 100 + std::stoi(d));
}
static string money(const string& c) {
  if (c.empty()) return "";
  long long n = std::stoll(c); char b[32];
  std::snprintf(b, sizeof b, "%lld,%02lld", n / 100, n % 100);
  return b;
}
static string image_ext(const string& d) {
  if (d.rfind("\xFF\xD8\xFF", 0) == 0) return "jpg";
  if (d.rfind("\x89PNG", 0) == 0) return "png";
  if (d.size() > 12 && d.compare(4, 4, "ftyp") == 0) {
    string b = d.substr(8, 4);
    if (b == "heic" || b == "heix" || b == "mif1") return "heic";
  }
  return "";
}

// ---- vistas ----
static void page(Res& r, const string& body, int status = 200) {
  r.status = status;
  r.set_content("<!DOCTYPE html><html lang=es><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Admin</title><style>:root{color-scheme:light dark}body{font:16px system-ui;max-width:40rem;margin:auto;padding:1rem}"
    "input,select,button{font:inherit;padding:.5rem;margin:.2rem 0;max-width:100%}label{display:block}details{border-bottom:1px solid #8886;padding:.5rem 0}</style>"
    + body, "text/html; charset=utf-8");
}
static string input(const string& label, const string& name, const string& value = "", const string& extra = "") {
  return "<label>" + label + " <input name=" + name + " value=\"" + esc(value) + "\" " + extra + "></label>";
}

struct Session { string slug, tenant, csrf, base; };

static string form(const Session& s, const string& action, const string& inner, const string& attrs = "") {
  return "<form method=post action=" + s.base + "/" + action + " " + attrs + "><input type=hidden name=csrf value=" + s.csrf + ">" + inner + "</form>";
}
// p: id,name,price,original,category,available,image_ready   (vacio = producto nuevo)
static string product_form(const Session& s, const std::vector<Row>& cats, const Row& p) {
  string opts = "<option value=''>Sin categoría</option>";
  for (auto& c : cats) opts += "<option value=" + c[0] + (c[0] == p[4] ? " selected" : "") + ">" + esc(c[1]) + "</option>";
  return form(s, "producto", "<input type=hidden name=id value=\"" + p[0] + "\">"
    + input("Nombre", "name", p[1], "required maxlength=120")
    + input("Precio", "price", money(p[2]), "required inputmode=decimal")
    + input("Precio anterior (oferta)", "original", money(p[3]), "inputmode=decimal")
    + "<label>Categoría <select name=category>" + opts + "</select></label>"
    + "<label><input type=checkbox name=available " + (p[5] == "1" ? "checked" : "") + "> Disponible</label>"
    + "<label>Foto <input type=file name=photo accept='image/jpeg,image/png,image/heic'></label><button>Guardar</button>",
    "enctype=multipart/form-data");
}
static void home(const Session& s, Res& r) {
  auto cats = query("SELECT id,label FROM categories WHERE tenant_id=? ORDER BY sort_order,label", {s.tenant});
  string h = "<h1>Productos</h1><details><summary>➕ Nuevo producto</summary>" + product_form(s, cats, {"", "", "", "", "", "1", "0"}) + "</details>";
  for (auto& p : query("SELECT id,name,price_cents,original_price_cents,category_id,available,image_ready FROM products WHERE tenant_id=? ORDER BY name", {s.tenant}))
    h += "<details><summary>" + esc(p[1]) + " — " + money(p[2]) + (p[5] == "1" ? "" : " (oculto)") + (p[6] == "1" ? "" : " · sin foto lista") + "</summary>"
      + product_form(s, cats, p) + form(s, "borrar", "<input type=hidden name=id value=" + p[0] + "><label><input type=checkbox required> Confirmo</label><button>Borrar</button>") + "</details>";
  h += "<h2>Categorías</h2>" + form(s, "categoria", input("Nueva", "label", "", "required maxlength=60") + "<button>Agregar</button>");
  page(r, h + form(s, "salir", "<button>Salir</button>"));
}

// ---- acciones (para agregar una: escribir funcion y sumarla a ACTIONS) ----
static void save_product(const Session& s, const Req& q, Res& r) {
  string id = field(q, "id"), name = field(q, "name"), price = cents(field(q, "price")),
         old_raw = field(q, "original"), old = cents(old_raw), photo = field(q, "photo"), ext = image_ext(photo);
  if (name.empty() || name.size() > 240 || price.empty() || (!old_raw.empty() && old.empty()))
    return page(r, "Revisá nombre y precios (sin separador de miles). Volvé atrás.", 400);
  if (!photo.empty() && ext.empty()) return page(r, "La foto debe ser JPG, PNG o HEIC.", 400);
  string sale = !old.empty() && std::stoll(old) > std::stoll(price) ? "1" : "0";
  Row a = {name, price, old, sale, field(q, "category"), s.tenant, q.has_file("available") ? "1" : "0", s.tenant};
  const string cat = "(SELECT id FROM categories WHERE id=? AND tenant_id=?)";
  std::vector<Row> res;
  if (id.empty())
    res = query("INSERT INTO products(name,price_cents,original_price_cents,on_sale,category_id,available,tenant_id) "
                "VALUES(?,?,NULLIF(?,''),?," + cat + ",?,?) RETURNING id", a);
  else {
    a.push_back(id);
    res = query("UPDATE products SET name=?,price_cents=?,original_price_cents=NULLIF(?,''),on_sale=?,category_id=" + cat +
                ",available=? WHERE tenant_id=? AND id=? RETURNING id", a);
  }
  if (res.empty()) return page(r, "Producto inexistente", 404);
  if (!photo.empty()) {
    string dir = ROOT + "/raw/" + s.slug, file = res[0][0] + "." + ext;
    std::filesystem::create_directories(dir);
    std::ofstream out(dir + "/.tmp-" + file, std::ios::binary);
    out.write(photo.data(), photo.size());
    out.close();
    if (!out) throw std::runtime_error("no se pudo guardar la foto");
    std::filesystem::rename(dir + "/.tmp-" + file, dir + "/" + file);
  }
  r.set_redirect(s.base, 303);
}
static void delete_product(const Session& s, const Req& q, Res& r) {
  query("DELETE FROM products WHERE id=? AND tenant_id=?", {field(q, "id"), s.tenant});
  r.set_redirect(s.base, 303);
}
static void add_category(const Session& s, const Req& q, Res& r) {
  if (!field(q, "label").empty()) query("INSERT INTO categories(tenant_id,label) VALUES(?,?)", {s.tenant, field(q, "label")});
  r.set_redirect(s.base, 303);
}
static void logout(const Session& s, const Req&, Res& r) {
  query("DELETE FROM admin_sessions WHERE csrf=?", {s.csrf});
  r.set_redirect(s.base, 303);
}
static const std::map<string, void (*)(const Session&, const Req&, Res&)> ACTIONS = {
  {"/producto", save_product}, {"/borrar", delete_product}, {"/categoria", add_category}, {"/salir", logout}};

static void login(const string& slug, const string& base, const Req& q, Res& r) {
  auto u = query("SELECT u.id,u.password_hash FROM admin_users u JOIN tenants t ON t.id=u.tenant_id WHERE t.slug=? AND u.email=? AND u.active=1",
                 {slug, field(q, "email")});
  if (u.empty() || hashpw(field(q, "password"), u[0][1]) != u[0][1]) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
    return page(r, "Email o clave incorrectos. Volvé atrás.", 401);
  }
  string t = token();
  query("DELETE FROM admin_sessions WHERE expires_at < unixepoch()");
  query("INSERT INTO admin_sessions VALUES(?,?,?,unixepoch()+43200)", {sha256(t), token(), u[0][0]});
  string secure = std::getenv("INSECURE") ? "" : "; Secure";
  r.set_header("Set-Cookie", "s=" + t + "; Path=" + base + "; HttpOnly; SameSite=Strict" + secure);
  r.set_redirect(base, 303);
}

static void handle(const Req& q, Res& r) {
  string slug = q.matches[1], action = q.matches[2], base = "/" + slug + "/admin", cookie = q.get_header_value("Cookie");
  r.set_header("Cache-Control", "no-store");
  if (q.method == "POST" && action == "/entrar") return login(slug, base, q, r);
  std::smatch m;
  std::vector<Row> found;
  if (std::regex_search(cookie, m, std::regex("(?:^|; )s=([0-9a-f]{64})")))
    found = query("SELECT u.tenant_id,s.csrf FROM admin_sessions s JOIN admin_users u ON u.id=s.user_id JOIN tenants t ON t.id=u.tenant_id "
                  "WHERE s.token_hash=? AND t.slug=? AND u.active=1 AND s.expires_at>unixepoch()", {sha256(m[1].str()), slug});
  if (found.empty())
    return page(r, "<h1>Ingresar</h1><form method=post action=" + base + "/entrar>" + input("Email", "email", "", "type=email required")
                + input("Clave", "password", "", "type=password required") + "<button>Entrar</button></form>", q.method == "GET" ? 200 : 401);
  Session s{slug, found[0][0], found[0][1], base};
  if (q.method == "GET") return home(s, r);
  auto it = ACTIONS.find(action);
  if (it == ACTIONS.end()) return page(r, "No existe", 404);
  if (field(q, "csrf") != s.csrf) return page(r, "Token inválido", 403);
  it->second(s, q, r);
}

int main(int argc, char** argv) {
  if (argc == 4 && string(argv[1]) == "adduser") {
    string pw;
    std::getline(std::cin, pw);
    char* salt = crypt_gensalt(nullptr, 0, nullptr, 0);
    string h = salt ? hashpw(pw, salt) : "";
    if (pw.size() < 10 || h.empty()) { std::cerr << "clave: minimo 10 caracteres\n"; return 1; }
    auto res = query("INSERT INTO admin_users(tenant_id,email,password_hash) SELECT id,?,? FROM tenants WHERE slug=? RETURNING id", {argv[3], h, argv[2]});
    if (res.empty()) { std::cerr << "no existe el comercio\n"; return 1; }
    return 0;
  }
  httplib::Server server;
  server.set_payload_max_length(20 * 1024 * 1024);
  const char* route = R"(/([a-z0-9-]+)/admin(/[a-z]*)?)";
  server.Get(route, handle);
  server.Post(route, handle);
  return server.listen("127.0.0.1", 8081) ? 0 : 1;
}
