#include <catch2/catch.hpp>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <string>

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
