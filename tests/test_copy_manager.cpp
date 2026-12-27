#include <catch2/catch.hpp>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

#include "core/CopyManager.hpp"
#include "model/CopyQueue.hpp"

using namespace mediateca::core;
using namespace mediateca::model;

namespace {

std::filesystem::path makeTempDir(const std::string& name)
{
    const auto dir = std::filesystem::path(MEDIATECA_TEST_TMP_DIR) / ("tmp_copy_" + name);
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir, ec);
    return dir;
}

void writeFile(const std::filesystem::path& p, const std::string& content)
{
    std::ofstream out(p, std::ios::binary);
    out << content;
}

void writeLargeFile(const std::filesystem::path& p, std::size_t sizeBytes)
{
    std::ofstream out(p, std::ios::binary);
    std::string chunk(1024 * 1024, 'A'); // 1 MB of 'A'
    std::size_t written = 0;
    while (written < sizeBytes) {
        const std::size_t toWrite = std::min(chunk.size(), sizeBytes - written);
        out.write(chunk.data(), static_cast<std::streamsize>(toWrite));
        written += toWrite;
    }
}

std::string readFile(const std::filesystem::path& p)
{
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

} // namespace

TEST_CASE("CopyManager copies files preserving structure", "[copy]")
{
    const auto src = makeTempDir("src");
    const auto dst = makeTempDir("dst");
    std::filesystem::create_directories(src / "Serie1");
    writeFile(src / "Serie1" / "a.mp4", "hello");
    writeFile(src / "Serie1" / "b.mp4", "world");

    CopyQueue q;
    QueueFile f1;
    f1.name = "a.mp4";
    f1.path = src / "Serie1" / "a.mp4";
    f1.sizeBytes = 5;
    QueueFile f2;
    f2.name = "b.mp4";
    f2.path = src / "Serie1" / "b.mp4";
    f2.sizeBytes = 5;
    q.addFile("Serie1", src / "Serie1", f1);
    q.addFile("Serie1", src / "Serie1", f2);

    CopyManager mgr;
    const auto status = mgr.run(q, dst, nullptr, nullptr, nullptr);

    REQUIRE(status == CopyStatus::Completed);
    REQUIRE(std::filesystem::exists(dst / "Serie1" / "a.mp4"));
    REQUIRE(std::filesystem::exists(dst / "Serie1" / "b.mp4"));
    REQUIRE(readFile(dst / "Serie1" / "a.mp4") == "hello");
    REQUIRE(readFile(dst / "Serie1" / "b.mp4") == "world");
}

TEST_CASE("CopyManager cancels and cleans up copied files", "[copy]")
{
    const auto src = makeTempDir("cancel_src");
    const auto dst = makeTempDir("cancel_dst");
    std::filesystem::create_directories(src / "Serie1");
    writeFile(src / "Serie1" / "a.mp4", "hello");

    CopyQueue q;
    QueueFile f;
    f.name = "a.mp4";
    f.path = src / "Serie1" / "a.mp4";
    f.sizeBytes = 5;
    q.addFile("Serie1", src / "Serie1", f);

    std::atomic<bool> cancel{true};
    CopyManager mgr;
    const auto status = mgr.run(q, dst, nullptr, nullptr, &cancel);

    REQUIRE(status == CopyStatus::Cancelled);
    REQUIRE_FALSE(std::filesystem::exists(dst / "Serie1"));
}

TEST_CASE("CopyManager cancels mid-file and cleans up partial file", "[copy]")
{
    const auto src = makeTempDir("cancel_mid_src");
    const auto dst = makeTempDir("cancel_mid_dst");
    std::filesystem::create_directories(src / "Serie1");

    // 64 MB file so the copy goes through many 1 MB chunks.
    const std::size_t fileSize = 64 * 1024 * 1024;
    writeLargeFile(src / "Serie1" / "big.mp4", fileSize);

    CopyQueue q;
    QueueFile f;
    f.name = "big.mp4";
    f.path = src / "Serie1" / "big.mp4";
    f.sizeBytes = fileSize;
    q.addFile("Serie1", src / "Serie1", f);

    std::atomic<bool> cancel{false};
    CopyStatus status = CopyStatus::Completed;

    std::thread worker([&]() {
        CopyManager mgr;
        status = mgr.run(q, dst, nullptr, nullptr, &cancel);
    });

    // Wait until the destination file starts to exist, then cancel.
    const auto destFile = dst / "Serie1" / "big.mp4";
    for (int i = 0; i < 5000; ++i) {
        if (std::filesystem::exists(destFile)) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    cancel.store(true);

    worker.join();

    REQUIRE(status == CopyStatus::Cancelled);
    REQUIRE_FALSE(std::filesystem::exists(dst / "Serie1"));
}

TEST_CASE("CopyManager skips existing file when overwrite callback returns false", "[copy]")
{
    const auto src = makeTempDir("overwrite_src");
    const auto dst = makeTempDir("overwrite_dst");
    std::filesystem::create_directories(src / "Serie1");
    std::filesystem::create_directories(dst / "Serie1");
    writeFile(src / "Serie1" / "a.mp4", "new");
    writeFile(dst / "Serie1" / "a.mp4", "old");

    CopyQueue q;
    QueueFile f;
    f.name = "a.mp4";
    f.path = src / "Serie1" / "a.mp4";
    f.sizeBytes = 3;
    q.addFile("Serie1", src / "Serie1", f);

    CopyManager mgr;
    const auto status = mgr.run(q, dst,
                                nullptr,
                                [](const std::filesystem::path&) { return false; },
                                nullptr);

    REQUIRE(status == CopyStatus::Completed);
    REQUIRE(readFile(dst / "Serie1" / "a.mp4") == "old");
}

TEST_CASE("CopyManager overwrites existing file when callback returns true", "[copy]")
{
    const auto src = makeTempDir("overwrite2_src");
    const auto dst = makeTempDir("overwrite2_dst");
    std::filesystem::create_directories(src / "Serie1");
    std::filesystem::create_directories(dst / "Serie1");
    writeFile(src / "Serie1" / "a.mp4", "new");
    writeFile(dst / "Serie1" / "a.mp4", "old");

    CopyQueue q;
    QueueFile f;
    f.name = "a.mp4";
    f.path = src / "Serie1" / "a.mp4";
    f.sizeBytes = 3;
    q.addFile("Serie1", src / "Serie1", f);

    CopyManager mgr;
    const auto status = mgr.run(q, dst,
                                nullptr,
                                [](const std::filesystem::path&) { return true; },
                                nullptr);

    REQUIRE(status == CopyStatus::Completed);
    REQUIRE(readFile(dst / "Serie1" / "a.mp4") == "new");
}