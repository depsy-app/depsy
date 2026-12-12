# Instalar
Paquetes: lighttpd, guile-3.0, libvips-tools (con AVIF/HEIC), inotify-tools, brotli, sqlite3.

    useradd -r catalogo
    mkdir -p /var/app/{db,raw,dist}
    cp -r *.scm cart.js template.html vendor /var/app/
    sqlite3 /var/app/db/app.db < schema.sql
    chown -R catalogo: /var/app
    cp lighttpd.conf /etc/lighttpd/
    cp *.service /etc/systemd/system/
    systemctl daemon-reload && systemctl enable --now catalogo-images catalogo-build lighttpd

Alta de prueba (como usuario catalogo): INSERT en tenants y products; foto en
/var/app/raw/{slug}/{product_id}.jpg (subir como .tmp y renombrar).

Contrato del admin: INSERT producto, escribir /var/app/raw/{slug}/.tmp-{id}.jpg y renombrar a {id}.jpg.

## Admin
Paquetes: g++ xmake libsqlite3-dev libssl-dev libcrypt-dev. Requiere HTTPS en lighttpd (cookie Secure).

    xmake && install build/bin/admin /var/app/ && sqlite3 /var/app/db/app.db < auth.sql
    cp catalogo-admin.service /etc/systemd/system/ && systemctl daemon-reload && systemctl enable --now catalogo-admin
    echo 'CLAVE' | sudo -u catalogo /var/app/admin adduser SLUG EMAIL

Entrar en https://dominio/SLUG/admin
