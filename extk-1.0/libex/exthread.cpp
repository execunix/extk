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

#include <exthread.h>
#include <exmemory.h>
#include <exslice.h>
#include <exdebug.h>
#include <exerror.h>
#include <algorithm>
#include "excore_p.h"

#ifndef TLS_OUT_OF_INDEXES
#define TLS_OUT_OF_INDEXES 0xFFFFFFFF
#endif//_WIN32_WCE

ExThread ex_main_thread;

static DWORD ex_thread_self_tls = TLS_OUT_OF_INDEXES;
static DWORD ex_cond_event_tls = TLS_OUT_OF_INDEXES;

static void
ExThreadFiniWin32Impl()
{
	if (TLS_OUT_OF_INDEXES != ex_cond_event_tls)
		TlsFree(ex_cond_event_tls);
	if (TLS_OUT_OF_INDEXES != ex_thread_self_tls)
		TlsFree(ex_thread_self_tls);
}

static void
ExThreadInitWin32Impl()
{
	ex_thread_self_tls = TlsAlloc();
	assert(TLS_OUT_OF_INDEXES != ex_thread_self_tls);
	ex_cond_event_tls = TlsAlloc();
	assert(TLS_OUT_OF_INDEXES != ex_cond_event_tls);

	// init ex_main_thread
	ExThread* thread_self = &ex_main_thread;
	thread_self->hThread  = GetCurrentThread();
	thread_self->idThread = GetCurrentThreadId();
	#ifdef _WIN32_WCE
	thread_self->priority = CeGetThreadPriority(thread_self->hThread); // ExThread::PrioNormal
	#else
	thread_self->priority = GetThreadPriority(thread_self->hThread); // ExThread::PrioNormal
	#endif
	thread_self->joinable = false; // TBD
	dprint1(L"ExMainThread: hThread=%p idThread=%p priority=%d joinable=%d\n",
			thread_self->hThread, thread_self->idThread, thread_self->priority, thread_self->joinable);
	TlsSetValue(ex_thread_self_tls, thread_self);
}

static DWORD WINAPI
ExThreadProcWin32Impl(LPVOID lpParameter)
{
	DWORD dwExitCode;
	HANDLE cond_event;
	ExThread* thread_self = (ExThread*)lpParameter;
	assert(thread_self && thread_self->userproc);
	if (thread_self && thread_self->userproc) {
		TlsSetValue(ex_thread_self_tls, thread_self);
		dwExitCode = thread_self->userproc(thread_self);
		cond_event = (HANDLE)TlsGetValue(ex_cond_event_tls);
		if (cond_event) {
			CloseHandle(cond_event);
			TlsSetValue(ex_cond_event_tls, NULL);
		}
		if (thread_self->joinable == false) // is detached thread ?
			CloseHandle(thread_self->hThread);
		TlsSetValue(ex_thread_self_tls, NULL);
	}
	return dwExitCode;
}

bool
ExThread::Cond::TimedWait(Mutex* entered_mutex, ExTimeVal* abs_time)
{
	assert(this != NULL);
	assert(entered_mutex != NULL);

	ulong milliseconds = INFINITE;
	if (abs_time) {
		ExTimeVal current_time;
		ExGetCurrentTime(&current_time);
		if ((abs_time->tv_sec < current_time.tv_sec) ||
			(abs_time->tv_sec == current_time.tv_sec &&
			 abs_time->tv_usec <= current_time.tv_usec)) {
			milliseconds = 0;
		} else {
			milliseconds = (abs_time->tv_sec - current_time.tv_sec) * 1000 +
						   (abs_time->tv_usec - current_time.tv_usec) / 1000;
		}
	}
	ulong retval;
	HANDLE cond_event;
	cond_event = (HANDLE)TlsGetValue(ex_cond_event_tls);
	if (cond_event == NULL) {
		cond_event = CreateEvent(0, FALSE, FALSE, NULL);
		TlsSetValue(ex_cond_event_tls, cond_event);
		assert(cond_event != NULL);
	}
	EnterCriticalSection(&lock);
	retval = WaitForSingleObject(cond_event, 0);
	assert(retval == WAIT_TIMEOUT);
	hevs.push_back(cond_event);
	LeaveCriticalSection(&lock);

	entered_mutex->Unlock();
	retval = WaitForSingleObject(cond_event, milliseconds);
	assert(retval != WAIT_FAILED);
	entered_mutex->Lock();
	if (retval == WAIT_TIMEOUT) {
		EnterCriticalSection(&lock);
		hevs.erase(std::find(hevs.begin(), hevs.end(), cond_event));
		retval = WaitForSingleObject(cond_event, 0);
		assert(retval != WAIT_FAILED);
		LeaveCriticalSection(&lock);
	}
#ifdef Ex_DEBUG // for debug...
	EnterCriticalSection(&lock);
	assert(std::find(hevs.begin(), hevs.end(), cond_event) == hevs.end());
	LeaveCriticalSection(&lock);
#endif
	return retval != WAIT_TIMEOUT;
}

int
ExThread::Join(int wait)
{
	assert(this->hThread);
	if (this->joinable == false) {
		ExError(L"%s - not joinable.\n", __funcw__);
		return -1;
	}
	ExLeave(); // TBD
	if (WaitForSingleObject(this->hThread, wait) == WAIT_FAILED)
		ExError(L"%s - WaitForSingleObject fail.\n", __funcw__);
	ExEnter(); // TBD
	if (CloseHandle(this->hThread) == 0)
		ExError(L"%s - CloseHandle fail.\n", __funcw__);
	this->joinable = false;
	this->hThread = NULL;
	return 0;
}

