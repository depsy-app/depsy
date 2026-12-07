#include <httplib.h>
#include <ctime>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <zlib.h>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>

using json = nlohmann::json;

namespace {
static std::string read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open " + path);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// windowBits 15 + 16 => gzip wrapper
static std::string gzip(const std::string& in) {
    z_stream zs{};
    if (deflateInit2(&zs, Z_BEST_COMPRESSION, Z_DEFLATED, 15 + 16, 8,
                     Z_DEFAULT_STRATEGY) != Z_OK)
        throw std::runtime_error("deflateInit2 failed");

    zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(in.data()));
    zs.avail_in = static_cast<uInt>(in.size());

    std::string out;
    char buf[16384];
    int rc;
    do {
        zs.next_out = reinterpret_cast<Bytef*>(buf);
        zs.avail_out = sizeof buf;
        rc = deflate(&zs, Z_FINISH);
        out.append(buf, sizeof buf - zs.avail_out);
    } while (rc == Z_OK);

    deflateEnd(&zs);
    if (rc != Z_STREAM_END) throw std::runtime_error("deflate failed");
    return out;
}
} // namespace



int main(int argc, char** argv) {
    const std::string index_path = argc > 1 ? argv[1] : "public/index.html";
    const int port = argc > 2 ? std::atoi(argv[2]) : 8080;

    // compress once at startup, serve from memory
    const std::string index_gz = gzip(read_file(index_path));
    httplib::Server svr;
    svr.set_keep_alive_timeout(0);
    svr.set_keep_alive_max_count(0);
    enum class Method : size_t { Get, Post, Count };
    using Handler = std::function<void(const httplib::Request&, httplib::Response&)>;

    struct RouteHandlers {
        std::array<Handler, static_cast<size_t>(Method::Count)> methods;
        Handler& operator[](Method m) {
            return methods[static_cast<size_t>(m)];
        }
    };

    std::unordered_map<std::string, RouteHandlers> handlers;

   // Inicialización:
    handlers["/"] = {{{
    [&](const httplib::Request&, httplib::Response& res) {
        res.set_header("Content-Encoding", "gzip");
        res.set_header("Vary", "Accept-Encoding");
        res.set_content(index_gz, "text/html; charset=utf-8");
        std::cout << "/ CONTENT LENGHT: " << res.content_length_ << "\n";
    },
    [](const httplib::Request& req, httplib::Response& res) {
                // allow_exceptions=false -> returns "discarded" value on bad JSON
                 json j = json::parse(req.body, nullptr, false);
                 if (j.is_discarded()) {
                     res.status = 400;
                     res.set_content(R"({"error":"invalid json"})", "application/json");
                     return;
                 }
                 std::cout << j.dump() << "\n";
                 res.status = 204;
    }
    }}};

    // Acceso limpio y con tipado fuerte:
    svr.Get("/", handlers["/"][Method::Get]);
    svr.Post("/", handlers["/"][Method::Post]);

    std::cerr << "listening on http://0.0.0.0:" << port << "\n";
    if (!svr.listen("0.0.0.0", port)) {
        std::cerr << "listen failed\n";
        return 1;
}
}
