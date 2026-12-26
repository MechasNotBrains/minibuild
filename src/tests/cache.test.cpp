//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "../minibuild.hpp"

using unittest::describe;
using unittest::expect;
using unittest::it;

static void file_write (std::string const& path, std::string const& content) {
  std::filesystem::create_directories(std::filesystem::path(path).parent_path());
  std::ofstream file(path);
  file << content;
}

static void file_age (std::string const& path, int seconds) {
  std::filesystem::last_write_time(path, std::filesystem::last_write_time(path) - std::chrono::seconds(seconds));
}

int main() {
  describe("Cache.parse", [] {
    it("returns the inputs listed after the output", [] {
      expect(minibuild::Cache::parse("main.o: src/main.cpp src/main.hpp\n")).toBe({"src/main.cpp", "src/main.hpp"});
    });

    it("joins the lines continued with a backslash", [] {
      expect(minibuild::Cache::parse("main.o: src/main.cpp \\\n  src/main.hpp \\\n  src/other.hpp\n")).toBe({"src/main.cpp", "src/main.hpp", "src/other.hpp"});
    });

    it("keeps escaped spaces inside a path", [] {
      expect(minibuild::Cache::parse("main.o: src/my\\ file.cpp\n")).toBe({"src/my file.cpp"});
    });

    it("returns nothing for a file without inputs", [] {
      expect(minibuild::Cache::parse("main.o:\n")).toBe({});
    });
  });

  describe("Cache.read", [] {
    it("parses the inputs of a .d file", [] {
      file_write("bin/.tests/cache_read/main.o.d", "main.o: a.cpp b.hpp\n");
      expect(minibuild::Cache::read("bin/.tests/cache_read/main.o.d")).toBe({"a.cpp", "b.hpp"});
    });

    it("returns nothing when the file does not exist", [] {
      expect(minibuild::Cache::read("bin/.tests/cache_read/missing.d")).toBe({});
    });
  });

  describe("Cache.stamp_write", [] {
    it("stores the command next to the output", [] {
      std::string const root = "bin/.tests/cache_stamp";
      std::filesystem::remove_all(root);
      file_write(root + "/main.o", "");
      minibuild::Cache::stamp_write(root + "/main.o", "clang++ -c main.cpp");
      std::ifstream file(root + "/main.o.cmd");
      std::string const content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      expect(content).toBe("clang++ -c main.cpp");
    });
  });

  describe("Cache.stale", [] {
    it("is stale when the output does not exist", [] {
      std::string const root = "bin/.tests/cache_stale_missing";
      std::filesystem::remove_all(root);
      file_write(root + "/main.cpp", "");
      expect(minibuild::Cache::stale(root + "/main.o", "clang++", {root + "/main.cpp"})).toBe(true);
    });

    it("is up to date when the output is newer than every input and the command did not change", [] {
      std::string const root = "bin/.tests/cache_stale_fresh";
      std::filesystem::remove_all(root);
      file_write(root + "/main.cpp", "");
      file_age(root + "/main.cpp", 10);
      file_write(root + "/main.o", "");
      minibuild::Cache::stamp_write(root + "/main.o", "clang++");
      expect(minibuild::Cache::stale(root + "/main.o", "clang++", {root + "/main.cpp"})).toBe(false);
    });

    it("is stale when an input is newer than the output", [] {
      std::string const root = "bin/.tests/cache_stale_newer";
      std::filesystem::remove_all(root);
      file_write(root + "/main.o", "");
      minibuild::Cache::stamp_write(root + "/main.o", "clang++");
      file_age(root + "/main.o", 10);
      file_write(root + "/main.cpp", "");
      expect(minibuild::Cache::stale(root + "/main.o", "clang++", {root + "/main.cpp"})).toBe(true);
    });

    it("is stale when the command changed", [] {
      std::string const root = "bin/.tests/cache_stale_command";
      std::filesystem::remove_all(root);
      file_write(root + "/main.cpp", "");
      file_age(root + "/main.cpp", 10);
      file_write(root + "/main.o", "");
      minibuild::Cache::stamp_write(root + "/main.o", "clang++");
      expect(minibuild::Cache::stale(root + "/main.o", "clang++ -O2", {root + "/main.cpp"})).toBe(true);
    });

    it("is stale when an input no longer exists", [] {
      std::string const root = "bin/.tests/cache_stale_removed";
      std::filesystem::remove_all(root);
      file_write(root + "/main.o", "");
      minibuild::Cache::stamp_write(root + "/main.o", "clang++");
      expect(minibuild::Cache::stale(root + "/main.o", "clang++", {root + "/removed.hpp"})).toBe(true);
    });
  });
}
