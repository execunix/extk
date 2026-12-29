/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "excore.h"
#include "explat.h"
#include <exglfont.h>
#include <exglpack.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <cmath>

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

const char* exTypeName(ExType type) noexcept {
    switch (type) {
        case ExType::Int: return "int";
        case ExType::Boolean: return "bool";
        case ExType::Color: return "color";
        case ExType::String: return "string";
        case ExType::Enum: return "enum";
        case ExType::Flags: return "flags";
        case ExType::Font: return "font";
        case ExType::Image: return "image";
    }
    return "?";
}

static const char* const kEventAttr[] = { "onClick", "onChange", "onPress", "onRelease" };
static const char* const kEventCpp[] = {
    "ExEvent::Click", "ExEvent::Change", "ExEvent::Press", "ExEvent::Release"
};

const char* exEventAttr(ExEvent ev) noexcept {
    return (ev < ExEvent::Max) ? kEventAttr[static_cast<int>(ev)] : "?";
}

const char* exEventCpp(ExEvent ev) noexcept {
    return (ev < ExEvent::Max) ? kEventCpp[static_cast<int>(ev)] : "?";
}

bool exEventFromAttr(const char* attr, ExEvent& out) noexcept {
    for (int i = 0; i < static_cast<int>(ExEvent::Max); ++i) {
        if (strcmp(attr, kEventAttr[i]) == 0) {
            out = static_cast<ExEvent>(i);
            return true;
        }
    }
    return false;
}

// ExClass
//
const ExProp* ExClass::findProp(const char* name) const noexcept {
    for (const ExClass* k = this; k != nullptr; k = k->base) {
        for (size_t i = 0; i < k->nprops; ++i) {
            if (strcmp(k->props[i].name, name) == 0) {
                return &k->props[i];
            }
        }
    }
    return nullptr;
}

bool ExClass::hasEvent(ExEvent ev) const noexcept {
    for (const ExClass* k = this; k != nullptr; k = k->base) {
        if ((k->events & ExEventBit(ev)) != 0U) {
            return true;
        }
    }
    return false;
}

void ExClass::collectProps(std::vector<const ExProp*>& out) const {
    if (base != nullptr) {
        base->collectProps(out);
    }
    for (size_t i = 0; i < nprops; ++i) {
        out.push_back(&props[i]);
    }
}

// ExRegistry
//
static std::vector<const ExClass*>& registryList() {
    static std::vector<const ExClass*> list;
    return list;
}

void exRegisterBuiltins(); // exbasic.cpp

const std::vector<const ExClass*>& ExRegistry::all() {
    static const bool builtins = (exRegisterBuiltins(), true);
    (void)builtins;
    return registryList();
}

void ExRegistry::add(const ExClass* klass) {
    // must not call all()/find() here: add() runs while all() initializes the built-ins
    for (const ExClass* k : registryList()) {
        if (strcmp(k->tag, klass->tag) == 0) {
            return;
        }
    }
    registryList().push_back(klass);
}

