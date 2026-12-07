#!/usr/bin/env sh

docker run --rm -v "$PWD":/src -w /src alpine:latest sh -c '
  apk add --no-cache build-base meson ninja mbedtls-dev mbedtls-static linux-headers &&
  meson setup build \
    --buildtype=minsize \
    --default-library=static \
    -Dbuild_static=true \
    -Dwith_mbedtls=true \
    -Dwith_pcre2=disabled \
    -Dwith_zlib=disabled \
    -Dwith_zstd=disabled \
    -Dwith_brotli=disabled \
    -Dwith_lua=false \
    -Dc_link_args="-static" &&
  ninja -C build &&
  strip build/lighttpd
'
