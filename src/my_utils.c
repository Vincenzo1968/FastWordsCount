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
   along with this program.  If not, see <http://gnu.org>.
*/

#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <limits.h>
#include <ctype.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#if !defined(_WIN64) && !defined(_WIN32)
#include <termios.h>
#include <sys/sysinfo.h>
#include <sys/resource.h>
#include <sys/utsname.h>
#include <sched.h>
#endif

#include <pthread.h>

#if defined(_WIN64) || defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

#include "my_utils.h"

// Stringhe localizzate (Italiano / Inglese)
// Localized strings (Italian / English)
#define MSG_HEADER_IT         "Informazioni hardware e software:\n"
#define MSG_HEADER_EN         "Hardware and software information:\n"

#define MSG_COMP_CLANG_IT     "  Compilatore        : Clang %s\n"
#define MSG_COMP_CLANG_EN     "  Compiler           : Clang %s\n"
#define MSG_COMP_GCC_IT       "  Compilatore        : GCC %s\n"
#define MSG_COMP_GCC_EN       "  Compiler           : GCC %s\n"
#define MSG_COMP_MSVC_IT      "  Compilatore        : Microsoft Visual C++ (%d)\n"
#define MSG_COMP_MSVC_EN      "  Compiler           : Microsoft Visual C++ (%d)\n"
#define MSG_COMP_UNKNOWN_IT   "  Compilatore        : non identificato\n"
#define MSG_COMP_UNKNOWN_EN   "  Compiler           : unidentified\n"

#define MSG_BUILD_DEBUG_IT    "  Build              : DEBUG (-O0 -g)\n"
#define MSG_BUILD_DEBUG_EN    "  Build              : DEBUG (-O0 -g)\n"
#define MSG_BUILD_REL_IT      "  Build              : RELEASE (-O3)\n"
#define MSG_BUILD_REL_EN      "  Build              : RELEASE (-O3)\n"
#define MSG_OPT_ON_IT         "  Ottimizzazione     : attiva (livello %d)\n"
#define MSG_OPT_ON_EN         "  Optimization       : enabled (level %d)\n"
#define MSG_OPT_OFF_IT        "  Ottimizzazione     : non rilevata/disattivata\n"
#define MSG_OPT_OFF_EN        "  Optimization       : not detected/disabled\n"

#define MSG_STDC_IT           "  Standard C         : %s\n"
#define MSG_STDC_EN           "  C Standard         : %s\n"
#define MSG_STDC_PRE99_IT     "  Standard C         : versione precedente a C99\n"
#define MSG_STDC_PRE99_EN     "  C Standard         : pre-C99 version\n"

#define MSG_SYS_SECTION_IT    "\nSistema:\n"
#define MSG_SYS_SECTION_EN    "\nSystem:\n"
#define MSG_OS_NAME_IT        "  Sistema operativo : %s\n"
#define MSG_OS_NAME_EN        "  Operating system   : %s\n"
#define MSG_KERNEL_IT         "  Kernel             : %s\n"
#define MSG_KERNEL_EN         "  Kernel             : %s\n"
#define MSG_HW_ARCH_IT        "  Architettura HW    : %s\n"
#define MSG_HW_ARCH_EN        "  HW Architecture    : %s\n"