int
ExThread::Create(Proc& proc, bool joinable)
{
	this->userproc = proc;
	this->joinable = joinable;
	hThread = CreateThread(NULL, 0, ExThreadProcWin32Impl, this, 0, &idThread);
	dprint1(L"CreateThread: hThread=%p idThread=%p\n", hThread, idThread);
	return hThread == NULL ? -1 : 0;
}

void
ExThreadExit(DWORD dwExitCode)
{
	HANDLE cond_event;
	ExThread* thread_self;
	thread_self = (ExThread*)TlsGetValue(ex_thread_self_tls);
	if (thread_self) {
		cond_event = (HANDLE)TlsGetValue(ex_cond_event_tls);
		if (cond_event) {
			CloseHandle(cond_event);
			TlsSetValue(ex_cond_event_tls, NULL);
		}
		if (thread_self->joinable == false) // is detached thread ?
			CloseHandle(thread_self->hThread);
		TlsSetValue(ex_thread_self_tls, NULL);
	}
	ExitThread(dwExitCode);
}

ExThread*
ExThreadSelf()
{
	return (ExThread*)TlsGetValue(ex_thread_self_tls);
}

/////////////////////////////////////////////////////////////////////////////
// variables for the FrameWork

HANDLE ex_widget_mutex = NULL;

static wchar* ex_module_path = NULL;
static wchar* ex_module_name = NULL;

/////////////////////////////////////////////////////////////////////////////
// functions for the FrameWork

void ExLeave()
{
	ReleaseMutex(ex_widget_mutex);
}

void
ExEnter()
{
	DWORD dwWaitRet;
	for (int i = 0; i < 100; i++) {
		dwWaitRet = WaitForSingleObject(ex_widget_mutex, 3000);
		if (dwWaitRet == WAIT_OBJECT_0)
			break;
		ExError(L"ExEnter(TID=%p) %s %d\n", GetCurrentThreadId(),
				dwWaitRet == WAIT_TIMEOUT ? L"WAIT_TIMEOUT" : L"WAIT_FAILED", i);
	}
}

bool
ExTryEnter()
{
	DWORD dwWaitRet;
	dwWaitRet = WaitForSingleObject(ex_widget_mutex, 0);
	if (dwWaitRet == WAIT_OBJECT_0)
		return true;
	return false;
}

const wchar*
ExGetModulePath()
{
	return ex_module_path;
}

const wchar*
ExGetModuleName()
{
	return ex_module_name;
}

bool
ExIsValidAddress(const void* addr, int bytes, bool readwrite)
{
	//static const char __func__[] = "ExIsValidAddress";
	// simple version using Win-32 APIs for pointer validation.
	return (addr != NULL && !IsBadReadPtr(addr, bytes) &&
			(!readwrite || !IsBadWritePtr((LPVOID)addr, bytes)));
}

void
ExGetCurrentTime(ExTimeVal* result)
{
	FILETIME ft;
	uint64* time64 = (uint64*)&ft;
#ifdef _WIN32_WCE
	SYSTEMTIME st;
	GetSystemTime(&st);
	SystemTimeToFileTime(&st, &ft);
#else//_WIN32_WCE
	GetSystemTimeAsFileTime(&ft);
#endif//_WIN32_WCE
	*time64 -= Ex_INT64(116444736000000000);
	*time64 /= 10;
	result->tv_sec = (long)(*time64 / 1000000);
	result->tv_usec = (long)(*time64 % 1000000);
}

uint64
ExThreadGetTime()
{
	uint64 v;
	// Returns 100s of nanoseconds since start of 1601
#ifdef _WIN32_WCE
	SYSTEMTIME st;
	GetSystemTime(&st);
	SystemTimeToFileTime(&st, (FILETIME*)&v);
#else//_WIN32_WCE
	GetSystemTimeAsFileTime((FILETIME*)&v);
#endif//_WIN32_WCE
	// Offset to Unix epoch
	v -= Ex_INT64(116444736000000000);
	// Convert to nanoseconds
	v *= 100;
	return v;
}

void
ExFiniProcess()
{
	ExCore::Fini();
	ExThreadFiniWin32Impl();
	dprint1(L"ExFiniProcess(%s\\%s) %p\n", ex_module_path, ex_module_name, ex_widget_mutex);
	ExLeave();
	CloseHandle(ex_widget_mutex);
	assert(ex_module_path != NULL);
	assert(ex_module_name != NULL);
	exfree(ex_module_name);
	exfree(ex_module_path);
}

void
ExInitProcess()
{
	ex_widget_mutex = CreateMutex(NULL, FALSE, L"ex_widget_mutex");
	assert(ex_module_path == NULL);
	assert(ex_module_name == NULL);
	wchar buf[256];
	int len = GetModuleFileName(NULL, buf, 256);
	while (len > 0 && buf[len] != '\\')
		len--;
	buf[len] = 0;
	ex_module_path = exwcsdup(buf);
	ex_module_name = exwcsdup(buf + len + 1);
	ExEnter();
	dprint1(L"ExInitProcess(%s\\%s) %p\n", ex_module_path, ex_module_name, ex_widget_mutex);
	ExThreadInitWin32Impl();
	ExCore::Init();
}

