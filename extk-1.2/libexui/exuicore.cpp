/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exuicore.h"
#include "exuiplat.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

const char* exuiTypeName(ExUiType type) {
    switch (type) {
        case ExUiType::Int: return "int";
        case ExUiType::Boolean: return "bool";
        case ExUiType::Color: return "color";
        case ExUiType::String: return "string";
        case ExUiType::Enum: return "enum";
        case ExUiType::Font: return "font";
        case ExUiType::Image: return "image";
    }
    return "?";
}

static const char* const kEventAttr[] = { "onClick", "onChange", "onPress", "onRelease" };
static const char* const kEventCpp[] = {
    "ExUiEvent::Click", "ExUiEvent::Change", "ExUiEvent::Press", "ExUiEvent::Release"
};

const char* exuiEventAttr(ExUiEvent ev) {
    return (ev < ExUiEvent::Max) ? kEventAttr[static_cast<int>(ev)] : "?";
}

const char* exuiEventCpp(ExUiEvent ev) {
    return (ev < ExUiEvent::Max) ? kEventCpp[static_cast<int>(ev)] : "?";
}

bool exuiEventFromAttr(const char* attr, ExUiEvent& out) {
    for (int i = 0; i < static_cast<int>(ExUiEvent::Max); ++i) {
        if (strcmp(attr, kEventAttr[i]) == 0) {
            out = static_cast<ExUiEvent>(i);
            return true;
        }
    }
    return false;
}

// ExUiClass
//
const ExUiProp* ExUiClass::findProp(const char* name) const {
    for (const ExUiClass* k = this; k != nullptr; k = k->base) {
        for (size_t i = 0; i < k->nprops; ++i) {
            if (strcmp(k->props[i].name, name) == 0) {
                return &k->props[i];
            }
        }
    }
    return nullptr;
}

bool ExUiClass::hasEvent(ExUiEvent ev) const {
    for (const ExUiClass* k = this; k != nullptr; k = k->base) {
        if ((k->events & ExUiEventBit(ev)) != 0U) {
            return true;
        }
    }
    return false;
}

void ExUiClass::collectProps(std::vector<const ExUiProp*>& out) const {
    if (base != nullptr) {
        base->collectProps(out);
    }
    for (size_t i = 0; i < nprops; ++i) {
        out.push_back(&props[i]);
    }
}

// ExUiRegistry
//
static std::vector<const ExUiClass*>& registryList() {
    static std::vector<const ExUiClass*> list;
    return list;
}

void exuiRegisterBuiltins(); // exuiwidget.cpp

const std::vector<const ExUiClass*>& ExUiRegistry::all() {
    static const bool builtins = (exuiRegisterBuiltins(), true);
    (void)builtins;
    return registryList();
}

void ExUiRegistry::add(const ExUiClass* klass) {
    // must not call all()/find() here: add() runs while all() initializes the built-ins
    for (const ExUiClass* k : registryList()) {
        if (strcmp(k->tag, klass->tag) == 0) {
            return;
        }
    }
    registryList().push_back(klass);
}

const ExUiClass* ExUiRegistry::find(const char* tag) {
    for (const ExUiClass* k : all()) {
        if (strcmp(k->tag, tag) == 0) {
            return k;
        }
    }
    return nullptr;
}

// Value conversion
//
struct NamedColor {
    const char* name;
    uint32 argb;
};

static const NamedColor kNamedColors[] = {
    { "transparent", 0x00000000U },
    { "black", 0xFF000000U },
    { "white", 0xFFFFFFFFU },
    { "gray", 0xFF808080U },
    { "red", 0xFFFF0000U },
    { "green", 0xFF00FF00U },
    { "blue", 0xFF0000FFU },
    { "yellow", 0xFFFFFF00U },
};

