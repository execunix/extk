/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exxml.h"

#include <exiconv.h>
#include <explat.h>
#include <charconv>
#include <cstring>
#include <filesystem>
#include <fstream>

const ExXmlAttr* ExXmlNode::findAttr(const char* key) const noexcept {
    for (const ExXmlAttr& a : attrs) {
        if (a.name == key) {
            return &a;
        }
    }
    return nullptr;
}

const char* ExXmlNode::attr(const char* key, const char* def) const noexcept {
    const ExXmlAttr* a = findAttr(key);
    return (a != nullptr) ? a->value.c_str() : def;
}

namespace {

// XML 1.0 permits tab, LF and CR below U+0020, and excludes U+FFFE/U+FFFF.
bool xmlCharacter(char32_t cp) noexcept {
    return cp == '\t' || cp == '\r' || cp == '\n' ||
           (cp >= 0x20 && cp != 0xfffe && cp != 0xffff);
}

bool validateText(std::string_view text, ExXmlError& err) {
    int line = 1;
    while (!text.empty()) {
        const size_t end = text.find('\n');
        const auto part = text.substr(0, end);
        if (!exValidUtf8(part)) {
            err.line = line;
            err.message = "invalid UTF-8 in XML document";
            return false;
        }
        if (part.find("\xef\xbf\xbe") != part.npos || part.find("\xef\xbf\xbf") != part.npos ||
            std::any_of(part.begin(), part.end(), [](unsigned char c) { return !xmlCharacter(c); })) {
            err.line = line;
            err.message = "invalid XML character";
            return false;
        }
        if (end == text.npos) break;
        text.remove_prefix(end + 1);
        ++line;
    }
    return true;
}

class Parser {
    const std::string& s;
    size_t pos;
    int line;
    ExXmlError& err;
public:
    Parser(const std::string& src, ExXmlError& e) : s(src), pos(0), line(1), err(e) {}

