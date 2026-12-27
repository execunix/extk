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

#ifndef __exfunctor_h__
#define __exfunctor_h__

#include <extype.h>

/////////////////////////////////////////////////////////////////////////////
// Function Objects

template <class R>
struct ExFunctor0
{
	typedef R (ExAny::*ClassFunc)();
	typedef R (*Func)(void*);
	void* data;
	union { ClassFunc class_func; Func func; };
	template <class T>
	ExFunctor0(T* d, R (T::*f)()) : data(d), class_func((ClassFunc)f) { }
	ExFunctor0(void* d, Func f) : data(d), func(f) { }
	ExFunctor0() : data(NULL), func(NULL) { }
	ExFunctor0(const ExFunctor0& ff) : data(ff.data), func(ff.func) { }
	ExFunctor0& operator = (const ExFunctor0& ff) { data = ff.data; func = ff.func; return *this; }
	bool operator == (const ExFunctor0& ff) const { return (data == ff.data && func == ff.func); }
	R operator () () const { return func(data); }
	operator bool () const { return (func != NULL); }
};

template <class R, class A>
struct ExFunctor1
{
	typedef R (ExAny::*ClassFunc)(A);
	typedef R (*Func)(void*, A);
	void* data;
	union { ClassFunc class_func; Func func; };
	template <class T>
	ExFunctor1(T* d, R (T::*f)(A)) : data(d), class_func((ClassFunc)f) { }
	ExFunctor1(void* d, Func f) : data(d), func(f) { }
	ExFunctor1() : data(NULL), func(NULL) { }
	ExFunctor1(const ExFunctor1& ff) : data(ff.data), func(ff.func) { }
	ExFunctor1& operator = (const ExFunctor1& ff) { data = ff.data; func = ff.func; return *this; }
	bool operator == (const ExFunctor1& ff) const { return (data == ff.data && func == ff.func); }
	R operator () (A a) const { return func(data, a); }
	operator bool () const { return (func != NULL); }
};

template <class R, class A, class B>
struct ExFunctor2
{
	typedef R (ExAny::*ClassFunc)(A, B);
	typedef R (*Func)(void*, A, B);
	void* data;
	union { ClassFunc class_func; Func func; };
	template <class T>
	ExFunctor2(T* d, R (T::*f)(A, B)) : data(d), class_func((ClassFunc)f) { }
	ExFunctor2(void* d, Func f) : data(d), func(f) { }
	ExFunctor2() : data(NULL), func(NULL) { }
	ExFunctor2(const ExFunctor2& ff) : data(ff.data), func(ff.func) { }
	ExFunctor2& operator = (const ExFunctor2& ff) { data = ff.data; func = ff.func; return *this; }
	bool operator == (const ExFunctor2& ff) const { return (data == ff.data && func == ff.func); }
	R operator () (A a, B b) const { return func(data, a, b); }
	operator bool () const { return (func != NULL); }
};

template <class R, class A, class B, class C>
struct ExFunctor3
{
	typedef R (ExAny::*ClassFunc)(A, B, C);
	typedef R (*Func)(void*, A, B, C);
	void* data;
	union { ClassFunc class_func; Func func; };
	template <class T>
	ExFunctor3(T* d, R (T::*f)(A, B, C)) : data(d), class_func((ClassFunc)f) { }
	ExFunctor3(void* d, Func f) : data(d), func(f) { }
	ExFunctor3() : data(NULL), func(NULL) { }
	ExFunctor3(const ExFunctor3& ff) : data(ff.data), func(ff.func) { }
	ExFunctor3& operator = (const ExFunctor3& ff) { data = ff.data; func = ff.func; return *this; }
	bool operator == (const ExFunctor3& ff) const { return (data == ff.data && func == ff.func); }
	R operator () (A a, B b, C c) const { return func(data, a, b, c); }
	operator bool () const { return (func != NULL); }
};

template <class R, class A, class B, class C, class D>
struct ExFunctor4
{
	typedef R (ExAny::*ClassFunc)(A, B, C, D);
	typedef R (*Func)(void*, A, B, C, D);
	void* data;
	union { ClassFunc class_func; Func func; };
	template <class T>
	ExFunctor4(T* d, R (T::*f)(A, B, C, D)) : data(d), class_func((ClassFunc)f) { }
	ExFunctor4(void* d, Func f) : data(d), func(f) { }
	ExFunctor4() : data(NULL), func(NULL) { }
	ExFunctor4(const ExFunctor4& ff) : data(ff.data), func(ff.func) { }
	ExFunctor4& operator = (const ExFunctor4& ff) { data = ff.data; func = ff.func; return *this; }
	bool operator == (const ExFunctor4& ff) const { return (data == ff.data && func == ff.func); }
	R operator () (A a, B b, C c, D d) const { return func(data, a, b, c, d); }
	operator bool () const { return (func != NULL); }
};

template <class R, class A, class B, class C, class D, class E>
struct ExFunctor5
{
	typedef R (ExAny::*ClassFunc)(A, B, C, D, E);
	typedef R (*Func)(void*, A, B, C, D, E);
	void* data;
	union { ClassFunc class_func; Func func; };
	template <class T>
	ExFunctor5(T* d, R (T::*f)(A, B, C, D, E)) : data(d), class_func((ClassFunc)f) { }
	ExFunctor5(void* d, Func f) : data(d), func(f) { }
	ExFunctor5() : data(NULL), func(NULL) { }
	ExFunctor5(const ExFunctor5& ff) : data(ff.data), func(ff.func) { }
	ExFunctor5& operator = (const ExFunctor5& ff) { data = ff.data; func = ff.func; return *this; }
	bool operator == (const ExFunctor5& ff) const { return (data == ff.data && func == ff.func); }
	R operator () (A a, B b, C c, D d, E e) const { return func(data, a, b, c, d, e); }
	operator bool () const { return (func != NULL); }
};

#endif//__exfunctor_h__
