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

#ifndef __exthread_h__
#define __exthread_h__

#include <extype.h>
#include <exfunctor.h>
#include <list>

typedef struct {
	long tv_sec;
	long tv_usec;
} ExTimeVal;

#define Ex_CURRENT_TIME         0L
#define Ex_PARENT_RELATIVE      1L

/////////////////////////////////////////////////////////////////////////////
// class ExSignal declaration

class ExSignal {
protected:
	HANDLE hSignal;
public:
	~ExSignal() { CloseHandle(hSignal); }
	ExSignal() { hSignal = CreateEvent(NULL, TRUE, FALSE, NULL); }
public:
	bool IsSignal();
	void Signal() { SetEvent(hSignal); }
	void Reset() { ResetEvent(hSignal); }
};

inline bool ExSignal::IsSignal() {
	return (WaitForSingleObject(hSignal, 0) != WAIT_TIMEOUT);
}

/////////////////////////////////////////////////////////////////////////////
// class ExThread declaration

class ExThread {
public:
	class Mutex {
	protected:
		CRITICAL_SECTION cs;
	public:
		~Mutex() { DeleteCriticalSection(&cs); }
		Mutex() { InitializeCriticalSection(&cs); }
	public:
		void Lock() { EnterCriticalSection(&cs); }
		void Unlock() { LeaveCriticalSection(&cs); }
		uint TryLock() { return TryEnterCriticalSection(&cs); }
	};
	class Cond {
	protected:
		std::list<HANDLE> hevs;
		CRITICAL_SECTION lock;
	public:
		~Cond() { DeleteCriticalSection(&lock); }
		Cond() { InitializeCriticalSection(&lock); }
	public:
		void Signal();
		void Broadcast();
		void Wait(Mutex* entered_mutex) { TimedWait(entered_mutex, NULL); }
		bool TimedWait(Mutex* entered_mutex, ExTimeVal* abs_time);
	};
public:
	typedef ExFunctor1<int, ExThread*> Proc;
	// int (*)(void* data, ExThread* thread);
	enum Attr {
		Detached = 0,
		Joinable = 1,
	};
	enum Prio {
		PrioLow     = THREAD_PRIORITY_BELOW_NORMAL,
		PrioNormal  = THREAD_PRIORITY_NORMAL,
		PrioHigh    = THREAD_PRIORITY_ABOVE_NORMAL,
		PrioUrgent  = THREAD_PRIORITY_HIGHEST,
	};
public:
	long        errcode;
	HANDLE      hThread;
	DWORD       idThread;
	bool        joinable;
	int         priority;
	Proc        userproc;
	void*       userdata;
public:
	ExThread() : errcode(0), hThread(NULL), idThread(0),
		joinable(false), priority(PrioNormal), userproc(), userdata(NULL) { }
public:
//	operator HANDLE () const { return (this ? hThread : NULL); }
	int Join(int wait = 4000/*INFINITE*/);
	int Create(Proc& proc, bool joinable = true);
	#ifdef _WIN32_WCE
	int GetPriority() { return (hThread) ? CeGetThreadPriority(hThread) : -1; }
	int SetPriority(int priority) { return (hThread && CeSetThreadPriority(hThread, priority)) ? 0 : -1; }
	#else//_WIN32_WCE
	int GetPriority() { return (hThread) ? GetThreadPriority(hThread) : -1; }
	int SetPriority(int priority) { return (hThread && SetThreadPriority(hThread, priority)) ? 0 : -1; }
	#endif//_WIN32_WCE
};

typedef ExThread::Mutex ExThreadMutex;
typedef ExThread::Cond  ExThreadCond;
typedef ExThread::Proc  ExThreadProc;

inline void
ExThread::Cond::Signal()
{
	EnterCriticalSection(&lock);
	if (!hevs.empty()) {
		SetEvent(hevs.front());
		hevs.erase(hevs.begin());
	}
	LeaveCriticalSection(&lock);
}

inline void
ExThread::Cond::Broadcast()
{
	EnterCriticalSection(&lock);
	std::list<HANDLE>::iterator it = hevs.begin();
	while (it != hevs.end()) {
		SetEvent(*it);
		++it;
	}
	hevs.clear();
	LeaveCriticalSection(&lock);
}

