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

#include "my_utils.h"

/*
 * NOTE (encoding): the pattern is compiled with PCRE2_UTF, so its ranges
 * (65-90, 97-122, 192-214, 217-246, 249-255) are Unicode code points and the
 * input is read as UTF-8: "è" (0xC3 0xA8) is one letter. This matches
 * words_vlcRegexLibrary. words.c is still byte-oriented (Latin-1 ranges).
 * "bytes" is the raw file size, not a character count.
 */

typedef struct
{
    uint64_t countBytes, countRows, maxRowLen, countWords, maxWordLen;
    char longestWord[1024];
} FindRec;

int doCountPCRE2(const char *filename, FindRec *rec)
{
    memset(rec, 0, sizeof(FindRec));

    int fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        fprintf(stderr, "Error opening file %s.\n", filename);
        return -1;
    }

    struct stat st;
    if (fstat(fd, &st) < 0)
    {
        perror("fstat");
        close(fd);
        return -1;
    }

    if (st.st_size <= 0)
    {
        close(fd);
        return 0;
    }

    rec->countBytes = (uint64_t)st.st_size;

    const uint8_t *data = mmap(NULL, rec->countBytes, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (data == MAP_FAILED)
    {
        perror("mmap");
        rec->countBytes = 0;
        return -1;
    }

    /* Row counting */
    uint64_t col = 0;
    for (uint64_t i = 0; i < rec->countBytes; i++)
    {
        if (data[i] == '\n')
        {
            rec->countRows++;
            if (col > rec->maxRowLen) rec->maxRowLen = col;
            col = 0;
        }
        else
        {
            col++;
        }
    }
    /* Flush last row (file without trailing newline) */
    if (col > 0)
    {
        rec->countRows++;
        if (col > rec->maxRowLen) rec->maxRowLen = col;
    }

    /* Word counting */
    int errnum;
    PCRE2_SIZE erroff;
    PCRE2_SPTR pat = (PCRE2_SPTR)"[A-Za-z\\xC0-\\xD6\\xD9-\\xF6\\xF9-\\xFF]+";
    pcre2_code *re = pcre2_compile(pat, PCRE2_ZERO_TERMINATED, PCRE2_UTF, &errnum, &erroff, NULL);
    if (re == NULL)
    {
        fprintf(stderr, "PCRE2 compile error %d at pattern offset %llu\n",
                errnum, (unsigned long long)erroff);
        munmap((void *)data, rec->countBytes);
        rec->countBytes = 0;
        return -1;
    }

    int use_jit = (pcre2_jit_compile(re, PCRE2_JIT_COMPLETE) == 0);

    pcre2_match_data *md = pcre2_match_data_create_from_pattern(re, NULL);
    if (md == NULL)
    {
        fprintf(stderr, "PCRE2: failed to allocate match data.\n");
        pcre2_code_free(re);
        munmap((void *)data, rec->countBytes);
        rec->countBytes = 0;
        return -1;
    }

    PCRE2_SIZE offset = 0;
    while (offset < rec->countBytes)
    {
        int rc = use_jit
            ? pcre2_jit_match(re, data, rec->countBytes, offset, 0, md, NULL)
            : pcre2_match(re, data, rec->countBytes, offset, 0, md, NULL);
        if (rc < 0)
            break;  /* PCRE2_ERROR_NOMATCH or other: stop */

        PCRE2_SIZE *ov = pcre2_get_ovector_pointer(md);
        uint64_t wlen = (uint64_t)(ov[1] - ov[0]);
        rec->countWords++;
        if (wlen > rec->maxWordLen)
        {
            rec->maxWordLen = wlen;
            size_t copy = wlen < 1023 ? (size_t)wlen : 1023;
            memcpy(rec->longestWord, data + ov[0], copy);
            rec->longestWord[copy] = '\0';
        }
        offset = ov[1];
    }

    pcre2_match_data_free(md);
    pcre2_code_free(re);
    munmap((void *)data, rec->countBytes);
    return 0;
}

// gcc -Wall -W -std=c99 -O3 my_utils.c words_pcre2.c -o words_pcre2 -lpcre2-8
// ./words_pcre2 ~/AAA_TXT/myfile.txt

int main(int argc, char *argv[])
{
	int32_t bShowItalianMsg = 0;
	
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s InputFileName [w]\nThe optional 'w' flag, if specified, prints information about the PC's hardware configuration.\n", argv[0]);
        return 1;
    }

    FindRec rec;
    memset(&rec, 0, sizeof(FindRec));

    clock_t c_start = clock();
    int ret = doCountPCRE2(argv[1], &rec);
    clock_t c_end = clock();

    if (ret != 0)
        return 1;

    double time_taken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

    printf("Time taken -> %5.5f seconds\n\n\n", time_taken);
    printf("bytes        : %llu\n", (unsigned long long)rec.countBytes);
    printf("rows         : %llu\n", (unsigned long long)rec.countRows);
    printf("longest row  : %llu\n", (unsigned long long)rec.maxRowLen);
    printf("words        : %llu\n\n", (unsigned long long)rec.countWords);
    printf("longest word is long %llu characters\n\n", (unsigned long long)rec.maxWordLen);
    printf("one of the longest words: \"%s\".\n", rec.longestWord);
    
    if ( argc >= 3 && 'w' == argv[2][0] && '\0' == argv[2][1] )
        PrintHardwareInfo(bShowItalianMsg);

    return 0;
}
