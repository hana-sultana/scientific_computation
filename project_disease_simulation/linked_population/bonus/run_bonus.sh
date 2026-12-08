#!/usr/bin/env bash
set -e
cd -- "$(dirname -- "$0")"

build_dir=$(mktemp -d)
trap 'rm -rf -- "$build_dir"' EXIT

g++ -std=c++17 -O2 -Wall -Wextra settings_bonus.cpp -o "$build_dir/settings"
"$build_dir/settings"

g++ -std=c++17 -O2 -Wall -Wextra -fopenmp \
    parallel_bonus.cpp ../infect.cpp -o "$build_dir/parallel"
"$build_dir/parallel"

eigen_include=${EIGEN_INCLUDE_DIR:-${TACC_EIGEN_INC:-}}
if [ -z "$eigen_include" ]; then
    eigen_include=$(pkg-config --variable=includedir eigen3 2>/dev/null || true)
fi
eigen_include=${eigen_include:-/usr/include/eigen3}

if [ ! -f "$eigen_include/Eigen/Dense" ]; then
    echo "Eigen headers not found. Try: module spider eigen"
    exit 1
fi

g++ -std=c++17 -O2 -Wall -Wextra -isystem "$eigen_include" \
    sir_bonus.cpp -o "$build_dir/sir"
"$build_dir/sir"
