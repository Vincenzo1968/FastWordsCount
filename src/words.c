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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#include <vlcoptParser.h>


//#define BLOCK_SIZE 4096
//#define BLOCK_SIZE 8192
//#define BLOCK_SIZE 16384
#define BLOCK_SIZE 32768

#define MAX_WORD_BUF 1024

/*
 * NOTE (encoding): this program is byte-oriented and uses Latin-1 ranges
 * (65-90, 97-122, 192-214, 217-246, 249-255) to classify word characters.
 * It is NOT UTF-8 aware: a multibyte UTF-8 letter such as "è" (0xC3 0xA8)
 * is treated as one word byte (0xC3) followed by a separator (0xA8),
 * so accented letters may be miscounted. For a true UTF-8 word count
 * use a decoder or PCRE2 with PCRE2_UTF | PCRE2_UCP and \p{L}+.
 * The reported "bytes" value is the raw file size, not a character count.
 */

typedef struct tagFindRec
{
	uint64_t countBytes;
	uint64_t countRows;
	uint64_t maxRowLenght;
	uint64_t countWords;
	uint64_t maxWordLenght;
	char szLongerWord[MAX_WORD_BUF];
} FindRec;


void InitFindRec(FindRec *myFindRec);
int  doCount(const char *szFileName, FindRec *myFindRec, size_t blockSize);
void PrintReport(const char *fileName, const FindRec *rec, size_t blockSize, double timeTaken, int showHeader);

// ---------------------------------------------------------------------------------------------------------------------

/*

#define IS_VALID_WORD_CHAR(c)                              \
    ( ((unsigned char)(c) >= 65  && (unsigned char)(c) <= 90)  || \
      ((unsigned char)(c) >= 97  && (unsigned char)(c) <= 122) || \
      ((unsigned char)(c) >= 192 && (unsigned char)(c) <= 214) || \
      ((unsigned char)(c) >= 217 && (unsigned char)(c) <= 246) || \
      ((unsigned char)(c) >= 249 && (unsigned char)(c) <= 255) )

*/

static inline int isValidWordChar(int c)
{
    return ((c) >= 65  && (c) <= 90)  ||
           ((c) >= 97  && (c) <= 122) ||
           ((c) >= 192 && (c) <= 214) ||
           ((c) >= 217 && (c) <= 246) ||
           ((c) >= 249 && (c) <= 255);
}

void InitFindRec(FindRec *myFindRec)
{
	myFindRec->countBytes = 0;
	myFindRec->countRows = 0;
	myFindRec->maxRowLenght = 0;
	myFindRec->countWords = 0;
	myFindRec->maxWordLenght = 0;
	myFindRec->szLongerWord[0] = '\0';
}

int doCount(const char *szFileName, FindRec *myFindRec, size_t blockSize)
{
	uint64_t x;
	uint64_t index1;
	uint64_t column;
	uint64_t maxWordLenght;
	uint64_t blockLen;
	FILE *fp;
	char szWord[MAX_WORD_BUF];
	unsigned char *myBlock = NULL;

	szWord[0] = '\0';

	fp = fopen(szFileName, "rb");
	if (fp == NULL)
	{
		fprintf(stderr, "Error opening file %s.\n", szFileName);
		return -1;
	}

	myBlock = (unsigned char *) malloc(sizeof(unsigned char) * blockSize);
	if (!myBlock)
	{
		fprintf(stderr, "insufficient memory.\n");
		fclose(fp);
		return -1;
	}

	x = 0;
	blockLen = 0;
	column = 0;
	maxWordLenght = 0;
	index1 = 0;
	myFindRec->countBytes = 0;
	myFindRec->countWords = 0;
	myFindRec->countRows = 0;
	myFindRec->maxWordLenght = 0;
	myFindRec->maxRowLenght = 0;

	while ((blockLen = fread(myBlock, 1, blockSize, fp)) > 0)
	{
		myFindRec->countBytes += blockLen;

		while (index1 < blockLen)
		{
			if (myBlock[index1] == '\n')
			{
				myFindRec->countRows++;
				if (column > myFindRec->maxRowLenght)
					myFindRec->maxRowLenght = column;
				column = 0;
			}
			else
			{
				column++;
			}

			if (isValidWordChar(myBlock[index1]))
			{
				maxWordLenght++;
				if (x < MAX_WORD_BUF - 1)
				{
					szWord[x++] = myBlock[index1];
				}
			}
			else
			{
				if (x > 0)
				{
					if (isValidWordChar((unsigned char)szWord[0]))
					{
						myFindRec->countWords++;

						szWord[x] = '\0';

						if (maxWordLenght > myFindRec->maxWordLenght)
						{
							myFindRec->maxWordLenght = maxWordLenght;
							strcpy(myFindRec->szLongerWord, szWord);
						}
					}
				}
				x = 0;
				maxWordLenght = 0;
			}

			index1++;
		}
		index1 = 0;
	}

	if (ferror(fp))
	{
		perror("fread");
		fclose(fp);
		free(myBlock);
		return -1;
	}

	// Last line without a final newline
	if (column > 0)
	{
		myFindRec->countRows++;
		if (column > myFindRec->maxRowLenght)
			myFindRec->maxRowLenght = column;
	}

	// Last word without a final separator
	if (x > 0)
	{
		if (isValidWordChar((unsigned char)szWord[0]))
		{
			myFindRec->countWords++;

			szWord[x] = '\0';

			if (maxWordLenght > myFindRec->maxWordLenght)
			{
				myFindRec->maxWordLenght = maxWordLenght;
				strcpy(myFindRec->szLongerWord, szWord);
			}
		}
	}

	fclose(fp);
	free(myBlock);
	return 0;
}

