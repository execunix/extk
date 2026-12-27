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

#include <exapp.h>
#include <exinput.h>
#include "excore_p.h"

static long ex_modal_level = 0;
static long ex_event_serial = 0;
static ExModalCtrl ex_modal_main;

ExApp*       ExApp::exapp = NULL;
const wchar* ExApp::appname = NULL;
ExWindow*    ExApp::mainwnd = NULL;
HINSTANCE    ExApp::hInstance = NULL;
HINSTANCE    ExApp::hPrevInstance = NULL;
LPTSTR       ExApp::lpCmdLine = NULL;
int          ExApp::nCmdShow = 0;
int          ExApp::retcode = 0;
ExEvent      ExApp::event = { 0, };

ExApp::~ExApp()
{
	exapp = NULL;
}

ExApp::ExApp(const wchar* appname)
	: ExObject()
{
	assert(!exapp);
	this->exapp = this;
	this->appname = appname;
#if 0
	this->mainwnd = NULL;
	this->hInstance = NULL;
	this->hPrevInstance = NULL;
	this->lpCmdLine = NULL;
	this->nCmdShow = 0;
	this->retcode = 0;
	this->event.type = 0;
	this->event.subtype = 0;
	this->event.processing_flags = 0;
	this->event.emitter = NULL;
	this->event.collector = NULL;
	this->event.input_group = 0;
	this->event.flags = 0;
	this->event.serial = 0;
	this->event.timestamp = 0;
	this->event.translation.x = 0;
	this->event.translation.y = 0;
	this->event.num_rects = 0;
	this->event.data_len = 0;
	this->event.data = NULL;
	this->event.msg.hwnd = NULL;
	this->event.msg.message = 0;
	this->event.msg.wParam = 0;
	this->event.msg.lParam = 0;
	this->event.msg.time = 0;
	this->event.msg.pt.x = 0;
	this->event.msg.pt.y = 0;
#endif
}

int
ExModalUnblock(ExModalCtrl* ctrl, void* result)
{
	assert(ctrl->flags & 0x80000000);
	ctrl->flags = 0;
	ctrl->result = result;
	ExWakeupMainThread();
	//PostThreadMessage(ex_main_thread.idThread, WM_ExEvWake, 0, 1); // wakeup
	return 0;
}

void*
ExModalBlock(ExModalCtrl* ctrl, long flags)
{
	int r;
	ulong waittick;
	ex_modal_level++;
	ExEvent& event = ExApp::event;
	ctrl->flags = flags | 0x80000000;
	ctrl->level = ex_modal_level;
	ctrl->result = NULL;
	ctrl->cond = NULL;
	ctrl->prev = NULL;
	ctrl->next = NULL;
	while (ExCore::GetHalt() == 0 &&
		   (ctrl->flags & 0x80000000)) {
		waittick = ex_core_timer_list_invoke(ex_tick_count);
		if (waittick == 0xffffffff) // is halt ?
			break; // stop event loop
		ExCore::FlushPendingUpdate();
		r = ExAppInvokeInput(waittick);
		if (r < 0) // is halt ?
			break; // stop event loop
		//if (r == 0) // is error or no message ?
		//	continue; // continue to process next timer event
		while ((ctrl->flags & 0x80000000) &&
			   ex_event_func(event) > 0) { // is message available ?
			if (event.msg.message == WM_ExEvWake)
				continue;
			event.processing_flags = 0;
			event.serial = ex_event_serial++;
			//event.emitter = NULL; // GWES
			//event.collector = ExApp::exapp; // ExApp
			//event.timestamp = event.msg.time;
			if (event.msg.message == WM_QUIT) { // WM_DESTROY=>PostQuitMessage
				ExApp::retcode = (int)event.msg.wParam; // cause DestroyWindow(mainwnd)
				ExCore::SetHalt(0); // stop event loop
				break;
			}
			//ExLeave();
			ExApp::exapp->Dispatch(event.msg);
			//ExEnter();
			ExCore::FlushPendingUpdate();
		}
		ExCore::ClearDestroyedList();
	}
	ex_modal_level--;
	return ctrl->result;
}

/**
ExQuitMainLoop()
	Cause ExMainLoop() in the calling thread to return
Description:
	This function causes ExMainLoop() in the calling thread to return right after in finishes
	processing the current event.
Returns:
	0	Success.
	-1	The thread has already called ExQuitMainLoop().
*/
int
ExQuitMainLoop()
{
	static int quit = 0;
	PostQuitMessage(0);
	if (quit++ != 0)
		return -1;
	return 0;
}

/**
ExMainLoop()
	Implement an application main loop
Description:
	This is a convenience function that implements an application main loop using
	ExEventNext() and ExEventHandler().
*/
void
ExMainLoop()
{
	ExModalBlock(&ex_modal_main, 0);
}

void
ExExit(int retcode)
{
	dprintf(L"%s(%d)\n", __funcw__, retcode);
	if (!ExIsMainThread()) {
		dprintf(L"pause main thread\n");
		ExEnter();
	}
	ExApp::retcode = retcode;
	ExApp::exapp->Cleanup();
	ExitProcess(retcode);
}

// EntryPoint - WinMainCRTStartup
int
ExMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
	ExInitProcess();
	atexit(ExFiniProcess);
	ExApp::hInstance = hInstance;
	ExApp::hPrevInstance = hPrevInstance;
	ExApp::lpCmdLine = lpCmdLine;
	ExApp::nCmdShow = nCmdShow;
	ExApp::retcode = EXIT_FAILURE;
	ex_tick_count = GetTickCount();
	ex_comp_value = ex_tick_count - 3600000;
	if (ExApp::exapp == NULL)
		return ExApp::retcode;
	if (ExApp::exapp->InitArg() != Ex_Continue)
		return ExApp::retcode;
	if (ExApp::exapp->InitOpt() != Ex_Continue)
		return ExApp::retcode;
	if (ExApp::exapp->Startup() != Ex_Continue)
		return ExApp::retcode;
	ExApp::retcode = EXIT_SUCCESS;
	ExMainLoop();
	ExCore::ClearDestroyedList();
	ex_core_timer_list_clearlist();
	if (ExApp::exapp->Cleanup() != Ex_Continue)
		return ExApp::retcode;
	return ExApp::retcode;
}

