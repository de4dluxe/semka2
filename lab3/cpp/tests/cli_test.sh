#!/bin/sh
set -eu
APP="$1"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

if "$APP" >/dev/null 2>&1; then exit 1; fi
if "$APP" --file "$TMP/db.bin" --query 'UNKNOWN x' >/dev/null 2>&1; then exit 1; fi
"$APP" --file "$TMP/db.bin" --query 'MPUSH values hello'
"$APP" --file "$TMP/db.bin" --query 'MINSERT values 0 first'
"$APP" --file "$TMP/db.bin" --query 'MGET values 0'
"$APP" --file "$TMP/db.bin" --query 'HADD hashes alpha 10'
"$APP" --file "$TMP/db.bin" --query 'HADD hashes beta 20'
"$APP" --file "$TMP/db.bin" --query 'HGET hashes alpha'
"$APP" --file "$TMP/db.bin" --query 'HDEL hashes beta'
"$APP" --file "$TMP/db.bin" --query 'PRINT hashes'
"$APP" --file "$TMP/db.bin" --query 'TINSERT tree 30'
"$APP" --file "$TMP/db.bin" --query 'TINSERT tree 20'
"$APP" --file "$TMP/db.bin" --query 'TINSERT tree 10'
"$APP" --file "$TMP/db.bin" --query 'TFIND tree 20'
"$APP" --file "$TMP/db.bin" --query 'PRINT tree'
"$APP" --file "$TMP/db.bin" --query 'PRINT values'
printf 'help\n\nSPUSH stack item\nSPEEK stack\nSPOP stack\nexit\n' | "$APP" --file "$TMP/db.bin" >/dev/null
printf 'bad command\nexit\n' | "$APP" --file "$TMP/db.bin" >/dev/null
printf '{broken' > "$TMP/bad.json"
if "$APP" --file "$TMP/bad.json" >/dev/null 2>&1; then exit 1; fi

# Текстовая JSON-база: запись, повторное чтение и сохранение в JSON.
"$APP" --file "$TMP/db.json" --query 'MPUSH words hello'
"$APP" --file "$TMP/db.json" --query 'MPUSH words world'
grep -q '"data"' "$TMP/db.json"
grep -q '"type": "array"' "$TMP/db.json"
"$APP" --file "$TMP/db.json" --query 'PRINT words' | grep -q 'hello, world'
