/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __excore_h__
#define __excore_h__

#include <extk2.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

class ExBasic;

// Property value types understood by the UI document, the loader and the code generator.
//
enum class ExType : uint8 {
    Int,    // "12", "-3"
    Boolean, // "true" | "false" (named to avoid the X11 Bool macro)
    Color,  // "#RRGGBB" | "#RRGGBBAA" | named ("white", "transparent", ...) -> 0xAARRGGBB
    String, // UTF-8 text
    Enum,   // one of ExProp::enumNames
    Flags,  // comma-separated ExProp::enumNames; each name maps to bit 1 << index
    Font,   // id of a <Font> resource
    Image,  // id of an <Image> resource
};

const char* exTypeName(ExType type) noexcept;

struct ExValue {
    int64       i = 0; // Int, Bool, Color, Enum, Flags
    std::string s;     // String, Font, Image

    static ExValue ofInt(int64 v) { ExValue r; r.i = v; return r; }
    static ExValue ofStr(const std::string& v) { ExValue r; r.s = v; return r; }
};

// Property descriptor: one entry of a widget class's reflection table.
//
struct ExProp {
    const char*         name;       // XML attribute name
    ExType              type;
    const char*         defval;     // documented default (text form), may be nullptr
    const char* const*  enumNames;  // Enum/Flags: XML names, nullptr terminated
    const char* const*  enumCpp;    // Enum/Flags: C++ constants, same order as enumNames
    int32               minv;       // Int: inclusive range
    int32               maxv;
    const char*         cppSetter;  // member function used by generated code
    void    (*set)(ExBasic* w, const ExValue& v);
    ExValue (*get)(const ExBasic* w);
    const char*         desc;
};

// Events a widget can emit. The XML attribute is "on" + name, e.g. onClick="startPressed".
//
enum class ExEvent : uint8 {
    Click = 0,
    Change,
    Press,
    Release,
    Max
};

inline uint32 ExEventBit(ExEvent ev) noexcept { return 1U << static_cast<uint32>(ev); }
const char* exEventAttr(ExEvent ev) noexcept;       // "onClick"
const char* exEventCpp(ExEvent ev) noexcept;        // "ExEvent::Click"
bool exEventFromAttr(const char* attr, ExEvent& out) noexcept;

// Widget class descriptor.
//
struct ExClass {
    const char*      tag;        // XML element name, e.g. "Button"
    const char*      cppType;    // e.g. "ExXmlButton"
    const ExClass*   base;       // inherited properties and events
    const ExProp*    props;
    size_t           nprops;
    uint32           events;     // ExEventBit mask (own, base is merged by hasEvent)
    bool             container;  // may have child widgets
    ExBasic*       (*create)(ExWidget* parent); // nullptr for abstract classes
    const char*      desc;
    const char*      cppFactory = "create"; // static factory for a generated child widget

    const ExProp* findProp(const char* name) const noexcept;
    bool hasEvent(ExEvent ev) const noexcept;
    void collectProps(std::vector<const ExProp*>& out) const; // base first
};

// Registry of the widget classes that can appear in a UI document.
//
class ExRegistry {
public:
    static void add(const ExClass* klass);
    static const ExClass* find(const char* tag);
    static const std::vector<const ExClass*>& all();
};

// Value conversion helpers.
//
bool exParseColor(const std::string& text, uint32& out);
std::string exFormatColor(uint32 argb);
bool exParseValue(const ExProp& prop, const std::string& text, ExValue& out, std::string& err);
std::string exFormatValue(const ExProp& prop, const ExValue& v);
std::string exCppValue(const ExProp& prop, const ExValue& v); // C++ literal for generated code
std::string exCppString(const std::string& utf8);             // quoted C++ string literal
bool exIsIdentifier(const std::string& s) noexcept;

// Shared resources (fonts and images) referenced by id from widget properties.
//
class ExRes {
public:
    static ExRes& get();
    static std::shared_ptr<ExRes> makeIsolated();

    bool loadFont(const std::string& id, const std::string& file, std::string& err);
    bool loadImage(const std::string& id, const std::string& file, std::string& err);
    // Keep a usable default or try EX_FONT, the document directory and system fonts.
    // Return whether a default is available. Only a newly loaded fallback sets fallbackFile.
    bool ensureDefaultFont(const std::string& baseDir, std::string* fallbackFile = nullptr);
    void setDefaultFont(const std::string& id);
    // Additional scalable faces in lookup order, after the default font.
    void setFallbackFonts(const std::vector<std::string>& ids);
    const std::string& getDefaultFont() const noexcept { return defaultFont; }
    bool hasFont(const std::string& id) const { return fonts.count(id) != 0U; }
    bool hasImage(const std::string& id) const { return images.count(id) != 0U; }
    ExglCtx::FontFace* font(const std::string& id) const; // falls back to the default font
    ExImage* image(const std::string& id) const;
    void clear();

private:
    ExRes() = default;
    ~ExRes() = default;
    // Publish a complete shared resource set without invalidating the registry itself.
    friend class ExDoc;
    void swap(ExRes& other) noexcept {
        fonts.swap(other.fonts);
        images.swap(other.images);
        defaultFont.swap(other.defaultFont);
        fallbackFonts.swap(other.fallbackFonts);
    }
    using Font = std::shared_ptr<ExglFontFace>;
    static Font loadScalableFont(const char* file);
    void updateFontFallbacks();
    std::vector<std::string> fallbackFonts;
    std::map<std::string, Font> fonts;
    std::map<std::string, std::unique_ptr<ExImage>> images;
    std::string defaultFont;
};

// Theme: the colors used when a widget leaves a color property unset (0).
//
struct ExTheme {
    uint32 text;        // default text color
    uint32 textDim;     // disabled text
    uint32 accent;      // buttons, checked state, slider fill
    uint32 accentText;  // text on accent
    uint32 surface;     // raised surfaces (unchecked boxes, tracks)
    uint32 border;
    int32  fontSize;
    int32  radius;

    static ExTheme& get() noexcept;
};

#endif//__excore_h__
