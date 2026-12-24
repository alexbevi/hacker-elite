// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/resources.h"

#include <chrono>
#include <fstream>
#include <functional>
#include <future>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

namespace fs = std::filesystem;
using HackerElite::Resources;
using HackerElite::ResourceVariant;

struct Fixture {
    fs::path previous = fs::current_path();
    fs::path root;

    explicit Fixture(const fs::path &parent) {
        root = fs::absolute(parent) / ("resource-lifecycle-" +
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if (!fs::create_directory(root))
            throw std::runtime_error("Could not create isolated fixture directory");
    }

    ~Fixture() {
        std::error_code error;
        fs::current_path(previous, error);
        fs::remove_all(root, error);
    }
};

void write(const fs::path &path, std::string_view bytes) {
    std::ofstream output(path, std::ios::binary);
    if (!output.write(bytes.data(), static_cast<std::streamsize>(bytes.size())))
        throw std::runtime_error("Could not write fixture");
}

void dataset(const fs::path &path, ResourceVariant variant) {
    fs::create_directories(path);
    std::string emptyZip("PK\5\6", 4);
    emptyZip.resize(22);
    for (const auto *name : {"data.dat", "graphics.dat", "loading.dat", "sounds.dat", "music.dat", "fonts.dat"})
        write(path / name, emptyZip);
    if (variant == ResourceVariant::WindowsLinux) {
        for (const auto *name : {"patch.dat", "patch2.dat", "patch3.dat"})
            write(path / name, emptyZip);
    }
}

void expectError(const std::function<void()> &operation, std::string_view reason) {
    try {
        operation();
    } catch (const std::exception &error) {
        if (std::string_view(error.what()).find(reason) != std::string_view::npos)
            return;
        throw std::runtime_error(std::string("Unexpected error: ") + error.what());
    }
    throw std::runtime_error("Expected error: " + std::string(reason));
}

void expectBytes(const std::vector<std::uint8_t> &bytes, std::string_view expected) {
    if (std::string(bytes.begin(), bytes.end()) != expected)
        throw std::runtime_error("Resource bytes differ from expected content");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    if (argc != 2)
        return 2;
    try {
        Fixture fixture(argv[1]);
        const auto nine = fixture.root / "nine";
        const auto six = fixture.root / "six";
        dataset(nine, ResourceVariant::WindowsLinux);
        dataset(six, ResourceVariant::MacOS);
        write(nine / "state", "first");
        write(six / "other", "macos");
        const auto archives = fs::absolute(argv[1]);
        fs::copy_file(archives / "native.dat", nine / "data.dat", fs::copy_options::overwrite_existing);
        fs::copy_file(archives / "later.dat", nine / "patch.dat", fs::copy_options::overwrite_existing);
        fs::copy_file(archives / "different.dat", six / "data.dat", fs::copy_options::overwrite_existing);

        std::vector<std::uint8_t> retained;
        Resources::Reader mounted, copy;
        expectError([&] { mounted.read("state"); }, "No resource dataset loaded");
        expectError([&] { mounted.list("data", ".txt"); }, "No resource dataset loaded");
        {
            Resources resources;
            expectError([&] { resources.read("state"); }, "No resource dataset loaded");
            fs::current_path(fixture.root);
            resources.load(fs::relative(nine), ResourceVariant::WindowsLinux);
            mounted = resources.reader();
            copy = mounted;
            auto backgroundRead = std::async(std::launch::async, [copy] {
                for (int i = 0; i < 32; ++i)
                    expectBytes(copy.read("data/pool.txt"), "native-pool");
            });
            for (int i = 0; i < 32; ++i)
                expectBytes(mounted.read("DATA\\POOL.TXT"), "native-pool");
            backgroundRead.get();
            retained = resources.read("state");
            fs::current_path(fixture.root.parent_path());
            expectBytes(resources.read("STATE"), "first");
            write(nine / "state", "second");
            expectBytes(resources.read("state"), "second");
            expectBytes(mounted.read("state"), "second");
            write(nine / "added", "new file");
            fs::create_directory(nine / "data");
            write(nine / "data/added.txt", "new member");
            expectError([&] { resources.read("added"); }, "Resource not found");
            resources.load(nine, ResourceVariant::WindowsLinux);
            expectBytes(resources.read("added"), "new file");
            expectError([&] { mounted.read("added"); }, "Resource not found");
            if (resources.reader().list("data/", ".txt") != std::vector<std::string>{"data/pool.txt", "data/added.txt"} ||
                mounted.list("data/", ".txt") != std::vector<std::string>{"data/pool.txt"})
                throw std::runtime_error("Discovery did not follow the retained or current dataset mount");

            fs::remove(nine / "fonts.dat");
            expectError([&] { resources.load(nine, ResourceVariant::WindowsLinux); }, "fonts.dat");
            expectError([&] { resources.read("state"); }, "No resource dataset loaded");
            expectBytes(mounted.read("data/pool.txt"), "native-pool");
            expectError([&] { resources.reader().read("state"); }, "No resource dataset loaded");
            expectBytes(retained, "first");
            dataset(nine, ResourceVariant::WindowsLinux);
            resources.load(nine, ResourceVariant::WindowsLinux);
            expectBytes(resources.read("state"), "second");

            resources.load(six, ResourceVariant::MacOS);
            expectBytes(resources.read("data/pool.txt"), "different-dataset");
            expectBytes(mounted.read("data/pool.txt"), "native-pool");
            expectBytes(resources.read("other"), "macos");
            expectError([&] { resources.read("state"); }, "Resource not found");
            fs::remove(six / "other");
            expectError([&] { resources.read("other"); }, "Loose resource is no longer a regular file");
            write(six / "fonts.dat", "broken");
            expectError([&] { resources.load(six, ResourceVariant::MacOS); }, "Not a ZIP archive");
            expectError([&] { resources.read("other"); }, "No resource dataset loaded");
            resources.load(nine, ResourceVariant::WindowsLinux);
            expectBytes(resources.read("state"), "second");
        }
        expectBytes(retained, "first");
        fs::remove(nine / "data.dat");
        fs::remove(nine / "patch.dat");
        mounted = Resources::Reader{};
        expectBytes(copy.read("data/pool.txt"), "native-pool");
        if (copy.list("data", ".txt") != std::vector<std::string>{"data/pool.txt"})
            throw std::runtime_error("Copied reader lost discovery after mount and archive removal");
        expectBytes(copy.read("state"), "second");
        fs::remove(nine / "state");
        expectError([&] { copy.read("state"); }, "Loose resource is no longer a regular file");
        std::cout << "Resource lifecycle checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Resource lifecycle: " << error.what() << '\n';
        return 1;
    }
}
