# DEPSY

DEPSY is a self-hosted, multi-tenant catalog platform for small businesses. Merchants manage products and categories through a tenant-scoped admin page, while visitors get a static, generated catalog and build an order for WhatsApp.

The current working MVP includes product management, image processing, static catalog generation, and WhatsApp checkout.

## Current features

- Tenants (`/SLUG/`) with an isolated admin panel at `/SLUG/admin`
- Email/password administration with HTTP-only, SameSite sessions and CSRF protection
- Product creation, editing, availability, categories, sale prices, and deletion
- JPG, PNG, and HEIC image uploads
- Automatic thumbnail and full-size AVIF generation
- Static HTML and compressed asset generation
- Catalog search, category filters, sorting, and local-storage cart
- WhatsApp order links
- SQLite data and build queue

## Architecture

1. `lighttpd` serves generated files from `.dev/dist` in development and `/var/app/dist` in production.
2. `admin.cpp` provides the tenant admin API and writes product data and uploaded images.
3. `build.scm` reads the SQLite database and generates static tenant catalogs.
4. `images.scm` watches `/raw/{tenant}` and creates thumbnail/full AVIF images with libvips.
5. `lighttpd.conf` proxies `/SLUG/admin` requests to the C++ admin service on port 8081.
6. `cart.js` runs entirely in the browser and opens a preformatted WhatsApp URL.

The plain-text UML sources are in [`DIAGRAMAS/`](DIAGRAMAS/). The corresponding architecture and usage diagrams are also stored in that directory.

## Local development

Run the complete local environment with:

```sh
sh dev.sh
```

This script creates `.dev/`, builds the C++ admin binary, initializes SQLite with a demo tenant and user, and starts:

- Admin: `http://localhost:8080/demo/admin`
- Catalog: `http://localhost:8080/demo/`
- Demo login: `demo@local.test`
- Demo password: `clavesegura1`

The script keeps the processes in the foreground; press Ctrl+C to stop them. Remove `.dev/` to recreate the local database and demo data from scratch.

### Required local tools

`dev.sh` requires:

- `xmake`
- A C++17 compiler
- `sqlite3`
- Guile 3.0 with the SQLite module
- `lighttpd`
- `libvips`/`vips` with AVIF support
- `inotifywait`
- `brotli`
- OpenSSL and libcrypt development libraries

## Manual setup

The production layout is documented in [`LEEME.md`](LEEME.md). The systemd units are provided for the admin, catalog builder, and image worker:

- `catalogo-admin.service`
- `catalogo-build.service`
- `catalogo-images.service`

The database layout is defined in [`schema.sql`](schema.sql), and admin tables are in [`auth.sql`](auth.sql).

## Repository layout

```text
admin.cpp              C++ tenant admin server
schema.sql             Tenant, product, category, and build queue schema
auth.sql               Admin users and sessions schema
build.scm              Static catalog generator
images.scm             Image resize and AVIF worker
template.html          Catalog page template and styles
cart.js                Filters, sorting, and WhatsApp cart
lighttpd.conf          Web routing and compression configuration
dev.sh                 Local development launcher
xmake.lua              Xmake configuration
DIAGRAMAS/             UML and architecture diagrams
src/main.cpp           Legacy standalone server experiment; not used by dev.sh
Makefile               Alternate direct build for admin.cpp
```

## Project status

This is an MVP; it is not a complete hosted commerce system. Account deletion, retention processing, backups, audits, and several governance and legal requirements are still documented as planned or to be defined.

Before changing deletion, retention, authentication, schema, or billing behavior, follow [`PRIVACY.md`](PRIVACY.md) and [`GOVERNANCE.md`](GOVERNANCE.md).

## Contributing

External contributions are not currently accepted. Day-to-day changes require a pull request and approval from the other founder. Significant privacy, security, authentication, schema, billing, or deletion changes require both founders' approval.

## License

This project is licensed under the [GNU Affero General Public License v3.0](LICENSE).
