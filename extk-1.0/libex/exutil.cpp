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

#include <exutil.h>

const int exlib_major_version = Ex_MAJOR_VERSION;
const int exlib_minor_version = Ex_MINOR_VERSION;
const int exlib_micro_version = Ex_MICRO_VERSION;
const int exlib_interface_age = Ex_INTERFACE_AGE;
const int exlib_binary_age = Ex_BINARY_AGE;

const char*
ExLibCheckVersion(int required_major, int required_minor, int required_micro)
{
	int exlib_effective_micro = 100 * Ex_MINOR_VERSION + Ex_MICRO_VERSION;
	int required_effective_micro = 100 * required_minor + required_micro;

	if (required_major > Ex_MAJOR_VERSION)
		return "ExLib version too old (major mismatch)";
	if (required_major < Ex_MAJOR_VERSION)
		return "ExLib version too new (major mismatch)";
	if (required_effective_micro < exlib_effective_micro - Ex_BINARY_AGE)
		return "ExLib version too new (micro mismatch)";
	if (required_effective_micro > exlib_effective_micro)
		return "ExLib version too old (micro mismatch)";
	return NULL;
}

