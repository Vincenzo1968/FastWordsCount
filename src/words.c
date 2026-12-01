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
#include <malloc.h>
#include <stdint.h>
#include <time.h>

#include <vlcoptParser.h>


//#define BLOCK_SIZE 4096
//#define BLOCK_SIZE 8192
//#define BLOCK_SIZE 16384
#define BLOCK_SIZE 32768

#define MAX_WORD_BUF 1024

typedef struct tagFindRec
{
	uint64_t countChars;
	uint64_t countRows;
	uint64_t maxRowLenght;
	uint64_t countWords;
	uint64_t maxWordLenght;	
	char szLongerWord[MAX_WORD_BUF];	
} FindRec;


void InitFindRec(FindRec *myFindRec);
void doCount(const char *szFileName, FindRec *myFindRec, size_t blockSize);
int  isValidSeparatorChar(int c);
int isValidWordChar(int c);
void PrintHelp(const char *szProg);
void ExtractFileName(const char *szPathName, char *szFileName);

/*---------------------------------------------------------------------------------------------------------------------*/

void InitFindRec(FindRec *myFindRec)
{
	myFindRec->countChars = 0;
	myFindRec->countRows = 0;
	myFindRec->maxRowLenght = 0;
	myFindRec->countWords = 0;
	myFindRec->maxWordLenght = 0;		
	myFindRec->szLongerWord[0] = '\0';
}

