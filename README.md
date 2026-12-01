# FastWordsCount

A fast, lightweight command-line utility written in C for counting characters, lines, and words in text files, as well as finding the longest line and the longest word.

## Features

* **High Performance**: Reads files using an 8 KB buffer and optimizes character classification without heavy library overhead.
* **Detailed Statistics**: Reports total characters, total rows, longest row length, total words, and the longest word found.
* **Benchmark Suite**: Includes Bash scripts (`bench_wc.sh` and `benchmark.sh`) to compare execution times against standard system utilities (`find` and `wc -w`).

## Prerequisites

* **vlcOptionParser**: Required for command-line argument parsing ([Vincenzo1968/vlcOptionParser](https://github.com/Vincenzo1968/vlcOptionParser)).
* **PCRE2** *(optional)*: Required only to build the `words_pcre2` baseline (`libpcre2-dev` on Ubuntu/Debian).
* **GNU Autotools**: `autoconf`, `automake`, and a C99-compatible compiler (`gcc`).

## How to compile

### Using GNU Autotools (Linux)

```bash
autoreconf --install
./configure
make -j\$(nproc)
sudo make install
```

This builds `src/words` (and `src/words_pcre2` if `libpcre2-8` is detected on your system).

### Manual compilation

```bash
gcc -Wall -W -std=c99 -O3 -funroll-loops -I/usr/local/include -L/usr/local/lib src/words.c -o words -lvlcOptionParser
```

## Benchmarking

Make the benchmark scripts executable and run them against a directory of `.txt` files (update `TARGET_DIR` inside the scripts if needed):

```bash
chmod +x tests/bench_wc.sh tests/bench_wc_pcre2.sh tests/benchmark.sh  tests/test_valgrind.sh
tests/bench_wc.sh
```

## How to use

```bash
src/words myfile.txt
```
### Example output

```text
\$ src/words ./myfiles/regexprtrans_01.txt
Time taken -> 0.00012 seconds

characters   : 8766
rows         : 610
longest row  : 62
words        : 1073

longest word is long 14 characters

one of the longest words: "sottolineatura".
```

## Valgrind test

```bash
$ tests/test_valgrind.sh 
Enter directory with .txt samples (or press Enter to use repository files): /home/vincenzo/AAA_DATI_21042026
==================================================================
 VALGRIND MEMORY TEST SUITE FOR /usr/local/bin/words
==================================================================
[TEST 1] No arguments (print help)                     ... PASS (Exit code: 255)
[TEST 2] Non-existent file                             ... PASS (Exit code: 0)
[TEST 3] Empty file (0 bytes)                          ... PASS (Exit code: 0)
[TEST 4] Small real file (AAAA_OUTPUT_05.txt)          ... PASS (Exit code: 0)
[TEST 5] Large real file (mio.txt)                     ... PASS (Exit code: 0)
==================================================================
 RESULT: ALL 5 TESTS PASSED WITH ZERO ERRORS OR LEAKS!
==================================================================
```

## PCRE2 Baseline Benchmark

The repository also includes `words_pcre2.c` and `bench_wc_pcre2.sh` as a reference baseline using the **PCRE2** library (with JIT compilation enabled) and `mmap()`.

### How to compile `words_pcre2`

```bash
gcc -Wall -W -std=c99 -O3 src/words_pcre2.c -o src/words_pcre2 -lpcre2-8
```

### Benchmark output

```text
\$ tests/bench_wc_pcre2.sh 
Analyzing 79 files (words(BS:32768) vs words_pcre2)...

====================================================================================
 WORD COUNT EXECUTION TIME COMPARISON (79 .txt files)
====================================================================================
Mode                       |  find (wc -w) |   words(BS:32768) |     words_pcre2
---------------------------+---------------+-------------------+-----------------
Sequential (1 proc/file)   |      83,72 ms |          77,42 ms |        95,34 ms
Batch (-exec ... +)        |      16,98 ms |          10,98 ms |    N/A (1 file)
Parallel (4 cores)         |      33,92 ms |          31,37 ms |        31,87 ms
====================================================================================

WORD COUNT SUMMARY:
 - Total words counted by find (wc -w) : 232929
 - Total words counted by words(BS:32768) : 257442
 - Total words counted by words_pcre2  : 258722
```

## License

This project is licensed under the GNU General Public License v3.0 - see the [COPYING](COPYING) file for details.