#define MSG_HW_SECTION_IT     "\nHardware:\n"
#define MSG_HW_SECTION_EN     "\nHardware:\n"
#define MSG_CPU_ONLINE_IT     "  CPU logiche online : %ld\n"
#define MSG_CPU_ONLINE_EN     "  Online logical CPUs: %ld\n"
#define MSG_CPU_ONLINE_WIN_IT "  CPU logiche online : %u\n"
#define MSG_CPU_ONLINE_WIN_EN "  Online logical CPUs: %u\n"
#define MSG_CPU_NOT_DET_IT    "  CPU logiche online : non rilevate\n"
#define MSG_CPU_NOT_DET_EN    "  Online logical CPUs: not detected\n"
#define MSG_OS_ARCH_IT        "  Architettura OS    : %s\n"
#define MSG_OS_ARCH_EN        "  OS Architecture    : %s\n"
#define MSG_UNKNOWN_IT        "Sconosciuta"
#define MSG_UNKNOWN_EN        "Unknown"
#define MSG_BUILD_ARCH_IT     "  Architettura build : %ld-bit\n"
#define MSG_BUILD_ARCH_EN     "  Build architecture : %ld-bit\n"
#define MSG_CPU_ALLOWED_IT    "  CPU consentite     : %d\n"
#define MSG_CPU_ALLOWED_EN    "  Allowed CPUs       : %d\n"
#define MSG_CPU_MODEL_IT      "  CPU                : %s\n"
#define MSG_CPU_MODEL_EN      "  CPU                : %s\n"
#define MSG_CPU_FREQ_IT       "  Frequenza max CPU  : %.2f GHz (valore dichiarato)\n"
#define MSG_CPU_FREQ_EN       "  Max CPU frequency  : %.2f GHz (declared value)\n"
#define MSG_RAM_TOTAL_IT      "  RAM totale         : %.2f GiB\n"
#define MSG_RAM_TOTAL_EN      "  Total RAM          : %.2f GiB\n"
#define MSG_RAM_AVAIL_IT      "  RAM disponibile    : %.2f GiB (utilizzo sistema stimato: %.1f%%)\n"
#define MSG_RAM_AVAIL_EN      "  Available RAM      : %.2f GiB (estimated system usage: %.1f%%)\n"
#define MSG_RAM_AVAIL_WIN_IT  "  RAM disponibile    : %.2f GiB (utilizzo sistema: %lu%%)\n"
#define MSG_RAM_AVAIL_WIN_EN  "  Available RAM      : %.2f GiB (system usage: %lu%%)\n"
#define MSG_PEAK_RSS_IT       "  Picco RSS processo : %.2f MiB\n"
#define MSG_PEAK_RSS_EN       "  Process peak RSS   : %.2f MiB\n"

