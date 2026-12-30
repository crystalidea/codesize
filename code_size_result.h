#pragma once

class CodeSizeResult
{
public:

    CodeSizeResult() = default;

    CodeSizeResult(uint64_t sizeInBytes, uint32_t totalFiles, uint32_t codeLines, bool hasErrors)
        : _nSizeInBytes(sizeInBytes), _nTotalFiles(totalFiles), _codeLines(codeLines), _hasErrors(hasErrors) {}

    CodeSizeResult operator+(const CodeSizeResult& other) const {
        return CodeSizeResult(
            this->_nSizeInBytes + other._nSizeInBytes,
            this->_nTotalFiles + other._nTotalFiles,
            this->_codeLines + other._codeLines,
            this->_hasErrors || other._hasErrors
        );
    }

    CodeSizeResult& operator+=(const CodeSizeResult& other) {
        this->_nSizeInBytes += other._nSizeInBytes;
        this->_nTotalFiles += other._nTotalFiles;
        this->_codeLines += other._codeLines;
        this->_hasErrors |= other._hasErrors;
        return *this;
    }

    void print(const string &codeTypeName) const;

    // true if something could not be read, i.e. the totals are incomplete
    bool hasErrors() const { return _hasErrors; }

private:

    uint64_t _nSizeInBytes = 0;
    uint32_t _nTotalFiles = 0;
    uint32_t _codeLines = 0;
    bool _hasErrors = false;
};