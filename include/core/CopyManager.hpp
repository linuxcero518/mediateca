#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

#include "model/CopyQueue.hpp"

namespace mediateca::core {

enum class CopyStatus {
    Completed,
    Cancelled,
    ErrorNotFound,
    ErrorPermission,
    ErrorNoSpace,
    Error
};

struct CopyProgress {
    std::size_t seriesTotal = 0;
    std::size_t seriesCompleted = 0;
    std::string currentSeries;
    std::string currentFile;
    std::size_t filesCopied = 0;
    std::size_t filesTotal = 0;
    std::uintmax_t bytesCopied = 0;
    std::uintmax_t bytesTotal = 0;
    double bytesPerSecond = 0.0;
    double etaSeconds = 0.0;
    std::string lastError;
    std::filesystem::path lastErrorPath;
};

using CopyProgressCallback = std::function<void(const CopyProgress&)>;
using OverwriteCallback = std::function<bool(const std::filesystem::path& destination)>;

class CopyManager {
public:
    CopyStatus run(const model::CopyQueue& queue,
                   const std::filesystem::path& destination,
                   const CopyProgressCallback& onProgress,
                   const OverwriteCallback& onOverwrite,
                   const std::atomic<bool>* cancel) const;
};

} // namespace mediateca::core