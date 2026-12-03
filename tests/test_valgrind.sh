#!/bin/bash

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"

if [ -x "$ROOT_DIR/src/words" ]; then
    PROG="$ROOT_DIR/src/words"
elif [ -x "/usr/local/bin/words" ]; then
    PROG="/usr/local/bin/words"
else
    echo "Error: executable 'words' not found in src/ or /usr/local/bin."
    exit 1
fi

# Gestione cartella campione (argomento $1, prompt interattivo o fallback sul repo)
TARGET_DIR="$1"
if [ -z "$TARGET_DIR" ] && [ -t 0 ] && [ -z "$srcdir" ]; then
    read -e -p "Enter directory with .txt samples (or press Enter to use repository files): " TARGET_DIR
fi

TARGET_DIR="${TARGET_DIR/#\~/$HOME}"
TARGET_DIR="${TARGET_DIR%/}"

if [ -n "$TARGET_DIR" ]; then
    if [ ! -d "$TARGET_DIR" ]; then
        echo "Error: directory '$TARGET_DIR' does not exist."
        exit 1
    fi
    # Seleziona automaticamente il file .txt non vuoto più piccolo e quello più grande nella cartella
    SAMPLE_SMALL=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -size +0c -printf "%s %p\n" | sort -n | head -n 1 | cut -d' ' -f2-)
    SAMPLE_LARGE=$(find "$TARGET_DIR" -maxdepth 1 -type f -name "*.txt" -size +0c -printf "%s %p\n" | sort -nr | head -n 1 | cut -d' ' -f2-)
else
    # Fallback portabile sui file del repository (ideale per 'make check')
    SAMPLE_SMALL="$ROOT_DIR/README.md"
    SAMPLE_LARGE="$ROOT_DIR/COPYING"
fi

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
