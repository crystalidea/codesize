#include "../pch.h"
#include "../helpers.h"
#include "../user_ignored_files.h"

using namespace std::string_literals;

static int failures = 0;

static void check(bool ok, const string& what)
{
    if (!ok)
    {
        ++failures;
        std::cerr << "FAILED: " << what << std::endl;
    }
}

static void checkLines(uint32_t expected, const string& text)
{
    const uint32_t actual = Helpers::countCodeLinesInText(text);
    check(actual == expected, std::format("expected {} lines, got {}:\n{}", expected, actual, text));
}

static bool skips(const string& option, const string& file, const string& root)
{
    return UserIgnoredFiles(option).matchesFile(fs::path(root) / file, root);
}

int main()
{
    // blank lines, brackets, comments
    checkLines(0, "");
    checkLines(2, "void f()\n{\n\n  int a;\n}\n");
    checkLines(2, "// x\n/* y\nz\n*/\nint a; // t\n/* q */ int b;\n/* w */\n");
    checkLines(1, "// c \\\n still a comment\nint a;\n");
    checkLines(1, "// c \\\r\n still a comment\r\nint a;\r\n");

    // comment markers inside literals
    checkLines(4, "auto s = \"/*\";\nauto u = \"http://x\";\nchar c = '\"';\nint d; /* e */\n");
    checkLines(3, "auto s = \"a \\\n// b /* \\\n\";\n");
    checkLines(4, "auto s = R\"(\nimage/*\n)\";\nint a;\n");
    checkLines(5, "auto s = u8R\"x(\n// )\" \n/*\n)x\"; // c\nint a;\n");
    checkLines(2, "auto s = FOOR\"(\"; /*\n*/ int a;\n");

    // digit separators are not char literals
    checkLines(2, "int x = 1'000; /*\n c\n */\nint y;\n");
    checkLines(2, "int x = 0xFF'FF'FF'FF + 'a' + L'\"'; /*\n c\n */\nint y;\n");

    // encodings
    checkLines(1, "\xEF\xBB\xBF// c\nint a;\n");
    checkLines(1, "\xFF\xFE/\0/\0\x2F\x04\n\0a\0;\0\n\0"s);
    checkLines(1, "\xFE\xFF\0/\0/\x04\x2F\0\n\0a\0;\0\n"s);
    checkLines(1, "int a;\r\n\x1A");

    // --skip
    for (const string root : { "proj", "proj/", "./", ".", "/build/proj" })
    {
        check(skips("3rdParty", "3rdparty/x.cpp", root), "folder, root " + root);
        check(skips("a.cpp", "src/a.cpp", root), "file, root " + root);
        check(skips("x, build/ ,y", "src/build/a.cpp", root), "list with spaces, root " + root);
        check(!skips("build", "src/a.cpp", root), "folder above root, root " + root);
        check(!skips("build", "build2/a.cpp", root), "part of a name, root " + root);
        check(!skips(",", "src/a.cpp", root), "empty items, root " + root);
    }

    check(Helpers::formatFileSize(5ull << 30) == "5.00 GB", "size above 4 GB");

    return failures ? 1 : 0;
}
