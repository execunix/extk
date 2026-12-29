/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exxml_h__
#define __exxml_h__

#include <memory>
#include <string>
#include <vector>

// ExXml - a small, dependency free XML reader/writer for UI documents.
//
// Supported: elements, attributes ('..' or ".."), comments, <?xml ..?> prolog,
// CDATA, character data and the predefined/numeric entities.
// Not supported: DTD, namespaces (a prefix is kept as part of the name).
//
struct ExXmlAttr {
    std::string name;
    std::string value;
    int         line;
};

struct ExXmlNode {
    std::string name;
    std::string text;   // concatenated character data (trimmed)
    int         line;
    std::vector<ExXmlAttr> attrs;
    std::vector<std::unique_ptr<ExXmlNode>> children;

    const ExXmlAttr* findAttr(const char* key) const noexcept;
    const char* attr(const char* key, const char* def = nullptr) const noexcept;
};

struct ExXmlError {
    int         line;
    std::string message;
};

class ExXml {
public:
    static std::unique_ptr<ExXmlNode> parse(const std::string& src, ExXmlError& err);
    static std::unique_ptr<ExXmlNode> parseFile(const std::string& path, ExXmlError& err);
    static std::string escape(const std::string& s);
    static void write(const ExXmlNode& node, std::string& out, int depth = 0);
};

#endif//__exxml_h__
