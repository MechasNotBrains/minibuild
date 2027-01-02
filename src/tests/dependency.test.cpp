//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <filesystem>
#include <fstream>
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

static std::string repository_create (std::string const& dir) {
  std::filesystem::remove_all(dir);
  file_write(dir + "/src/value.h", "#define VALUE 0\n");
  minibuild::Command({"git", "init", "-q", dir}).run();
  minibuild::Command({"git", "-C", dir, "add", "."}).run();
  minibuild::Command({"git", "-C", dir, "-c", "user.name=minibuild", "-c", "user.email=minibuild@localhost", "-c", "commit.gpgsign=false", "commit", "-q", "-m", "init"}).run();
  return std::filesystem::absolute(dir).string();
}

static minibuild::Config config_create (std::string const& root) {
  std::filesystem::remove_all(root);
  minibuild::Config result;
  result.dir.lib = root + "/lib";
  return result;
}

int main() {
  describe("Dependency.create", [] {
    it("keeps the name and the url", [] {
      minibuild::Dependency const dep = minibuild::Dependency::create("godot-cpp", "https://example.com/godot-cpp", {});
      expect(dep.name).toBe("godot-cpp");
      expect(dep.url).toBe("https://example.com/godot-cpp");
    });

    it("uses src as the source folder when none is given", [] {
      expect(minibuild::Dependency::create("dep", "url", {}).src).toBe("src");
    });

    it("uses no branch and no sub-dependencies when none are given", [] {
      minibuild::Dependency const dep = minibuild::Dependency::create("dep", "url", {});
      expect(dep.branch.has_value()).toBe(false);
      expect(dep.deps.empty()).toBe(true);
    });

    it("keeps the given source folder, branch and sub-dependencies", [] {
      minibuild::Dependency const sub = minibuild::Dependency::create("sub", "url_sub", {});
      minibuild::Dependency const dep = minibuild::Dependency::create("dep", "url", {.src = "include", .branch = "4.3", .deps = {sub}});
      expect(dep.src).toBe("include");
      expect(*dep.branch).toBe("4.3");
      expect(dep.deps.at(0).name).toBe("sub");
    });
  });

  describe("Dependency.path", [] {
    it("joins the lib folder and the name", [] {
      expect(minibuild::Dependency::create("dep", "url", {}).path(minibuild::Config())).toBe("bin/.lib/dep");
    });
  });

  describe("Dependency.path_src", [] {
    it("joins the path and the source folder", [] {
      expect(minibuild::Dependency::create("dep", "url", {.src = "include"}).path_src(minibuild::Config())).toBe("bin/.lib/dep/include");
    });
  });

  describe("Dependency.download_command", [] {
    it("clones the url and its submodules into the path", [] {
      expect(minibuild::Dependency::create("dep", "url", {}).download_command(minibuild::Config()).parts).toBe({"git", "clone", "--recurse-submodules", "url", "bin/.lib/dep"});
    });

    it("clones the given branch", [] {
      expect(minibuild::Dependency::create("dep", "url", {.branch = "4.3"}).download_command(minibuild::Config()).parts).toBe({"git", "clone", "-b", "4.3", "--recurse-submodules", "url", "bin/.lib/dep"});
    });
  });

  describe("Dependency.download", [] {
    it("clones the repository into the path", [] {
      std::string const url = repository_create("bin/.tests/dependency_download/remote");
      minibuild::Config const cfg = config_create("bin/.tests/dependency_download/local");
      minibuild::Dependency::create("dep", url, {}).download(cfg);
      expect(std::filesystem::exists("bin/.tests/dependency_download/local/lib/dep/src/value.h")).toBe(true);
    });

    it("clones nothing when the path already exists", [] {
      minibuild::Config const cfg = config_create("bin/.tests/dependency_download_exists");
      file_write("bin/.tests/dependency_download_exists/lib/dep/keep.txt", "");
      minibuild::Dependency::create("dep", "bin/.tests/dependency_download_exists/missing", {}).download(cfg);
      expect(std::filesystem::exists("bin/.tests/dependency_download_exists/lib/dep/keep.txt")).toBe(true);
    });

    it("clones the sub-dependencies", [] {
      std::string const url = repository_create("bin/.tests/dependency_download_sub/remote");
      minibuild::Config const cfg = config_create("bin/.tests/dependency_download_sub/local");
      minibuild::Dependency const sub = minibuild::Dependency::create("sub", url, {});
      minibuild::Dependency::create("dep", url, {.deps = {sub}}).download(cfg);
      expect(std::filesystem::exists("bin/.tests/dependency_download_sub/local/lib/sub/src/value.h")).toBe(true);
      expect(std::filesystem::exists("bin/.tests/dependency_download_sub/local/lib/dep/src/value.h")).toBe(true);
    });
  });
}
