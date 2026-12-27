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

#include <exunicode.h>
#include <exunicomp.h>
#include <exmemory.h>

unichar* exUtf8NormalizeWc(const char* str, ssize_t max_len, ExNormalizeMode mode);

#define CC_PART1(Page, Char) \
	((combining_class_table_part1[Page] >= Ex_UNICODE_MAX_TABLE_INDEX) \
		? (combining_class_table_part1[Page] - Ex_UNICODE_MAX_TABLE_INDEX) \
		: (cclass_data[combining_class_table_part1[Page]][Char]))

#define CC_PART2(Page, Char) \
	((combining_class_table_part2[Page] >= Ex_UNICODE_MAX_TABLE_INDEX) \
		? (combining_class_table_part2[Page] - Ex_UNICODE_MAX_TABLE_INDEX) \
		: (cclass_data[combining_class_table_part2[Page]][Char]))

#define COMBINING_CLASS(Char) \
	(((Char) <= Ex_UNICODE_LAST_CHAR_PART1) \
		? CC_PART1((Char) >> 8, (Char) & 0xff) \
		: (((Char) >= 0xe0000 && (Char) <= Ex_UNICODE_LAST_CHAR) \
			? CC_PART2(((Char) - 0xe0000) >> 8, (Char) & 0xff) \
			: 0))

/**
 * ExUnicharCombiningClass:
 * @uc: a Unicode character
 *
 * Determines the canonical combining class of a Unicode character.
 *
 * Return value: the combining class of the character
 *
 * Since: 2.14
 **/
int
ExUnicharCombiningClass(unichar uc)
{
	return COMBINING_CLASS(uc);
}

/* constants for hangul syllable [de]composition */
#define SBase	0xAC00
#define LBase	0x1100
#define VBase	0x1161
#define TBase	0x11A7
#define LCount	19
#define VCount	21
#define TCount	28
#define NCount	(VCount * TCount)
#define SCount	(LCount * NCount)

/**
 * ExUnicodeCanonicalOrdering:
 * @string: a UCS-4 encoded string.
 * @len: the maximum length of @string to use.
 *
 * Computes the canonical ordering of a string in-place.
 * This rearranges decomposed characters in the string
 * according to their combining classes.  See the Unicode
 * manual for more information.
 **/
void
ExUnicodeCanonicalOrdering(unichar* string, size_t len)
{
	size_t i;
	int swap = 1;

	while (swap) {
		int last;
		swap = 0;
		last = COMBINING_CLASS(string[0]);
		for (i = 0; i < len - 1; ++i) {
			int next = COMBINING_CLASS(string[i + 1]);
			if (next != 0 && last > next) {
				size_t j;
				/* Percolate item leftward through string.  */
				for (j = i + 1; j > 0; --j) {
					unichar t;
					if (COMBINING_CLASS(string[j - 1]) <= next)
						break;
					t = string[j];
					string[j] = string[j - 1];
					string[j - 1] = t;
					swap = 1;
				}
				/* We're re-entering the loop looking at the old character again. */
				next = last;
			}
			last = next;
		}
	}
}

/* http://www.unicode.org/unicode/reports/tr15/#Hangul
 * r should be null or have sufficient space. Calling with r == NULL will
 * only calculate the result_len; however, a buffer with space for three
 * characters will always be big enough. */
static void
decompose_hangul(unichar s, unichar* r, size_t* result_len)
{
	int SIndex = s - SBase;

	/* not a hangul syllable */
	if (SIndex < 0 || SIndex >= SCount) {
		if (r)
			r[0] = s;
		*result_len = 1;
	} else {
		unichar L = LBase + SIndex / NCount;
		unichar V = VBase + (SIndex % NCount) / TCount;
		unichar T = TBase + SIndex % TCount;

		if (r) {
			r[0] = L;
			r[1] = V;
		}
		if (T != TBase) {
			if (r)
				r[2] = T;
			*result_len = 3;
		} else
			*result_len = 2;
	}
}

/* returns a pointer to a null-terminated UTF-8 string */
static const char*
find_decomposition(unichar ch, Bool compat)
{
	int start = 0;
	int end = Ex_NUM_ELEMENTS(decomp_table);

	if (ch >= decomp_table[start].ch &&
		ch <= decomp_table[end - 1].ch) {
		while (TRUE) {
			int half = (start + end) / 2;
			if (ch == decomp_table[half].ch) {
				int offset;
				if (compat) {
					offset = decomp_table[half].compat_offset;
					if (offset == Ex_UNICODE_NOT_PRESENT_OFFSET)
						offset = decomp_table[half].canon_offset;
				} else {
					offset = decomp_table[half].canon_offset;
					if (offset == Ex_UNICODE_NOT_PRESENT_OFFSET)
						return NULL;
				}
				return &(decomp_expansion_string[offset]);
			} else if (half == start)
				break;
			else if (ch > decomp_table[half].ch)
				start = half;
			else
				end = half;
		}
	}
	return NULL;
}

