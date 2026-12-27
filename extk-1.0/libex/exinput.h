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

#ifndef __exinput_h__
#define __exinput_h__

#include <excallback.h>
#include <exobject.h>

/////////////////////////////////////////////////////////////////////////////
// class ExInput declaration

class ExInput : public ExObject
{
protected:
	union {
		struct {
			ulong       f_invoked : 31;
			ulong       f_removed : 1;
		};
		ulong           flags;			// (R/O) count & state
	};
public:
	HANDLE              handle;
	ExCallback          input_cb;
	union {
		ulong           usercode;		// Storing arbitrary user code
		void*           userdata;		// Storing arbitrary user data
	};
protected: // not allow new & delete
	static void operator delete (void* ptr) { exfree(ptr); }
	static void operator delete[] (void* ptr) { exfree(ptr); }
	static void* operator new (std::size_t size) { return exalloc(size); }
	static void* operator new[] (std::size_t size) { return exalloc(size); }
	static void operator delete (void*, void* placement) { }
	static void operator delete[] (void*, void* placement) { }
	static void* operator new (std::size_t, void* placement) { return placement; }
	static void* operator new[] (std::size_t, void* placement) { return placement; }
public:
	virtual ~ExInput() { }
	explicit ExInput(HANDLE handle, ExCallback input_cb) : ExObject()
		, flags(0), handle(handle), input_cb(input_cb) { }
//	operator ExInput* () { return this; }
public:
	ulong GetCount() const { return f_invoked; } // notes: valid in callback only.
public:
	friend class ExInputList;
public:
	Ex_DECLARE_TYPEINFO(ExInput, ExObject);
};

int      ExAppInvokeInput(ulong waittick);
void     ExAppRemoveInput(ExInput* input);
ExInput* ExAppAddInput(HANDLE handle, ExCallback& input_cb);
ExInput* ExAppFindInput(HANDLE handle);
int      ExAppEnumInput(ExCallback& input_cb, ExCallbackInfo* cbinfo); // broadcasting

#endif//__exinput_h__
