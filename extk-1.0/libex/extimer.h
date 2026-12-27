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

#ifndef __extimer_h__
#define __extimer_h__

#include <exobject.h>
#include <excallback.h>

extern ulong ex_timer_min_initial;
extern ulong ex_timer_min_repeat;

/////////////////////////////////////////////////////////////////////////////
// class ExTimer declaration

class ExTimer : public ExObject
{
protected:
	union {
		struct {
			ulong       f_invoked : 31;
			ulong       f_actived : 1;	// timer is started and inserted
		};
		ulong           flags;			// (R/O) count & state
	};
	ulong               value;			// (R/O) The time, in milliseconds, reference time
	ulong               repeat;			// (R/O) The time, in milliseconds, repeat period
public:
	ExCallback          timer_cb;
	union {
		ulong           usercode;		// Storing arbitrary user code
		void*           userdata;		// Storing arbitrary user data
	};
public: // allow new & delete
	static void operator delete (void* ptr) { exfree(ptr); }
	static void operator delete[] (void* ptr) { exfree(ptr); }
	static void* operator new (std::size_t size) { return exalloc(size); }
	static void* operator new[] (std::size_t size) { return exalloc(size); }
	static void operator delete (void*, void* placement) { }
	static void operator delete[] (void*, void* placement) { }
	static void* operator new (std::size_t, void* placement) { return placement; }
	static void* operator new[] (std::size_t, void* placement) { return placement; }
public:
	virtual ~ExTimer() { Stop(); }
	explicit ExTimer() : ExObject()
		, flags(0), value(0), repeat(0), timer_cb(), userdata(NULL) { }
	explicit ExTimer(ExCallback& timer_cb) : ExObject()
		, flags(0), value(0), repeat(0), timer_cb(timer_cb), userdata(NULL) { }
//	operator ExTimer* () { return this; }
public:
	int Stop(); // notes: clear f_invoked, clear f_actived by remove from timerlist.
	int Start(ulong initial); // notes: clear f_invoked by stop, set f_actived by insert to timerlist.
	int Start(ulong initial, ulong repeat) { SetRepeat(repeat); return Start(initial); }
	void SetCallback(ExCallback& timer_cb) { this->timer_cb = timer_cb; }
	bool IsActive() const { return f_actived ? true : false; } // notes: always false in callback itself.
	ulong GetCount() const { return f_invoked; } // notes: clear invoked count by start or stop.
	ulong GetValue() const { return value; }
	ulong GetRepeat() const { return repeat; }
	ulong SetRepeat(ulong repeat);
	ulong GetRemain() const;
public:
	friend class ExTimerList;
public:
	Ex_DECLARE_TYPEINFO(ExTimer, ExObject);
};

/**
ExTimer
	A timer that invokes a callback after a given length of time
Description:
	A ExTimer invokes a callback after an initial and repeated time period,
	given in milliseconds.
	To disable the timer, set repeat to 0 or stop the timer.
	To delete the timer on callback, should return Ex_End.
*/

/**
usage1: create static allocated instance
	static ExTimer timer; // should be not stack but global instance
	timer.SetCallback(ExCallback(NULL, &func));
	timer.Start(999, 999);
	timer.Stop();
	- or -
	static ExTimer timer(ExCallback(NULL, &func));
	timer.Start(1);
	timer.Stop();
usage2: create dynamic allocated instance
	ExTimer* timer = new ExTimer;
	timer->SetCallback(ExCallback(NULL, &func));
	timer->Start(1);
	timer->Stop();
	delete timer;
	- or -
	ExTimer* timer = new ExTimer(ExCallback(NULL, &func));
	timer->Start(1);
	timer->Stop();
	delete timer;
*/

/**
ExTimer::Start()
 - initial
	The time, in milliseconds, before the first timer callback is activated.
 - repeat
	The time, in milliseconds, for the repeat rate of the timer once
	the initial time period has expired.
*/

#endif//__extimer_h__