    bool fail(const std::string& msg) {
        if (err.message.empty()) {
            err.line = line;
            err.message = msg;
        }
        return false;
    }
    bool eof() const { return pos >= s.size(); }
    char peek(size_t k = 0) const { return (pos + k < s.size()) ? s[pos + k] : '\0'; }
    bool startsWith(const char* lit) const { return s.compare(pos, strlen(lit), lit) == 0; }
    void advance(size_t n = 1) {
        for (size_t i = 0; i < n && pos < s.size(); ++i, ++pos) {
            if (s[pos] == '\n') {
                ++line;
            }
        }
    }
    void skipSpace() {
        while (!eof() && (peek() == ' ' || peek() == '\t' || peek() == '\r' || peek() == '\n')) {
            advance();
        }
    }
    static bool isNameStart(char c) {
        return (c == '_') || (c == ':') || ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) ||
               (static_cast<unsigned char>(c) >= 0x80);
    }
    static bool isNameChar(char c) {
        return isNameStart(c) || (c == '-') || (c == '.') || ((c >= '0') && (c <= '9'));
    }
    bool readName(std::string& out) {
        if (!isNameStart(peek())) {
            return fail("name expected");
        }
        size_t b = pos;
        while (!eof() && isNameChar(peek())) {
            advance();
        }
        out.assign(s, b, pos - b);
        return true;
    }
    bool readEntity(std::string& out) { // at '&'
        size_t semi = s.find(';', pos);
        if (semi == std::string::npos || semi - pos > 12) {
            return fail("unterminated entity reference");
        }
        std::string ent(s, pos + 1, semi - pos - 1);
        if (ent == "lt") out += '<';
        else if (ent == "gt") out += '>';
        else if (ent == "amp") out += '&';
        else if (ent == "quot") out += '"';
        else if (ent == "apos") out += '\'';
        else if (!ent.empty() && ent[0] == '#') {
            const bool hex = ent.size() > 1 && (ent[1] == 'x' || ent[1] == 'X');
            const char* end = ent.data() + ent.size();
            uint32_t value = 0;
            const auto result = std::from_chars(ent.data() + (hex ? 2 : 1), end, value, hex ? 16 : 10);
            const char32_t cp = value;
            std::string encoded;
            if (result.ec != std::errc{} || result.ptr != end || !xmlCharacter(cp) ||
                !exU32ToUtf8({&cp, 1}, encoded)) {
                return fail("bad character reference &" + ent + ";");
            }
            out += encoded;
        } else {
            return fail("unknown entity &" + ent + ";");
        }
        advance(semi - pos + 1);
        return true;
    }
    bool checkEncoding(std::string_view declaration) {
        const size_t key = declaration.find("encoding");
        if (key == declaration.npos) return true;
        const size_t equal = declaration.find_first_not_of(" \r\n\t", key + 8);
        if (equal == declaration.npos || declaration[equal] != '=')
            return fail("invalid XML encoding declaration");
        const size_t quote = declaration.find_first_not_of(" \r\n\t", equal + 1);
        if (quote == declaration.npos || (declaration[quote] != '"' && declaration[quote] != '\''))
            return fail("invalid XML encoding declaration");
        const size_t end = declaration.find(declaration[quote], quote + 1);
        if (end == declaration.npos)
            return fail("invalid XML encoding declaration");
        std::string encoding(declaration.substr(quote + 1, end - quote - 1));
        for (char& c : encoding) {
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        }
        return encoding == "UTF-8" || encoding == "UTF8" || fail("expected UTF-8 XML encoding");
    }
    bool skipMisc() { // comments, PIs, doctype
        for (;;) {
            skipSpace();
            if (startsWith("<!--")) {
                size_t e = s.find("-->", pos + 4);
                if (e == std::string::npos) {
                    return fail("unterminated comment");
                }
                advance(e + 3 - pos);
            } else if (startsWith("<?")) {
                size_t e = s.find("?>", pos + 2);
                if (e == std::string::npos) {
                    return fail("unterminated processing instruction");
                }
                if (startsWith("<?xml") && std::strchr(" \r\n\t", peek(5)) &&
                    !checkEncoding(std::string_view(s).substr(pos + 5, e - pos - 5))) {
                    return false;
                }
                advance(e + 2 - pos);
            } else if (startsWith("<!DOCTYPE")) {
                size_t e = s.find('>', pos);
                if (e == std::string::npos) {
                    return fail("unterminated DOCTYPE");
                }
                advance(e + 1 - pos);
            } else {
                return true;
            }
        }
    }
    bool readAttrValue(std::string& out) {
        char q = peek();
        if (q != '"' && q != '\'') {
            return fail("attribute value must be quoted");
        }
        advance();
        while (!eof() && peek() != q) {
            if (peek() == '<') {
                return fail("'<' not allowed in attribute value");
            }
            if (peek() == '&') {
                if (!readEntity(out)) {
                    return false;
                }
            } else {
                out += peek();
                advance();
            }
        }
        if (eof()) {
            return fail("unterminated attribute value");
        }
        advance(); // closing quote
        return true;
    }
    static std::string trim(const std::string& t) {
        size_t b = t.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) {
            return std::string();
        }
        size_t e = t.find_last_not_of(" \t\r\n");
        return t.substr(b, e - b + 1);
    }
    std::unique_ptr<ExXmlNode> readElement(int depth) {
        if (depth > 64) {
            fail("element nesting too deep");
            return nullptr;
        }
        if (peek() != '<') {
            fail("'<' expected");
            return nullptr;
        }
        std::unique_ptr<ExXmlNode> node(new ExXmlNode());
        node->line = line;
        advance();
        if (!readName(node->name)) {
            return nullptr;
        }
        for (;;) {
            skipSpace();
            if (startsWith("/>")) {
                advance(2);
                return node;
            }
            if (peek() == '>') {
                advance();
                break;
            }
            ExXmlAttr a;
            a.line = line;
            if (!readName(a.name)) {
                return nullptr;
            }
            if (node->findAttr(a.name.c_str()) != nullptr) {
                fail("duplicate attribute '" + a.name + "'");
                return nullptr;
            }
            skipSpace();
            if (peek() != '=') {
                fail("'=' expected after attribute '" + a.name + "'");
                return nullptr;
            }
            advance();
            skipSpace();
            if (!readAttrValue(a.value)) {
                return nullptr;
            }
            node->attrs.push_back(std::move(a));
        }
        std::string text;
        for (;;) {
            if (eof()) {
                fail("missing </" + node->name + ">");
                return nullptr;
            }
            if (startsWith("</")) {
                advance(2);
                std::string closing;
                if (!readName(closing)) {
                    return nullptr;
                }
                if (closing != node->name) {
                    fail("</" + closing + "> does not match <" + node->name + ">");
                    return nullptr;
                }
                skipSpace();
                if (peek() != '>') {
                    fail("'>' expected");
                    return nullptr;
                }
                advance();
                node->text = trim(text);
                return node;
            }
            if (startsWith("<!--")) {
                size_t e = s.find("-->", pos + 4);
                if (e == std::string::npos) {
                    fail("unterminated comment");
                    return nullptr;
                }
                advance(e + 3 - pos);
            } else if (startsWith("<![CDATA[")) {
                size_t e = s.find("]]>", pos + 9);
                if (e == std::string::npos) {
                    fail("unterminated CDATA");
                    return nullptr;
                }
                text.append(s, pos + 9, e - pos - 9);
                advance(e + 3 - pos);
            } else if (startsWith("<?")) {
                size_t e = s.find("?>", pos + 2);
                if (e == std::string::npos) {
                    fail("unterminated processing instruction");
                    return nullptr;
                }
                advance(e + 2 - pos);
            } else if (peek() == '<') {
                std::unique_ptr<ExXmlNode> child = readElement(depth + 1);
                if (!child) {
                    return nullptr;
                }
                node->children.push_back(std::move(child));
            } else if (peek() == '&') {
                if (!readEntity(text)) {
                    return nullptr;
                }
            } else {
                text += peek();
                advance();
            }
        }
    }
    std::unique_ptr<ExXmlNode> document() {
        if (startsWith("\xEF\xBB\xBF")) {
            advance(3); // UTF-8 BOM
        }
        if (!skipMisc()) {
            return nullptr;
        }
        if (eof()) {
            fail("empty document");
            return nullptr;
        }
        std::unique_ptr<ExXmlNode> root = readElement(0);
        if (!root) {
            return nullptr;
        }
        if (!skipMisc()) {
            return nullptr;
        }
        if (!eof()) {
            fail("content after the root element");
            return nullptr;
        }
        return root;
    }
};

} // namespace