void doCount(const char *szFileName, FindRec *myFindRec, size_t blockSize)
{
	uint64_t x;
	int myChar;
	uint64_t index1;
	uint64_t column;
	uint64_t maxWordLenght;	
	uint64_t blockLen;
	FILE *fp;
	//char szWord[1024];
	char szWord[MAX_WORD_BUF];
	unsigned char *myBlock = NULL;
	
	szWord[0] = '\0';
		
	fp = fopen( szFileName, "rb");
	if ( fp == NULL )
	{
		printf("Error opening file %s.\n", szFileName);
		return;
	}

	myBlock = ( unsigned char *) malloc( sizeof( unsigned char) * blockSize);
	if ( ! myBlock )
	{
		printf("insufficient memory.\n");
		fclose( fp);
		return;
	}
	
	x = 0;
	blockLen = 0;
	column = 0;
	maxWordLenght = 0;
	index1 = 0;
	myFindRec->countChars = 0;
	myFindRec->countWords = 0;
	myFindRec->countRows = 0;
	myFindRec->maxWordLenght = 0;
	myFindRec->maxRowLenght = 0;
	while ( (blockLen = fread(myBlock, 1, blockSize, fp)) )
	{
		myFindRec->countChars += blockLen;
		
		while ( index1 < blockLen )
		{
			if ( myBlock[index1] == '\n' )
			{
				myFindRec->countRows++;
				if ( column > myFindRec->maxRowLenght )
					myFindRec->maxRowLenght = column;
				column = 1;
			}
			else
			{
				column++;
			}
			
			if ( isValidWordChar(myBlock[index1]) )			
			{
				maxWordLenght++;
				if ( x < MAX_WORD_BUF - 1 )
				{
					szWord[x++] = myBlock[index1];
				}
			}			
			else
			{
				if ( x > 0 )
				{
					myChar = (unsigned char)szWord[0];
					if (
					     (myChar >= 'A' && myChar <= 'Z') || (myChar >= 'a' && myChar <= 'z')
					     || (myChar >= 128 && myChar <= 154) || (myChar >= 224 && myChar <= 237)
					   )
					{
						myFindRec->countWords++;
						
						szWord[x] = '\0';					
						
						if ( maxWordLenght > myFindRec->maxWordLenght )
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
	
	// Gestione dell'eventuale ultima parola alla fine del file senza separatore finale
	if ( x > 0 )
	{
		myChar = (unsigned char)szWord[0];
		if (
		     (myChar >= 'A' && myChar <= 'Z') || (myChar >= 'a' && myChar <= 'z')
		     || (myChar >= 128 && myChar <= 154) || (myChar >= 224 && myChar <= 237)
		   )
		{
			myFindRec->countWords++;
			
			szWord[x] = '\0';					
			
			if ( maxWordLenght > myFindRec->maxWordLenght )
			{
				myFindRec->maxWordLenght = maxWordLenght;				
				strcpy(myFindRec->szLongerWord, szWord);
			}
		}
	}

	fclose(fp);

	free(myBlock);
}

int isValidSeparatorChar(int c)
{
	if (
		(c >= 65 && c <= 90)	||
		(c >= 97 && c <= 122)	|| 
		(c >= 192 && c <= 214)	||
		(c >= 217 && c <= 246)	||
		(c >= 249 && c <= 255) 
	 )
		return 0;
	
	return 1;	
}

int isValidWordChar(int c)
{
	if (
		(c >= 65 && c <= 90)	||
		(c >= 97 && c <= 122)	|| 
		(c >= 192 && c <= 214)	||
		(c >= 217 && c <= 246)	||
		(c >= 249 && c <= 255) 
	 )
		return 1;
	
	return 0;	
}

void PrintHelp(const char *szProg)
{
	//printf("\n\nUso: %s NomeFileInput\n\n", szProg);
	printf("\n\nUsage: %s InputFileName\n\n", szProg);	
}

void ExtractFileName(const char *szPathName, char *szFileName) 
{
	int k, i, x;
	char c;

	k = strlen(szPathName);

/* #ifdef __linux__ || __gnu_linux__ */
#if __linux__ || __gnu_linux__ || __APPLE__
	c = '/';
#else
	c = '\\';
#endif

	i = k - 1;
	while ( i >= 0 )
	{
		if ( szPathName[i] == c )
			break;
		i--;
	}
	i++;
	x = 0;
	for (;;)
	{
		szFileName[x] = szPathName[i];
		if (szFileName[x] == '\0' || szFileName[x] == '.' )
			break;
		x++;
		i++;
	}
	szFileName[x] = '\0';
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
	
	/* Fast-path: singolo file senza opzioni (evita overhead di init parser) */
	/* Fast-path: singolo file senza opzioni (evita overhead di init parser) */
	if ( argc == 2 && argv[1][0] != '-' )
	{
		InitFindRec(&myFindRec);
		c_start = clock();
		doCount(argv[1], &myFindRec, blockSize);
		c_end = clock();

		TimeTaken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

		printf("Time taken -> %5.5f seconds\n\n\n", TimeTaken);
		printf("BLOCK_SIZE = %zu\n\n", blockSize);
		printf("characters   : %llu\n", (unsigned long long)myFindRec.countChars);
		printf("rows         : %llu\n", (unsigned long long)myFindRec.countRows);
		printf("longest row  : %llu\n", (unsigned long long)(myFindRec.maxRowLenght > 0 ? myFindRec.maxRowLenght - 1 : 0));
		printf("words        : %llu\n\n", (unsigned long long)myFindRec.countWords);
		printf("longest word is long %llu characters\n\n", (unsigned long long)myFindRec.maxWordLenght);
		printf("one of the longest words: \"%s\".\n\n", myFindRec.szLongerWord);

		return 0;
	}

	parser = vlcopt_InitParser();
	if ( !parser )
		return -1;

	idGroup = vlcopt_AddGroup(parser, "Options", false, false);
	
	idHelp  = vlcopt_AddOption(parser, idGroup, 'h', "help", "Print this message and exit", false, MOB_OVERRIDE, 0, 0, "");
	
	idVer   = vlcopt_AddOption(parser, idGroup, 'v', "version", "Print version and license", false, MOB_OVERRIDE, 0, 0, "");
	
	idBlock = vlcopt_AddOption(parser, idGroup, 'b', "block-size", "Buffer size in bytes (default: 32768)", false, MOB_OVERRIDE, 1, 1, "int");

	vlcopt_SetPositionalArgsParams(parser, "FILES", 1, OR_MORE, "string");
	//vlcopt_SetPositionalArgsParams(parser, "FILES", 0, OR_MORE, "string");

	bool bParse = vlcopt_ParseArray(parser, argc, argv);
	
	idHelp = vlcopt_LookupLong(parser, "help");
	if ( idHelp >= 0 && parser->arrayOptArgs[idHelp].countOccurrences > 0 )
	{
		printf("%s", parser->strUsage);
		vlcopt_FreeParser(parser);
		return 0;
	}

	idVer = vlcopt_LookupLong(parser, "version");
	if ( idVer >= 0 && parser->arrayOptArgs[idVer].countOccurrences > 0 )
	{
		showMessage();
		vlcopt_FreeParser(parser);
		return 0;
	}

	if ( !bParse )
	{
		printf("%s%s", parser->strUsage, parser->strErrors);
		vlcopt_FreeParser(parser);
		return -1;
	}

	if ( parser->countPosArgs < 1 )
	{
		printf("%sError: at least one input file must be specified.\n", parser->strUsage);
		vlcopt_FreeParser(parser);
		return -1;
	}

	idBlock = vlcopt_LookupLong(parser, "block-size");
	if ( idBlock >= 0 && parser->arrayOptArgs[idBlock].countOccurrences > 0 )
	{
		if ( parser->arrayOptArgs[idBlock].arrayArgs->intValue > 0 )
			blockSize = (size_t)parser->arrayOptArgs[idBlock].arrayArgs->intValue;
	}
	
	if ( idBlock >= 0 && parser->arrayOptArgs[idBlock].countOccurrences > 0 )
	{
		if ( parser->arrayOptArgs[idBlock].arrayArgs[0].intValue > 0 )
			blockSize = (size_t)parser->arrayOptArgs[idBlock].arrayArgs[0].intValue;
	}
	
	for ( x = 0; x < parser->countPosArgs; x++ )
	{
		const char *fileName = parser->arrayPosArgs[x].strValue;
		InitFindRec(&myFindRec);
		c_start = clock();
		doCount(fileName, &myFindRec, blockSize);
		c_end = clock();
		TimeTaken = (double)(c_end - c_start) / CLOCKS_PER_SEC;

		if ( parser->countPosArgs > 1 )
			printf("=== File: %s ===\n", fileName);
		printf("Time taken -> %5.5f seconds\n\n\n", TimeTaken);
		printf("BLOCK_SIZE = %zu\n\n", blockSize);
		printf("characters   : %llu\n", (unsigned long long)myFindRec.countChars);
		printf("rows         : %llu\n", (unsigned long long)myFindRec.countRows);
		printf("longest row  : %llu\n", (unsigned long long)(myFindRec.maxRowLenght > 0 ? myFindRec.maxRowLenght - 1 : 0));
		printf("words        : %llu\n\n", (unsigned long long)myFindRec.countWords);
		printf("longest word is long %llu characters\n\n", (unsigned long long)myFindRec.maxWordLenght);
		printf("one of the longest words: \"%s\".\n\n", myFindRec.szLongerWord);
	}
	
    // Gestione di help, versione, errori di parsing, blocco opzionale e ciclo sui file posizionali con rilascio del parser
    vlcopt_FreeParser(parser);
    
    return 0;
}

/*
int main(int argc, char* argv[])
{
	FindRec myFindRec;
	clock_t c_start, c_end;
	double TimeTaken;
	
	if ( argc < 2 )
	{

#if __linux__ || __gnu_linux__ || __APPLE__
		PrintHelp(argv[0]);
#else
		ExtractFileName(argv[0], szExeName);
		PrintHelp(szExeName);
#endif

	showMessage();

		return -1;
	}
	
	InitFindRec(&myFindRec);
		
	c_start = clock();
	doCount(argv[1], &myFindRec);
	c_end = clock();
	
	TimeTaken = (double)(c_end - c_start) / CLOCKS_PER_SEC;
	//printf("Tempo impiegato -> %5.5f secondi\n\n", TimeTaken);	
	printf("Time taken -> %5.5f seconds\n\n", TimeTaken);	

	printf("\n");
	
	//printf("Il file \"%s\" contiene %llu caratteri.\n", argv[1], myFindRec.countChars);
	//printf("Il file contiene %d righe.\n", myFindRec.countRows);
	//printf("La riga più lunga è lunga %d byte.\n", myFindRec.maxRowLenght - 1);
	//printf("Nel file ci sono %d parole.\n", myFindRec.countWords);	
	//printf("\nLa parola più lunga è lunga %d byte.\n", myFindRec.maxWordLenght);
	//printf("\nEcco una delle parole più lunghe: \"%s\".\n", myFindRec.szLongerWord);	
	
	printf("BLOCK_SIZE = %d\n\n", BLOCK_SIZE);
	
	printf("characters   : %llu\n", (unsigned long long)myFindRec.countChars);		
	printf("rows         : %llu\n", (unsigned long long)myFindRec.countRows);
	printf("longest row  : %llu\n", (unsigned long long)myFindRec.maxRowLenght - 1);
	printf("words        : %llu\n", (unsigned long long)myFindRec.countWords);	
	printf("\nlongest word is long %llu characters\n", (unsigned long long)myFindRec.maxWordLenght);
	printf("\none of the longest words: \"%s\".\n", myFindRec.szLongerWord);
	
	printf("\n");
					
	return 0;
}
*/
