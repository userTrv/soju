#!/bin/bash
# GnuTLS для движка: GMP, Nettle, libtasn1 и GnuTLS под x86_64 в $SOJU_WORK/deps/x86_64.
# В Wine на нём держатся schannel (HTTPS), эллиптические кривые в bcrypt и проверка
# сертификатов ECDSA. Без него онлайн-игры не могут войти на свои серверы.
#
#   scripts/build-gnutls.sh      зовёт build-engine.sh; готовые версии не пересобираются
set -euo pipefail
# shellcheck source=lib.sh
source "$(dirname "$0")/lib.sh"

JOBS="${JOBS:-$(sysctl -n hw.ncpu)}"
HOST=x86_64-apple-darwin
DEPS="$W/deps/x86_64"
export MACOSX_DEPLOYMENT_TARGET=11.0
export SDKROOT="${SDKROOT:-$(xcrun --show-sdk-path)}"
# pkg-config видит только наши x86_64-зависимости, не arm64-библиотеки Homebrew.
export PKG_CONFIG_LIBDIR="$DEPS/lib/pkgconfig" PKG_CONFIG_PATH=
CLANG="$(xcrun -f clang)"

# dep ИМЯ ВЕРСИЯ URL SHA256 [АРГУМЕНТЫ configure…]
dep() {
  local name="$1" ver="$2" url="$3" sha="$4"; shift 4
  [[ "$(cat "$DEPS/$name.version" 2>/dev/null)" == "$ver" ]] && return
  local tar dir="$W/obj/$name-$ver"
  tar="$W/dl/$(basename "${url%% *}")"
  fetch "$url" "$sha" "$tar"
  say "собираю $name $ver"
  mkdir -p "$dir" "$DEPS"
  tar xf "$tar" -C "$dir" --strip-components 1
  # Компилятор работает нативно, а тестовые программы configure запускает Rosetta.
  (cd "$dir" && ./configure --host="$HOST" --prefix="$DEPS" --libdir="$DEPS/lib" \
      --enable-shared --disable-static \
      CC="$CLANG -arch x86_64" CPPFLAGS="-I$DEPS/include" LDFLAGS="-L$DEPS/lib" "$@" \
    && make -j"$JOBS" && make install) > "$dir.log" 2>&1 \
    || { tail -30 "$dir.log" >&2; die "$name не собрался, лог: $dir.log"; }
  # Лицензии уходят в архив движка вместе с библиотеками.
  mkdir -p "$DEPS/licenses/$name"
  cp "$dir"/COPYING* "$DEPS/licenses/$name/"
  echo "$ver" > "$DEPS/$name.version"
}

dep gmp "$GMP_VERSION" "$GMP_URL" "$GMP_SHA256" CC_FOR_BUILD="$CLANG"
dep nettle "$NETTLE_VERSION" "$NETTLE_URL" "$NETTLE_SHA256" CC_FOR_BUILD="$CLANG" \
  --disable-documentation --disable-openssl
dep libtasn1 "$LIBTASN1_VERSION" "$LIBTASN1_URL" "$LIBTASN1_SHA256" --disable-doc
dep gnutls "$GNUTLS_VERSION" "$GNUTLS_URL" "$GNUTLS_SHA256" \
  --with-included-unistring --without-p11-kit --without-idn \
  --without-tpm --without-tpm2 --without-zlib --without-brotli --without-zstd \
  --disable-cxx --disable-doc --disable-tests --disable-tools --disable-nls --disable-libdane

# Библиотеки лежат рядом в lib/ движка и ищут друг друга рядом с собой.
for lib in "$DEPS"/lib/lib{gmp,nettle,hogweed,tasn1,gnutls}.*.dylib; do
  [[ -L "$lib" ]] && continue
  id="$(otool -D "$lib" | tail -1)"
  args=(-id "@rpath/$(basename "$id")")
  for ref in $(otool -L "$lib" | awk 'NR > 1 {print $1}'); do
    [[ "$ref" == "$DEPS/lib/"* && "$ref" != "$id" ]] && args+=(-change "$ref" "@loader_path/$(basename "$ref")")
  done
  install_name_tool "${args[@]}" "$lib" 2>/dev/null
done