std::unique_ptr<ExXmlNode> ExXml::parse(const std::string& src, ExXmlError& err) {
    err.line = 0;
    err.message.clear();
    if (!validateText(src, err)) return nullptr;
    Parser p(src, err);
    return p.document();
}

std::unique_ptr<ExXmlNode> ExXml::parseFile(const std::string& path, ExXmlError& err) {
    err.line = 0;
    if (path.find('\0') != path.npos || !exValidUtf8(path)) {
        err.message = "invalid UTF-8 XML file path";
        return nullptr;
    }
#ifdef WIN32
    std::wstring native;
    if (!ExPath::toWin32(path, native)) {
        err.message = "cannot resolve " + path;
        return nullptr;
    }
    std::ifstream in(std::filesystem::path(native), std::ios::binary);
#else
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
#endif
    if (!in) {
        err.message = "cannot open " + path;
        return nullptr;
    }
    std::string src;
    char buf[8192];
    while (in.read(buf, sizeof(buf)) || in.gcount() > 0)
        src.append(buf, static_cast<size_t>(in.gcount()));
    if (in.bad() || !in.eof()) {
        err.message = "cannot read " + path;
        return nullptr;
    }
    return parse(src, err);
}

std::string ExXml::escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '&': out += "&amp;"; break;
            case '"': out += "&quot;"; break;
            case '\n': out += "&#10;"; break;
            default: out += c; break;
        }
    }
    return out;
}

void ExXml::write(const ExXmlNode& node, std::string& out, int depth) {
    std::string indent(static_cast<size_t>(depth) * 2U, ' ');
    out += indent + "<" + node.name;
    for (const ExXmlAttr& a : node.attrs) {
        out += " " + a.name + "=\"" + escape(a.value) + "\"";
    }
    if (node.children.empty() && node.text.empty()) {
        out += "/>\n";
        return;
    }
    out += ">";
    if (!node.text.empty()) {
        out += escape(node.text);
    }
    if (!node.children.empty()) {
        out += "\n";
        for (const auto& c : node.children) {
            write(*c, out, depth + 1);
        }
        out += indent;
    }
    out += "</" + node.name + ">\n";
}
