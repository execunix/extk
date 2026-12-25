/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etcore.h"
#include "etplat.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

const char* etTypeName(EtType type) noexcept {
    switch (type) {
        case EtType::Int: return "int";
        case EtType::Boolean: return "bool";
        case EtType::Color: return "color";
        case EtType::String: return "string";
        case EtType::Enum: return "enum";
        case EtType::Flags: return "flags";
        case EtType::Font: return "font";
        case EtType::Image: return "image";
    }
    return "?";
}

static const char* const kEventAttr[] = { "onClick", "onChange", "onPress", "onRelease" };
static const char* const kEventCpp[] = {
    "EtEvent::Click", "EtEvent::Change", "EtEvent::Press", "EtEvent::Release"
};

const char* etEventAttr(EtEvent ev) noexcept {
    return (ev < EtEvent::Max) ? kEventAttr[static_cast<int>(ev)] : "?";
}

const char* etEventCpp(EtEvent ev) noexcept {
    return (ev < EtEvent::Max) ? kEventCpp[static_cast<int>(ev)] : "?";
}

bool etEventFromAttr(const char* attr, EtEvent& out) noexcept {
    for (int i = 0; i < static_cast<int>(EtEvent::Max); ++i) {
        if (strcmp(attr, kEventAttr[i]) == 0) {
            out = static_cast<EtEvent>(i);
            return true;
        }
    }
    return false;
}

// EtClass
//
const EtProp* EtClass::findProp(const char* name) const noexcept {
    for (const EtClass* k = this; k != nullptr; k = k->base) {
        for (size_t i = 0; i < k->nprops; ++i) {
            if (strcmp(k->props[i].name, name) == 0) {
                return &k->props[i];
            }
        }
    }
    return nullptr;
}

bool EtClass::hasEvent(EtEvent ev) const noexcept {
    for (const EtClass* k = this; k != nullptr; k = k->base) {
        if ((k->events & EtEventBit(ev)) != 0U) {
            return true;
        }
    }
    return false;
}

void EtClass::collectProps(std::vector<const EtProp*>& out) const {
    if (base != nullptr) {
        base->collectProps(out);
    }
    for (size_t i = 0; i < nprops; ++i) {
        out.push_back(&props[i]);
    }
}

// EtRegistry
//
static std::vector<const EtClass*>& registryList() {
    static std::vector<const EtClass*> list;
    return list;
}

void etRegisterBuiltins(); // etwidget.cpp

const std::vector<const EtClass*>& EtRegistry::all() {
    static const bool builtins = (etRegisterBuiltins(), true);
    (void)builtins;
    return registryList();
}

void EtRegistry::add(const EtClass* klass) {
    // must not call all()/find() here: add() runs while all() initializes the built-ins
    for (const EtClass* k : registryList()) {
        if (strcmp(k->tag, klass->tag) == 0) {
            return;
        }
    }
    registryList().push_back(klass);
}

