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
// class ExCallbackList

int
ExCallbackList::Size()
{
	int cnt = 0;
	iterator i = begin();
	for (; i != end(); ++i)
		if ((*i).func)
			++cnt;
	return cnt;
}

int
ExCallbackList::Remove(ExCallback& cb)
{
	int cnt = 0;
	iterator i = begin();
	#if 0 // 중복콜백허용
	while (i != end()) {
		if (*i == cb) { // for all
			i = erase(i);
			++cnt;
		} else {
			++i;
		}
	}
	//remove(cb);
	#else // 중복콜백배제
	i = std::find(i, end(), cb);
	if (i != end()) {
		erase(i);
		++cnt;
	}
	#endif
	return cnt;
}

#if 0
int
ExCallbackList::Append(ExCallback& cb)
{
	int cnt = 0;
	iterator i = begin();
	while (i != end()) {
	#if 0 // 중복콜백허용
		if ((*i).func)
			++cnt;
		++i;
	#else // 중복콜백배제
		if (*i == cb) {
			i = erase(i);
		} else {
			if ((*i).func)
				++cnt;
			++i;
		}
	#endif
	}
	push_back(cb);
	return cnt;
}
#endif

int
ExCallbackList::Insert(ExCallback& cb, int pos)
{
	int cnt = 0;
	iterator i = begin();
	#if 0 // 중복콜백허용
	;
	#else // 중복콜백배제
	i = std::find(i, end(), cb);
	if (i != end()) { // 중복콜백배제
		ExError(L"%s - duplicate callback.\n", __funcw__);
		erase(i);
	}
	i = begin();
	#endif
	while (i != end()) {
		if ((*i).func) {
			if (cnt == pos) {
				insert(i, cb);
				return pos;
			}
			++cnt;
		}
		++i;
	}
	push_back(cb);
	return cnt;

	#if 0 // deprecated 사본만드는거보다토큰삽입이더효율적
	int siz = size();
	if (pos < 0 ||
		pos > siz)
		pos = siz;
	if (pos >= siz)
		push_back(cb);
	else if (pos <= 0)
		push_front(cb);
	else {
		iterator i = begin();
		advance(i, pos);
		insert(i, cb);
	}
	return pos;
	#endif
}

int
ExCallbackList::Invoke(ExObject* object, ExCallbackInfo& cbinfo)
{
	int r = Ex_Continue;
	ExCallback cb_nil; // token
	push_front(cb_nil);
//	cb_nil.data = &cb_nil;
	iterator nil = begin(); // const
	iterator run = nil;
	while (++run != end()) {
		ExCallback cb(*run);
		// for speed. if same allocator, just relink
		splice(nil, *this, run);
		if (cb.func == NULL) // is recurs ?
			goto run_next;
		r = cb(object, &cbinfo);
		if ((r & Ex_Halt) == Ex_Halt) {
			return ExCore::SetHalt(r);
		}
		if (r & Ex_Remove) { // should remove by invoker ?
			iterator i = nil;
			while (i != begin()) {
				if (*--i == cb) {
					erase(i);
					break;
				}
			}
		}
		if (r & Ex_Consume) // should skip remain callbacks ?
			break;
run_next:
		run = nil;
	}
	erase(nil);
	return r;

	#if 0 // deprecated 사본만드는거보다토큰삽입이더효율적
	int r = 0;
	ExCallbackList cblist(cbtype); // make copy
	cblist.assign(begin(), end()); // more fast
	iterator run = cblist.begin();
	while (run != cblist.end()) {
		ExCallback cb(*run);
		r = cb(widget, &cbinfo);
		if ((r & Ex_Halt) == Ex_Halt)
			return ExCore::SetHalt(r);
		if (r & Ex_Remove) { // should remove by invoker ?
			iterator i = begin();
			i = std::find(i, end(), cb);
			if (i != end())
				erase(i);
		}
		if (r & Ex_Consume) // should skip remain callbacks ?
			break;
		++run;
	}
	return r;
	#endif
}

/////////////////////////////////////////////////////////////////////////////
// class ExMsgCallbackList

int
ExMsgCallbackList::Size()
{
	int cnt = 0;
	iterator i = begin();
	for (; i != end(); ++i)
		if ((*i).func)
			++cnt;
	return cnt;
}

int
ExMsgCallbackList::Remove(ExMsgCallback& msg_cb)
{
	int cnt = 0;
	iterator i = begin();
	i = std::find(i, end(), msg_cb);
	if (i != end()) { // 중복콜백배제
		erase(i);
		++cnt;
	}
//	remove(msg_cb);
	return cnt;
}

int
ExMsgCallbackList::Insert(ExMsgCallback& msg_cb, int pos)
{
	int cnt = 0;
	iterator i = begin();
	i = std::find(i, end(), msg_cb);
	if (i != end()) { // 중복콜백배제
		ExError(L"%s - duplicate callback.\n", __funcw__);
		erase(i);
	}
	i = begin();
	while (i != end()) {
		if ((*i).func) {
			if (cnt == pos) {
				insert(i, msg_cb);
				return pos;
			}
			++cnt;
		}
		++i;
	}
	push_back(msg_cb);
	return cnt;
}

int
ExMsgCallbackList::Invoke(ExWindow* window, MSG& msg, LRESULT& lResult)
{
	int r = Ex_Continue;
	ExMsgCallback cb_nil; // token
	push_front(cb_nil);
//	cb_nil.data = &cb_nil;
	iterator nil = begin(); // const
	iterator run = nil;
	while (++run != end()) {
		ExMsgCallback msg_cb(*run);
		// for speed. if same allocator, just relink
		splice(nil, *this, run);
		if (msg_cb.func == NULL) // is recurs ?
			goto run_next;
		r = msg_cb(window, msg, lResult);
		if ((r & Ex_Halt) == Ex_Halt) {
			return ExCore::SetHalt(r);
		}
		if (r & Ex_Remove) { // should remove by invoker ?
			iterator i = nil;
			while (i != begin()) {
				if (*--i == msg_cb) {
					erase(i);
					break;
				}
			}
		}
		if (r & Ex_Consume) // should skip remain callbacks ?
			break;
run_next:
		run = nil;
	}
	erase(nil);
	#if 0 // 재활용확률상리소스정리안함
//	if (r != Ex_Consume) // TBD
//		r = Ex_Continue;
	if (empty() && owner) {
		if (owner->msg_filter_list == this)
			owner->msg_filter_list = NULL;
		if (owner->msg_handler_list == this)
			owner->msg_handler_list = NULL;
		delete this;
	}
	#endif
	return r;
}

