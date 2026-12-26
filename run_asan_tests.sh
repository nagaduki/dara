#!/usr/bin/env bash
set -euo pipefail

BIN="./main"
DO_BUILD=0

# --build 指定時のみ ASan/UBSan 付きで再ビルド
if [[ "${1:-}" == "--build" ]]; then
    DO_BUILD=1
    shift
fi

if [[ "$DO_BUILD" -eq 1 || ! -x "$BIN" ]]; then
    echo "[BUILD] Compiling $BIN with ASan + UBSan..."
    g++ -std=c++23 -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined \
        main.cpp parser_expr.cpp parser_decl.cpp parser_stmt.cpp parser_pattern.cpp \
        lexer.cpp ast.cpp interpreter.cpp interpreter_decl.cpp interpreter_stmt.cpp \
        interpreter_expr.cpp interpreter_pattern.cpp combinator.cpp callable.cpp \
        printer_dot.cpp printer_string.cpp utils.cpp value.cpp class.cpp instance.cpp \
        builtin.cpp array.cpp error.cpp map.cpp string.cpp tuple.cpp io.cpp \
        repl.cpp debug.cpp -o "$BIN"
fi

# 引数があればそれを実行、なければデフォルトの回帰テスト一覧を実行
if [[ "$#" -gt 0 ]]; then
    TESTS=("$@")
else
    TESTS=(
        "sample/pmr_leak_test.dara"
        "sample/shared_string_test2.dara"
        "sample/io00.dara"
    )
fi

export ASAN_OPTIONS="detect_leaks=1:halt_on_error=1:check_initialization_order=1"
export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1"

passed=0
failed=0

cleanup() {
    rm -f /tmp/dara_shared_string_io_test.txt
}
trap cleanup EXIT

for test_file in "${TESTS[@]}"; do
    echo "========================================"
    echo "[RUN] $test_file"
    echo "========================================"
    if [[ ! -f "$test_file" ]]; then
        echo "[FAIL] File not found: $test_file"
        failed=$((failed + 1))
        continue
    fi

    if "$BIN" "$test_file"; then
        echo "[PASS] $test_file"
        passed=$((passed + 1))
    else
        status=$?
        echo "[FAIL] $test_file (exit code: $status)"
        failed=$((failed + 1))
    fi
done

echo "========================================"
echo "Summary: passed=$passed, failed=$failed"
echo "========================================"

[[ "$failed" -eq 0 ]]