const ExClass* ExRegistry::find(const char* tag) {
    for (const ExClass* k : all()) {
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

bool exParseColor(const std::string& text, uint32& out) {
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

std::string exFormatColor(uint32 argb) {
    char buf[16];
    if ((argb >> 24) == 0xFFU) {
        snprintf(buf, sizeof(buf), "#%06X", argb & 0xFFFFFFU);
    } else {
        snprintf(buf, sizeof(buf), "#%06X%02X", argb & 0xFFFFFFU, argb >> 24);
    }
    return buf;
}

bool exParseValue(const ExProp& prop, const std::string& text, ExValue& out, std::string& err) {
    out = ExValue();
    switch (prop.type) {
        case ExType::Int: {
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
        case ExType::Boolean:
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
        case ExType::Color: {
            uint32 c = 0U;
            if (!exParseColor(text, c)) {
                err = "'" + text + "' is not a color (#RRGGBB, #RRGGBBAA or a color name)";
                return false;
            }
            out.i = c;
            return true;
        }
        case ExType::Enum: {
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
        case ExType::Flags: {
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
        case ExType::String:
        case ExType::Font:
        case ExType::Image:
            out.s = text;
            return true;
    }
    err = "unknown property type";
    return false;
}

std::string exFormatValue(const ExProp& prop, const ExValue& v) {
    switch (prop.type) {
        case ExType::Int: return std::to_string(v.i);
        case ExType::Boolean: return v.i ? "true" : "false";
        case ExType::Color: return exFormatColor(static_cast<uint32>(v.i));
        case ExType::Enum: {
            for (int i = 0; prop.enumNames[i] != nullptr; ++i) {
                if (i == v.i) {
                    return prop.enumNames[i];
                }
            }
            return "?";
        }
        case ExType::Flags: {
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
        case ExType::String:
        case ExType::Font:
        case ExType::Image:
            return v.s;
    }
    return std::string();
}

std::string exCppString(const std::string& utf8) {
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

std::string exCppValue(const ExProp& prop, const ExValue& v) {
    switch (prop.type) {
        case ExType::Int: return std::to_string(v.i);
        case ExType::Boolean: return v.i ? "true" : "false";
        case ExType::Color: {
            char buf[16];
            snprintf(buf, sizeof(buf), "0x%08XU", static_cast<uint32>(v.i));
            return buf;
        }
        case ExType::Enum: {
            for (int i = 0; prop.enumCpp[i] != nullptr; ++i) {
                if (i == v.i) {
                    return prop.enumCpp[i];
                }
            }
            return "0";
        }
        case ExType::Flags: {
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
        case ExType::String:
        case ExType::Font:
        case ExType::Image:
            return exCppString(v.s);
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

bool exIsIdentifier(const std::string& s) noexcept {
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

// ExRes
//
ExRes& ExRes::get() {
    static ExRes instance;
    return instance;
}

std::shared_ptr<ExRes> ExRes::makeIsolated() {
    return std::shared_ptr<ExRes>(new ExRes(), [](ExRes* res) { delete res; });
}


namespace {
// Keep scalable font support in the widget library. The core only blends
// glyph masks, so packed-font applications need no FreeType dependency.
struct ScalableFont final : ExglFontFace {
    FT_Library library = nullptr;
    FT_Face face = nullptr;
    std::vector<uint8> bytes;
    unsigned pixels = 0;

    ~ScalableFont() {
        if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
    }
    bool load(const char* path) {
        const auto closeFile = [](FILE* stream) { fclose(stream); };
        std::unique_ptr<FILE, decltype(closeFile)> input(ExglPack::openRead(path), closeFile);
        if (!input || fseek(input.get(), 0, SEEK_END)) return false;
        const long count = ftell(input.get());
        if (count <= 0 || fseek(input.get(), 0, SEEK_SET)) return false;
        bytes.resize(static_cast<size_t>(count));
        if (fread(bytes.data(), 1, bytes.size(), input.get()) != bytes.size() ||
            FT_Init_FreeType(&library) ||
            FT_New_Memory_Face(library, bytes.data(), count, 0, &face)) return false;
        metrics = measure;
        glyph = lookup;
        return true;
    }
    FT_Face select(double size) noexcept {
        if (!(size > 0. && size <= 4096.)) return nullptr;
        const unsigned px = std::max(1U, unsigned(size + .5));
        if (px != pixels && FT_Set_Pixel_Sizes(face, 0, px)) return nullptr;
        pixels = px;
        return face;
    }
    static void measure(ExglFontFace* font, double size, exgl_font_extents_t* out) noexcept {
        const auto face = static_cast<ScalableFont*>(font)->select(size);
        if (!face) return;
        const auto& m = face->size->metrics;
        *out = {m.ascender / 64., -m.descender / 64., m.height / 64., m.max_advance / 64., 0.};
    }
    static bool lookup(ExglFontFace* font, double size, uint32 cp, bool render, ExglGlyph& g) noexcept {
        const auto face = static_cast<ScalableFont*>(font)->select(size);
        if (!face || FT_Load_Char(face, cp, FT_LOAD_NO_BITMAP | (render ? FT_LOAD_RENDER : 0))) return false;
        const auto slot = face->glyph;
        const auto& b = slot->bitmap;
        g = {slot->bitmap_left, -slot->bitmap_top, int(b.width), int(b.rows), slot->advance.x / 64., b.buffer};
        return !render || !b.width || (b.pixel_mode == FT_PIXEL_MODE_GRAY && b.pitch == int(b.width));
    }
};
} // namespace

bool ExRes::loadFont(const std::string& id, const std::string& file, std::string& err) {
    if (file.find('\0') != file.npos || !exValidUtf8(file)) {
        err = "invalid UTF-8 font path";
        return false;
    }
    const auto dir = exDirName(file);
    const auto base = exBaseName(file);
    Exgl::Face face{};
    if (face.load(dir.c_str(), base.c_str())) {
        fonts.insert_or_assign(id, Font(face.crf, [](ExglFontFace*) {}));
    } else {
        auto scalable = std::make_shared<ScalableFont>();
        if (!scalable->load(file.c_str())) {
            err = "cannot load font '" + file + "'";
            return false;
        }
        fonts.insert_or_assign(id, std::move(scalable));
    }
    if (defaultFont.empty()) {
        defaultFont = id;
    }
    return true;
}

bool ExRes::ensureDefaultFont(const std::string& baseDir, std::string* fallbackFile) {
    if (fallbackFile) fallbackFile->clear();
    if (font("") != nullptr) return true;

    std::vector<std::string> candidates;
#ifdef WIN32
    std::string env;
    const wchar_t* overrideFont = _wgetenv(L"EX_FONT");
    if (overrideFont && *overrideFont && exWideToUtf8(overrideFont, env)) candidates.push_back(env);
#else
    const char* env = std::getenv("EX_FONT");
    if (env && *env) candidates.emplace_back(env);
#endif
    candidates.push_back(exJoinPath(baseDir, "font/NanumGothic.ttf"));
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
        if (exFileExists(file) && loadFont("__fallback", file, err)) {
            setDefaultFont("__fallback");
            if (fallbackFile) *fallbackFile = file;
            return true;
        }
    }
    return false;
}

bool ExRes::loadImage(const std::string& id, const std::string& file, std::string& err) {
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

Exgl::FontFace* ExRes::font(const std::string& id) const {
    auto it = fonts.find(id.empty() ? defaultFont : id);
    if (it == fonts.end()) {
        it = fonts.find(defaultFont);
    }
    return it != fonts.end() ? it->second.get() : exglFontFace();
}

ExImage* ExRes::image(const std::string& id) const {
    auto it = images.find(id);
    return (it != images.end()) ? it->second.get() : nullptr;
}

void ExRes::clear() {
    fonts.clear();
    images.clear();
    defaultFont.clear();
}

// ExTheme
//
ExTheme& ExTheme::get() noexcept {
    static ExTheme theme = {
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