const EtClass* EtRegistry::find(const char* tag) {
    for (const EtClass* k : all()) {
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

bool etParseColor(const std::string& text, uint32& out) {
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

std::string etFormatColor(uint32 argb) {
    char buf[16];
    if ((argb >> 24) == 0xFFU) {
        snprintf(buf, sizeof(buf), "#%06X", argb & 0xFFFFFFU);
    } else {
        snprintf(buf, sizeof(buf), "#%06X%02X", argb & 0xFFFFFFU, argb >> 24);
    }
    return buf;
}

bool etParseValue(const EtProp& prop, const std::string& text, EtValue& out, std::string& err) {
    out = EtValue();
    switch (prop.type) {
        case EtType::Int: {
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
        case EtType::Boolean:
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
        case EtType::Color: {
            uint32 c = 0U;
            if (!etParseColor(text, c)) {
                err = "'" + text + "' is not a color (#RRGGBB, #RRGGBBAA or a color name)";
                return false;
            }
            out.i = c;
            return true;
        }
        case EtType::Enum: {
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
        case EtType::Flags: {
            auto trim = [](const std::string& s) {
                const size_t first = s.find_first_not_of(" \t\r\n");
                if (first == std::string::npos) return std::string();
                const size_t last = s.find_last_not_of(" \t\r\n");
                return s.substr(first, last - first + 1U);
            };
            const std::string value = trim(text);
            if (value.empty() || value == "none") {
                out.i = 0;
                return true;
            }
            size_t begin = 0;
            while (begin <= value.size()) {
                const size_t end = value.find(',', begin);
                const std::string token = trim(value.substr(begin, end == std::string::npos ? end : end - begin));
                bool found = false;
                for (int i = 0; prop.enumNames[i] != nullptr; ++i) {
                    if (token == prop.enumNames[i]) {
                        if (i >= 32) {
                            err = "flag properties support at most 32 names";
                            return false;
                        }
                        out.i |= (static_cast<int64>(1) << i);
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    std::string choices = "none";
                    for (int i = 0; prop.enumNames[i] != nullptr; ++i) {
                        choices += std::string("|") + prop.enumNames[i];
                    }
                    err = "'" + token + "' is not one of " + choices + " (comma-separated)";
                    return false;
                }
                if (end == std::string::npos) break;
                begin = end + 1U;
            }
            return true;
        }
        case EtType::String:
        case EtType::Font:
        case EtType::Image:
            out.s = text;
            return true;
    }
    err = "unknown property type";
    return false;
}

std::string etFormatValue(const EtProp& prop, const EtValue& v) {
    switch (prop.type) {
        case EtType::Int: return std::to_string(v.i);
        case EtType::Boolean: return v.i ? "true" : "false";
        case EtType::Color: return etFormatColor(static_cast<uint32>(v.i));
        case EtType::Enum: {
            for (int i = 0; prop.enumNames[i] != nullptr; ++i) {
                if (i == v.i) {
                    return prop.enumNames[i];
                }
            }
            return "?";
        }
        case EtType::Flags: {
            if (v.i == 0) return "none";
            std::string out;
            for (int i = 0; prop.enumNames[i] != nullptr; ++i) {
                if (i >= 32) break;
                if ((static_cast<uint64>(v.i) & (static_cast<uint64>(1) << i)) != 0U) {
                    out += (out.empty() ? "" : ",") + std::string(prop.enumNames[i]);
                }
            }
            return out.empty() ? "?" : out;
        }
        case EtType::String:
        case EtType::Font:
        case EtType::Image:
            return v.s;
    }
    return std::string();
}

std::string etCppString(const std::string& utf8) {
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

std::string etCppValue(const EtProp& prop, const EtValue& v) {
    switch (prop.type) {
        case EtType::Int: return std::to_string(v.i);
        case EtType::Boolean: return v.i ? "true" : "false";
        case EtType::Color: {
            char buf[16];
            snprintf(buf, sizeof(buf), "0x%08XU", static_cast<uint32>(v.i));
            return buf;
        }
        case EtType::Enum: {
            for (int i = 0; prop.enumCpp[i] != nullptr; ++i) {
                if (i == v.i) {
                    return prop.enumCpp[i];
                }
            }
            return "0";
        }
        case EtType::Flags: {
            if (v.i == 0) return "0U";
            std::string out;
            for (int i = 0; prop.enumCpp[i] != nullptr; ++i) {
                if (i >= 32) break;
                if ((static_cast<uint64>(v.i) & (static_cast<uint64>(1) << i)) != 0U) {
                    out += (out.empty() ? "" : " | ") + std::string(prop.enumCpp[i]);
                }
            }
            return out.empty() ? "0U" : out;
        }
        case EtType::String:
        case EtType::Font:
        case EtType::Image:
            return etCppString(v.s);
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

bool etIsIdentifier(const std::string& s) noexcept {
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

// EtRes
//
EtRes& EtRes::get() {
    static EtRes instance;
    return instance;
}

std::shared_ptr<EtRes> EtRes::makeIsolated() {
    return std::shared_ptr<EtRes>(new EtRes(), [](EtRes* res) { delete res; });
}

namespace {

const cr_user_data_key_t kFreeTypeFaceKey{};

void doneFreeTypeFace(void* data) {
    ExCairo::Face face{nullptr, static_cast<ft_face_t*>(data)};
    face.destroy();
    ExCairo::Face::finiFtLib();
}

} // namespace

static void splitPath(const std::string& file, std::string& dir, std::string& base) {
    const size_t slash = etLastSeparator(file);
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

bool EtRes::loadFont(const std::string& id, const std::string& file, std::string& err) {
    if (file.find('\0') != file.npos || !exValidUtf8(file)) {
        err = "invalid UTF-8 font path";
        return false;
    }
    std::string dir;
    std::string base;
    splitPath(file, dir, base);
    ExCairo::Face face{};
    ExCairo::Face::initFtLib();
    if (!face.load(dir.c_str(), base.c_str()) || cr_font_face_status(face.crf) != CR_STATUS_SUCCESS) {
        if (face.crf || face.ftFace) face.destroy();
        ExCairo::Face::finiFtLib();
        err = "cannot load font '" + file + "'";
        return false;
    }
    // A Cairo context or scaled-font cache may retain this face past clear().
    // Its last reference releases both the FT face and its library ownership.
    if (cr_font_face_set_user_data(face.crf, &kFreeTypeFaceKey, face.ftFace, doneFreeTypeFace) !=
        CR_STATUS_SUCCESS) {
        face.destroy();
        ExCairo::Face::finiFtLib();
        err = "cannot retain font '" + file + "'";
        return false;
    }
    fonts.insert_or_assign(id, Font(face.crf, cr_font_face_destroy));
    if (defaultFont.empty()) {
        defaultFont = id;
    }
    return true;
}

bool EtRes::ensureDefaultFont(const std::string& baseDir, std::string* fallbackFile) {
    if (fallbackFile) fallbackFile->clear();
    if (font("") != nullptr) return true;

    std::vector<std::string> candidates;
#ifdef WIN32
    std::string env;
    const wchar_t* overrideFont = _wgetenv(L"ET_FONT");
    if (overrideFont && *overrideFont && exWideToUtf8(overrideFont, env)) candidates.push_back(env);
#else
    const char* env = std::getenv("ET_FONT");
    if (env && *env) candidates.emplace_back(env);
#endif
    candidates.push_back(etJoinPath(baseDir, "font/NanumGothic.ttf"));
#ifdef WIN32
    const wchar_t* windir = _wgetenv(L"WINDIR");
    std::string root;
    if (!windir || !*windir || !exWideToUtf8(windir, root)) root = "C:\\Windows";
    const std::string fonts = root + "\\Fonts\\";
    candidates.push_back(fonts + "malgun.ttf");
    candidates.push_back(fonts + "segoeui.ttf");
    candidates.push_back(fonts + "arial.ttf");
#endif
    candidates.emplace_back("/usr/share/fonts/truetype/nanum/NanumGothic.ttf");
    candidates.emplace_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
    candidates.emplace_back("/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc");
    candidates.emplace_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    std::string err;
    for (const std::string& file : candidates) {
        if (etFileExists(file) && loadFont("__fallback", file, err)) {
            setDefaultFont("__fallback");
            if (fallbackFile) *fallbackFile = file;
            return true;
        }
    }
    return false;
}

bool EtRes::loadImage(const std::string& id, const std::string& file, std::string& err) {
    if (file.find('\0') != file.npos || !exValidUtf8(file)) {
        err = "invalid UTF-8 image path";
        return false;
    }
    std::unique_ptr<ExImage> img(new ExImage());
    if (!img->load(file.c_str()) || img->crs == nullptr) {
        err = "cannot load image '" + file + "'";
        return false;
    }
    images[id] = std::move(img);
    return true;
}

cr_font_face_t* EtRes::font(const std::string& id) const {
    auto it = fonts.find(id.empty() ? defaultFont : id);
    if (it == fonts.end()) {
        it = fonts.find(defaultFont);
    }
    return (it != fonts.end()) ? it->second.get() : nullptr;
}

ExImage* EtRes::image(const std::string& id) const {
    auto it = images.find(id);
    return (it != images.end()) ? it->second.get() : nullptr;
}

void EtRes::clear() {
    fonts.clear();
    images.clear();
    defaultFont.clear();
}

// EtTheme
//
EtTheme& EtTheme::get() noexcept {
    static EtTheme theme = {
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