void PrintHardwareInfo(int32_t bItalian)
{
    printf("%s", bItalian ? MSG_HEADER_IT : MSG_HEADER_EN);

    // Informazioni sul compilatore e sulla configurazione di build.
    // Information about the compiler and build configuration.
#if defined(__clang__)
    printf(bItalian ? MSG_COMP_CLANG_IT : MSG_COMP_CLANG_EN, __VERSION__);
#elif defined(__GNUC__)
    printf(bItalian ? MSG_COMP_GCC_IT : MSG_COMP_GCC_EN, __VERSION__);
#elif defined(_MSC_VER)
    printf(bItalian ? MSG_COMP_MSVC_IT : MSG_COMP_MSVC_EN, _MSC_VER);
#else
    printf("%s", bItalian ? MSG_COMP_UNKNOWN_IT : MSG_COMP_UNKNOWN_EN);
#endif

#if defined(MYPDFSEARCH_BUILD_DEBUG)
    printf("%s", bItalian ? MSG_BUILD_DEBUG_IT : MSG_BUILD_DEBUG_EN);
#elif defined(MYPDFSEARCH_BUILD_RELEASE)
    printf("%s", bItalian ? MSG_BUILD_REL_IT : MSG_BUILD_REL_EN);
#elif defined(__OPTIMIZE__)
    printf(bItalian ? MSG_OPT_ON_IT : MSG_OPT_ON_EN, __OPTIMIZE__);
#else
    printf("%s", bItalian ? MSG_OPT_OFF_IT : MSG_OPT_OFF_EN);
#endif

#if defined(__STDC_VERSION__)
#if __STDC_VERSION__ >= 201710L
#ifdef __STRICT_ANSI__
    printf(bItalian ? MSG_STDC_IT : MSG_STDC_EN, "C17");
#else
    printf(bItalian ? MSG_STDC_IT : MSG_STDC_EN, "GNU C17");
#endif
#elif __STDC_VERSION__ >= 201112L
#ifdef __STRICT_ANSI__
    printf(bItalian ? MSG_STDC_IT : MSG_STDC_EN, "C11");
#else
    printf(bItalian ? MSG_STDC_IT : MSG_STDC_EN, "GNU C11");
#endif
#elif __STDC_VERSION__ >= 199901L
#ifdef __STRICT_ANSI__
    printf(bItalian ? MSG_STDC_IT : MSG_STDC_EN, "C99");
#else
    printf(bItalian ? MSG_STDC_IT : MSG_STDC_EN, "GNU C99");
#endif
#else
    printf("%s", bItalian ? MSG_STDC_PRE99_IT : MSG_STDC_PRE99_EN);
#endif
#endif

#if defined(_WIN64) || defined(_WIN32)
    SYSTEM_INFO sysInfo;
    MEMORYSTATUSEX memStatus;

    GetNativeSystemInfo(&sysInfo);
    printf("%s", bItalian ? MSG_HW_SECTION_IT : MSG_HW_SECTION_EN);
    printf(bItalian ? MSG_CPU_ONLINE_WIN_IT : MSG_CPU_ONLINE_WIN_EN, sysInfo.dwNumberOfProcessors);
    if (sysInfo.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64)
        printf(bItalian ? MSG_OS_ARCH_IT : MSG_OS_ARCH_EN, "x64");
    else if (sysInfo.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_INTEL)
        printf(bItalian ? MSG_OS_ARCH_IT : MSG_OS_ARCH_EN, "x86");
    else
        printf(bItalian ? MSG_OS_ARCH_IT : MSG_OS_ARCH_EN, bItalian ? MSG_UNKNOWN_IT : MSG_UNKNOWN_EN);

    printf(bItalian ? MSG_BUILD_ARCH_IT : MSG_BUILD_ARCH_EN, (long)(sizeof(void *) * 8));

    // Il nome CPU viene letto dal Registro di sistema.
    // The CPU name is read from the Windows Registry.
    {
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                          "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                          0, KEY_READ, &hKey) == ERROR_SUCCESS)
        {
            char cpuName[256] = {0};
            DWORD bufferSize = sizeof(cpuName);
            if (RegQueryValueExA(hKey, "ProcessorNameString", NULL, NULL,
                                 (LPBYTE)cpuName, &bufferSize) == ERROR_SUCCESS)
            {
                printf(bItalian ? MSG_CPU_MODEL_IT : MSG_CPU_MODEL_EN, cpuName);
            }
            RegCloseKey(hKey);
        }
    }

    memStatus.dwLength = sizeof(memStatus);
    if (GlobalMemoryStatusEx(&memStatus))
    {
        double totalRamGiB = (double)memStatus.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
        double availRamGiB = (double)memStatus.ullAvailPhys / (1024.0 * 1024.0 * 1024.0);
        printf(bItalian ? MSG_RAM_TOTAL_IT : MSG_RAM_TOTAL_EN, totalRamGiB);
        printf(bItalian ? MSG_RAM_AVAIL_WIN_IT : MSG_RAM_AVAIL_WIN_EN,
               availRamGiB, memStatus.dwMemoryLoad);
    }

#else
    // Informazioni sul sistema operativo e sul kernel.
    // Information about the operating system and the kernel.
    struct utsname osInfo;
    if (uname(&osInfo) == 0)
    {
        printf("%s", bItalian ? MSG_SYS_SECTION_IT : MSG_SYS_SECTION_EN);
        printf(bItalian ? MSG_OS_NAME_IT : MSG_OS_NAME_EN, osInfo.sysname);
        printf(bItalian ? MSG_KERNEL_IT : MSG_KERNEL_EN, osInfo.release);
        printf(bItalian ? MSG_HW_ARCH_IT : MSG_HW_ARCH_EN, osInfo.machine);
    }

    // CPU logiche visibili al sistema.
    // Logical CPUs visible to the system.
    {
        long numProcessors = sysconf(_SC_NPROCESSORS_ONLN);
        printf("%s", bItalian ? MSG_HW_SECTION_IT : MSG_HW_SECTION_EN);
        if (numProcessors > 0)
            printf(bItalian ? MSG_CPU_ONLINE_IT : MSG_CPU_ONLINE_EN, numProcessors);
        else
            printf("%s", bItalian ? MSG_CPU_NOT_DET_IT : MSG_CPU_NOT_DET_EN);
    }

    printf(bItalian ? MSG_BUILD_ARCH_IT : MSG_BUILD_ARCH_EN, (long)(sizeof(void *) * 8));

    // CPU logiche consentite al processo secondo la CPU affinity.
    // Logical CPUs permitted for the process according to CPU affinity.
#if defined(__linux__)
    {
        cpu_set_t cpuSet;
        CPU_ZERO(&cpuSet);
        if (sched_getaffinity(0, sizeof(cpuSet), &cpuSet) == 0)
        {
			int allowedCpus = CPU_COUNT(&cpuSet);
			if (allowedCpus > 0)
			printf(bItalian ? MSG_CPU_ALLOWED_IT : MSG_CPU_ALLOWED_EN, allowedCpus);
		}
	}
#endif

	// Modello CPU letto da /proc/cpuinfo.
	// CPU model read from /proc/cpuinfo.
	{
		FILE *fpCpu = fopen("/proc/cpuinfo", "r");
		if (fpCpu != NULL)
		{
			char line[512];
			while (fgets(line, sizeof(line), fpCpu) != NULL)
			{
				if (strncmp(line, "model name", 10) == 0)
				{
					char *colon = strchr(line, ':');
					if (colon != NULL)
					{
						char *cpuName = colon + 1;
						size_t len;
						while (*cpuName == ' ' || *cpuName == '\t')
							cpuName++;
						len = strlen(cpuName);
						while (len > 0 && (cpuName[len - 1] == '\n' || cpuName[len - 1] == '\r'))
							cpuName[--len] = '\0';
						printf(bItalian ? MSG_CPU_MODEL_IT : MSG_CPU_MODEL_EN, cpuName);
					}
					break;
				}
			}
			
			fclose(fpCpu);
		}
	}

	// Frequenza massima dichiarata dal driver cpufreq (non frequenza istantanea).
	// Maximum frequency reported by the cpufreq driver (not the instantaneous frequency).
	{
		FILE *fpFreq = fopen("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq", "r");
		if (fpFreq != NULL)
		{
			unsigned long maxFreqKHz;
		
			if (fscanf(fpFreq, "%lu", &maxFreqKHz) == 1)
				printf(bItalian ? MSG_CPU_FREQ_IT : MSG_CPU_FREQ_EN, (double)maxFreqKHz / 1000000.0);
		
			fclose(fpFreq);
		}
	}
	
	// Memoria complessiva del sistema: fotografia al termine del test.
	// Total system memory: snapshot taken at the end of the test.
	{
		FILE *fpMem = fopen("/proc/meminfo", "r");
		if (fpMem != NULL)
		{
			char line[256];
			unsigned long long memTotal = 0;
			unsigned long long memAvailable = 0;
			while (fgets(line, sizeof(line), fpMem) != NULL)
			{
				if (strncmp(line, "MemTotal:", 9) == 0)
					(void)sscanf(line, "MemTotal: %llu", &memTotal);
				else if (strncmp(line, "MemAvailable:", 13) == 0)
					(void)sscanf(line, "MemAvailable: %llu", &memAvailable);
				if (memTotal > 0 && memAvailable > 0)
					break;
			}
			fclose(fpMem);
			if (memTotal > 0)
			{
				double totalRamGiB = (double)memTotal / (1024.0 * 1024.0);
				double availRamGiB = (double)memAvailable / (1024.0 * 1024.0);
				double usedPercent = 0.0;
				
				if (memAvailable <= memTotal)
					usedPercent = ((double)(memTotal - memAvailable) / (double)memTotal) * 100.0;
					
				printf(bItalian ? MSG_RAM_TOTAL_IT : MSG_RAM_TOTAL_EN, totalRamGiB);
				printf(bItalian ? MSG_RAM_AVAIL_IT : MSG_RAM_AVAIL_EN, availRamGiB, usedPercent);
			}
		}
	}
	
	// Picco di memoria residente (RSS) del solo processo corrente.
	// Peak resident set size (RSS) of the current process only.
	{
		struct rusage processUsage;
		if (getrusage(RUSAGE_SELF, &processUsage) == 0)
		{
			// Linux esprime ru_maxrss in KiB; macOS lo esprime in byte.
			// Linux expresses ru_maxrss in KiB; macOS expresses it in bytes.
#if defined(APPLE)
			printf(bItalian ? MSG_PEAK_RSS_IT : MSG_PEAK_RSS_EN,
			(double)processUsage.ru_maxrss / (1024.0 * 1024.0));
#else
			printf(bItalian ? MSG_PEAK_RSS_IT : MSG_PEAK_RSS_EN,
			(double)processUsage.ru_maxrss / 1024.0);
#endif
		}
	}
#endif

}

