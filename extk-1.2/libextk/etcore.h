/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etcore_h__
#define __etcore_h__

#include <ex2.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

class EtWidget;

// Property value types understood by the UI document, the loader and the code generator.
//
enum class EtType : uint8 {
    Int,    // "12", "-3"
    Boolean, // "true" | "false" (named to avoid the X11 Bool macro)
    Color,  // "#RRGGBB" | "#RRGGBBAA" | named ("white", "transparent", ...) -> 0xAARRGGBB
    String, // UTF-8 text
    Enum,   // one of EtProp::enumNames
    Flags,  // comma-separated EtProp::enumNames; each name maps to bit 1 << index
    Font,   // id of a <Font> resource
    Image,  // id of an <Image> resource
};

const char* etTypeName(EtType type) noexcept;

struct EtValue {
    int64       i = 0; // Int, Bool, Color, Enum, Flags
    std::string s;     // String, Font, Image

    static EtValue ofInt(int64 v) { EtValue r; r.i = v; return r; }
    static EtValue ofStr(const std::string& v) { EtValue r; r.s = v; return r; }
};

// Property descriptor: one entry of a widget class's reflection table.
//
struct EtProp {
    const char*         name;       // XML attribute name
    EtType              type;
    const char*         defval;     // documented default (text form), may be nullptr
    const char* const*  enumNames;  // Enum/Flags: XML names, nullptr terminated
    const char* const*  enumCpp;    // Enum/Flags: C++ constants, same order as enumNames
    int32               minv;       // Int: inclusive range
    int32               maxv;
    const char*         cppSetter;  // member function used by generated code
    void    (*set)(EtWidget* w, const EtValue& v);
    EtValue (*get)(const EtWidget* w);
    const char*         desc;
};

// Events a widget can emit. The XML attribute is "on" + name, e.g. onClick="startPressed".
//
enum class EtEvent : uint8 {
    Click = 0,
    Change,
    Press,
    Release,
    Max
};

inline uint32 EtEventBit(EtEvent ev) noexcept { return 1U << static_cast<uint32>(ev); }
const char* etEventAttr(EtEvent ev) noexcept;       // "onClick"
const char* etEventCpp(EtEvent ev) noexcept;        // "EtEvent::Click"
bool etEventFromAttr(const char* attr, EtEvent& out) noexcept;

// Widget class descriptor.
//
struct EtClass {
    const char*      tag;        // XML element name, e.g. "Button"
    const char*      cppType;    // e.g. "EtXmlButton"
    const EtClass*   base;       // inherited properties and events
    const EtProp*    props;
    size_t           nprops;
    uint32           events;     // EtEventBit mask (own, base is merged by hasEvent)
    bool             container;  // may have child widgets
    EtWidget*      (*create)(ExWidget* parent); // nullptr for abstract classes
    const char*      desc;

    const EtProp* findProp(const char* name) const noexcept;
    bool hasEvent(EtEvent ev) const noexcept;
    void collectProps(std::vector<const EtProp*>& out) const; // base first
};

// Registry of the widget classes that can appear in a UI document.
//
class EtRegistry {
public:
    static void add(const EtClass* klass);
    static const EtClass* find(const char* tag);
    static const std::vector<const EtClass*>& all();
};

// Value conversion helpers.
//
bool etParseColor(const std::string& text, uint32& out);
std::string etFormatColor(uint32 argb);
bool etParseValue(const EtProp& prop, const std::string& text, EtValue& out, std::string& err);
std::string etFormatValue(const EtProp& prop, const EtValue& v);
std::string etCppValue(const EtProp& prop, const EtValue& v); // C++ literal for generated code
std::string etCppString(const std::string& utf8);             // quoted C++ string literal
bool etIsIdentifier(const std::string& s) noexcept;

// Shared resources (fonts and images) referenced by id from widget properties.
//
class EtRes {
public:
    static EtRes& get();
    static std::shared_ptr<EtRes> makeIsolated();

    bool loadFont(const std::string& id, const std::string& file, std::string& err);
    bool loadImage(const std::string& id, const std::string& file, std::string& err);
    // Keep a usable default or try ET_FONT, the document directory and system fonts.
    // Return whether a default is available. Only a newly loaded fallback sets fallbackFile.
    bool ensureDefaultFont(const std::string& baseDir, std::string* fallbackFile = nullptr);
    void setDefaultFont(const std::string& id) { defaultFont = id; }
    const std::string& getDefaultFont() const noexcept { return defaultFont; }
    bool hasFont(const std::string& id) const { return fonts.count(id) != 0U; }
    bool hasImage(const std::string& id) const { return images.count(id) != 0U; }
    cr_font_face_t* font(const std::string& id) const; // falls back to the default font
    ExImage* image(const std::string& id) const;
    void clear();

private:
    EtRes() = default;
    ~EtRes() = default;
    using Font = std::unique_ptr<cr_font_face_t, decltype(&cr_font_face_destroy)>;
    std::map<std::string, Font> fonts;
    std::map<std::string, std::unique_ptr<ExImage>> images;
    std::string defaultFont;
};

// Theme: the colors used when a widget leaves a color property unset (0).
//
struct EtTheme {
    uint32 text;        // default text color
    uint32 textDim;     // disabled text
    uint32 accent;      // buttons, checked state, slider fill
    uint32 accentText;  // text on accent
    uint32 surface;     // raised surfaces (unchecked boxes, tracks)
    uint32 border;
    int32  fontSize;
    int32  radius;

    static EtTheme& get() noexcept;
};

#endif//__etcore_h__
