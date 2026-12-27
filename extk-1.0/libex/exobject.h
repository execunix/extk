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

#ifndef __exobject_h__
#define __exobject_h__

#include <exmemory.h>

// Emulate The C++ RTTI(Run-Time Type Info)
class ExTypeInfo
{
	const wchar* name;
	const ExTypeInfo* base;
public:
	explicit ExTypeInfo(const wchar* name, const ExTypeInfo* base)
		: name(name), base(base) { }
	operator const wchar* () const { return name; }
	bool IsBase(const ExTypeInfo* type) const
	{
		for (const ExTypeInfo* t = this; t; t = t->base)
			if (t == type) return true;
		return false;
	}
};

#define Ex_DECLARE_TYPEINFO(ClassName, BaseClass) \
	virtual const ExTypeInfo* GetDynamicTypeInfo() const \
	{ \
		return GetStaticTypeInfo(); \
	} \
	static const ExTypeInfo* GetStaticTypeInfo() \
	{ \
		static ExTypeInfo typeinfo(L#ClassName, BaseClass::GetStaticTypeInfo()); \
		return &typeinfo; \
	}

#if 0 // deprecated
#define ExTypeIsBase(Obj, Type) ((Obj)->GetDynamicTypeInfo()->IsBase(Type::GetStaticTypeInfo()))
#define ExTypeIsType(Obj, Type) ((Obj)->GetDynamicTypeInfo() == Type::GetStaticTypeInfo())
#endif

// Emulate dynamic_cast<T>(obj)
// usage: if (ExIsBase<ExWindow>(widget))
template <typename T> inline bool ExIsBase(const ExObject* obj)
{
	return /*obj && */obj->GetDynamicTypeInfo()->IsBase(T::GetStaticTypeInfo());
}

// Emulate typeid(T)==typeid(obj)
// usage: if (ExIsType<ExWindow>(widget))
template <typename T> inline bool ExIsType(const ExObject* obj)
{
	return /*obj && */obj->GetDynamicTypeInfo() == T::GetStaticTypeInfo();
}

class ExObject
{
protected:
	virtual ~ExObject() { }
	explicit ExObject() { }
public:
	const wchar* GetTypeName() const
	{
		return *GetDynamicTypeInfo();
	}
public:
	virtual const ExTypeInfo* GetDynamicTypeInfo() const
	{
		return GetStaticTypeInfo();
	}
	static const ExTypeInfo* GetStaticTypeInfo()
	{
		static ExTypeInfo typeinfo(L"ExObject", NULL);
		return &typeinfo;
	}
};

class ExNonCopyable : protected ExObject
{
	ExNonCopyable& operator = (const ExNonCopyable&);
	ExNonCopyable(const ExNonCopyable&);
public:
	explicit ExNonCopyable() { }
public:
//	Ex_DECLARE_TYPEINFO(ExNonCopyable, ExObject);
};

class ExAutoFree : protected ExNonCopyable
{
	void* ptr;
	ExAutoFree(const ExAutoFree&);
	ExAutoFree& operator = (const ExAutoFree&);
public:
	virtual ~ExAutoFree() { exfree(ptr); }
	explicit ExAutoFree(void* ptr) : ptr(ptr) { }
	explicit ExAutoFree() : ptr(NULL) { }
	void* detach() { return this->set(NULL); }
	void  free() { exfree(ptr); ptr = NULL; }
	void* get() const { return ptr; }
	void* set(void* ptr)
	{
		void* prev = ptr;
		this->ptr = ptr;
		return prev;
	}
public:
//	Ex_DECLARE_TYPEINFO(ExAutoFree, ExNonCopyable);
};

class ExRefCnt : protected ExNonCopyable
{
	mutable int refcnt;
public:
	virtual ~ExRefCnt() { assert(refcnt == 1); }
	explicit ExRefCnt() : refcnt(1) { }
	void Ref() const;
	void Unref() const;
	void SafeRef() const { if (this) this->Ref(); }
	void SafeUnref() const { if (this) this->Unref(); }
	int  GetRefCnt() const { return refcnt; }
public:
	Ex_DECLARE_TYPEINFO(ExRefCnt, ExNonCopyable);
};

inline void
ExRefCnt::Ref() const
{
	assert(refcnt > 0);
	ExAtomicInc(&refcnt);
}

inline void
ExRefCnt::Unref() const
{
	assert(refcnt > 0);
	if (ExAtomicDec(&refcnt) == 1) {
		refcnt = 1;
		delete this;
	}
}

#endif//__exobject_h__
