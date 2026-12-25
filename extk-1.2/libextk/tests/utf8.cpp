/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <excairo.h>
#include <exiconv.h>
#include <eximage.h>
#include <ethost.h>
#include <etplat.h>
#include <etproject.h>
#include <etxml.h>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>

namespace {

namespace fs = std::filesystem;

void testConversions()
{
    static_assert(noexcept(exValidUtf8({})));
    std::wstring wide = L"previous";
    std::u32string scalars = U"previous";
    std::string bytes = "previous";
    assert(exValidUtf8({}));
    assert(exUtf8ToWide({}, wide) && wide.empty());
    assert(exUtf8ToU32({}, scalars) && scalars.empty());
    assert(exWideToUtf8({}, bytes) && bytes.empty());
    assert(exU32ToUtf8({}, bytes) && bytes.empty());

    // Include an embedded NUL, modern decomposed Hangul and a surrogate pair on Windows.
    const char input[] = u8"한글\0한 \U0001f600";
    const std::string original(input, sizeof(input) - 1);
    const std::u32string expected{U'한', U'글', 0, 0x1112, 0x1161, 0x11ab, U' ', 0x1f600};
    assert(exUtf8ToWide(original, wide));
    assert(wide.size() == expected.size() + (sizeof(wchar_t) == 2 ? 1 : 0));
    assert(exWideToUtf8(wide, bytes) && bytes == original);
    assert(exUtf8ToU32(original, scalars) && scalars == expected);
    assert(exU32ToUtf8(scalars, bytes) && bytes == original);

    const std::wstring saved = wide;
    for (const char* bad : {"\x80", "\xc0\xaf", "\xe0\x80\xaf", "\xed\xa0\x80", "\xed\xbf\xbf",
                            "\xe1\x80", "\xf0\x80\x80\x80", "\xf4\x90\x80\x80", "\xf8\x88\x80\x80\x80",
                            "\xe1\x80X", "\xff", "\xc7\xd1\xb1\xdb"}) {
        assert(!exValidUtf8(bad));
        assert(!exUtf8ToWide(bad, wide) && wide == saved);
        assert(!exUtf8ToU32(bad, scalars) && scalars == expected);
    }
    assert(!exWideToUtf8(std::wstring(1, static_cast<wchar_t>(0xd800)), bytes) && bytes == original);
    for (const char32_t bad : {0xd800U, 0xdfffU, 0x110000U}) {
        assert(!exU32ToUtf8({&bad, 1}, bytes) && bytes == original);
    }
    const std::u32string limits{0, 0x7f, 0x80, 0x7ff, 0x800, 0xd7ff, 0xe000, 0xffff, 0x10000, 0x10ffff};
    assert(exU32ToUtf8(limits, bytes) && exValidUtf8(bytes));
    assert(exUtf8ToU32(bytes, scalars) && scalars == limits);
}

void testLegacyConversions()
{
    wchar_t wide[4] = {0, 0, 0, L'!'};
    char bytes[8] = {0, 0, 0, 0, 0, 0, 0, '!'};
    assert(mbs2wcs(wide, 3, u8"한글X", 6, CP_UTF8) == 2 && wide[3] == L'!');
    assert(std::wstring(wide) == L"한글");
    assert(wcs2mbs(bytes, 7, L"한글X", 2, CP_UTF8) == 6 && bytes[7] == '!');
    assert(std::string(bytes) == u8"한글");
    wide[2] = L'!';
    bytes[6] = '!';
    assert(mbs2wcs(wide, 2, u8"한글", -1, CP_UTF8) == 0 && wide[0] == 0 && wide[2] == L'!');
    assert(wcs2mbs(bytes, 6, L"한글", -1, CP_UTF8) == 0 && bytes[0] == 0 && bytes[6] == '!');
    assert(mbs2wcs(wide, 3, u8"한글", 5, CP_UTF8) == 0 && wide[0] == 0);
    const ucs2_t pair[] = {0xd83d, 0xde00, 0};
    assert(std::string(wcs2utf8(pair)) == u8"\U0001f600");
    const std::basic_string<ucs4_t> longText(2048, static_cast<ucs4_t>(0xd55c));
    assert(std::string(wcs2utf8(longText.c_str())).size() == 2048 * 3);
}

void testXmlEncoding()
{
    const std::string xml = u8"\ufeff<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
                            u8"<Screen title=\"한글 &#x1F600;\"/>";
    EtXmlError err{};
    const auto root = EtXml::parse(xml, err);
    assert(root && std::string(root->attr("title")) == u8"한글 \U0001f600");
    for (const char* bad : {"<!--\xc7\xd1\xb1\xdb-->", "<x>&#xD800;</x>", "<x>&#x110000;</x>",
                            "<x>&#xFFFF;</x>", "<x>\x01</x>", "<x>&#1;</x>", "<x a='\xff'/>"}) {
        assert(!EtXml::parse(std::string("<root>\n") + bad + "</root>", err));
        assert(err.line == 2 && !err.message.empty());
    }
    assert(!EtXml::parse("<?xml version='1.0' encoding='CP949'?><x/>", err));
    assert(!EtXml::parse(std::string("<x/>") + '\0', err));
    assert(!EtXml::parseFile("\xff", err));

    const fs::path dir = fs::temp_directory_path() /
        fs::u8path(u8"시험 폴더 " + std::to_string(std::random_device{}()));
    assert(fs::create_directory(dir));
    const auto file = dir / fs::u8path(u8"한글 이름.xml");
    {
        std::ofstream out(file, std::ios::binary);
        assert(out << xml);
    }
    const auto fromFile = EtXml::parseFile(file.u8string(), err);
    assert(fromFile && std::string(fromFile->attr("title")) == root->attr("title"));
    assert(!EtXml::parseFile(file.u8string() + '\0' + ".bak", err));
    assert(fs::remove(file) && fs::remove(dir));
}

void testSavePaths()
{
    const auto dir = fs::temp_directory_path() /
        fs::u8path(u8"저장 시험 " + std::to_string(std::random_device{}()));
    assert(fs::create_directory(dir));
    const auto file = dir / fs::u8path(u8"창.xml");
    const auto invalid = file.u8string() + '\0' + ".bak";
    EtHost host;
    assert(host.open("test", 80, 40, EtHost::Headless));
    assert(!host.renderPng(invalid) && !fs::exists(file));
    std::string err;
    assert(!etWriteTextFile(invalid, "test", err) && !fs::exists(file));
    assert(!etWriteTextFile(file.u8string() + "\xff", "test", err));
#ifndef WIN32
    const auto manifest = (dir / "project.xml").u8string();
    const auto source = dir / "source.xml";
    const std::string screen = "<Screen w='80' h='40'/>";
    EtProject project;
    assert(EtProject::parse("<Project startup='main'><Window id='main' file='창.xml'/>"
                            "<Dialog id='dlg' file='dlg.xml'/></Project>", manifest, project, err,
                            [&](const std::string&, std::string& xml) { xml = screen; return true; }));
    assert(project.replaceScreen("main", screen, err));
    fs::create_symlink(source, file);
    assert(!project.save(err) && fs::is_symlink(file) && !fs::exists(manifest));
    // A failed save keeps the pending edit. Retry once the link target exists.
    assert(etWriteTextFile(source.u8string(), "", err));
    assert(project.save(err) && fs::is_symlink(file) && fs::file_size(source) == screen.size());
    assert(fs::remove(file));
    fs::create_symlink(manifest, file);
    assert(project.replaceScreen("main", screen, err) && !project.save(err));
    assert(fs::is_symlink(file) && fs::file_size(manifest) == project.toXml().size());
    assert(fs::remove(file) && fs::remove(source) && fs::remove(manifest));
#endif
    assert(fs::remove(dir));
}

// Create the fixture using a native path. Pass the original UTF-8 path to each API.
fs::path nativePath(const fs::path& path)
{
#ifdef WIN32
    std::wstring wide;
    if (!exWin32Path(path.u8string(), wide)) std::abort();
    return fs::path(wide);
#else
    return path;
#endif
}

void testResourcePaths()
{
    // Each component fits NAME_MAX, while the complete path exceeds MAX_PATH on Windows.
    const auto root = fs::temp_directory_path() /
        fs::u8path(u8"글꼴 시험 " + std::to_string(std::random_device{}()));
    const auto part = fs::u8path(u8"한글 자료 " + std::string(135, 'a'));
    const auto parent = root / part;
    const auto dir = parent / part;
    assert(fs::create_directory(nativePath(root)));
    assert(fs::create_directory(nativePath(parent)));
    assert(fs::create_directory(nativePath(dir)));

    const auto font = dir / fs::u8path(u8"나눔 고딕.ttf");
    assert(fs::copy_file("../appdemo/res/font/NanumGothic.ttf", nativePath(font)));
    ExCairo::Face::initFtLib();
    ExCairo::Face face{};
    assert(face.load(dir.u8string().c_str(), font.filename().u8string().c_str()));
    assert(cr_font_face_status(face.crf) == CR_STATUS_SUCCESS);
    const uint32 flags = cr_ft_font_face_get_synthesize(face.crf);
    cr_ft_font_face_set_synthesize(face.crf, CR_FT_SYNTHESIZE_OBLIQUE);
    assert((cr_ft_font_face_get_synthesize(face.crf) & CR_FT_SYNTHESIZE_OBLIQUE) != 0);
    cr_ft_font_face_unset_synthesize(face.crf, CR_FT_SYNTHESIZE_OBLIQUE);
    cr_ft_font_face_set_synthesize(face.crf, flags);
    assert(cr_ft_font_face_get_synthesize(face.crf) == flags);
    face.destroy();
    ExCairo::Face::finiFtLib();
    assert(fs::remove(nativePath(font)));

    const auto png = dir / fs::u8path(u8"작은 그림.png");
    uint32 pixels[] = {0xff123456U, 0xffabcdefU};
    auto* surface = cr_image_surface_create_for_data(
        reinterpret_cast<uint8*>(pixels), CR_FORMAT_ARGB32, 2, 1, sizeof(pixels));
    assert(cr_surface_write_to_png(surface, png.u8string().c_str()) == CR_STATUS_SUCCESS);
    cr_surface_destroy(surface);
    auto* decoded = cr_image_surface_create_from_png(png.u8string().c_str());
    assert(cr_surface_status(decoded) == CR_STATUS_SUCCESS);
    assert(cr_image_surface_get_width(decoded) == 2 && cr_image_surface_get_height(decoded) == 1);
    cr_surface_flush(decoded);
    assert(std::memcmp(cr_image_surface_get_data(decoded), pixels, sizeof(pixels)) == 0);
    cr_surface_destroy(decoded);
    ExImage image;
    assert(image.load(png.u8string().c_str()));
    assert(image.width == 2 && image.height == 1 && image.bits);
    assert(std::memcmp(image.bits, pixels, sizeof(pixels)) == 0);
    assert(fs::remove(nativePath(png)));
    assert(fs::remove(nativePath(dir)));
    assert(fs::remove(nativePath(parent)));
    assert(fs::remove(nativePath(root)));
}

} // namespace

void testUtf8()
{
    testConversions();
    testLegacyConversions();
    testXmlEncoding();
    testSavePaths();
    testResourcePaths();
}
