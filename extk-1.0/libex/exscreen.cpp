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

#include <exscreen.h>

ExColormap*
ExScreenGetDefaultColormap(ExScreen* screen)
{
	return NULL;
}

void
ExScreenSetDefaultColormap(ExScreen* screen, ExColormap* colormap)
{
}

ExColormap*
ExScreenGetSystemColormap(ExScreen* screen)
{
	return NULL;
}

ExVisual*
ExScreenGetSystemVisual(ExScreen* screen)
{
	return NULL;
}

ExColormap*
ExScreenGetRgbaColormap(ExScreen* screen)
{
	return NULL;
}

ExVisual*
ExScreenGetRgbaVisual(ExScreen* screen)
{
	return NULL;
}

ExColormap*
ExScreenGetRgbColormap(ExScreen* screen)
{
	return NULL;
}

ExVisual*
ExScreenGetRgbVisual(ExScreen* screen)
{
	return NULL;
}

Bool
ExScreenIsComposited(ExScreen* screen)
{
	return TRUE;
}

ExWindow*
ExScreenGetRootWindow(ExScreen* screen)
{
	return NULL;
}

ExDisplay*
ExScreenGetDisplay(ExScreen* screen)
{
	return NULL;
}

int
ExScreenGetNumber(ExScreen* screen)
{
	return 1;
}

int
ExScreenGetWidth(ExScreen* screen)
{
	return 800;
}

int
ExScreenGetHeight(ExScreen* screen)
{
	return 480;
}

int
ExScreenGetMonitorNumber(ExScreen* screen)
{
	return 1;
}

void
ExScreenGetMonitorArea(ExScreen* screen, int monitor_num, ExArea* dest)
{
}

int
ExScreenGetMonitorAtPoint(ExScreen* screen, int x, int y)
{
	return 1;
}

int
ExScreenGetMonitorAtWindow(ExScreen* screen, ExWindow* window)
{
	return 1;
}

void
ExScreenBroadcastClientMessage(ExScreen* screen, ExEvent* event)
{
}

ExScreen*
ExScreenGetDefault(void)
{
	return NULL;
}

void
ExScreenSetFontOptions(ExScreen* screen, const cairo_font_options_t* options)
{
}

const cairo_font_options_t*
ExScreenGetFontOptions(ExScreen* screen)
{
	return NULL;
}

ExWindow*
ExScreenGetActiveWindow(ExScreen* screen)
{
	return NULL;
}

double
ExScreenGetResolution(ExScreen* screen)
{
	return 1.0;
}

void
ExScreenSetResolution(ExScreen* screen, double dpi)
{
}

