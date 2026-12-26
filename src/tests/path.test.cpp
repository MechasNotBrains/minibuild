//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <filesystem>
#include <fstream>
#include <string>
#include "../minibuild.hpp"

using unittest::describe;
using unittest::expect;
using unittest::it;

int main() {
  describe("Path.join", [] {
    it("joins two parts with a slash", [] {
      expect(minibuild::Path::join("./src", "main.cpp")).toBe("src/main.cpp");
    });

    it("returns the first part when the second is empty", [] {
      expect(minibuild::Path::join("./bin", "")).toBe("bin");
    });

    it("keeps nested folders", [] {
      expect(minibuild::Path::join("bin", "x86_64-linux-gnu/qvm")).toBe("bin/x86_64-linux-gnu/qvm");
    });
  });

  describe("Path.glob", [] {
    it("returns the sorted paths of the files in a folder with the full extension, joined to the folder", [] {
      std::string const root = "bin/.tests/path_glob";
      std::filesystem::remove_all(root);
      std::filesystem::create_directories(root + "/nested");
      for (std::string const name : {"b.test.cpp", "a.test.cpp", "main.cpp", "nested/c.test.cpp"}) std::ofstream(root + "/" + name) << "";
      expect(minibuild::Path::glob(root, ".test.cpp")).toBe({root + "/a.test.cpp", root + "/b.test.cpp"});
    });
    it("skips the files that match one of the filter excludes", [] {
      std::string const root = "bin/.tests/path_glob_filter";
      std::filesystem::remove_all(root);
      std::filesystem::create_directories(root);
      for (std::string const name : {"codegen.cpp", "codegen.test.cpp", "frontend.cpp"}) std::ofstream(root + "/" + name) << "";
      expect(minibuild::Path::glob(root, ".cpp", {.excludes = {".test.cpp"}})).toBe({root + "/codegen.cpp", root + "/frontend.cpp"});
    });

    it("reads the folder relative to cwd and returns the paths relative to cwd", [] {
      std::string const root = "bin/.tests/path_glob_cwd";
      std::filesystem::remove_all(root);
      std::filesystem::create_directories(root + "/qvm");
      for (std::string const name : {"codegen.cpp", "codegen.test.cpp"}) std::ofstream(root + "/qvm/" + name) << "";
      expect(minibuild::Path::glob("qvm", ".test.cpp", {.cwd = root})).toBe({"qvm/codegen.test.cpp"});
    });

    it("returns the files of every subfolder when recursive is set", [] {
      std::string const root = "bin/.tests/path_glob_recursive";
      std::filesystem::remove_all(root);
      std::filesystem::create_directories(root + "/stack/deep");
      for (std::string const name : {"codegen.cpp", "codegen.test.cpp", "stack/frame.cpp", "stack/deep/slot.cpp"}) std::ofstream(root + "/" + name) << "";
      expect(minibuild::Path::glob(root, ".cpp", {.recursive = true, .excludes = {".test.cpp"}})).toBe({root + "/codegen.cpp", root + "/stack/deep/slot.cpp", root + "/stack/frame.cpp"});
    });

    it("returns nothing for a folder without matching files", [] {
      std::string const root = "bin/.tests/path_glob_empty";
      std::filesystem::remove_all(root);
      std::filesystem::create_directories(root);
      expect(minibuild::Path::glob(root, ".test.cpp")).toBe({});
    });
  });

  describe("Path.glob_skip", [] {
    it("is true when the extension of the file ends with one of the excludes", [] {
      expect(minibuild::Path::glob_skip("codegen.test.cpp", {.excludes = {".c", ".test.cpp"}})).toBe(true);
    });

    it("is false when the extension of the file ends with none of the excludes", [] {
      expect(minibuild::Path::glob_skip("codegen.cpp", {.excludes = {".test.cpp"}})).toBe(false);
    });

    it("is false without excludes", [] {
      expect(minibuild::Path::glob_skip("codegen.cpp", {})).toBe(false);
    });
  });

  describe("Path.name", [] {
    it("returns the file name without folders or extension", [] {
      expect(minibuild::Path::name("qvm/main.cpp")).toBe("main");
    });
  });

  describe("Path.extension", [] {
    it("returns the extension with its dot", [] {
      expect(minibuild::Path::extension("qvm/main.cpp")).toBe(".cpp");
    });

    it("returns everything after the first dot of the file name", [] {
      expect(minibuild::Path::extension("qvm/codegen.test.cpp")).toBe(".test.cpp");
    });

    it("ignores dots in folder names", [] {
      expect(minibuild::Path::extension("bin/.lib/main.cpp")).toBe(".cpp");
    });

    it("returns nothing for a file without a dot", [] {
      expect(minibuild::Path::extension("bin/qvm")).toBe("");
    });
  });
}
