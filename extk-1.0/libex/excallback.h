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

#ifndef __excallback_h__
#define __excallback_h__

#include <extype.h>
#include <list>

/////////////////////////////////////////////////////////////////////////////
// struct ExCallbackInfo

struct ExCallbackInfo
{
	long reason;
	long reason_subtype;
	ExEvent* event;	// A pointer to a ExEvent structure that describes the event that caused this callback to be invoked.
	void* data;		// A pointer to callback-specific data.

	ExCallbackInfo() /*
		: reason(0), reason_subtype(0), event(NULL), data(NULL) */{ }
	ExCallbackInfo(long reason)
		: reason(reason), reason_subtype(0), event(NULL), data(NULL) { }
	ExCallbackInfo(long reason, long reason_subtype)
		: reason(reason), reason_subtype(reason_subtype), event(NULL), data(NULL) { }
	ExCallbackInfo(long reason, long reason_subtype, ExEvent* event)
		: reason(reason), reason_subtype(reason_subtype), event(event), data(NULL) { }
	ExCallbackInfo(long reason, long reason_subtype, ExEvent* event, void* data)
		: reason(reason), reason_subtype(reason_subtype), event(event), data(data) { }
};

/////////////////////////////////////////////////////////////////////////////
// Callback functions

struct ExFlushFunc
{
	typedef void (ExAny::*ClassFunc)(ExRegion* update_rgn);
	typedef void (*Func)(ExWindow* w, ExRegion* update_rgn);
	ExWindow* window;
	union {
		ClassFunc class_func;
		Func func;
	};
	template <class A>
	ExFlushFunc(A* w, void (A::*f)(ExRegion* update_rgn))
		: window(w), class_func(reinterpret_cast<ClassFunc>(f)) { }
	ExFlushFunc(ExWindow* w, Func f) : window(w), func(f) { }
	ExFlushFunc() : window(NULL), func(NULL) { }
	ExFlushFunc(const ExFlushFunc& ff) : window(ff.window), func(ff.func) { }
	ExFlushFunc& operator = (const ExFlushFunc& ff) {
		window = ff.window;
		func = ff.func;
		return *this;
	}
	bool operator == (const ExFlushFunc& ff) const {
		return (window == ff.window && func == ff.func);
	}
	void operator () (ExRegion* update_rgn) const {
		func(window, update_rgn);
	}
	operator bool () const {
		return (window && func);
	}
};

typedef ExFlushFunc ExPaintFunc; // TBD 알하나더필요한가

struct ExDrawFunc
{
	typedef void (ExAny::*ClassFunc)(ExWidget* widget, const ExRegion* damage);
	typedef void (*Func)(void* data, ExWidget* widget, const ExRegion* damage);
	void* data;
	union {
		ClassFunc class_func;
		Func func;
	};
	template <class A, class B>
	ExDrawFunc(void* d, void (A::*f)(B* widget, const ExRegion* damage))
		: data(d), class_func(reinterpret_cast<ClassFunc>(f)) { }
	template <class A, class B>
	ExDrawFunc(void* d, void (*f)(A* data, B* widget, const ExRegion* damage))
		: data(d), func(reinterpret_cast<Func>(f)) { }
	ExDrawFunc() : data(NULL), func(NULL) { }
	ExDrawFunc(const ExDrawFunc& df) : data(df.data), func(df.func) { }
	ExDrawFunc& operator = (const ExDrawFunc& df) {
		data = df.data;
		func = df.func;
		return *this;
	}
	bool operator == (const ExDrawFunc& df) const {
		return (data == df.data && func == df.func);
	}
	void operator () (ExWidget* widget, const ExRegion* damage) const {
		func(data, widget, damage);
	}
	operator bool () const {
		return (func != NULL);
	}
};

