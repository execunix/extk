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

#ifndef __exunicode_h__
#define __exunicode_h__

#include <extype.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef const uint32 cunichar;
typedef       uint32  unichar;

/* These are the possible character classifications.
 * See http://www.unicode.org/Public/UNIDATA/UCD.html#General_Category_Values
 */
typedef enum {
	Ex_UNICODE_CONTROL,
	Ex_UNICODE_FORMAT,
	Ex_UNICODE_UNASSIGNED,
	Ex_UNICODE_PRIVATE_USE,
	Ex_UNICODE_SURROGATE,
	Ex_UNICODE_LOWERCASE_LETTER,
	Ex_UNICODE_MODIFIER_LETTER,
	Ex_UNICODE_OTHER_LETTER,
	Ex_UNICODE_TITLECASE_LETTER,
	Ex_UNICODE_UPPERCASE_LETTER,
	Ex_UNICODE_COMBINING_MARK,
	Ex_UNICODE_ENCLOSING_MARK,
	Ex_UNICODE_NON_SPACING_MARK,
	Ex_UNICODE_DECIMAL_NUMBER,
	Ex_UNICODE_LETTER_NUMBER,
	Ex_UNICODE_OTHER_NUMBER,
	Ex_UNICODE_CONNECT_PUNCTUATION,
	Ex_UNICODE_DASH_PUNCTUATION,
	Ex_UNICODE_CLOSE_PUNCTUATION,
	Ex_UNICODE_FINAL_PUNCTUATION,
	Ex_UNICODE_INITIAL_PUNCTUATION,
	Ex_UNICODE_OTHER_PUNCTUATION,
	Ex_UNICODE_OPEN_PUNCTUATION,
	Ex_UNICODE_CURRENCY_SYMBOL,
	Ex_UNICODE_MODIFIER_SYMBOL,
	Ex_UNICODE_MATH_SYMBOL,
	Ex_UNICODE_OTHER_SYMBOL,
	Ex_UNICODE_LINE_SEPARATOR,
	Ex_UNICODE_PARAGRAPH_SEPARATOR,
	Ex_UNICODE_SPACE_SEPARATOR
} ExUnicodeType;

/* These are the possible line break classifications.
 * Note that new types may be added in the future.
 * Implementations may regard unknown values like Ex_UNICODE_BREAK_UNKNOWN
 * See http://www.unicode.org/unicode/reports/tr14/
 */
typedef enum {
	Ex_UNICODE_BREAK_MANDATORY,
	Ex_UNICODE_BREAK_CARRIAGE_RETURN,
	Ex_UNICODE_BREAK_LINE_FEED,
	Ex_UNICODE_BREAK_COMBINING_MARK,
	Ex_UNICODE_BREAK_SURROGATE,
	Ex_UNICODE_BREAK_ZERO_WIDTH_SPACE,
	Ex_UNICODE_BREAK_INSEPARABLE,
	Ex_UNICODE_BREAK_NON_BREAKING_GLUE,
	Ex_UNICODE_BREAK_CONTINGENT,
	Ex_UNICODE_BREAK_SPACE,
	Ex_UNICODE_BREAK_AFTER,
	Ex_UNICODE_BREAK_BEFORE,
	Ex_UNICODE_BREAK_BEFORE_AND_AFTER,
	Ex_UNICODE_BREAK_HYPHEN,
	Ex_UNICODE_BREAK_NON_STARTER,
	Ex_UNICODE_BREAK_OPEN_PUNCTUATION,
	Ex_UNICODE_BREAK_CLOSE_PUNCTUATION,
	Ex_UNICODE_BREAK_QUOTATION,
	Ex_UNICODE_BREAK_EXCLAMATION,
	Ex_UNICODE_BREAK_IDEOGRAPHIC,
	Ex_UNICODE_BREAK_NUMERIC,
	Ex_UNICODE_BREAK_INFIX_SEPARATOR,
	Ex_UNICODE_BREAK_SYMBOL,
	Ex_UNICODE_BREAK_ALPHABETIC,
	Ex_UNICODE_BREAK_PREFIX,
	Ex_UNICODE_BREAK_POSTFIX,
	Ex_UNICODE_BREAK_COMPLEX_CONTEXT,
	Ex_UNICODE_BREAK_AMBIGUOUS,
	Ex_UNICODE_BREAK_UNKNOWN,
	Ex_UNICODE_BREAK_NEXT_LINE,
	Ex_UNICODE_BREAK_WORD_JOINER,
	Ex_UNICODE_BREAK_HANGUL_L_JAMO,
	Ex_UNICODE_BREAK_HANGUL_V_JAMO,
	Ex_UNICODE_BREAK_HANGUL_T_JAMO,
	Ex_UNICODE_BREAK_HANGUL_LV_SYLLABLE,
	Ex_UNICODE_BREAK_HANGUL_LVT_SYLLABLE
} ExUnicodeBreakType;