static int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool exuiParseColor(const std::string& text, uint32& out) {
    for (const NamedColor& nc : kNamedColors) {
        if (text == nc.name) {
            out = nc.argb;
            return true;
        }
    }
    if (text.size() < 2 || text[0] != '#') {
        return false;
    }
    std::string hex = text.substr(1);
    for (char c : hex) {
        if (hexDigit(c) < 0) {
            return false;
        }
    }
    if (hex.size() == 3) { // #RGB
        hex = std::string{ hex[0], hex[0], hex[1], hex[1], hex[2], hex[2] };
    }
    if (hex.size() != 6 && hex.size() != 8) {
        return false;
    }
    uint32 v = static_cast<uint32>(strtoul(hex.c_str(), nullptr, 16));
    if (hex.size() == 6) {
        out = 0xFF000000U | v;
    } else { // #RRGGBBAA -> 0xAARRGGBB
        out = ((v & 0xFFU) << 24) | (v >> 8);
    }
    return true;
}

std::string exuiFormatColor(uint32 argb) {
    char buf[16];
    if ((argb >> 24) == 0xFFU) {
        snprintf(buf, sizeof(buf), "#%06X", argb & 0xFFFFFFU);
    } else {
        snprintf(buf, sizeof(buf), "#%06X%02X", argb & 0xFFFFFFU, argb >> 24);
    }
    return buf;
}

bool exuiParseValue(const ExUiProp& prop, const std::string& text, ExUiValue& out, std::string& err) {
    out = ExUiValue();
    switch (prop.type) {
        case ExUiType::Int: {
            errno = 0;
            char* end = nullptr;
            long long v = strtoll(text.c_str(), &end, 10);
            if (text.empty() || end == nullptr || *end != '\0' || errno != 0) {
                err = "'" + text + "' is not an integer";
                return false;
            }
            if (v < prop.minv || v > prop.maxv) {
                err = "'" + text + "' is out of range [" + std::to_string(prop.minv) + ", " +
                      std::to_string(prop.maxv) + "]";
                return false;
            }
            out.i = v;
            return true;
        }
        case ExUiType::Boolean:
            if (text == "true" || text == "1") {
                out.i = 1;
                return true;
            }
            if (text == "false" || text == "0") {
                out.i = 0;
                return true;
            }
            err = "'" + text + "' is not a boolean (true|false)";
            return false;
        case ExUiType::Color: {
            uint32 c = 0U;
            if (!exuiParseColor(text, c)) {
                err = "'" + text + "' is not a color (#RRGGBB, #RRGGBBAA or a color name)";
                return false;
            }
            out.i = c;
            return true;
        }
        case ExUiType::Enum: {
            std::string choices;
            for (int i = 0; prop.enumNames[i] != nullptr; ++i) {
                if (text == prop.enumNames[i]) {
                    out.i = i;
                    return true;
                }
                choices += (i == 0 ? "" : "|");
                choices += prop.enumNames[i];
            }
            err = "'" + text + "' is not one of " + choices;
            return false;
        }
        case ExUiType::String:
        case ExUiType::Font:
        case ExUiType::Image:
            out.s = text;
            return true;
    }
    err = "unknown property type";
    return false;
}

std::string exuiFormatValue(const ExUiProp& prop, const ExUiValue& v) {
    switch (prop.type) {
        case ExUiType::Int: return std::to_string(v.i);
        case ExUiType::Boolean: return v.i ? "true" : "false";
        case ExUiType::Color: return exuiFormatColor(static_cast<uint32>(v.i));
        case ExUiType::Enum: {
            for (int i = 0; prop.enumNames[i] != nullptr; ++i) {
                if (i == v.i) {
                    return prop.enumNames[i];
                }
            }
            return "?";
        }
        case ExUiType::String:
        case ExUiType::Font:
        case ExUiType::Image:
            return v.s;
    }
    return std::string();
}

std::string exuiCppString(const std::string& utf8) {
    // plain literal (not u8): stays a const char* under both C++17 and C++20 (char8_t).
    // UTF-8 bytes pass through; the compiler must read sources as UTF-8 (MSVC: /utf-8).
    std::string out = "\"";
    for (unsigned char c : utf8) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\x%02X\"\"", c); // split to stop hex run-on
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    out += "\"";
    return out;
}