struct ExCallback
{
	typedef int (ExAny::*ClassFunc)(ExObject* object, ExCallbackInfo* cbinfo);
	typedef int (*Func)(void* data, ExObject* object, ExCallbackInfo* cbinfo);
	void* data;
	union {
		ClassFunc class_func;
		Func func;
	};
	template <class A, class B>
	ExCallback(void* d, int (A::*f)(B* object, ExCallbackInfo* cbinfo))
		: data(d), class_func(reinterpret_cast<ClassFunc>(f)) { }
	template <class A, class B>
	ExCallback(void* d, int (*f)(A* data, B* object, ExCallbackInfo* cbinfo))
		: data(d), func(reinterpret_cast<Func>(f)) { }
	ExCallback() : data(NULL), func(NULL) { }
	ExCallback(const ExCallback& cb) : data(cb.data), func(cb.func) { }
	ExCallback& operator = (const ExCallback& cb) {
		data = cb.data;
		func = cb.func;
		return *this;
	}
	bool operator == (const ExCallback& cb) const {
		return (data == cb.data && func == cb.func);
	}
	int operator () (ExObject* object, ExCallbackInfo* cbinfo) const {
		return func(data, object, cbinfo);
	}
	operator bool () const {
		return (func != NULL);
	}
};

struct ExMsgCallback
{
	typedef int (ExAny::*ClassFunc)(ExWindow* window, MSG& msg, LRESULT& lResult);
	typedef int (*Func)(void* data, ExWindow* window, MSG& msg, LRESULT& lResult);
	void* data;
	union {
		ClassFunc class_func;
		Func func;
	};
	template <class A>
	ExMsgCallback(void* d, int (A::*f)(ExWindow* window, MSG& msg, LRESULT& lResult))
		: data(d), class_func(reinterpret_cast<ClassFunc>(f)) { }
	ExMsgCallback(void* d, Func f) : data(d), func(f) { }
	ExMsgCallback() : data(NULL), func(NULL) { }
	ExMsgCallback(const ExMsgCallback& cb) : data(cb.data), func(cb.func) { }
	ExMsgCallback& operator = (const ExMsgCallback& cb) {
		data = cb.data;
		func = cb.func;
		return *this;
	}
	bool operator == (const ExMsgCallback& cb) const {
		return (data == cb.data && func == cb.func);
	}
	int operator () (ExWindow* window, MSG& msg, LRESULT& lResult) const {
		return func(data, window, msg, lResult);
	}
	operator bool () const {
		return (func != NULL);
	}
};

struct ExEventCallback
{
	typedef int (ExAny::*ClassFunc)(ExEvent* event);
	typedef int (*Func)(void* data, ExEvent* event);
	void* data;
	union {
		ClassFunc class_func;
		Func func;
	};
	template <class A>
	ExEventCallback(void* d, int (A::*f)(ExEvent*))
		: data(d), class_func(reinterpret_cast<ClassFunc>(f)) { }
	ExEventCallback(void* d, Func f) : data(d), func(f) { }
	ExEventCallback() : data(NULL), func(NULL) { }
	ExEventCallback(const ExEventCallback& cb) : data(cb.data), func(cb.func) { }
	ExEventCallback& operator = (const ExEventCallback& cb) {
		data = cb.data;
		func = cb.func;
		return *this;
	}
	bool operator == (const ExEventCallback& cb) const {
		return (data == cb.data && func == cb.func);
	}
	int operator () (ExEvent* event) const {
		return func(data, event);
	}
	operator bool () const {
		return (func != NULL);
	}
};

/////////////////////////////////////////////////////////////////////////////
// class ExCallbackList

class ExCallbackList : public std::list<ExCallback>
{
public://protected:
	long cbtype; // R/O
//	long evmask; // R/O
//	long influx; // R/O recurs nil count
public:
	ExCallbackList(long cbtype) : std::list<ExCallback>(), cbtype(cbtype) { }
	bool operator < (const ExCallbackList& right) const { // less traits
		return (cbtype < right.cbtype);
	}
public:
	int Size(); // count valid but nil (size() - influx)
	int Remove(ExCallback& cb);
//	int Append(ExCallback& cb); // deprecated
	int Insert(ExCallback& cb, int pos);
	int Invoke(ExObject* object, ExCallbackInfo& cbinfo);
	int Invoke(ExObject* object) { return Invoke(object, ExCallbackInfo(cbtype)); }
};

/////////////////////////////////////////////////////////////////////////////
// class ExMsgCallbackList

class ExMsgCallbackList : public std::list<ExMsgCallback>
{
public:
	ExMsgCallbackList() : std::list<ExMsgCallback>() { }
public:
	int Size(); // count valid but nil
	int Remove(ExMsgCallback& msg_cb);
//	int Append(ExMsgCallback& msg_cb); // deprecated
	int Insert(ExMsgCallback& msg_cb, int pos);
	int Invoke(ExWindow* window, MSG& msg, LRESULT& lResult);
};

#endif//__excallback_h__