typedef enum {
	/* ISO 15924 code */
	Ex_UNICODE_SCRIPT_INVALID_CODE		= -1,
	Ex_UNICODE_SCRIPT_COMMON			= 0,	/* Zyyy */
	Ex_UNICODE_SCRIPT_INHERITED,				/* Qaai */
	Ex_UNICODE_SCRIPT_ARABIC,					/* Arab */
	Ex_UNICODE_SCRIPT_ARMENIAN,					/* Armn */
	Ex_UNICODE_SCRIPT_BENGALI,					/* Beng */
	Ex_UNICODE_SCRIPT_BOPOMOFO,					/* Bopo */
	Ex_UNICODE_SCRIPT_CHEROKEE,					/* Cher */
	Ex_UNICODE_SCRIPT_COPTIC,					/* Qaac */
	Ex_UNICODE_SCRIPT_CYRILLIC,					/* Cyrl (Cyrs) */
	Ex_UNICODE_SCRIPT_DESERET,					/* Dsrt */
	Ex_UNICODE_SCRIPT_DEVANAGARI,				/* Deva */
	Ex_UNICODE_SCRIPT_ETHIOPIC,					/* Ethi */
	Ex_UNICODE_SCRIPT_GEORGIAN,					/* Geor (Geon, Geoa) */
	Ex_UNICODE_SCRIPT_GOTHIC,					/* Goth */
	Ex_UNICODE_SCRIPT_GREEK,					/* Grek */
	Ex_UNICODE_SCRIPT_GUJARATI,					/* Gujr */
	Ex_UNICODE_SCRIPT_GURMUKHI,					/* Guru */
	Ex_UNICODE_SCRIPT_HAN,						/* Hani */
	Ex_UNICODE_SCRIPT_HANGUL,					/* Hang */
	Ex_UNICODE_SCRIPT_HEBREW,					/* Hebr */
	Ex_UNICODE_SCRIPT_HIRAGANA,					/* Hira */
	Ex_UNICODE_SCRIPT_KANNADA,					/* Knda */
	Ex_UNICODE_SCRIPT_KATAKANA,					/* Kana */
	Ex_UNICODE_SCRIPT_KHMER,					/* Khmr */
	Ex_UNICODE_SCRIPT_LAO,						/* Laoo */
	Ex_UNICODE_SCRIPT_LATIN,					/* Latn (Latf, Latg) */
	Ex_UNICODE_SCRIPT_MALAYALAM,				/* Mlym */
	Ex_UNICODE_SCRIPT_MONGOLIAN,				/* Mong */
	Ex_UNICODE_SCRIPT_MYANMAR,					/* Mymr */
	Ex_UNICODE_SCRIPT_OGHAM,					/* Ogam */
	Ex_UNICODE_SCRIPT_OLD_ITALIC,				/* Ital */
	Ex_UNICODE_SCRIPT_ORIYA,					/* Orya */
	Ex_UNICODE_SCRIPT_RUNIC,					/* Runr */
	Ex_UNICODE_SCRIPT_SINHALA,					/* Sinh */
	Ex_UNICODE_SCRIPT_SYRIAC,					/* Syrc (Syrj, Syrn, Syre) */
	Ex_UNICODE_SCRIPT_TAMIL,					/* Taml */
	Ex_UNICODE_SCRIPT_TELUGU,					/* Telu */
	Ex_UNICODE_SCRIPT_THAANA,					/* Thaa */
	Ex_UNICODE_SCRIPT_THAI,						/* Thai */
	Ex_UNICODE_SCRIPT_TIBETAN,					/* Tibt */
	Ex_UNICODE_SCRIPT_CANADIAN_ABORIGINAL,		/* Cans */
	Ex_UNICODE_SCRIPT_YI,						/* Yiii */
	Ex_UNICODE_SCRIPT_TAGALOG,					/* Tglg */
	Ex_UNICODE_SCRIPT_HANUNOO,					/* Hano */
	Ex_UNICODE_SCRIPT_BUHID,					/* Buhd */
	Ex_UNICODE_SCRIPT_TAGBANWA,					/* Tagb */
	/* Unicode-4.0 additions */
	Ex_UNICODE_SCRIPT_BRAILLE,					/* Brai */
	Ex_UNICODE_SCRIPT_CYPRIOT,					/* Cprt */
	Ex_UNICODE_SCRIPT_LIMBU,					/* Limb */
	Ex_UNICODE_SCRIPT_OSMANYA,					/* Osma */
	Ex_UNICODE_SCRIPT_SHAVIAN,					/* Shaw */
	Ex_UNICODE_SCRIPT_LINEAR_B,					/* Linb */
	Ex_UNICODE_SCRIPT_TAI_LE,					/* Tale */
	Ex_UNICODE_SCRIPT_UGARITIC,					/* Ugar */
	/* Unicode-4.1 additions */
	Ex_UNICODE_SCRIPT_NEW_TAI_LUE,				/* Talu */
	Ex_UNICODE_SCRIPT_BUGINESE,					/* Bugi */
	Ex_UNICODE_SCRIPT_GLAGOLITIC,				/* Glag */
	Ex_UNICODE_SCRIPT_TIFINAGH,					/* Tfng */
	Ex_UNICODE_SCRIPT_SYLOTI_NAGRI,				/* Sylo */
	Ex_UNICODE_SCRIPT_OLD_PERSIAN,				/* Xpeo */
	Ex_UNICODE_SCRIPT_KHAROSHTHI,				/* Khar */
	/* Unicode-5.0 additions */
	Ex_UNICODE_SCRIPT_UNKNOWN,					/* Zzzz */
	Ex_UNICODE_SCRIPT_BALINESE,					/* Bali */
	Ex_UNICODE_SCRIPT_CUNEIFORM,				/* Xsux */
	Ex_UNICODE_SCRIPT_PHOENICIAN,				/* Phnx */
	Ex_UNICODE_SCRIPT_PHAGS_PA,					/* Phag */
	Ex_UNICODE_SCRIPT_NKO,						/* Nkoo */
	/* Unicode-5.1 additions */
	Ex_UNICODE_SCRIPT_KAYAH_LI,					/* Kali */
	Ex_UNICODE_SCRIPT_LEPCHA,					/* Lepc */
	Ex_UNICODE_SCRIPT_REJANG,					/* Rjng */
	Ex_UNICODE_SCRIPT_SUNDANESE,				/* Sund */
	Ex_UNICODE_SCRIPT_SAURASHTRA,				/* Saur */
	Ex_UNICODE_SCRIPT_CHAM,						/* Cham */
	Ex_UNICODE_SCRIPT_OL_CHIKI,					/* Olck */
	Ex_UNICODE_SCRIPT_VAI,						/* Vaii */
	Ex_UNICODE_SCRIPT_CARIAN,					/* Cari */
	Ex_UNICODE_SCRIPT_LYCIAN,					/* Lyci */
	Ex_UNICODE_SCRIPT_LYDIAN					/* Lydi */
} ExUnicodeScript;

