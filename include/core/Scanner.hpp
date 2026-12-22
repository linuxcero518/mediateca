#pragma once

#include <atomic>
#include <filesystem>
#include <functional>
#include <vector>

#include "model/Series.hpp"

namespace mediateca::core {

// Scans the given roots and builds a list of Series.
// A Series is any folder that contains at least one video file in its
// subtree. The folder name is the series name. The size is the total size
// of the folder (all files in its subtree).
class Scanner {
public:
    // Callback invoked for each series found (optional). May be called from
    // the scanning thread.
    using ProgressCallback = std::function<void(const model::Series&)>;

    // Scans all roots and returns the list of series found.
    // If `cancel` becomes true, stops early and returns what it has.
    std::vector<model::Series> scan(const std::vector<std::filesystem::path>& roots,
                                    const std::atomic<bool>* cancel = nullptr,
                                    const ProgressCallback& onFound = nullptr) const;

private:
    // Scans a single root and appends found series to `out`.
    void scanRoot(const std::filesystem::path& root,
                  std::vector<model::Series>& out,
                  const std::atomic<bool>* cancel,
                  const ProgressCallback& onFound) const;
};

} // namespace mediateca::core
