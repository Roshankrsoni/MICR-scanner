#!/usr/bin/env bash
set -eu
mkdir -p build/bench
if [ ! -f build/GnuMICR.ttf ]; then
 curl -fLsS https://raw.githubusercontent.com/alerque/gnumicr/1e94676f26709922ce5627621f8ccb8590e5c35a/GnuMICR.ttf -o build/GnuMICR.ttf
fi
echo '03b599cf9fa9adadbe099f2d8b6a3241c36b1788a26fab6f4e5ec6e8f6d29e52  build/GnuMICR.ttf' | shasum -a 256 -c -
swift -module-cache-path build/mod training/extra.swift
