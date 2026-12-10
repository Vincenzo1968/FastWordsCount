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

#ifndef MYUTILS_H
#define MYUTILS_H

#ifdef __cplusplus
#define BEGIN_C_DECLS \
	extern "C"        \
	{
#define END_C_DECLS }
#else /* !__cplusplus */
#define BEGIN_C_DECLS
#define END_C_DECLS
#endif /* __cplusplus */

#ifndef MAX_STRLEN
#define MAX_STRLEN 4096
#endif

#include <stdint.h>

BEGIN_C_DECLS

void PrintHardwareInfo(int32_t bItalian);

END_C_DECLS

#endif // MYUTILS_H
