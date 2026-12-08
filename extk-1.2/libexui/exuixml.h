/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exuixml_h__
#define __exuixml_h__

#include <memory>
#include <string>
#include <vector>

// ExUiXml - a small, dependency free XML reader/writer for UI documents.
//
// Supported: elements, attributes ('..' or ".."), comments, <?xml ..?> prolog,
// CDATA, character data and the predefined/numeric entities.
// Not supported: DTD, namespaces (a prefix is kept as part of the name).
//
struct ExUiXmlAttr {
    std::string name;
    std::string value;
    int         line;
};

struct ExUiXmlNode {
    std::string name;
    std::string text;   // concatenated character data (trimmed)
    int         line;
    std::vector<ExUiXmlAttr> attrs;
    std::vector<std::unique_ptr<ExUiXmlNode>> children;

    const ExUiXmlAttr* findAttr(const char* key) const;
    const char* attr(const char* key, const char* def = nullptr) const;
};

struct ExUiXmlError {
    int         line;
    std::string message;
};

class ExUiXml {
public:
    static std::unique_ptr<ExUiXmlNode> parse(const std::string& src, ExUiXmlError& err);
    static std::unique_ptr<ExUiXmlNode> parseFile(const std::string& path, ExUiXmlError& err);
    static std::string escape(const std::string& s);
    static void write(const ExUiXmlNode& node, std::string& out, int depth = 0);
};

#endif//__exuixml_h__
