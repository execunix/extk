/* Ex Library.
   Copyright (C) 2001-2006 C.H Park <execunix@gmail.com>

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#ifndef __exutil_h__
#define __exutil_h__

#include <extype.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32_WCE
#define DIR_SEPARATOR			'\\'
#define DIR_SEPARATOR_S			"\\"
#define IS_DIR_SEPARATOR(c)		((c) == DIR_SEPARATOR || (c) == '/')
#define SEARCHPATH_SEPARATOR	';'
#define SEARCHPATH_SEPARATOR_S	";"
#else /* !_WIN32_WCE */
#define DIR_SEPARATOR			'/'
#define DIR_SEPARATOR_S			"/"
#define IS_DIR_SEPARATOR(c)		((c) == DIR_SEPARATOR)
#define SEARCHPATH_SEPARATOR	':'
#define SEARCHPATH_SEPARATOR_S	":"
#endif /* !_WIN32_WCE */

#ifdef _WIN32_WCE
#define ExGetUserName ExGetUserNameUtf8
#define ExGetRealName ExGetRealNameUtf8
#define ExGetHomeDir  ExGetHomeDirUtf8
#define ExGetTmpDir   ExGetTmpDirUtf8
#endif
const char* ExGetUserName(void);
const char* ExGetRealName(void);
const char* ExGetHomeDir(void);
const char* ExGetTmpDir(void);
const char* ExGetHostName(void);
const char* ExGetProgramName(void);
void        ExSetProgramName(const char* program_name);
const char* ExGetApplicationName(void);
void        ExSetApplicationName(const char* application_name);

const char* ExGetUserDataDir(void);
const char* ExGetUserConfigDir(void);
const char* ExGetUserCacheDir(void);
const char* const* ExGetSystemConfigDir(void);
const char* const* ExGetLanguageNames(void);

typedef enum {
	Ex_USERDIR_DESKTOP,
	Ex_USERDIR_DOCUMENTS,
	Ex_USERDIR_DOWNLOAD,
	Ex_USERDIR_MUSIC,
	Ex_USERDIR_PICTURES,
	Ex_USERDIR_PUBLIC_SHARE,
	Ex_USERDIR_TEMPLATES,
	Ex_USERDIR_VIDEOS,
	Ex_USER_N_DIRECTORIES
} ExUserDirectory;

const char* ExGetUserSpecialDir(ExUserDirectory directory);

typedef struct {
	const char* key;
	uint value;
} ExDebugKey;

uint ExParseDebugString(const char* string, const ExDebugKey* keys, uint nkeys);
int  ExSnprintf(char* string, ulong n, char const* format, ...);
int  ExVsnprintf(char* string, ulong n, char const* format, va_list args);
Bool ExPathIsAbsolute(const char* file_name);
const char* ExPathSkipRoot(const char* file_name);

#ifdef _WIN32_WCE
#define ExGetCurrentDir ExGetCurrentDirUtf8
#endif

char* ExGetCurrentDir(void);
char* ExPathGetBasename(const char* file_name);
char* ExPathGetDirname(const char* file_name);
void  ExNullifyPointer(void** nullify_location);

#ifdef _WIN32_WCE
#define ExGetEnv				ExGetEnvUtf8
#define ExSetEnv				ExSetEnvUtf8
#define ExUnsetEnv				ExUnsetEnvUtf8
#define ExFindProgramInPath		ExFindProgramInPathUtf8
#endif

const char* ExGetEnv(const char* variable);
Bool        ExSetEnv(const char* variable, const char* value, Bool overwrite);
void        ExUnsetEnv(const char* variable);
char**      ExListEnv(void);
const char* ExGetEnvNomalloc(const char* variable, char buffer[1024]);

typedef void (*ExVoidFunc)(void);

#ifdef _WIN32_WCE
int atexit(void (*)(void));
#define ex_atexit(func) atexit(func)
#else
void ex_atexit(ExVoidFunc func);
#endif

char* ExFindProgramInPath(const char* program);

typedef struct _ExTrashStack {
	struct _ExTrashStack* next;
} ExTrashStack;

static inline int
ExBitNthLSF(ulong mask, int nth_bit)
{
	if (nth_bit < -1)
		nth_bit = -1;
	while (nth_bit < ((Ex_SIZEOF_LONG * 8) - 1)) {
		nth_bit++;
		if (mask & (1UL << nth_bit))
			return nth_bit;
	}
	return -1;
}

static inline int
ExBitNthMSF(ulong mask, int nth_bit)
{
	if (nth_bit < 0 || nth_bit > Ex_SIZEOF_LONG * 8)
		nth_bit = Ex_SIZEOF_LONG * 8;
	while (nth_bit > 0) {
		nth_bit--;
		if (mask & (1UL << nth_bit))
			return nth_bit;
	}
	return -1;
}

static inline uint
ExBitStorage(ulong number)
{
	register uint n_bits = 0;
	do {
		n_bits++;
		number >>= 1;
	} while (number);
	return n_bits;
}

static inline void
ExTrashStackPush(ExTrashStack** stack_p, void* data_p)
{
	ExTrashStack* data = (ExTrashStack*)data_p;
	data->next = *stack_p;
	*stack_p = data;
}

static inline void*
ExTrashStackPop(ExTrashStack** stack_p)
{
	ExTrashStack* data;
	data = *stack_p;
	if (data) {
		*stack_p = data->next;
		data->next = NULL;
	}
	return data;
}

static inline void*
ExTrashStackPeek(ExTrashStack** stack_p)
{
	ExTrashStack* data;
	data = *stack_p;
	return data;
}

static inline uint
ExTrashStackHeight(ExTrashStack** stack_p)
{
	ExTrashStack* data;
	uint i = 0;
	for (data = *stack_p; data; data = data->next)
		i++;
	return i;
}

extern const int exlib_major_version;
extern const int exlib_minor_version;
extern const int exlib_micro_version;
extern const int exlib_interface_age;
extern const int exlib_binary_age;

const char* ExLibCheckVersion(int required_major, int required_minor, int required_micro);

#define ExLIB_CHECK_VERSION(major, minor, micro) \
		(Ex_MAJOR_VERSION > (major) || \
		(Ex_MAJOR_VERSION == (major) && Ex_MINOR_VERSION > (minor)) || \
		(Ex_MAJOR_VERSION == (major) && Ex_MINOR_VERSION == (minor) && Ex_MICRO_VERSION >= (micro)))

#ifdef __cplusplus
}
#endif

#endif//__exutil_h__
