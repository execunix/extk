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

#include <exinput.h>
#include <exdebug.h>
#include <exerror.h>
#include <exthread.h>
#include "excore_p.h"

class ExInputList : public std::list<ExInput>
{
public:
	ulong	setup;
	ulong	count;
	HANDLE	handles[MAXIMUM_WAIT_OBJECTS];
public:
	ExInputList()
		: std::list<ExInput>()
		, setup(0)
		, count(0)
	{
	}
public:
	ulong Setup()
	{
		if (setup) {
			setup = 0;
			int cnt = 0;
			iterator i = begin();
			while (i != end()) {
				ExInput* input = &*i;
				if (input->f_removed) {
					i = erase(i);
				} else {
					handles[cnt++] = input->handle;
					i++;
				}
			}
			assert(cnt < MAXIMUM_WAIT_OBJECTS);
			assert(cnt == count);
		}
		return count;
	}
	int Remove(ExInput* input)
	{
		for (iterator i = begin(); i != end(); i++) {
			if (input == &*i) {
				if (input->f_removed)
					return 1; // already removed
				input->f_removed = 1;
				ExWakeupMainThread();
				assert(count > 0);
				count--;
				setup++;
				return 0;
			}
		}
		return -1; // invalid input
	}
	int Enum(ExCallback& input_cb, ExCallbackInfo* cbinfo)
	{
		int cnt = 0;
		for (iterator i = begin(); i != end(); i++) {
			ExInput* input = &*i;
			if (!input->f_removed) {
				cnt++;
				int r = input->input_cb(input, cbinfo);
				if (r != Ex_Continue)
					break;
			}
		}
		return cnt;
	}
	ExInput* Search(HANDLE handle)
	{
		for (iterator i = begin(); i != end(); i++) {
			ExInput* input = &*i;
			if (input->handle == handle &&
				!input->f_removed) {
				return input;
			}
		}
		return NULL;
	}
	ExInput* Insert(HANDLE handle, ExCallback& input_cb, int pos)
	{
		return NULL; // TBD
	}
	ExInput* Append(HANDLE handle, ExCallback& input_cb)
	{
		ExInput* input = Search(handle);
		if (input != NULL) { // 중복핸들제거
			input->f_removed = 1;
			count--;
		}
		if (count < MAXIMUM_WAIT_OBJECTS) {
			count++;
			setup++;
			ExWakeupMainThread();
			return &*insert(end(), ExInput(handle, input_cb));
		}
		return NULL;
	}
	int Invoke(ulong waittick = INFINITE)
	{
		DWORD nCount = Setup();
		LPHANDLE pHandles = handles;
		DWORD dwMilliseconds = waittick;//INFINITE;
		DWORD dwWakeMask = QS_ALLEVENTS;//QS_ALLINPUT;
		DWORD dwFlags = MWMO_INPUTAVAILABLE;
		DWORD dwWaitRet; // signaled number
		ExLeave();
		Sleep(1);
		dwWaitRet = MsgWaitForMultipleObjectsEx(nCount, pHandles,
			dwMilliseconds, dwWakeMask, dwFlags);
		ExEnter();
		ex_tick_count = GetTickCount();
		if (dwWaitRet == WAIT_TIMEOUT) {
			dprint0(L"ExInputMgr: nCount=%d WAIT_TIMEOUT\n", nCount);
			return 0; // no messages are available
		}
		if (dwWaitRet == WAIT_OBJECT_0 + nCount) {
			dprint0(L"ExInputMgr: nCount=%d GOT_GWES_MSG\n", nCount);
			return 1; // got message from gwes
		}
		if (dwWaitRet >= WAIT_OBJECT_0 &&
			dwWaitRet < (WAIT_OBJECT_0 + nCount)) {
			dprintf(L"ExInputMgr: dwWaitRet=%p nCount=%d\n", dwWaitRet, nCount);
			iterator i = begin();
			for (DWORD n = 0; n < nCount; n++) {
				assert(i != end());
				ExInput* input = &*i++; // proc input handler
				assert(input->handle == pHandles[n]);
				if (input->f_removed)
					continue;
				if (input->handle == pHandles[dwWaitRet - WAIT_OBJECT_0] ||
					WaitForSingleObject(input->handle, 0) == WAIT_OBJECT_0) {
					input->f_invoked++; // increase invoked count
					assert(input->input_cb.func);
					int r = input->input_cb(input, &ExCallbackInfo(Ex_CbInput));
					if ((r & Ex_Halt) == Ex_Halt) {
						return ExCore::SetHalt(r);
					}
					if (r == Ex_End && !input->f_removed) {
						input->f_removed = 1;//Remove(input);
						count--;
						setup++;
					}
				}
			}
			return 1; // got input signal
		}
		ExError(L"ExInputMgr: dwWaitRet=%p GetLastError=0x%p\n", dwWaitRet, GetLastError());
		return 0/*-1*/; // error
	}
};

ExInputList ex_input_list;

int
ExAppInvokeInput(ulong waittick)
{
	return ex_input_list.Invoke(waittick);
}

void
ExAppRemoveInput(ExInput* input)
{
	if (input == NULL)
		return;
	ex_input_list.Remove(input);
}

// This routine adds a function to a ExMainLoop() input-event processing chain.
ExInput*
ExAppAddInput(HANDLE handle, ExCallback& input_cb/*, int pos*/)
{
	if (handle == NULL ||
		handle == INVALID_HANDLE_VALUE)
		return NULL;
	assert(input_cb.func);
	return ex_input_list.Append(handle, input_cb);
//	return ex_input_list.Insert(handle, input_cb, pos);
}

ExInput*
ExAppFindInput(HANDLE handle)
{
	if (handle == NULL ||
		handle == INVALID_HANDLE_VALUE)
		return NULL;
	return ex_input_list.Search(handle);
}

int
ExAppEnumInput(ExCallback& input_cb, ExCallbackInfo* cbinfo)
{
	if (input_cb == false)
		return 0;
	return ex_input_list.Enum(input_cb, cbinfo);
}