/* Returns TRUE if current locale uses UTF-8 charset.  If CHARSET is
 * not null, sets *CHARSET to the name of the current locale's
 * charset.  This value is statically allocated, and should be copied
 * in case the locale's charset will be changed later using setlocale()
 * or in some other way.
 */
Bool ExGetCharset(const char** charset);

/* These are all analogs of the <ctype.h> functions.
 */
Bool ExUnicharIsAlnum(unichar c);
Bool ExUnicharIsAlpha(unichar c);
Bool ExUnicharIsCntrl(unichar c);
Bool ExUnicharIsDigit(unichar c);
Bool ExUnicharIsGraph(unichar c);
Bool ExUnicharIsLower(unichar c);
Bool ExUnicharIsPrint(unichar c);
Bool ExUnicharIsPunct(unichar c);
Bool ExUnicharIsSpace(unichar c);
Bool ExUnicharIsUpper(unichar c);
Bool ExUnicharIsXdigit(unichar c);
Bool ExUnicharIsTitle(unichar c);
Bool ExUnicharIsDefined(unichar c);
Bool ExUnicharIsWide(unichar c);
Bool ExUnicharIsWideKcj(unichar c);
Bool ExUnicharIsZeroWidth(unichar c);
Bool ExUnicharIsMark(unichar c);

/* More <ctype.h> functions.  These convert between the three cases.
 * See the Unicode book to understand title case.  */
unichar ExUnicharToUpper(unichar c);
unichar ExUnicharToLower(unichar c);
unichar ExUnicharToTitle(unichar c);

/* If C is a digit (according to `ExUnicharIsDigit'), then return its
   numeric value.  Otherwise return -1.  */
int ExUnicharDigitValue(unichar c);

int ExUnicharXdigitValue(unichar c);

/* Return the Unicode character type of a given character.  */
ExUnicodeType ExUnicharType(unichar c);

