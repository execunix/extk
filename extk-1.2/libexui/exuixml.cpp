/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exuixml.h"

#include <cstring>
#include <fstream>
#include <sstream>

const ExUiXmlAttr* ExUiXmlNode::findAttr(const char* key) const {
    for (const ExUiXmlAttr& a : attrs) {
        if (a.name == key) {
            return &a;
        }
    }
    return nullptr;
}

const char* ExUiXmlNode::attr(const char* key, const char* def) const {
    const ExUiXmlAttr* a = findAttr(key);
    return (a != nullptr) ? a->value.c_str() : def;
}

namespace {

class Parser {
    const std::string& s;
    size_t pos;
    int line;
    ExUiXmlError& err;
public:
    Parser(const std::string& src, ExUiXmlError& e) : s(src), pos(0), line(1), err(e) {}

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
    static void appendUtf8(std::string& out, unsigned long cp) {
        if (cp < 0x80) {
            out += static_cast<char>(cp);
        } else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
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
            char* end = nullptr;
            unsigned long cp = (ent.size() > 1 && (ent[1] == 'x' || ent[1] == 'X'))
                ? strtoul(ent.c_str() + 2, &end, 16)
                : strtoul(ent.c_str() + 1, &end, 10);
            if (end == nullptr || *end != '\0' || cp == 0 || cp > 0x10FFFF) {
                return fail("bad character reference &" + ent + ";");
            }
            appendUtf8(out, cp);
        } else {
            return fail("unknown entity &" + ent + ";");
        }
        advance(semi - pos + 1);
        return true;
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
    std::unique_ptr<ExUiXmlNode> readElement(int depth) {
        if (depth > 64) {
            fail("element nesting too deep");
            return nullptr;
        }
        if (peek() != '<') {
            fail("'<' expected");
            return nullptr;
        }
        std::unique_ptr<ExUiXmlNode> node(new ExUiXmlNode());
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
            ExUiXmlAttr a;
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
                std::unique_ptr<ExUiXmlNode> child = readElement(depth + 1);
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
    std::unique_ptr<ExUiXmlNode> document() {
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
        std::unique_ptr<ExUiXmlNode> root = readElement(0);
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

std::unique_ptr<ExUiXmlNode> ExUiXml::parse(const std::string& src, ExUiXmlError& err) {
    err.line = 0;
    err.message.clear();
    Parser p(src, err);
    return p.document();
}

std::unique_ptr<ExUiXmlNode> ExUiXml::parseFile(const std::string& path, ExUiXmlError& err) {
    std::ifstream in(path, std::ios::in | std::ios::binary);
    if (!in) {
        err.line = 0;
        err.message = "cannot open " + path;
        return nullptr;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    return parse(ss.str(), err);
}

std::string ExUiXml::escape(const std::string& s) {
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

void ExUiXml::write(const ExUiXmlNode& node, std::string& out, int depth) {
    std::string indent(static_cast<size_t>(depth) * 2U, ' ');
    out += indent + "<" + node.name;
    for (const ExUiXmlAttr& a : node.attrs) {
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
