#!/bin/bash

# Memory leak and error check using Valgrind for FastWordsCount binaries

if ! command -v valgrind &> /dev/null; then
    echo "Error: valgrind is not installed. Install it with: sudo apt install valgrind"
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"

find_exec() {
    local name="$1"
    if [ -x "$ROOT_DIR/src/$name" ]; then
        echo "$ROOT_DIR/src/$name"
    elif [ -x "/usr/local/bin/$name" ]; then
        echo "/usr/local/bin/$name"
    else
        echo ""
    fi
}

PROG_WORDS=$(find_exec "words")
if [ -z "$PROG_WORDS" ]; then
    echo "Error: executable 'words' not found in src/ or /usr/local/bin."
    exit 1
fi

# Ask user for directory with sample .txt files, or default to repository root
# Under "make check" (MAKELEVEL set) or with no terminal we never prompt:
# with no samples the test is skipped (exit 77 = SKIP for automake).
INTERACTIVE=0
if [ -n "$1" ]; then
    SAMPLE_DIR="$1"
elif [ -z "$MAKELEVEL" ] && [ -t 0 ]; then
    INTERACTIVE=1
    read -e -p "Enter directory with .txt samples (or press Enter to use repository files): " SAMPLE_DIR
else
    SAMPLE_DIR=""
fi

if [ -z "$SAMPLE_DIR" ]; then
    SAMPLE_DIR="$ROOT_DIR"
else
    SAMPLE_DIR="${SAMPLE_DIR/#\~/$HOME}"
    SAMPLE_DIR="${SAMPLE_DIR%/}"
fi

if [ ! -d "$SAMPLE_DIR" ]; then
    echo "Error: directory '$SAMPLE_DIR' does not exist."
    exit 1
fi

# Find a small file and the largest .txt file in SAMPLE_DIR
SMALL_FILE=$(find "$SAMPLE_DIR" -maxdepth 1 -type f -name "*.txt" -printf "%s %p\n" 2>/dev/null | sort -n | head -n 1 | cut -d' ' -f2-)
LARGE_FILE=$(find "$SAMPLE_DIR" -maxdepth 1 -type f -name "*.txt" -printf "%s %p\n" 2>/dev/null | sort -n | tail -n 1 | cut -d' ' -f2-)

if [ -z "$SMALL_FILE" ] || [ -z "$LARGE_FILE" ]; then
    if [ -z "$1" ] && [ "$INTERACTIVE" -eq 0 ]; then
        echo "SKIP: no .txt samples in '$SAMPLE_DIR' (run: tests/test_valgrind.sh <dir with .txt files>)."
        exit 77
    fi
    echo "Error: no .txt files found in '$SAMPLE_DIR'."
    exit 1
fi

EMPTY_FILE=$(mktemp /tmp/fastwordscount_empty.XXXXXX.txt)
trap 'rm -f "$EMPTY_FILE"' EXIT

TOTAL_FAILURES=0

run_vg_test() {
    local desc="$1"
    local expected_exit="$2"
    shift 2

    printf "%-54s ... " "$desc"
    valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --error-exitcode=99 "$@" > /dev/null 2>&1
    local rc=$?

    if [ "$rc" -eq 99 ]; then
        echo "FAIL (Valgrind detected memory errors or leaks!)"
        valgrind --leak-check=full --show-leak-kinds=all "$@"
        TOTAL_FAILURES=$((TOTAL_FAILURES + 1))
    elif [ "$rc" -ne "$expected_exit" ]; then
        echo "FAIL (Expected exit code $expected_exit, got $rc)"
        TOTAL_FAILURES=$((TOTAL_FAILURES + 1))
    else
        echo "PASS (Exit code: $rc)"
    fi
}

echo "=========================================================================="
echo " VALGRIND MEMORY TEST SUITE FOR $PROG_WORDS"
echo "=========================================================================="
run_vg_test "[TEST 1] No arguments (print help)"                     255 "$PROG_WORDS"
run_vg_test "[TEST 2] Non-existent file"                             1   "$PROG_WORDS" /tmp/non_existent_file_12345.txt
run_vg_test "[TEST 3] Empty file (0 bytes)"                          0   "$PROG_WORDS" "$EMPTY_FILE"
run_vg_test "[TEST 4] Small real file ($(basename "$SMALL_FILE"))"   0   "$PROG_WORDS" "$SMALL_FILE"
run_vg_test "[TEST 5] Large real file ($(basename "$LARGE_FILE"))"   0   "$PROG_WORDS" "$LARGE_FILE"

for bin in words_pcre2 words_pcre2_JIT words_vlcRegexLibrary words_vlc_JIT; do
    PROG_BIN=$(find_exec "$bin")
    if [ -z "$PROG_BIN" ]; then
        echo ""
        echo "Skipping $bin (not built/installed)."
        continue
    fi
    echo ""
    echo "=========================================================================="
    echo " VALGRIND MEMORY TEST SUITE FOR $PROG_BIN"
    echo "=========================================================================="
    run_vg_test "[TEST 1] No arguments (print usage)"                    1 "$PROG_BIN"
    run_vg_test "[TEST 2] Non-existent file"                             1 "$PROG_BIN" /tmp/non_existent_file_12345.txt
    run_vg_test "[TEST 3] Empty file (0 bytes)"                          0 "$PROG_BIN" "$EMPTY_FILE"
    run_vg_test "[TEST 4] Small real file ($(basename "$SMALL_FILE"))"   0 "$PROG_BIN" "$SMALL_FILE"
    run_vg_test "[TEST 5] Large real file ($(basename "$LARGE_FILE"))"   0 "$PROG_BIN" "$LARGE_FILE"
done

echo ""
echo "=========================================================================="
if [ "$TOTAL_FAILURES" -eq 0 ]; then
    echo " RESULT: ALL TESTS PASSED WITH ZERO ERRORS OR LEAKS!"
    echo "=========================================================================="
    exit 0
else
    echo " RESULT: $TOTAL_FAILURES TEST(S) FAILED!"
    echo "=========================================================================="
    exit 1
fi
