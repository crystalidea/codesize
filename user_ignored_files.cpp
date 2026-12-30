#include "pch.h"
#include "user_ignored_files.h"
#include "helpers.h"

UserIgnoredFiles::UserIgnoredFiles(const string& cmdOption)
{
    if (!cmdOption.empty()) {
        std::stringstream ss(cmdOption);
        std::string item;
        while (std::getline(ss, item, ',')) {
            item = fs::path(item).generic_string();
            item.erase(0, item.find_first_not_of(" \t/"));
            item.erase(item.find_last_not_of(" \t/") + 1);

            _ignoredFiles.push_back(item);
        }
    }
}

bool UserIgnoredFiles::matchesFile(const fs::path& file_path, const fs::path& root) const
{
    const string relativePath = "/" + file_path.lexically_relative(root).generic_string() + "/";

    for (const string& skipped : _ignoredFiles)
    {
        if (Helpers::containsNoCase(relativePath, "/" + skipped + "/"))
            return true;
    }

    return false;
}