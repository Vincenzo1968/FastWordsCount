/*
   Copyright (C) 2013-2026 Vincenzo Lo Cicero

   Author: Vincenzo Lo Cicero.
   e-mail: vincenzolocicero68@gmail.com

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#define PCRE2_CODE_UNIT_WIDTH 8
#define _POSIX_C_SOURCE 200809L

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <pcre2.h>

typedef struct
{
    uint64_t countChars, countRows, maxRowLen, countWords, maxWordLen;
    char longestWord[1024];
} FindRec;

void doCountPCRE2(const char *filename, FindRec *rec)
{
    memset(rec, 0, sizeof(FindRec));
    
    int fd = open(filename, O_RDONLY);
    
    if (fd < 0)
    {
		printf("Error opening file %s.\n", filename);
		return;
	}

    struct stat st;
    
    if (fstat(fd, &st) < 0 || st.st_size == 0)
    {
		close(fd);
		return;
	}
    rec->countChars = (uint64_t)st.st_size;

    const uint8_t *data = mmap(NULL, rec->countChars, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (data == MAP_FAILED) return;

    uint64_t col = 0;
    for (uint64_t i = 0; i < rec->countChars; i++) {
        if (data[i] == '\n') {
            rec->countRows++;
            if (col > rec->maxRowLen) rec->maxRowLen = col;
            col = 0;
        } else col++;
    }

    int errnum;
    PCRE2_SIZE erroff;
    PCRE2_SPTR pat = (PCRE2_SPTR)"[A-Za-z\\xC0-\\xD6\\xD9-\\xF6\\xF9-\\xFF]+";
    pcre2_code *re = pcre2_compile(pat, PCRE2_ZERO_TERMINATED, 0, &errnum, &erroff, NULL);
    pcre2_jit_compile(re, PCRE2_JIT_COMPLETE);
    pcre2_match_data *md = pcre2_match_data_create_from_pattern(re, NULL);

    PCRE2_SIZE offset = 0;
    while (offset < rec->countChars &&
           pcre2_jit_match(re, data, rec->countChars, offset, 0, md, NULL) >= 0) {
        PCRE2_SIZE *ov = pcre2_get_ovector_pointer(md);
        uint64_t wlen = ov[1] - ov[0];
        rec->countWords++;
        if (wlen > rec->maxWordLen) {
            rec->maxWordLen = wlen;
            size_t copy = wlen < 1023 ? wlen : 1023;
            memcpy(rec->longestWord, data + ov[0], copy);
            rec->longestWord[copy] = '\0';
        }
        offset = ov[1];
    }

    pcre2_match_data_free(md);
    pcre2_code_free(re);
    munmap((void *)data, rec->countChars);
}

// gcc -Wall -W -std=c99 -O3 words_pcre2.c -o words_pcre2 -lpcre2-8
// ./words_pcre2 /home/vincenzo/AAA_DATI_21042026/MyGit/AAA_TXT/regexprtrans_01.txt

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Usage: %s InputFileName\n", argv[0]);
        return -1;
    }

    FindRec rec;
    memset(&rec, 0, sizeof(FindRec));

    clock_t c_start = clock();
    doCountPCRE2(argv[1], &rec);
    clock_t c_end = clock();

    double time_taken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

    printf("Time taken -> %5.5f seconds\n\n\n", time_taken);
    printf("characters   : %llu\n", (unsigned long long)rec.countChars);
    printf("rows         : %llu\n", (unsigned long long)rec.countRows);
    printf("longest row  : %llu\n", (unsigned long long)(rec.maxRowLen > 0 ? rec.maxRowLen - 1 : 0));
    printf("words        : %llu\n\n", (unsigned long long)rec.countWords);
    printf("longest word is long %llu characters\n\n", (unsigned long long)rec.maxWordLen);
    printf("one of the longest words: \"%s\".\n", rec.longestWord);

    return 0;
}
