/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exobject_h__
#define __exobject_h__

#include "extypes.h"

/* Emulate The C++ RTTI(Run-Time Type Info)
 */
class ExTypeInfo {
    const char* name;
    const ExTypeInfo* base;
public:
    explicit ExTypeInfo(const char* name, const ExTypeInfo* base) noexcept
        : name(name), base(base) {}
    operator const char* () const noexcept { return name; }
    bool isBase(const ExTypeInfo* type) const noexcept {
        for (const ExTypeInfo* t = this; t; t = t->base) {
            if (t == type) {
                return true;
            }
        }
        return false;
    }
};

/* ExObject
 */
class ExObject {
protected:
    virtual ~ExObject() noexcept {}
    explicit ExObject() noexcept {}
public:
    const char* getTypeName() const {
        return *getDynamicTypeInfo();
    }
public:
    virtual const ExTypeInfo* getDynamicTypeInfo() const {
        return getStaticTypeInfo();
    }
    static const ExTypeInfo* getStaticTypeInfo() {
        static ExTypeInfo typeinfo("ExObject", NULL);
        return &typeinfo;
    }
};

#define Ex_DECLARE_TYPEINFO(ClassName, BaseClass) \
    const ExTypeInfo* getDynamicTypeInfo() const override { \
        return getStaticTypeInfo(); } \
    static const ExTypeInfo* getStaticTypeInfo() { \
        static ExTypeInfo typeinfo(#ClassName, BaseClass::getStaticTypeInfo()); \
        return &typeinfo; }

// Emulate dynamic_cast<T>(obj)
// usage: if (ExIsBase<ExWindow>(widget))
template <typename T> inline bool ExIsBase(const ExObject* obj) {
    return obj->getDynamicTypeInfo()->isBase(T::getStaticTypeInfo());
}

// Emulate typeid(T)==typeid(obj)
// usage: if (ExIsType<ExWindow>(widget))
template <typename T> inline bool ExIsType(const ExObject* obj) {
    return obj->getDynamicTypeInfo() == T::getStaticTypeInfo();
}

#endif//__exobject_h__
