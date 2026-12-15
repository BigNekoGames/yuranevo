#pragma once
#include "score.hpp"
#include <cstdio>
#include <filesystem>
#include <memory>
#include <system_error>

namespace lac {
namespace fs = std::filesystem;

// Reserve only new files. Roll back incomplete outputs on exceptions.
class Output {
    fs::path path;
    FILE* file = nullptr;
    bool committed = false;

  public:
    explicit Output(const fs::path& target) : path(target) {
#ifdef _WIN32
        _wfopen_s(&file, path.c_str(), L"wbx");
#else
        file = std::fopen(path.c_str(), "wbx");
#endif
        if (!file)
            throw Error("io", "",
                        "Cannot create new file (exists or inaccessible): " + path.u8string());
    }
    Output(const Output&) = delete;
    Output& operator=(const Output&) = delete;
    void write(const void* data, size_t bytes) {
        if (std::fwrite(data, 1, bytes, file) != bytes)
            throw Error("io", "", "Write failed: " + path.u8string());
    }
    void close() {
        if (!file)
            return;
        auto f = file;
        file = nullptr;
        if (std::fclose(f) != 0)
            throw Error("io", "", "Close failed: " + path.u8string());
    }
    void commit() {
        close();
        committed = true;
    }
    ~Output() {
        if (file)
            std::fclose(file);
        if (!committed) {
            std::error_code ignored;
            fs::remove(path, ignored);
        }
    }
};

Obj render(const Score& score, const fs::path& mix, const fs::path& stems, int jobs,
           int buffer_mib = 0);
Obj midi(const Score& score, const fs::path& destination, bool bends);
} // namespace lac
