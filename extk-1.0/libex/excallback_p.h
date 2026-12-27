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

#ifndef __excallback_p_h__
#define __excallback_p_h__

#include <extype.h>
#include <excore.h>
#include <exerror.h>
#include <algorithm>
#include <set>

/////////////////////////////////////////////////////////////////////////////
// class ExCallbackTable

struct ExCallbackListComp { // less traits
	bool operator () (const ExCallbackList& left,
					  const ExCallbackList& right) const {
		return (left.cbtype < right.cbtype);
	}
};

class ExCallbackTable : public std::set<ExCallbackList, ExCallbackListComp>
{
	ExCallbackList key_value; // cache for speed (single thread only)
	const ExCallbackList& value(long cbtype) {
		key_value.cbtype = cbtype;
		return key_value;
	}
public:
	ExCallbackTable() : std::set<ExCallbackList, ExCallbackListComp>(), key_value(0) { }
public:
	int Remove(long cbtype, ExCallback& cb);
	int Insert(long cbtype, ExCallback& cb, int pos);
	int Invoke(long cbtype, ExCallbackInfo* cbinfo, ExWidget* widget);
	ExCallbackList* Insert(long cbtype) { // for insert, remove
		iterator i = find(value(cbtype));
		if (i != end()) return &(*i);
		std::pair<iterator, bool> pr;
		pr = insert(value(cbtype));
		return &(*pr.first);
	}
	ExCallbackList* Search(long cbtype) { // for invoke
		iterator i = find(value(cbtype));
		if (i != end() && !(*i).empty())
			return &(*i);
		return NULL;
	}
};

#endif//__excallback_p_h__