/**
 * ExUnicodeCanonicalDecomposition:
 * @ch: a Unicode character.
 * @result_len: location to store the length of the return value.
 *
 * Computes the canonical decomposition of a Unicode character.
 *
 * Return value: a newly allocated string of Unicode characters.
 *   @result_len is set to the resulting length of the string.
 **/
unichar*
ExUnicodeCanonicalDecomposition(unichar ch, size_t* result_len)
{
	const char* decomp;
	const char* p;
	unichar* r;

	/* Hangul syllable */
	if (ch >= 0xac00 && ch <= 0xd7a3) {
		decompose_hangul(ch, NULL, result_len);
		r = (unichar*)exalloc(*result_len * sizeof(unichar));
		decompose_hangul(ch, r, result_len);
	} else
	if ((decomp = find_decomposition(ch, FALSE)) != NULL) {
		/* Found it.  */
		int i;
		*result_len = ExUtf8Strlen(decomp, -1);
		r = (unichar*)exalloc(*result_len * sizeof(unichar));
		for (p = decomp, i = 0; *p != '\0'; p = ExUtf8NextChar(p), i++)
			r[i] = ExUtf8GetChar(p);
	} else {
		/* Not in our table.  */
		r = (unichar*)exalloc(sizeof(unichar));
		*r = ch;
		*result_len = 1;
	}
	/* Supposedly following the Unicode 2.1.9 table means that the
	   decompositions come out in canonical order.  I haven't tested
	   this, but we rely on it here.  */
	return r;
}

/* L,V => LV and LV,T => LVT  */
static Bool
combine_hangul(unichar a, unichar b, unichar* result)
{
	int LIndex = a - LBase;
	int SIndex = a - SBase;

	int VIndex = b - VBase;
	int TIndex = b - TBase;

	if (0 <= LIndex && LIndex < LCount &&
		0 <= VIndex && VIndex < VCount) {
		*result = SBase + (LIndex * VCount + VIndex) * TCount;
		return TRUE;
	} else
	if (0 <= SIndex && SIndex < SCount && (SIndex % TCount) == 0 &&
		0 < TIndex && TIndex < TCount) {
		*result = a + TIndex;
		return TRUE;
	}
	return FALSE;
}

#define CI(Page, Char) \
	((compose_table[Page] >= Ex_UNICODE_MAX_TABLE_INDEX) \
		? (compose_table[Page] - Ex_UNICODE_MAX_TABLE_INDEX) \
		: (compose_data[compose_table[Page]][Char]))

#define COMPOSE_INDEX(Char) \
	(((Char >> 8) > (COMPOSE_TABLE_LAST)) \
		? 0 : CI((Char) >> 8, (Char) & 0xff))

static Bool
combine(unichar a, unichar b, unichar* result)
{
	ushort index_a, index_b;

	if (combine_hangul(a, b, result))
		return TRUE;

	index_a = COMPOSE_INDEX(a);

	if (index_a >= COMPOSE_FIRST_SINGLE_START && index_a < COMPOSE_SECOND_START) {
		if (b == compose_first_single[index_a - COMPOSE_FIRST_SINGLE_START][0]) {
			*result = compose_first_single[index_a - COMPOSE_FIRST_SINGLE_START][1];
			return TRUE;
		} else
			return FALSE;
	}
	index_b = COMPOSE_INDEX(b);
	if (index_b >= COMPOSE_SECOND_SINGLE_START) {
		if (a == compose_second_single[index_b - COMPOSE_SECOND_SINGLE_START][0]) {
			*result = compose_second_single[index_b - COMPOSE_SECOND_SINGLE_START][1];
			return TRUE;
		} else
			return FALSE;
	}
	if (index_a >= COMPOSE_FIRST_START && index_a < COMPOSE_FIRST_SINGLE_START &&
		index_b >= COMPOSE_SECOND_START && index_b < COMPOSE_SECOND_SINGLE_START) {
		unichar res = compose_array[index_a - COMPOSE_FIRST_START][index_b - COMPOSE_SECOND_START];
		if (res) {
			*result = res;
			return TRUE;
		}
	}
	return FALSE;
}

