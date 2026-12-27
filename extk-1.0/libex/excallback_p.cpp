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

#include <excallback.h>
#include "excallback_p.h"

/////////////////////////////////////////////////////////////////////////////
// class ExCallbackTable

int
ExCallbackTable::Remove(long cbtype, ExCallback& cb)
{
	iterator table_i = find(value(cbtype));
	if (table_i == end())
		return -1;
//	ExCallbackList* cblist = Search(cbtype);
	ExCallbackList& cblist = *table_i;
	int cnt = cblist.Remove(cb);
//	if (cblist.empty())
//		erase(table_i);
	return cnt;
}

int
ExCallbackTable::Insert(long cbtype, ExCallback& cb, int pos)
{
	iterator table_i = find(value(cbtype));
	if (table_i == end()) { // 아직 등록안된 cbtype은 run이 아니다.
	//	std::pair<iterator, bool> pr = insert(ExCallbackList(cbtype));
		std::pair<iterator, bool> pr = insert(value(cbtype)); // verify ok
		assert(pr.second && (*pr.first).empty());
		(*pr.first).push_back(cb);
		return 0;
	}
//	ExCallbackList* cblist = Insert(cbtype);
	ExCallbackList& cblist = *table_i;
	return cblist.Insert(cb, pos);
}

int
ExCallbackTable::Invoke(long cbtype, ExCallbackInfo* cbinfo, ExWidget* widget)
{
	iterator table_i = find(value(cbtype));
	if (table_i == end())
		return 0; // callback list of cbtype is empty
//	ExCallbackList* cblist = Search(cbtype);
	ExCallbackList& cblist = *table_i;
	ExCallbackInfo tmp_cbinfo;
	if (cbinfo == NULL) {
		cbinfo = &tmp_cbinfo;
		cbinfo->reason = cbtype;
		cbinfo->reason_subtype = 0;
		cbinfo->event = NULL;
		cbinfo->data = NULL;
		//cbinfo = new (&tmp_cbinfo) ExCallbackInfo(cbtype); // test: 메모리할당없이생성자호출
		//cbinfo = &(tmp_cbinfo.ExCallbackInfo::ExCallbackInfo(cbtype));
	}
	int r = cblist.Invoke(widget, *cbinfo);
	if (ExCore::GetHalt())
		return r;
	#if 0 // 재활용확률상리소스정리안함
//	if (r != Ex_Consume) // TBD
//		r = Ex_Continue;
	if (cblist.empty())
		erase(table_i);
	if (empty() && owner &&
		cbtype != Ex_CbIsDestroyed) {
		owner->cb_table = NULL;
		delete this;
	}
	#endif
	return r;
}