/* Return the line break property for a given character */
ExUnicodeBreakType ExUnicharBreakType(unichar c);

/* Returns the combining class for a given character */
int ExUnicharCombiningClass(unichar uc);

/* Compute canonical ordering of a string in-place.  This rearranges
   decomposed characters in the string according to their combining
   classes.  See the Unicode manual for more information.  */
void ExUnicodeCanonicalOrdering(unichar* string, size_t len);

/* Compute canonical decomposition of a character.  Returns exalloc()d
   string of Unicode characters.  RESULT_LEN is set to the resulting
   length of the string.  */
unichar* ExUnicodeCanonicalDecomposition(unichar ch, size_t* result_len);

/* Array of skip-bytes-per-initial character.
 */
extern const char* const ex_utf8_skip;

#define ExUtf8NextChar(p) (char*)((p) + ex_utf8_skip[*(const uchar*)(p)])

unichar ExUtf8GetChar(const char* p);
unichar ExUtf8GetCharValidated(const char* p, ssize_t max_len);

char* ExUtf8OffsetToPointer(const char* str, long offset);
long  ExUtf8PointerToOffset(const char* str, const char* pos);
char* ExUtf8PrevChar(const char* p);
char* ExUtf8FindNextChar(const char* p, const char* end);
char* ExUtf8FindPrevChar(const char* str, const char* p);

long  ExUtf8Strlen(const char* p, ssize_t max);

/* Copies n characters from src to dest */
char* ExUtf8Strncpy(char* dest, const char* src, size_t n);

/* Find the UTF-8 character corresponding to ch, in string p. These
   functions are equivalants to strchr and strrchr */
char* ExUtf8Strchr(const char* p, ssize_t len, unichar c);
char* ExUtf8Strrchr(const char* p, ssize_t len, unichar c);
char* ExUtf8Strreverse(const char* str, ssize_t len);

wchar*   ExUtf8ToUtf16(const char* str, long len, long* items_read, long* items_written, int** error);
unichar* ExUtf8ToUcs4 (const char* str, long len, long* items_read, long* items_written, int** error);
unichar* ExUtf8ToUcs4Fast(const char* str, long len, long* items_written);
unichar* ExUtf16ToUcs4(const wchar* str, long len, long* items_read, long* items_written, int** error);
char*    ExUtf16ToUtf8(const wchar* str, long len, long* items_read, long* items_written, int** error);
wchar*   ExUcs4ToUtf16(const unichar* str, long len, long* items_read, long* items_written, int** error);
char*    ExUcs4ToUtf8 (const unichar* str, long len, long* items_read, long* items_written, int** error);

/* Convert a single character into UTF-8. outbuf must have at
 * least 6 bytes of space. Returns the number of bytes in the
 * result.
 */
int ExUnicharToUtf8(unichar c, char* utf8);

/* Validate a UTF8 string, return TRUE if valid, put pointer to
 * first invalid char in **end
 */
Bool ExUtf8Validate(const char* str, ssize_t max_len, const char** end);

/* Validate a Unicode character */
Bool ExUnicharValidate(unichar ch);

char* ExUtf8StrUp   (const char* str, ssize_t len);
char* ExUtf8StrDown (const char* str, ssize_t len);
char* ExUtf8CaseFold(const char* str, ssize_t len);

typedef enum {
	Ex_NORMALIZE_DEFAULT,
	Ex_NORMALIZE_NFD					= Ex_NORMALIZE_DEFAULT,
	Ex_NORMALIZE_DEFAULT_COMPOSE,
	Ex_NORMALIZE_NFC					= Ex_NORMALIZE_DEFAULT_COMPOSE,
	Ex_NORMALIZE_ALL,
	Ex_NORMALIZE_NFKD					= Ex_NORMALIZE_ALL,
	Ex_NORMALIZE_ALL_COMPOSE,
	Ex_NORMALIZE_NFKC					= Ex_NORMALIZE_ALL_COMPOSE
} ExNormalizeMode;

char* ExUtf8Normalize(const char* str, ssize_t len, ExNormalizeMode mode);

int   ExUtf8Collate(const char* str1, const char* str2);
char* ExUtf8CollateKey(const char* str, ssize_t len);
char* ExUtf8CollateKeyForFilename(const char* str, ssize_t len);

Bool  ExUnicharGetMirrorChar(unichar ch, unichar* mirrored_ch);

ExUnicodeScript ExUnicharGetScript(unichar ch);

/* private */
char* exUtf8MakeValid(const char* name);

#ifdef __cplusplus
}
#endif

#endif//__exunicode_h__