unichar*
exUtf8NormalizeWc(const char* str, ssize_t max_len, ExNormalizeMode mode)
{
	size_t n_wc;
	unichar* wc_buffer;
	const char* p;
	size_t last_start;
	Bool do_compat = (mode == Ex_NORMALIZE_NFKC || mode == Ex_NORMALIZE_NFKD);
	Bool do_compose = (mode == Ex_NORMALIZE_NFC || mode == Ex_NORMALIZE_NFKC);

	n_wc = 0;
	p = str;
	while ((max_len < 0 || p < str + max_len) && *p) {
		const char*  decomp;
		unichar wc = ExUtf8GetChar(p);
		if (wc >= 0xac00 && wc <= 0xd7a3) {
			size_t result_len;
			decompose_hangul(wc, NULL, &result_len);
			n_wc += result_len;
		} else {
			decomp = find_decomposition(wc, do_compat);
			if (decomp)
				n_wc += ExUtf8Strlen(decomp, -1);
			else
				n_wc++;
		}
		p = ExUtf8NextChar(p);
	}
	wc_buffer = ExNew(unichar, n_wc + 1);

	last_start = 0;
	n_wc = 0;
	p = str;
	while ((max_len < 0 || p < str + max_len) && *p) {
		unichar wc = ExUtf8GetChar(p);
		const char*  decomp;
		int cc;
		size_t old_n_wc = n_wc;
		if (wc >= 0xac00 && wc <= 0xd7a3) {
			size_t result_len;
			decompose_hangul(wc, wc_buffer + n_wc, &result_len);
			n_wc += result_len;
		} else {
			decomp = find_decomposition(wc, do_compat);
			if (decomp) {
				const char* pd;
				for (pd = decomp; *pd != '\0'; pd = ExUtf8NextChar(pd))
					wc_buffer[n_wc++] = ExUtf8GetChar(pd);
			} else
				wc_buffer[n_wc++] = wc;
		}
		if (n_wc > 0) {
			cc = COMBINING_CLASS(wc_buffer[old_n_wc]);
			if (cc == 0) {
				ExUnicodeCanonicalOrdering(wc_buffer + last_start, n_wc - last_start);
				last_start = old_n_wc;
			}
		}
		p = ExUtf8NextChar(p);
	}
	if (n_wc > 0) {
		ExUnicodeCanonicalOrdering(wc_buffer + last_start, n_wc - last_start);
		last_start = n_wc;
	}
	wc_buffer[n_wc] = 0;

	/* All decomposed and reordered */
	if (do_compose && n_wc > 0) {
		size_t i, j;
		int last_cc = 0;
		last_start = 0;
		for (i = 0; i < n_wc; i++) {
			int cc = COMBINING_CLASS(wc_buffer[i]);
			if (i > 0 && (last_cc == 0 || last_cc < cc) &&
				combine(wc_buffer[last_start], wc_buffer[i], &wc_buffer[last_start])) {
				for (j = i + 1; j < n_wc; j++)
					wc_buffer[j - 1] = wc_buffer[j];
				n_wc--;
				i--;
				if (i == last_start)
					last_cc = 0;
				else
					last_cc = COMBINING_CLASS(wc_buffer[i - 1]);
				continue;
			}
			if (cc == 0)
				last_start = i;
			last_cc = cc;
		}
	}
	wc_buffer[n_wc] = 0;
	return wc_buffer;
}

/**
 * ExUtf8Normalize:
 * @str: a UTF-8 encoded string.
 * @len: length of @str, in bytes, or -1 if @str is nul-terminated.
 * @mode: the type of normalization to perform.
 *
 * Converts a string into canonical form, standardizing
 * such issues as whether a character with an accent
 * is represented as a base character and combining
 * accent or as a single precomposed character. The
 * string has to be valid UTF-8, otherwise %NULL is
 * returned. You should generally call ExUtf8Normalize()
 * before comparing two Unicode strings.
 *
 * The normalization mode %Ex_NORMALIZE_DEFAULT only
 * standardizes differences that do not affect the
 * text content, such as the above-mentioned accent
 * representation. %Ex_NORMALIZE_ALL also standardizes
 * the "compatibility" characters in Unicode, such
 * as SUPERSCRIPT THREE to the standard forms
 * (in this case DIGIT THREE). Formatting information
 * may be lost but for most text operations such
 * characters should be considered the same.
 *
 * %Ex_NORMALIZE_DEFAULT_COMPOSE and %Ex_NORMALIZE_ALL_COMPOSE
 * are like %Ex_NORMALIZE_DEFAULT and %Ex_NORMALIZE_ALL,
 * but returned a result with composed forms rather
 * than a maximally decomposed form. This is often
 * useful if you intend to convert the string to
 * a legacy encoding or pass it to a system with
 * less capable Unicode handling.
 *
 * Return value: a newly allocated string, that is the
 *   normalized form of @str, or %NULL if @str is not
 *   valid UTF-8.
 **/
char*
ExUtf8Normalize(const char* str, ssize_t len, ExNormalizeMode mode)
{
	unichar* result_wc = exUtf8NormalizeWc(str, len, mode);
	char* result;

	result = ExUcs4ToUtf8(result_wc, -1, NULL, NULL, NULL);
	exfree(result_wc);

	return result;
}
