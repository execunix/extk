/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etxml_h__
#define __etxml_h__

#include <memory>
#include <string>
#include <vector>

// EtXml - a small, dependency free XML reader/writer for UI documents.
//
// Supported: elements, attributes ('..' or ".."), comments, <?xml ..?> prolog,
// CDATA, character data and the predefined/numeric entities.
// Not supported: DTD, namespaces (a prefix is kept as part of the name).
//
struct EtXmlAttr {
    std::string name;
    std::string value;
    int         line;
};

struct EtXmlNode {
    std::string name;
    std::string text;   // concatenated character data (trimmed)
    int         line;
    std::vector<EtXmlAttr> attrs;
    std::vector<std::unique_ptr<EtXmlNode>> children;

    const EtXmlAttr* findAttr(const char* key) const noexcept;
    const char* attr(const char* key, const char* def = nullptr) const noexcept;
};

struct EtXmlError {
    int         line;
    std::string message;
};

class EtXml {
public:
    static std::unique_ptr<EtXmlNode> parse(const std::string& src, EtXmlError& err);
    static std::unique_ptr<EtXmlNode> parseFile(const std::string& path, EtXmlError& err);
    static std::string escape(const std::string& s);
    static void write(const EtXmlNode& node, std::string& out, int depth = 0);
};

#endif//__etxml_h__