std::string exuiCppValue(const ExUiProp& prop, const ExUiValue& v) {
    switch (prop.type) {
        case ExUiType::Int: return std::to_string(v.i);
        case ExUiType::Boolean: return v.i ? "true" : "false";
        case ExUiType::Color: {
            char buf[16];
            snprintf(buf, sizeof(buf), "0x%08XU", static_cast<uint32>(v.i));
            return buf;
        }
        case ExUiType::Enum: {
            for (int i = 0; prop.enumCpp[i] != nullptr; ++i) {
                if (i == v.i) {
                    return prop.enumCpp[i];
                }
            }
            return "0";
        }
        case ExUiType::String:
        case ExUiType::Font:
        case ExUiType::Image:
            return exuiCppString(v.s);
    }
    return "0";
}

static const char* const kCppKeywords[] = {
    "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case",
    "catch", "char", "char16_t", "char32_t", "char8_t", "class", "compl", "concept", "const", "consteval",
    "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield", "decltype",
    "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern",
    "false", "float", "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace",
    "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private", "protected",
    "public", "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof",
    "static", "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local",
    "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual",
    "void", "volatile", "wchar_t", "while", "xor", "xor_eq", nullptr
};

bool exuiIsIdentifier(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (const char* const* k = kCppKeywords; *k != nullptr; ++k) {
        if (s == *k) {
            return false;
        }
    }
    for (size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        const bool alpha = (c == '_') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        const bool digit = (c >= '0' && c <= '9');
        if (!(alpha || (i > 0 && digit))) {
            return false;
        }
    }
    return true;
}

// ExUiRes
//
ExUiRes& ExUiRes::get() {
    static ExUiRes instance;
    return instance;
}

ExUiRes::ExUiRes() {
    ExCairo::Face::initFtLib();
}

ExUiRes::~ExUiRes() {
    // Fonts are intentionally not destroyed here: the FreeType library may already be gone
    // during static destruction. Call clear() explicitly before shutdown.
    for (auto& f : fonts) {
        (void)f.second.release();
    }
}

static void splitPath(const std::string& file, std::string& dir, std::string& base) {
    const size_t slash = exuiLastSeparator(file);
    if (slash == std::string::npos) {
        dir = ".";
        base = file;
    } else if (slash == 0U) {
        dir = "";
        base = file.substr(1);
    } else {
        dir = file.substr(0, slash);
        base = file.substr(slash + 1);
    }
}

bool ExUiRes::loadFont(const std::string& id, const std::string& file, std::string& err) {
    std::string dir;
    std::string base;
    splitPath(file, dir, base);
    std::unique_ptr<ExCairo::Face> face(new ExCairo::Face());
    face->crf = nullptr;
    face->ftFace = nullptr;
    if (!face->load(dir.c_str(), base.c_str())) {
        err = "cannot load font '" + file + "'";
        return false;
    }
    auto it = fonts.find(id);
    if (it != fonts.end()) {
        it->second->destroy();
    }
    fonts[id] = std::move(face);
    if (defaultFont.empty()) {
        defaultFont = id;
    }
    return true;
}

bool ExUiRes::loadImage(const std::string& id, const std::string& file, std::string& err) {
    std::unique_ptr<ExImage> img(new ExImage());
    if (!img->load(file.c_str()) || img->crs == nullptr) {
        err = "cannot load image '" + file + "'";
        return false;
    }
    images[id] = std::move(img);
    return true;
}

cr_font_face_t* ExUiRes::font(const std::string& id) const {
    auto it = fonts.find(id.empty() ? defaultFont : id);
    if (it == fonts.end()) {
        it = fonts.find(defaultFont);
    }
    return (it != fonts.end()) ? it->second->crf : nullptr;
}

ExImage* ExUiRes::image(const std::string& id) const {
    auto it = images.find(id);
    return (it != images.end()) ? it->second.get() : nullptr;
}

void ExUiRes::clear() {
    for (auto& f : fonts) {
        f.second->destroy();
    }
    fonts.clear();
    images.clear();
    defaultFont.clear();
}

// ExUiTheme
//
ExUiTheme& ExUiTheme::get() {
    static ExUiTheme theme = {
        0xFFE6E6E6U, // text
        0xFF808080U, // textDim
        0xFF3D7EFFU, // accent
        0xFFFFFFFFU, // accentText
        0xFF3A3A3AU, // surface
        0xFF5A5A5AU, // border
        16,          // fontSize
        6,           // radius
    };
    return theme;
}
