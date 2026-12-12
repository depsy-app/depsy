#!/bin/sh
# Entorno local en ./.dev (borrar la carpeta para empezar de cero). Ctrl+C detiene todo.
set -e
cd "$(dirname "$0")"
export APP_ROOT="$PWD/.dev" INSECURE=1 LANG=C.UTF-8
GUILE=$(command -v guile3.0 || command -v guile)
export GUILE_LOAD_PATH="$PWD/vendor/guile"
"$GUILE" -c "(use-modules (sqlite3))" || { echo "No carga sqlite3 (dnf install sqlite-devel)"; exit 1; }
xmake f -y -m debug && xmake build -y admin
mkdir -p "$APP_ROOT/db" "$APP_ROOT/raw" "$APP_ROOT/dist"
cp template.html cart.js "$APP_ROOT/"
if [ ! -f "$APP_ROOT/db/app.db" ]; then
  sqlite3 "$APP_ROOT/db/app.db" < schema.sql
  sqlite3 "$APP_ROOT/db/app.db" < auth.sql
  sqlite3 "$APP_ROOT/db/app.db" "INSERT INTO tenants(slug,name,short_name,whatsapp_number) VALUES('demo','Demo','Demo','5490000000000')"
  echo clavesegura1 | build/bin/admin adduser demo demo@local.test
fi
sed "s#/var/app#$APP_ROOT#; s#server.port = 80\$#server.port = 8080\nserver.bind = \"127.0.0.1\"#" lighttpd.conf > "$APP_ROOT/lighttpd.conf"
trap 'kill 0' INT TERM EXIT
build/bin/admin &
"$GUILE" --no-auto-compile -s images.scm &
"$GUILE" --no-auto-compile -s build.scm &
echo "Admin:    http://localhost:8080/demo/admin  (demo@local.test / clavesegura1)"
echo "Catalogo: http://localhost:8080/demo/"
lighttpd -D -f "$APP_ROOT/lighttpd.conf"
