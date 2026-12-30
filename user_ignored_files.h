#pragma once

class UserIgnoredFiles
{
public:

    UserIgnoredFiles() = default;
    UserIgnoredFiles(const string& cmdOption);

    // file_path must be inside root; folders above root are not matched
    bool matchesFile(const fs::path& file_path, const fs::path& root) const;

private:

    string_list _ignoredFiles;
};