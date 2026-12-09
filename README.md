# FastWordsCount

[![Build and Test](https://github.com/Vincenzo1968/FastWordsCount/actions/workflows/ci.yml/badge.svg)](https://github.com/Vincenzo1968/FastWordsCount/actions/workflows/ci.yml)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://gnu.org)
[![Language: C99](https://img.shields.io/badge/Language-C99-00599C.svg?logo=c&logoColor=white)](https://wikipedia.org)
[![Platform: Linux](https://img.shields.io/badge/Platform-Linux-lightgrey.svg)](#building-and-installing)
[![Dependencies: vlcOptionParser | PCRE2 | vlcRegexLibrary](https://img.shields.io/badge/Dependencies-vlcOptionParser%20%7C%20PCRE2%20%7C%20vlcRegexLibrary-orange.svg)](#dependencies)
[![Release](https://img.shields.io/github/v/release/Vincenzo1968/FastWordsCount?color=brightgreen)](https://github.com/Vincenzo1968/FastWordsCount/releases)

**FastWordsCount** is a high-performance command-line utility written in C for counting bytes, lines, longest line length, words, and longest word length in text files.

Alongside the main optimized buffered reader (`words`), the project includes four regex-based comparison implementations built on **PCRE2** (`words_pcre2`, `words_pcre2_JIT`) and **[vlcRegexLibrary](https://github.com/Vincenzo1968/vlcRegexLibrary)** (`words_vlcRegexLibrary`, `words_vlc_JIT`), plus a benchmark suite comparing all of them against GNU `wc -w`.

---

## Features

* **High-Speed Buffered I/O (`words`)**: Processes files in configurable blocks (default: `32768` bytes) with a fast-path for single-file execution and multi-file batch support.
* **Regex Engine Comparisons (Bytecode VM vs. JIT)**:
  * `words_pcre2`: Uses `mmap` and **PCRE2** (`pcre2_match`, standard bytecode VM without JIT), compiling the pattern once across all input files.
  * `words_pcre2_JIT`: Uses `mmap` and **PCRE2** with `PCRE2_JIT_COMPLETE` (`pcre2_jit_match`).
  * `words_vlcRegexLibrary`: Uses `mmap`, **libvlcregex** bytecode VM (`vlc_vm_exec`), and single-pass `memchr` newline counting across all input files.
  * `words_vlc_JIT`: Uses `mmap` and **libvlcregex** native JIT engine (`vlcregex_compile` / `vlcregex_exec`).
* **Hardware & Build Diagnostics (`-w`, `--hardware-info`)**: Displays compiler version, optimization level, C standard, OS/kernel info, CPU model, allowed logical CPUs (via `sched_getaffinity`), RAM statistics, and process peak RSS.
* **Bilingual Output (`-i`, `--italian-msg`)**: Supports both English (default) and Italian output for reports and hardware diagnostics.

> **Note on Character Encoding:** All four regex executables (`words_vlcRegexLibrary`, `words_vlc_JIT`, `words_pcre2`, and `words_pcre2_JIT`) read the input as UTF-8 and use the pattern `[A-Za-z\xC0-\xD6\xD9-\xF6\xF9-\xFF]+` on Unicode code points, so accented letters count as single characters. `words` is byte-oriented and applies the same ranges to Latin-1 bytes: on UTF-8 files with accented letters its word count can therefore differ from the regex engines.

---

## Directory Structure

* `src/` — C source and header files:
  * `words.c`: Main buffered word counter using `vlcOptionParser`.
  * `words_pcre2.c`: Memory-mapped word counter using `libpcre2-8` (built both without JIT as `words_pcre2` and with `-DUSE_JIT` as `words_pcre2_JIT`).
  * `words_vlcRegexLibrary.c`: Memory-mapped word counter using `libvlcregex` (built both on bytecode VM as `words_vlcRegexLibrary` and with `-DUSE_JIT` as `words_vlc_JIT`).
  * `my_utils.c` / `my_utils.h`: Cross-platform hardware and build information helper (`PrintHardwareInfo`).
* `tests/` — Benchmark and memory-check scripts (`bench_wc_pcre2.sh`, `test_valgrind.sh`).

---

## Dependencies

* **Required**:
  * C compiler (`gcc` or `clang`) and GNU Autotools (`autoconf`, `automake`)
  * [vlcOptionParser](https://github.com/Vincenzo1968/vlcOptionParser) (`-lvlcOptionParser`)
* **Optional** (automatically detected by `./configure`):
  * **PCRE2** (`libpcre2-8-dev` / `-lpcre2-8`) — enables building `words_pcre2` and `words_pcre2_JIT`
  * **[vlcRegexLibrary](https://github.com/Vincenzo1968/vlcRegexLibrary)** (`-lvlcregex`, single public header `<vlcregex/vlcregex.h>`) — enables building `words_vlcRegexLibrary` and `words_vlc_JIT`

---

## Building and Installing

From the root directory of the repository:

```bash
autoreconf -fi
./configure
make -j\$(nproc)
sudo make install
```

To clean generated build artifacts before committing:

```bash
make distclean
```

---

## Usage

### `words` (Main CLI)

```bash
words [OPTIONS] FILES...
```

**Options:**
* `-h, --help` — Print usage message and exit
* `-v, --version` — Print version and GPLv3 license information
* `-b, --block-size <int>` — Set read buffer size in bytes (default: `32768`)
* `-w, --hardware-info` — Print PC hardware and build configuration details
* `-i, --italian-msg` — Display report and hardware messages in Italian

**Examples:**
```bash
# Fast single-file count (English output)
words document.txt

# Count multiple files with custom buffer size, hardware info, and Italian output
words -b 65536 -w -i file1.txt file2.txt
```

### Regex Engine Binaries (`words_pcre2`, `words_pcre2_JIT`, `words_vlcRegexLibrary`, `words_vlc_JIT`)

```bash
words_pcre2 InputFileName [InputFileName ...] [w] [i]
words_pcre2_JIT InputFileName [InputFileName ...] [w] [i]
words_vlcRegexLibrary InputFileName [InputFileName ...] [w] [i]
words_vlc_JIT InputFileName [InputFileName ...] [w] [i]
```

* `w` — Print PC hardware and software information
* `i` — Show messages in Italian

**Example:**
```bash
words_vlc_JIT document.txt wi
```

---

## Benchmark Results

Tested on **81 `.txt` files** in RAM disk (`/dev/shm`, 257,775 UTF-8 words) on an Intel Core i5-3350P (4 cores, Linux x86_64) using `tests/bench_wc_pcre2.sh`:

| Execution Mode | `find (wc -w)` | `words(BS:32768)` | `words_vlcRegexLibrary` | `words_pcre2` | `words_vlc_JIT` | `words_pcre2_JIT` |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Sequential** (`1 proc/file`) | 81.98 ms | **70.13 ms** | 88.46 ms | 114.41 ms | 115.87 ms | 132.48 ms |
| **Batch** (`-exec ... +`) | 19.00 ms | **13.19 ms** | 18.49 ms | 46.35 ms | 26.27 ms | 27.08 ms |
| **Parallel** (`4 cores`) | 43.95 ms | 35.93 ms | 35.26 ms | 36.95 ms | **35.19 ms** | 35.25 ms |

> *Notes:*
> * *`wc -w` counts whitespace-delimited tokens (235,606), whereas all four regex executables count UTF-8 alphabetic words matching `[A-Za-z\xC0-\xD6\xD9-\xF6\xF9-\xFF]+` (257,775).*
> * *On many small-to-medium files, the bytecode VM (`words_vlcRegexLibrary`) outperforms JIT compilation (`words_vlc_JIT` and `words_pcre2_JIT`) because native machine-code emission overhead outweighs the matching speedup; on multi-megabyte inputs, JIT compilation amortizes its startup cost.*

---

## License

This project is licensed under the **GNU General Public License v3.0 (GPLv3)** — see the `COPYING` file for details.
