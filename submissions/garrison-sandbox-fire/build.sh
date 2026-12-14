#!/usr/bin/env bash
# Submission contract: builds the server from source as a normal user (10-minute limit).
# The toolchain is the flake's devshell, realised by install.sh. Ninja compiles each translation unit in
# parallel (world.cpp alone is 9 s of the ~22 s a serial build took; the files are independent).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ENV=/opt/garrison/devshell.sh
[ -f "$ENV" ] || { echo "build.sh: $ENV is missing; run install.sh as root first" >&2; exit 1; }
set +u
# shellcheck disable=SC1090
source "$ENV"
set -u
cd "$HERE"
mkdir -p build
# Vector instructions, chosen at compile time as FoundationDB does (cmake/ConfigureCompiler.cmake: USE_AVX
# on by default, USE_AVX512F off). Code picks its path with #if __AVX512F__ / #elif __AVX2__ / scalar.
# AVX2 runs on the c6in box (Ice Lake), the CI runners and the desk (Zen 2); AVX-512 only on the box.
USE_AVX=${USE_AVX:-1} USE_AVX512F=${USE_AVX512F:-0} SIMD=""
[ "$(uname -m)" = x86_64 ] || USE_AVX=0 USE_AVX512F=0
[ "$USE_AVX" = 1 ] && SIMD="-mavx2 -mbmi2 -mpopcnt"
[ "$USE_AVX512F" = 1 ] && SIMD="$SIMD -mavx512f -mavx512bw"
# -g and frame pointers: symbols and stacks for bpftrace/perf profiling (about 1% cost).
# morton2d_gen.c and scan_run_gen.c are generated from Lean (server/lean, Trust-Lean): compiled as C11, as proved.
CFLAGS="-std=c11 -O2 $SIMD -g -fno-omit-frame-pointer -Wall -Werror"
CXXFLAGS="-std=c++20 -O2 $SIMD -g -fno-omit-frame-pointer -ffp-contract=off -Wall -Ithird_party/hidama-logic-store/include"
# A build.ninja: one object a source (parallel), then one link. Ninja skips a step whose inputs did not change.
{
	echo "cflags = $CFLAGS"
	echo "cxxflags = $CXXFLAGS"
	echo "rule cc"
	echo "  command = cc \$cflags -MMD -MF \$out.d -c \$in -o \$out"
	echo "  depfile = \$out.d"
	echo "  deps = gcc"
	echo "rule cxx"
	echo "  command = c++ \$cxxflags -MMD -MF \$out.d -c \$in -o \$out"
	echo "  depfile = \$out.d"
	echo "  deps = gcc"
	echo "rule link"
	echo "  command = c++ \$cxxflags -o \$out \$in -lfdb_c -lpthread"
	objs=""
	for c in server/src/morton2d_gen.c server/src/scan_run_gen.c server/src/row_gen.c; do
		o="build/$(basename "${c%.c}").o"; objs="$objs $o"
		echo "build $o: cc $c"
	done
	for c in server/src/*.cpp; do
		o="build/$(basename "${c%.cpp}").o"; objs="$objs $o"
		echo "build $o: cxx $c"
	done
	echo "build build/garrison-server: link$objs"
	echo "default build/garrison-server"
} >build/build.ninja
ninja -f build/build.ninja