void      ExThreadExit(DWORD dwExitCode);
ExThread* ExThreadSelf();

/////////////////////////////////////////////////////////////////////////////
// module exports

extern ExThread ex_main_thread;
extern HANDLE ex_widget_mutex;
extern ulong ex_wait_timeout;

inline bool ExIsMainThread() {
	return (ExThreadSelf() == &ex_main_thread);
}

void ExLeave();
void ExEnter();
bool ExTryEnter();

const wchar* ExGetModulePath();
const wchar* ExGetModuleName();
bool    ExIsValidAddress(const void* addr, int bytes, bool readwrite = true);
void    ExGetCurrentTime(ExTimeVal* result);
uint64  ExThreadGetTime();
void    ExFiniProcess();
void    ExInitProcess();

#ifdef __cplusplus
extern "C" {
#endif

/* these are some convenience macros that expand to nothing if GLib
 * was configured with --disable-threads. for using StaticMutexes,
 * you define them with Ex_LOCK_DEFINE_STATIC (name) or Ex_LOCK_DEFINE (name)
 * if you need to export the mutex. With Ex_LOCK_EXTERN (name) you can
 * declare such an globally defined lock. name is a unique identifier
 * for the protected varibale or code portion. locking, testing and
 * unlocking of such mutexes can be done with Ex_LOCK(), Ex_UNLOCK() and
 * Ex_TRYLOCK() respectively.
 */
extern void exlib_dummy_decl(void);
#define Ex_LOCK_NAME(name)	ex__ ## name ## _lock
#ifdef Ex_THREADS_ENABLED
#define Ex_LOCK_DEFINE_STATIC(name)	static Ex_LOCK_DEFINE(name)
#define Ex_LOCK_DEFINE(name)		ExStaticMutex Ex_LOCK_NAME(name) = Ex_STATIC_MUTEX_INIT
#define Ex_LOCK_EXTERN(name)		extern ExStaticMutex Ex_LOCK_NAME(name)
#ifdef Ex_DEBUG_LOCKS
#define Ex_LOCK(name) do { \
		exlog(Ex_LOG_DOMAIN, Ex_LOG_LEVEL_DEBUG, \
			"file %s: line %d (%s): locking: %s ", \
			__FILE__, __LINE__, __func__, #name); \
		ExStaticMutexLock(&Ex_LOCK_NAME(name)); \
	} while (0)
#define Ex_UNLOCK(name) do { \
		exlog(Ex_LOG_DOMAIN, Ex_LOG_LEVEL_DEBUG, \
			"file %s: line %d (%s): unlocking: %s ", \
			__FILE__, __LINE__, __func__, #name); \
		ExStaticMutexUnlock(&Ex_LOCK_NAME(name)); \
	} while (0)
#define Ex_TRYLOCK(name) do { \
		exlog(Ex_LOG_DOMAIN, Ex_LOG_LEVEL_DEBUG, \
			"file %s: line %d (%s): try locking: %s ", \
			__FILE__, __LINE__, __func__, #name); \
		ExStaticMutexTryLock(&Ex_LOCK_NAME(name)); \
	} while (0)
#else /* !Ex_DEBUG_LOCKS */
#define Ex_LOCK(name)    ExStaticMutexLock(&Ex_LOCK_NAME(name))
#define Ex_UNLOCK(name)  ExStaticMutexUnlock(&Ex_LOCK_NAME(name))
#define Ex_TRYLOCK(name) ExStaticMutexTryLock(&Ex_LOCK_NAME(name))
#endif /* !Ex_DEBUG_LOCKS */
#else /* !Ex_THREADS_ENABLED */
#define Ex_LOCK_DEFINE_STATIC(name)	extern void exlib_dummy_decl(void)
#define Ex_LOCK_DEFINE(name)		extern void exlib_dummy_decl(void)
#define Ex_LOCK_EXTERN(name)		extern void exlib_dummy_decl(void)
#define Ex_LOCK(name)
#define Ex_UNLOCK(name)
#define Ex_TRYLOCK(name) (TRUE)
#endif /* !Ex_THREADS_ENABLED */

#ifdef __cplusplus
}
#endif

#endif//__exthread_h__
