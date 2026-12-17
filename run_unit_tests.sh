#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
SRC="$ROOT/backend/src"
TEST_DIR="$ROOT/tests/unit"
BUILD="$ROOT/.threadline-test-build"
mkdir -p "$BUILD"

if [ ! -f "$SRC/HashTable.cpp" ]; then
  echo "Missing backend/src/HashTable.cpp" >&2
  exit 1
fi

CXX="${CXX:-clang++}"
FLAGS=(-std=c++17 -O0 -g -pthread -I"$SRC" -I"$TEST_DIR")
run_one() {
  local name="$1"
  shift
  echo "=== $name ==="
  "$CXX" "${FLAGS[@]}" "$TEST_DIR/$name.cpp" "$@" -o "$BUILD/$name"
  "$BUILD/$name"
}

# Basic unit tests (run locally on macOS).
run_one test_hash_table "$SRC/HashTable.cpp"
run_one test_inverted_index "$SRC/InvertedIndex.cpp" "$SRC/HashTable.cpp"
run_one test_thread_pool "$SRC/ThreadPool.cpp"
run_one test_data_loader "$SRC/DataLoader.cpp"

# httplib.h and nlohmann/json are installed in the Docker backend image.
cd "$ROOT"
docker compose build search-server
docker compose run --rm --no-deps \
  -v "$TEST_DIR:/tests/unit:ro" \
  --entrypoint /bin/bash search-server -c '
    set -euo pipefail
    FLAGS="-std=c++17 -O0 -g -pthread -I/app/src -I/tests/unit"
    COMMON="/app/src/SearchServer.cpp /app/src/InvertedIndex.cpp /app/src/HashTable.cpp /app/src/ThreadPool.cpp /app/src/DataLoader.cpp /app/src/OllamaClient.cpp"

    echo "=== test_api_json ==="
    g++ $FLAGS /tests/unit/test_api_json.cpp -o /tmp/test_api_json
    /tmp/test_api_json

    echo "=== test_search_server ==="
    g++ $FLAGS /tests/unit/test_search_server.cpp $COMMON -o /tmp/test_search_server
    /tmp/test_search_server
  '
echo "All unit tests passed."
