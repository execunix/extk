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
#include <exunibreak.h>

#define TPROP_PART1(Page, Char) \
	((break_property_table_part1[Page] >= Ex_UNICODE_MAX_TABLE_INDEX) \
		? (break_property_table_part1[Page] - Ex_UNICODE_MAX_TABLE_INDEX) \
		: (break_property_data[break_property_table_part1[Page]][Char]))

#define TPROP_PART2(Page, Char) \
	((break_property_table_part2[Page] >= Ex_UNICODE_MAX_TABLE_INDEX) \
		? (break_property_table_part2[Page] - Ex_UNICODE_MAX_TABLE_INDEX) \
		: (break_property_data[break_property_table_part2[Page]][Char]))

#define PROP(Char) \
	(((Char) <= Ex_UNICODE_LAST_CHAR_PART1) \
		? TPROP_PART1((Char) >> 8, (Char) & 0xff) \
		: (((Char) >= 0xe0000 && (Char) <= Ex_UNICODE_LAST_CHAR) \
			? TPROP_PART2(((Char) - 0xe0000) >> 8, (Char) & 0xff) \
			: Ex_UNICODE_BREAK_UNKNOWN))

/**
 * ExUnicharBreakType:
 * @c: a Unicode character
 *
 * Determines the break type of @c. @c should be a Unicode character
 * (to derive a character from UTF-8 encoded text, use
 * ExUtf8GetChar()). The break type is used to find word and line
 * breaks ("text boundaries"), Pango implements the Unicode boundary
 * resolution algorithms and normally you would use a function such
 * as pango_break() instead of caring about break types yourself.
 *
 * Return value: the break type of @c
 **/
ExUnicodeBreakType
ExUnicharBreakType(unichar c)
{
	return (ExUnicodeBreakType)PROP(c);
}