void showMessage(void)
{
#ifdef PACKAGE_STRING
   printf("%s\n", PACKAGE_STRING);
#else
   printf("FastWordsCount 1.0.0\n");
#endif

   printf("Copyright (C) 2013-2026 Vincenzo Lo Cicero\n");
   printf("\nAuthor: Vincenzo Lo Cicero.\n");
#ifdef PACKAGE_BUGREPORT
   printf("e-mail: %s\n", PACKAGE_BUGREPORT);
#else
   printf("e-mail: vincenzolocicero68@gmail.com\n");
#endif

   printf("\nThis program is free software: you can redistribute it and/or modify\n");
   printf("it under the terms of the GNU General Public License as published by\n");
   printf("the Free Software Foundation, either version 3 of the License, or\n");
   printf("(at your option) any later version.\n");

   printf("\nThis program is distributed in the hope that it will be useful,\n");
   printf("but WITHOUT ANY WARRANTY; without even the implied warranty of\n");
   printf("MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n");
   printf("GNU General Public License for more details.\n");

   printf("You should have received a copy of the GNU General Public License\n");
   printf("along with this program.  If not, see <http://www.gnu.org/licenses/>.\n");
}

void PrintReport(const char *fileName, const FindRec *rec, size_t blockSize, double timeTaken, int showHeader)
{
	if (showHeader && fileName != NULL)
		printf("=== File: %s ===\n", fileName);

	printf("Time taken -> %5.5f seconds\n\n\n", timeTaken);
	printf("BLOCK_SIZE = %zu\n\n", blockSize);
	printf("bytes        : %llu\n", (unsigned long long)rec->countBytes);
	printf("rows         : %llu\n", (unsigned long long)rec->countRows);
	printf("longest row  : %llu\n", (unsigned long long)rec->maxRowLenght);
	printf("words        : %llu\n\n", (unsigned long long)rec->countWords);
	printf("longest word is long %llu characters\n\n", (unsigned long long)rec->maxWordLenght);
	printf("one of the longest words: \"%s\".\n\n", rec->szLongerWord);
}

// gcc -Wall -W -std=c99 -O3 -funroll-loops -I/usr/local/include -L/usr/local/lib words.c -o words -lvlcOptionParser

int main(int argc, char* argv[])
{
	FindRec myFindRec;
	clock_t c_start, c_end;
	double TimeTaken;
	size_t blockSize = BLOCK_SIZE;
	vlcopt_Parser_t parser;
	int32_t idGroup, idHelp, idVer, idBlock;
	int x;
	int exitCode = 0;

	// Fast-path: single file without options
	if (argc == 2 && argv[1][0] != '-')
	{
		InitFindRec(&myFindRec);
		c_start = clock();
		if (doCount(argv[1], &myFindRec, blockSize) != 0)
			return 1;
		c_end = clock();

		TimeTaken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

		PrintReport(NULL, &myFindRec, blockSize, TimeTaken, 0);

		return 0;
	}

	parser = vlcopt_InitParser();
	if (!parser)
		return -1;

	idGroup = vlcopt_AddGroup(parser, "Options", false, false);

	idHelp  = vlcopt_AddOption(parser, idGroup, 'h', "help", "Print this message and exit", false, MOB_OVERRIDE, 0, 0, "");

	idVer   = vlcopt_AddOption(parser, idGroup, 'v', "version", "Print version and license", false, MOB_OVERRIDE, 0, 0, "");

	idBlock = vlcopt_AddOption(parser, idGroup, 'b', "block-size", "Buffer size in bytes (default: 32768)", false, MOB_OVERRIDE, 1, 1, "int");

	vlcopt_SetPositionalArgsParams(parser, "FILES", 1, OR_MORE, "string");

	bool bParse = vlcopt_ParseArray(parser, argc, argv);

	idHelp = vlcopt_LookupLong(parser, "help");
	if (idHelp >= 0 && parser->arrayOptArgs[idHelp].countOccurrences > 0)
	{
		printf("%s", parser->strUsage);
		printf("\nNote: byte-oriented counting (Latin-1 ranges). "
		       "UTF-8 accented letters may be miscounted.\n");
		vlcopt_FreeParser(parser);
		return 0;
	}

	idVer = vlcopt_LookupLong(parser, "version");
	if (idVer >= 0 && parser->arrayOptArgs[idVer].countOccurrences > 0)
	{
		showMessage();
		vlcopt_FreeParser(parser);
		return 0;
	}

	if (!bParse)
	{
		printf("%s%s", parser->strUsage, parser->strErrors);
		vlcopt_FreeParser(parser);
		return -1;
	}

	if (parser->countPosArgs < 1)
	{
		printf("%sError: at least one input file must be specified.\n", parser->strUsage);
		vlcopt_FreeParser(parser);
		return -1;
	}

	idBlock = vlcopt_LookupLong(parser, "block-size");
	if (idBlock >= 0 && parser->arrayOptArgs[idBlock].countOccurrences > 0)
	{
		if (parser->arrayOptArgs[idBlock].arrayArgs->intValue > 0)
			blockSize = (size_t)parser->arrayOptArgs[idBlock].arrayArgs->intValue;
	}

	for (x = 0; x < parser->countPosArgs; x++)
	{
		const char *fileName = parser->arrayPosArgs[x].strValue;
		InitFindRec(&myFindRec);
		c_start = clock();
		int ret = doCount(fileName, &myFindRec, blockSize);
		c_end = clock();
		if (ret != 0)
		{
			exitCode = 1;
			continue;
		}
		TimeTaken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

		PrintReport(fileName, &myFindRec, blockSize, TimeTaken, parser->countPosArgs > 1);
	}

	vlcopt_FreeParser(parser);

	return exitCode;
}
