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

#ifndef __exapp_h__
#define __exapp_h__

#include <exevent.h>
#include <exwindow.h>

/////////////////////////////////////////////////////////////////////////////
// class ExApp declaration

class ExApp : public ExObject
{
	ExApp& operator = (const ExApp&); // restricted to non-copyable
	ExApp(const ExApp&); // restricted to non-copyable
	ExApp(); // restrict default constructor
public:
	static ExApp*       exapp;
	static const wchar* appname;
	static ExWindow*    mainwnd;
	static HINSTANCE    hInstance;
	static HINSTANCE    hPrevInstance;
	static LPTSTR       lpCmdLine;
	static int          nCmdShow;
	static int          retcode; // 0:EXIT_SUCCESS,1:EXIT_FAILURE
	static ExEvent      event;
public:
	virtual ~ExApp();
	explicit ExApp(const wchar* appname);
public:
	virtual int InitArg(); // should return Ex_Continue to continue.
	virtual int InitOpt(); // should return Ex_Continue to continue.
	virtual int Startup(); // should return Ex_Continue to continue.
	virtual int Cleanup(); // should return Ex_Continue to continue.
	virtual void Dispatch(MSG& msg);
//	operator const wchar* () const { return appname; }
public:
	Ex_DECLARE_TYPEINFO(ExApp, ExObject);
};

inline int
ExApp::InitArg()
{
	if (!ExWindow::ClassInit(hInstance))
		return Ex_Halt;
	return Ex_Continue;
}

inline int
ExApp::InitOpt()
{
	return Ex_Continue;
}

inline int
ExApp::Startup()
{
	if (mainwnd == NULL)
		return Ex_Halt;
	return Ex_Continue;
}

inline int
ExApp::Cleanup()
{
	return Ex_Continue;
}

inline void
ExApp::Dispatch(MSG& msg)
{
	TranslateMessage(&msg);
	DispatchMessage(&msg);
}

//
// ExApp APIs
//
inline ExApp*
ExGetApp()
{
	return ExApp::exapp;
}

inline const wchar*
ExAppName()
{
	return ExApp::appname;
}

inline HINSTANCE
ExInstance()
{
	return ExApp::hInstance;
}

inline ExWindow*
ExGetMainWnd()
{
	return ExApp::mainwnd;
}

inline ExWindow*
ExSetMainWnd(ExWindow* window)
{
	ExWindow* prevWnd = ExApp::mainwnd;
	ExApp::mainwnd = window;
	return prevWnd;
}

int   ExQuitMainLoop();
void  ExMainLoop();
void  ExExit(int retcode);
int   ExMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow);

#endif//__exapp_h__
