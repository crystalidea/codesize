#include "pch.h"
#include "helpers.h"

#include <fstream>
#include <iostream>
#include <string_view>
#include <ranges>
#include <sstream>
#include <iomanip>
#include <algorithm>

std::string Helpers::formatFileSize(uint64_t size)
{
    const uint64_t KB = 1024;
    const uint64_t MB = 1024 * KB;
    const uint64_t GB = 1024 * MB;
    const uint64_t TB = 1024 * GB;

    std::ostringstream oss;

    if (size >= TB)
    {
        oss << std::fixed << std::setprecision(2) << (size / static_cast<double>(TB)) << " TB";
    }
    else if (size >= GB)
    {
        oss << std::fixed << std::setprecision(2) << (size / static_cast<double>(GB)) << " GB";
    }
    else if (size >= MB)
    {
        oss << std::fixed << std::setprecision(2) << (size / static_cast<double>(MB)) << " MB";
    }
    else if (size >= KB)
    {
        oss << std::fixed << std::setprecision(2) << (size / static_cast<double>(KB)) << " KB";
    }
    else
    {
        oss << size << " bytes";
    }

    return oss.str();
}

struct file_size_facet : public std::numpunct<char> {
    explicit file_size_facet(size_t refs = 0) : std::numpunct<char>(refs) {}
    virtual char do_thousands_sep() const { return '.'; }
    virtual std::string do_grouping() const { return "\003"; }
};

std::string Helpers::formatCodeLines(uint32_t lines)
{
    static std::locale withgroupings(std::locale(), new file_size_facet);

    return std::format(withgroupings, "{:L}", lines);
}

std::optional<uint32_t> Helpers::countCodeLines(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open())
    {
        std::cerr << "Cannot open file: " << filePath << std::endl;
        return std::nullopt;
    }

    std::ostringstream text;
    text << file.rdbuf();

    return countCodeLinesInText(std::move(text).str());
}

// Reduces any supported encoding to plain text without BOM and '\r'
static std::string normalizeText(std::string text)
{
    const bool utf16le = text.starts_with("\xFF\xFE");
    const bool utf16be = text.starts_with("\xFE\xFF");

    if (utf16le || utf16be)
    {
        std::string narrow;
        narrow.reserve(text.size() / 2);

        for (size_t i = 2; i + 1 < text.size(); i += 2)
        {
            const char low = text[utf16le ? i : i + 1];
            const char high = text[utf16le ? i + 1 : i];
            narrow += (high == 0) ? low : 'x'; // only ASCII characters matter for counting
        }

        text = std::move(narrow);
    }
    else if (text.starts_with("\xEF\xBB\xBF"))
        text.erase(0, 3);

    if (text.ends_with('\x1A')) // DOS end-of-file mark
        text.pop_back();

    std::erase(text, '\r');
    return text;
}

// The identifier or number the code ends with
static std::string_view lastToken(std::string_view code)
{
    size_t start = code.size();

    while (start > 0 && (std::isalnum(static_cast<unsigned char>(code[start - 1])) || code[start - 1] == '_' || code[start - 1] == '\''))
        --start;

    return code.substr(start);
}

// If the quote at line[quotePos] opens a raw string, returns the )delimiter" which closes it, otherwise an empty string
static std::string rawStringTerminator(std::string_view codeBefore, const std::string& line, size_t quotePos)
{
    const std::string_view prefix = lastToken(codeBefore);

    if (prefix != "R" && prefix != "LR" && prefix != "uR" && prefix != "UR" && prefix != "u8R")
        return {};

    const size_t delimiterEnd = line.find_first_of("()\\\" \t", quotePos + 1);

    if (delimiterEnd == std::string::npos || line[delimiterEnd] != '(')
        return {};

    return ")" + line.substr(quotePos + 1, delimiterEnd - quotePos - 1) + "\"";
}

