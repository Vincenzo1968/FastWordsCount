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

#include "my_utils.h"

// Stringhe localizzate per PrintReport e messaggi principali (Italiano / Inglese)
// Localized strings for PrintReport and main messages (Italian / English)
#define MSG_REP_TIME_IT      "Tempo impiegato -> %5.5f secondi\n\n\n"
#define MSG_REP_TIME_EN      "Time taken -> %5.5f seconds\n\n\n"

#define MSG_REP_BSIZE_IT     "BLOCK_SIZE = %zu\n\n"
#define MSG_REP_BSIZE_EN     "BLOCK_SIZE = %zu\n\n"

#define MSG_REP_BYTES_IT     "byte             : %llu\n"
#define MSG_REP_BYTES_EN     "bytes            : %llu\n"

#define MSG_REP_ROWS_IT      "righe            : %llu\n"
#define MSG_REP_ROWS_EN      "rows             : %llu\n"

#define MSG_REP_MAXROW_IT    "riga più lunga   : %llu\n"
#define MSG_REP_MAXROW_EN    "longest row      : %llu\n"

#define MSG_REP_WORDS_IT     "parole           : %llu\n\n"
#define MSG_REP_WORDS_EN     "words            : %llu\n\n"

#define MSG_REP_MAXWLEN_IT   "la parola più lunga è composta da %llu caratteri\n\n"
#define MSG_REP_MAXWLEN_EN   "longest word is long %llu characters\n\n"

#define MSG_REP_LONGEST_IT   "una delle parole più lunghe: \"%s\".\n\n"
#define MSG_REP_LONGEST_EN   "one of the longest words: \"%s\".\n\n"

#define MSG_ERR_NOFILE_IT    "%sErrore: deve essere specificato almeno un file di input.\n"
#define MSG_ERR_NOFILE_EN    "%sError: at least one input file must be specified.\n"

#define MSG_HELP_NOTE_IT     "\nNota: conteggio orientato ai byte (intervalli Latin-1). Le lettere accentate UTF-8 potrebbero essere conteggiate in modo errato.\n"
#define MSG_HELP_NOTE_EN     "\nNote: byte-oriented counting (Latin-1 ranges). UTF-8 accented letters may be miscounted.\n"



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
void PrintReport(const char *fileName, const FindRec *rec, size_t blockSize, double timeTaken, int showHeader, int bItalian);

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

void PrintReport(const char *fileName, const FindRec *rec, size_t blockSize, double timeTaken, int showHeader, int bItalian)
{
	if (showHeader && fileName != NULL)
		printf("=== File: %s ===\n", fileName);

	printf(bItalian ? MSG_REP_TIME_IT    : MSG_REP_TIME_EN,    timeTaken);
	printf(bItalian ? MSG_REP_BSIZE_IT   : MSG_REP_BSIZE_EN,   blockSize);
	printf(bItalian ? MSG_REP_BYTES_IT   : MSG_REP_BYTES_EN,   (unsigned long long)rec->countBytes);
	printf(bItalian ? MSG_REP_ROWS_IT    : MSG_REP_ROWS_EN,    (unsigned long long)rec->countRows);
	printf(bItalian ? MSG_REP_MAXROW_IT  : MSG_REP_MAXROW_EN,  (unsigned long long)rec->maxRowLenght);
	printf(bItalian ? MSG_REP_WORDS_IT   : MSG_REP_WORDS_EN,   (unsigned long long)rec->countWords);
	printf(bItalian ? MSG_REP_MAXWLEN_IT : MSG_REP_MAXWLEN_EN, (unsigned long long)rec->maxWordLenght);
	printf(bItalian ? MSG_REP_LONGEST_IT : MSG_REP_LONGEST_EN, rec->szLongerWord);
}

// gcc -Wall -W -std=c99 -O3 -funroll-loops -I/usr/local/include -L/usr/local/lib my_utils.c words.c -o words -lvlcOptionParser
// ./words ~/AAA_TXT/myfile.txt

int main(int argc, char* argv[])
{
	FindRec myFindRec;
	clock_t c_start, c_end;
	double TimeTaken;
	size_t blockSize = BLOCK_SIZE;
	vlcopt_Parser_t parser;
	int32_t idGroup, idHelp, idVer, idBlock, idHardwareInfo, idShowItalianMsg;
	int x;
	int exitCode = 0;
	
	int32_t bShowItalianMsg = 0;
	
	// Fast-path: single file without options
	if (argc == 2 && argv[1][0] != '-')
	{
		InitFindRec(&myFindRec);
		c_start = clock();
		if (doCount(argv[1], &myFindRec, blockSize) != 0)
			return 1;
		c_end = clock();

		TimeTaken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

		PrintReport(NULL, &myFindRec, blockSize, TimeTaken, 0, 0);

		return 0;
	}

	parser = vlcopt_InitParser();
	if (!parser)
		return -1;

	idGroup = vlcopt_AddGroup(parser, "Options", false, false);

	idHelp  = vlcopt_AddOption(parser, idGroup, 'h', "help", "Print this message and exit", false, MOB_OVERRIDE, 0, 0, "");

	idVer   = vlcopt_AddOption(parser, idGroup, 'v', "version", "Print version and license", false, MOB_OVERRIDE, 0, 0, "");

	idBlock = vlcopt_AddOption(parser, idGroup, 'b', "block-size", "Buffer size in bytes (default: 32768)", false, MOB_OVERRIDE, 1, 1, "int");
	
	idHardwareInfo = vlcopt_AddOption(parser, idGroup, 'w', "hardware-info", "The optional 'w' flag, if specified, prints information about the PC's hardware configuration.", false, MOB_OVERRIDE, 0, 0, "");
	
	idShowItalianMsg   = vlcopt_AddOption(parser, idGroup, 'i', "italian-msg", "show messages in Italian", false, MOB_OVERRIDE, 0, 0, "");

	vlcopt_SetPositionalArgsParams(parser, "FILES", 1, OR_MORE, "string");

	bool bParse = vlcopt_ParseArray(parser, argc, argv);
	
	idShowItalianMsg = vlcopt_LookupLong(parser, "italian-msg");
	if (idShowItalianMsg >= 0 && parser->arrayOptArgs[idShowItalianMsg].countOccurrences > 0)
	{
		bShowItalianMsg = 1;
	}

	idHelp = vlcopt_LookupLong(parser, "help");
	if (idHelp >= 0 && parser->arrayOptArgs[idHelp].countOccurrences > 0)
	{
		printf("%s", parser->strUsage);
		printf("%s", bShowItalianMsg ? MSG_HELP_NOTE_IT : MSG_HELP_NOTE_EN);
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
		printf(bShowItalianMsg ? MSG_ERR_NOFILE_IT : MSG_ERR_NOFILE_EN, parser->strUsage);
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

		PrintReport(fileName, &myFindRec, blockSize, TimeTaken, parser->countPosArgs > 1, bShowItalianMsg);
	}
	
	idHardwareInfo = vlcopt_LookupLong(parser, "hardware-info");
	if (idHardwareInfo >= 0 && parser->arrayOptArgs[idHardwareInfo].countOccurrences > 0)
	{
		PrintHardwareInfo(bShowItalianMsg);
	}

	vlcopt_FreeParser(parser);

	return exitCode;
}
