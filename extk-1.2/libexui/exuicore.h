/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exuicore_h__
#define __exuicore_h__

#include <ex.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

class ExUiWidget;

// Property value types understood by the UI document, the loader and the code generator.
//
enum class ExUiType : uint8 {
    Int,    // "12", "-3"
    Boolean, // "true" | "false" (named to avoid the X11 Bool macro)
    Color,  // "#RRGGBB" | "#RRGGBBAA" | named ("white", "transparent", ...) -> 0xAARRGGBB
    String, // UTF-8 text
    Enum,   // one of ExUiProp::enumNames
    Font,   // id of a <Font> resource
    Image,  // id of an <Image> resource
};

const char* exuiTypeName(ExUiType type);

struct ExUiValue {
    int64       i = 0; // Int, Bool, Color, Enum
    std::string s;     // String, Font, Image

    static ExUiValue ofInt(int64 v) { ExUiValue r; r.i = v; return r; }
    static ExUiValue ofStr(const std::string& v) { ExUiValue r; r.s = v; return r; }
};

// Property descriptor: one entry of a widget class's reflection table.
//
struct ExUiProp {
    const char*         name;       // XML attribute name
    ExUiType            type;
    const char*         defval;     // documented default (text form), may be nullptr
    const char* const*  enumNames;  // Enum: XML names, nullptr terminated
    const char* const*  enumCpp;    // Enum: C++ constants, same order as enumNames
    int32               minv;       // Int: inclusive range
    int32               maxv;
    const char*         cppSetter;  // member function used by generated code
    void      (*set)(ExUiWidget* w, const ExUiValue& v);
    ExUiValue (*get)(const ExUiWidget* w);
    const char*         desc;
};

// Events a widget can emit. The XML attribute is "on" + name, e.g. onClick="startPressed".
//
enum class ExUiEvent : uint8 {
    Click = 0,
    Change,
    Press,
    Release,
    Max
};

inline uint32 ExUiEventBit(ExUiEvent ev) { return 1U << static_cast<uint32>(ev); }
const char* exuiEventAttr(ExUiEvent ev);       // "onClick"
const char* exuiEventCpp(ExUiEvent ev);        // "ExUiEvent::Click"
bool exuiEventFromAttr(const char* attr, ExUiEvent& out);

// Widget class descriptor.
//
struct ExUiClass {
    const char*      tag;        // XML element name, e.g. "Button"
    const char*      cppType;    // e.g. "ExUiButton"
    const ExUiClass* base;       // inherited properties and events
    const ExUiProp*  props;
    size_t           nprops;
    uint32           events;     // ExUiEventBit mask (own, base is merged by hasEvent)
    bool             container;  // may have child widgets
    ExUiWidget*    (*create)(ExWidget* parent); // nullptr for abstract classes
    const char*      desc;

    const ExUiProp* findProp(const char* name) const;
    bool hasEvent(ExUiEvent ev) const;
    void collectProps(std::vector<const ExUiProp*>& out) const; // base first
};

// Registry of the widget classes that can appear in a UI document.
//
class ExUiRegistry {
public:
    static void add(const ExUiClass* klass);
    static const ExUiClass* find(const char* tag);
    static const std::vector<const ExUiClass*>& all();
};

// Value conversion helpers.
//
bool exuiParseColor(const std::string& text, uint32& out);
std::string exuiFormatColor(uint32 argb);
bool exuiParseValue(const ExUiProp& prop, const std::string& text, ExUiValue& out, std::string& err);
std::string exuiFormatValue(const ExUiProp& prop, const ExUiValue& v);
std::string exuiCppValue(const ExUiProp& prop, const ExUiValue& v); // C++ literal for generated code
std::string exuiCppString(const std::string& utf8);                 // quoted C++ string literal
bool exuiIsIdentifier(const std::string& s);

// Shared resources (fonts and images) referenced by id from widget properties.
//
class ExUiRes {
public:
    static ExUiRes& get();

    bool loadFont(const std::string& id, const std::string& file, std::string& err);
    bool loadImage(const std::string& id, const std::string& file, std::string& err);
    void setDefaultFont(const std::string& id) { defaultFont = id; }
    const std::string& getDefaultFont() const { return defaultFont; }
    bool hasFont(const std::string& id) const { return fonts.count(id) != 0U; }
    bool hasImage(const std::string& id) const { return images.count(id) != 0U; }
    cr_font_face_t* font(const std::string& id) const; // falls back to the default font
    ExImage* image(const std::string& id) const;
    void clear();

private:
    ExUiRes();
    ~ExUiRes();
    std::map<std::string, std::unique_ptr<ExCairo::Face>> fonts;
    std::map<std::string, std::unique_ptr<ExImage>> images;
    std::string defaultFont;
};

// Theme: the colors used when a widget leaves a color property unset (0).
//
struct ExUiTheme {
    uint32 text;        // default text color
    uint32 textDim;     // disabled text
    uint32 accent;      // buttons, checked state, slider fill
    uint32 accentText;  // text on accent
    uint32 surface;     // raised surfaces (unchecked boxes, tracks)
    uint32 border;
    int32  fontSize;
    int32  radius;

    static ExUiTheme& get();
};

#endif//__exuicore_h__
