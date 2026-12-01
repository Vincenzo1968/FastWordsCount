#!/bin/bash

PROG="./src/words"
TARGET_DIR="/home/vincenzo/AAA_DATI_21042026"
SAMPLE_SMALL="$TARGET_DIR/regexprtrans_01.txt"
SAMPLE_LARGE="$TARGET_DIR/mio.txt"

# Fallback if regexprtrans_01.txt is located inside AAA_TXT
if [ ! -f "$SAMPLE_SMALL" ]; then
    SAMPLE_SMALL="$TARGET_DIR/MyGit/AAA_TXT/regexprtrans_01.txt"
fi

# 1. Check prerequisites
if ! command -v valgrind &> /dev/null; then
    echo "Error: 'valgrind' is not installed. Install it with: sudo apt install valgrind"
    exit 1
fi

if [ ! -x "$PROG" ]; then
    echo "Error: executable $PROG not found. Please compile it first (recommended with -g)."
    exit 1
fi

# Empty temporary file for edge-case testing
TMP_EMPTY=$(mktemp /tmp/valgrind_empty_XXXXXX.txt)
trap 'rm -f "$TMP_EMPTY"' EXIT

FAILED=0
TOTAL=0

run_valgrind_test() {
    local desc="$1"
    shift
    TOTAL=$((TOTAL + 1))

    printf "[TEST %d] %-45s ... " "$TOTAL" "$desc"

    # Run Valgrind with full leak check and origin tracking
    valgrind \
        --leak-check=full \
        --show-leak-kinds=all \
        --track-origins=yes \
        --errors-for-leak-kinds=all \
        --error-exitcode=99 \
        "$PROG" "$@" > /dev/null 2> /tmp/vg_last_err.log

    local rc=$?

    if [ "$rc" -eq 99 ]; then
        echo "FAILED (Memory leaks or errors detected!)"
        cat /tmp/vg_last_err.log
        FAILED=$((FAILED + 1))
    else
        echo "PASS (Exit code: $rc)"
    fi
}

echo "=================================================================="
echo " VALGRIND MEMORY TEST SUITE FOR $PROG"
echo "=================================================================="

# Test 1: No arguments (verify clean exit without pending allocations)
run_valgrind_test "No arguments (print help)"

# Test 2: Non-existent file (verify proper error handling without leaks)
run_valgrind_test "Non-existent file" "/tmp/non_existent_file_99999.txt"

# Test 3: Empty file (0 bytes)
run_valgrind_test "Empty file (0 bytes)" "$TMP_EMPTY"

# Test 4: Small/medium real text file
if [ -f "$SAMPLE_SMALL" ]; then
    run_valgrind_test "Small real file ($(basename "$SAMPLE_SMALL"))" "$SAMPLE_SMALL"
else
    echo "[SKIP] Small sample file not found: $SAMPLE_SMALL"
fi

# Test 5: Large real text file (> 600 KB)
if [ -f "$SAMPLE_LARGE" ]; then
    run_valgrind_test "Large real file ($(basename "$SAMPLE_LARGE"))" "$SAMPLE_LARGE"
else
    echo "[SKIP] Large sample file not found: $SAMPLE_LARGE"
fi

rm -f /tmp/vg_last_err.log

echo "=================================================================="
if [ "$FAILED" -eq 0 ]; then
    echo " RESULT: ALL $TOTAL TESTS PASSED WITH ZERO ERRORS OR LEAKS!"
    echo "=================================================================="
    exit 0
else
    echo " RESULT: $FAILED OUT OF $TOTAL TESTS FAILED!"
    echo "=================================================================="
    exit 1
fi