uint32_t Helpers::countCodeLinesInText(std::string text)
{
    std::istringstream stream(normalizeText(std::move(text)));

    uint32_t lineCount = 0;
    std::string line;

    // State carried across lines
    bool inBlockComment = false;
    bool inLineComment = false;  // goes on if the line ends with a backslash
    bool inString = false;       // same
    std::string rawStringEnd;    // what closes the current raw string, empty if we're not in one

    while (std::getline(stream, line))
    {
        std::string code; // the line with // and /* */ comments stripped out
        bool inChar = false;

        for (size_t i = 0; i < line.size() && !inLineComment; ++i)
        {
            char c = line[i];
            char next = (i + 1 < line.size()) ? line[i + 1] : '\0';

            if (!rawStringEnd.empty())
            {
                const size_t end = line.find(rawStringEnd, i);

                if (end == std::string::npos)
                {
                    code.append(line, i);
                    break;
                }

                code.append(line, i, end + rawStringEnd.size() - i);
                i = end + rawStringEnd.size() - 1;
                rawStringEnd.clear();
                continue;
            }

            if (inBlockComment)
            {
                if (c == '*' && next == '/')
                {
                    inBlockComment = false;
                    ++i; // also consume the '/'
                }
                continue;
            }

            if (inString || inChar)
            {
                code += c;
                if (c == '\\' && next != '\0') // keep escaped char as-is
                    code += line[++i];
                else if (inString && c == '"')
                    inString = false;
                else if (inChar && c == '\'')
                    inChar = false;
                continue;
            }

            if (c == '/' && next == '/')
            {
                inLineComment = true; // rest of the line is a comment
                continue;
            }

            if (c == '/' && next == '*')
            {
                inBlockComment = true;
                ++i; // also consume the '*'
                continue;
            }

            if (c == '"')
            {
                rawStringEnd = rawStringTerminator(code, line, i);
                inString = rawStringEnd.empty();
            }
            else if (c == '\'')
            {
                const std::string_view token = lastToken(code);
                inChar = token.empty() || !std::isdigit(static_cast<unsigned char>(token[0])); // otherwise it's a digit separator: 1'000
            }

            code += c;
        }

        const bool continuesOnNextLine = line.ends_with('\\');
        inLineComment = inLineComment && continuesOnNextLine;
        inString = inString && continuesOnNextLine;

        // Trim leading and trailing whitespace
        code.erase(code.begin(), std::find_if(code.begin(), code.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        code.erase(std::find_if(code.rbegin(), code.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), code.end());

        if (code == "}" || code == "{") // we're not interested in these lines
            continue;

        if (!code.empty())
        {
            ++lineCount;
        }
    }

    return lineCount;
}

// Helper function to convert a string to lowercase using C++20 features
std::string toLowerCase(const std::string& str) {
    std::string result;
    std::ranges::transform(str, std::back_inserter(result), [](unsigned char c) {
        return std::tolower(c);
        });
    return result;
}

bool Helpers::startsWith(const std::string& mainStr, const std::string& toMatch)
{
    if (mainStr.size() < toMatch.size())
        return false;

    // Create views for the beginning of mainStr and the entire toMatch
    auto mainStrView = mainStr | std::ranges::views::take(toMatch.size());
    auto toMatchView = toMatch;

    // Use std::ranges::equal with a case-insensitive comparator
    return std::ranges::equal(mainStrView, toMatchView,
        [](char a, char b) {
            return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
        });
}

bool Helpers::compareNoCase(const std::string& str1, const std::string& str2)
{
    return toLowerCase(str1) == toLowerCase(str2);
}

bool Helpers::containsNoCase(const std::string& str1, const std::string& str2)
{
    std::string lowerStr1 = toLowerCase(str1);
    std::string lowerStr2 = toLowerCase(str2);

    // Check if lowerStr1 contains lowerStr2
    return lowerStr1.find(lowerStr2) != std::string::npos;
}
