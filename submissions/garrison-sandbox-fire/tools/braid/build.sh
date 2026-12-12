#!/usr/bin/env bash
# Build the vsrel toolchain check.sh needs, from pinned sources: hidama-logic-language
# (vsrel_to_json, vkrc, and vkr_native with an 8x heap: the cycle searches outgrow the
# runtime's 24M words) and Slang's headers (the release hidama-logic-language's CI pins).
# Usage: build.sh <out-dir>   Needs git, curl, sha256sum and g++ (C++17).
set -euo pipefail
OUT=$(mkdir -p "$1" && cd "$1" && pwd)
HLL_REF=1955ac4ecd9a094071f0212d6869ae47e4656a68
SLANG_URL=https://github.com/shader-slang/slang/releases/download/v2026.21/slang-2026.21-linux-x86_64.tar.gz
SLANG_SHA256=691f9341e5bec099eec97ee30a83bcbef541cee7fe3b4de68a821d42f9506c2f
cd "$OUT"
[ -d hidama-logic-language ] || git clone -q https://github.com/V-Sekai-fire/hidama-logic-language
git -C hidama-logic-language checkout -q "$HLL_REF"
[ -f slang.tgz ] || curl -sSfL -o slang.tgz "$SLANG_URL"
echo "$SLANG_SHA256  slang.tgz" | sha256sum -c - >/dev/null
mkdir -p slang && tar xzf slang.tgz -C slang include
R=hidama-logic-language/relations
g++ -std=c++17 -O2 -fno-exceptions -fno-rtti -DVSREL_MAIN $R/compiler/vsrel.cpp -o vsrel_to_json
g++ -std=c++17 -O2 $R/compiler/vkrc.cpp -o vkrc
sed -e 's/#define HEAP_WORDS (24u << 20)/#define HEAP_WORDS (192u << 20)/' -e 's/^\(\t*\)112u << 20,/\11024u << 20,/' \
	$R/runtime/vkr_runtime.cpp > $R/runtime/vkr_runtime_big.cpp
grep -q 'HEAP_WORDS (192u << 20)' $R/runtime/vkr_runtime_big.cpp
g++ -std=c++17 -O2 -w -fno-exceptions -fno-rtti -I$R/runtime -Islang/include -DVKR_NATIVE \
	$R/runtime/vkr_runtime_big.cpp -o vkr_native
echo "built $OUT/{vsrel_to_json,vkrc,vkr_native}"
