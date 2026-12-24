#include <catch2/catch.hpp>

#include "model/CopyQueue.hpp"

using namespace mediateca::model;

namespace {

QueueFile makeFile(const std::string& name, std::uintmax_t size,
                   const std::string& path)
{
    QueueFile f;
    f.name = name;
    f.sizeBytes = size;
    f.path = path;
    return f;
}

} // namespace

TEST_CASE("CopyQueue starts empty", "[queue]")
{
    CopyQueue q;
    REQUIRE(q.empty());
    REQUIRE(q.totalBytes() == 0);
    REQUIRE(q.totalFileCount() == 0);
}

TEST_CASE("CopyQueue adds files and groups by series", "[queue]")
{
    CopyQueue q;
    const auto f1 = makeFile("a.mp4", 100, "/series/A/a.mp4");
    const auto f2 = makeFile("b.mp4", 200, "/series/A/b.mp4");
    REQUIRE(q.addFile("A", "/series/A", f1));
    REQUIRE(q.addFile("A", "/series/A", f2));
    REQUIRE(q.items().size() == 1);
    REQUIRE(q.items()[0].files.size() == 2);
    REQUIRE(q.totalBytes() == 300);
    REQUIRE(q.totalFileCount() == 2);
}

TEST_CASE("CopyQueue detects duplicates by name, size and path", "[queue]")
{
    CopyQueue q;
    const auto f = makeFile("a.mp4", 100, "/series/A/a.mp4");
    REQUIRE(q.addFile("A", "/series/A", f));
    REQUIRE_FALSE(q.addFile("A", "/series/A", f));
    REQUIRE(q.items()[0].files.size() == 1);
}

TEST_CASE("CopyQueue excludes files from totals", "[queue]")
{
    CopyQueue q;
    const auto f1 = makeFile("a.mp4", 100, "/series/A/a.mp4");
    const auto f2 = makeFile("b.mp4", 200, "/series/A/b.mp4");
    q.addFile("A", "/series/A", f1);
    q.addFile("A", "/series/A", f2);
    q.setExcluded(f1, true);
    REQUIRE(q.totalBytes() == 200);
    REQUIRE(q.totalFileCount() == 1);
    REQUIRE(q.isExcluded(f1));
    REQUIRE_FALSE(q.isExcluded(f2));
}

TEST_CASE("CopyQueue removeExcluded removes excluded files", "[queue]")
{
    CopyQueue q;
    const auto f1 = makeFile("a.mp4", 100, "/series/A/a.mp4");
    const auto f2 = makeFile("b.mp4", 200, "/series/A/b.mp4");
    q.addFile("A", "/series/A", f1);
    q.addFile("A", "/series/A", f2);
    q.setExcluded(f1, true);
    REQUIRE(q.removeExcluded() == 1);
    REQUIRE(q.items()[0].files.size() == 1);
    REQUIRE(q.totalBytes() == 200);
}

TEST_CASE("CopyQueue removeFile removes a single file", "[queue]")
{
    CopyQueue q;
    const auto f1 = makeFile("a.mp4", 100, "/series/A/a.mp4");
    const auto f2 = makeFile("b.mp4", 200, "/series/A/b.mp4");
    q.addFile("A", "/series/A", f1);
    q.addFile("A", "/series/A", f2);
    REQUIRE(q.removeFile(f1));
    REQUIRE(q.items()[0].files.size() == 1);
    REQUIRE(q.totalBytes() == 200);
}

TEST_CASE("CopyQueue removeItem removes whole series", "[queue]")
{
    CopyQueue q;
    q.addFile("A", "/series/A", makeFile("a.mp4", 100, "/series/A/a.mp4"));
    q.addFile("B", "/series/B", makeFile("b.mp4", 200, "/series/B/b.mp4"));
    REQUIRE(q.removeItem(0));
    REQUIRE(q.items().size() == 1);
    REQUIRE(q.items()[0].seriesName == "B");
}

TEST_CASE("CopyQueue clear empties everything", "[queue]")
{
    CopyQueue q;
    q.addFile("A", "/series/A", makeFile("a.mp4", 100, "/series/A/a.mp4"));
    q.clear();
    REQUIRE(q.empty());
    REQUIRE(q.totalBytes() == 0);
}
