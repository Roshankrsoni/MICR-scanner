#!/usr/bin/env bash
set -eu
mkdir -p build/bench build/unseen
bash training/font-source.sh
swift -module-cache-path build/mod training/render.swift
c++ -std=c++17 -O3 training/train.cpp -o build/train
build/train > build/model.hpp
cp build/model.hpp cpp/weights.hpp
c++ -std=c++17 -O2 tests/benchmark.cpp -o build/measure
build/measure build/bench/*.gray
holdout=()
for i in $(cat training/holdout.txt);do holdout+=("build/bench/$i.tif.gray");done
build/measure "${holdout[@]}"
build/measure --small "${holdout[@]}"
final=()
for i in $(cat training/final.txt);do final+=("build/bench/$i.tif.gray");done
build/measure "${final[@]}"
build/measure --small "${final[@]}"
c++ -std=c++17 -O2 training/samples.cpp -o build/samples
build/samples
for c in CA US IN;do sips -s format png build/$c.pgm --out demo/assets/$c.png;done
c++ -std=c++17 -O3 -Icpp tests/stress.cpp -o build/stress
build/stress build/bench/*.gray
build/stress build/unseen/*.gray
