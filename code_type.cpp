#include "pch.h"
#include "code_type.h"
#include "user_ignored_files.h"
#include "helpers.h"

#include <algorithm>

bool CodeType::isMyFile(const fs::path& file) const
{
    string extension = file.extension().string();

    return std::ranges::any_of(_extensions, [&](const string& ext) { return Helpers::compareNoCase(ext, extension); });
}

CodeSizeResult CodeType::processDirectory(const string& directoryPath, const UserIgnoredFiles* pUserIgnored, bool verbose) const
{
    uint64_t totalSizeInBytes = 0;
    uint32_t nTotalFiles = 0;
    uint32_t codeLines = 0;
    bool hasErrors = false;

    if (fs::exists(directoryPath) && fs::is_directory(directoryPath))
    {
        std::error_code walkError;

        for (fs::recursive_directory_iterator it(directoryPath, walkError), end; it != end; it.increment(walkError))
        {
            const fs::directory_entry& entry = *it;

            try
            {
                if (entry.symlink_status().type() == fs::file_type::directory)
                {
                    // Try to open it here: a failure inside increment() would end the whole walk
                    std::error_code openError;
                    fs::directory_iterator probe(entry.path(), openError);

                    if (openError)
                    {
                        it.disable_recursion_pending();

                        if (!pUserIgnored->matchesFile(entry.path(), directoryPath))
                        {
                            hasErrors = true;
                            std::cerr << "Cannot open directory: " << entry.path().string() << std::endl;
                        }
                    }
                }
                else if (isMyFile(entry.path()) && fs::is_regular_file(entry.status())) // status() fails on links to inaccessible folders, so the extension goes first
                {
                    std::string filename = entry.path().filename().string();
                    std::string fullPath = entry.path().string();

                    if (isIgnoredFile(filename))
                    {
                        if (verbose)
                            std::cout << "Ignored file: " << fullPath << std::endl;

                        continue;
                    }

                    if (pUserIgnored->matchesFile(entry.path(), directoryPath))
                    {
                        if (verbose)
                            std::cout << "User ignored file: " << fullPath << std::endl;

                        continue;
                    }

                    if (verbose)
                        std::cout << "Code file: " << fullPath << std::endl;

                    totalSizeInBytes += fs::file_size(entry.path());
                    nTotalFiles++;

                    if (const auto fileLines = Helpers::countCodeLines(fullPath))
                        codeLines += *fileLines;
                    else
                        hasErrors = true;
                }
            }
            catch (const std::system_error& e) // e.g. the file has just been deleted
            {
                hasErrors = true;
                std::cerr << "Skipped an entry: " << e.what() << std::endl;
            }
        }

        if (walkError)
        {
            hasErrors = true;
            std::cerr << "Cannot read the whole directory: " << directoryPath << std::endl;
        }
    }
    else
    {
        hasErrors = true;
        std::cerr << "The provided path is not a directory or does not exist.\n";
    }

    return CodeSizeResult(totalSizeInBytes, nTotalFiles, codeLines, hasErrors);
}
