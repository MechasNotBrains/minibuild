//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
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

static minibuild::Config config_create (std::string const& root) {
  std::filesystem::remove_all(root);
  minibuild::Config result;
  result.dir.src   = root + "/src";
  result.dir.bin   = root + "/bin";
  result.dir.cache = root + "/cache";
  return result;
}

static std::filesystem::file_time_type file_time (std::string const& path) {
  return std::filesystem::last_write_time(path);
}

static void file_age (std::string const& path, int seconds) {
  std::filesystem::last_write_time(path, std::filesystem::last_write_time(path) - std::chrono::seconds(seconds));
}

int main() {
  describe("Target", [] {
    it("throws when no source is given", [] {
      bool failed = false;
      try {
        minibuild::Target const trg(minibuild::Kind::program, {});
      } catch (std::runtime_error const&) {
        failed = true;
      }
      expect(failed).toBe(true);
    });

    it("names the target after its first source when no name is given", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.src = {"qvm/main.cpp"}}).trg).toBe("main");
    });

    it("uses the given name", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.trg = "qvm", .src = {"qvm/main.cpp"}}).trg).toBe("qvm");
    });

    it("places every source inside the src folder", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.src = {"qvm/main.cpp", "qvm/emit.cpp"}}).src).toBe({"src/qvm/main.cpp", "src/qvm/emit.cpp"});
    });

    it("does not add the same source twice", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.src = {"main.cpp", "main.cpp"}}).src).toBe({"src/main.cpp"});
    });

    it("adds the globbed files after the sources, without the src folder", [] {
      std::string const root = "bin/.tests/target_globs";
      std::filesystem::remove_all(root);
      for (std::string const name : {"codegen.cpp", "codegen.test.cpp", "frontend.cpp"}) file_write(root + "/" + name, "");
      minibuild::Target const trg(minibuild::Kind::program, {
        .src   = {"main.cpp"},
        .globs = {{.dir = root, .ext = ".cpp", .excludes = {".test.cpp"}}},
      });
      expect(trg.src).toBe({"src/main.cpp", root + "/codegen.cpp", root + "/frontend.cpp"});
    });

    it("adds the files of the glob subfolders when the glob is recursive", [] {
      std::string const root = "bin/.tests/target_globs_recursive";
      std::filesystem::remove_all(root);
      for (std::string const name : {"codegen.cpp", "stack/frame.cpp"}) file_write(root + "/" + name, "");
      minibuild::Target const trg(minibuild::Kind::program, {
        .src   = {"main.cpp"},
        .globs = {{.dir = root, .ext = ".cpp", .recursive = true}},
      });
      expect(trg.src).toBe({"src/main.cpp", root + "/codegen.cpp", root + "/stack/frame.cpp"});
    });

    it("does not add a globbed file twice", [] {
      std::string const root = "bin/.tests/target_globs_twice";
      std::filesystem::remove_all(root);
      file_write(root + "/codegen.cpp", "");
      minibuild::Target const trg(minibuild::Kind::program, {
        .src   = {"main.cpp"},
        .globs = {{.dir = root, .ext = ".cpp"}, {.dir = root, .ext = ".cpp"}},
      });
      expect(trg.src).toBe({"src/main.cpp", root + "/codegen.cpp"});
    });

    it("identifies the language from its sources", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.src = {"main.c"}}).lang == minibuild::Language::c).toBe(true);
    });

    it("uses the flags of its language when no flags are given", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.src = {"main.c"}}).flags.compile).toBe(minibuild::Flags::defaults(minibuild::Language::c));
    });

    it("uses only the given flags in place of the flags of its language", [] {
      minibuild::Target const trg(minibuild::Kind::program, {.src = {"main.cpp"}, .flags = minibuild::Flags({.both = {"-pthread"}, .compile = {"-std=c++23", "-Wall"}, .link = {"-lm"}})});
      expect(trg.flags.both).toBe({"-pthread"});
      expect(trg.flags.compile).toBe({"-std=c++23", "-Wall"});
      expect(trg.flags.link).toBe({"-lm"});
    });

    it("keeps the given flags", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.src = {"main.cpp"}, .flags = minibuild::Flags({.compile = {"-O2"}})}).flags.compile).toBe({"-O2"});
    });

    it("has no dependencies when none are given", [] {
      expect(minibuild::Target(minibuild::Kind::program, {.src = {"main.cpp"}}).deps.empty()).toBe(true);
    });

    it("keeps the given dependencies", [] {
      minibuild::Target const trg(minibuild::Kind::program, {.src = {"main.cpp"}, .deps = {minibuild::Dependency::create("dep", "url", {})}});
      expect(trg.deps.at(0).name).toBe("dep");
    });
  });

  describe("Target.create_withEntry", [] {
    it("puts the entry before the other sources", [] {
      expect(minibuild::Target::create_withEntry(minibuild::Kind::program, "main.cpp", {.src = {"other.cpp"}}).src).toBe({"src/main.cpp", "src/other.cpp"});
    });

    it("names the target after the entry", [] {
      expect(minibuild::Target::create_withEntry(minibuild::Kind::program, "qvm.cpp", {.src = {"other.cpp"}}).trg).toBe("qvm");
    });
  });

  describe("minibuild.program", [] {
    it("creates a program with the entry before the other sources", [] {
      minibuild::Target const trg = minibuild::program("qvm.cpp", {.src = {"other.cpp"}});
      expect(trg.kind == minibuild::Kind::program).toBe(true);
      expect(trg.src).toBe({"src/qvm.cpp", "src/other.cpp"});
    });
  });

  describe("minibuild.dynamic", [] {
    it("creates a dynamic library with the entry before the other sources", [] {
      minibuild::Target const trg = minibuild::dynamic("tmove.cpp", {.src = {"other.cpp"}});
      expect(trg.kind == minibuild::Kind::dynamic).toBe(true);
      expect(trg.src).toBe({"src/tmove.cpp", "src/other.cpp"});
    });
  });

  describe("minibuild.unit_test", [] {
    it("creates a unit test with the entry before the other sources", [] {
      minibuild::Target const trg = minibuild::unit_test("main.test.cpp", {.src = {"other.cpp"}});
      expect(trg.kind == minibuild::Kind::unit_test).toBe(true);
      expect(trg.src).toBe({"src/main.test.cpp", "src/other.cpp"});
    });
  });

  describe("Target.program_create", [] {
    it("creates a program", [] {
      expect(minibuild::Target::program_create("main.cpp", {}).kind == minibuild::Kind::program).toBe(true);
    });
  });

  describe("Target.object_create", [] {
    it("creates an object", [] {
      expect(minibuild::Target::object_create("main.cpp", {}).kind == minibuild::Kind::object).toBe(true);
    });
  });

  describe("Target.dynamic_create", [] {
    it("creates a dynamic library", [] {
      expect(minibuild::Target::dynamic_create("main.cpp", {}).kind == minibuild::Kind::dynamic).toBe(true);
    });
  });

  describe("Target.unit_test_create", [] {
    it("creates a unit test", [] {
      expect(minibuild::Target::unit_test_create("main.test.cpp", {}).kind == minibuild::Kind::unit_test).toBe(true);
    });
  });

  describe("Target.out_dir", [] {
    it("joins the bin folder and the sub folder", [] {
      minibuild::Config cfg;
      cfg.dir.sub = "sub";
      expect(minibuild::Target::program_create("main.cpp", {.cfg = cfg}).out_dir()).toBe("bin/sub");
    });
  });

  describe("Target.out_bin", [] {
    it("is the target name with the extension of its kind", [] {
      expect(minibuild::Target::dynamic_create("main.cpp", {.trg = "qvm"}).out_bin()).toBe("qvm.so");
    });
  });

  describe("Target.binary", [] {
    it("places the binary inside the bin folder", [] {
      expect(minibuild::Target::program_create("main.cpp", {.trg = "qvm"}).binary()).toBe("bin/qvm");
    });

    it("adds the extension of the target system", [] {
      expect(minibuild::Target::object_create("main.cpp", {}).binary()).toBe("bin/main.o");
    });

    it("places the binary inside the sub folder", [] {
      minibuild::Config cfg;
      cfg.dir.sub = "x86_64-linux-gnu";
      expect(minibuild::Target::program_create("main.cpp", {.trg = "qvm", .cfg = cfg}).binary()).toBe("bin/x86_64-linux-gnu/qvm");
    });
  });

  describe("Target.object_path", [] {
    it("places the object of a source inside the cache folder of the target", [] {
      minibuild::Target const trg = minibuild::Target::program_create("qvm/main.cpp", {.trg = "qvm"});
      expect(trg.object_path("src/qvm/main.cpp")).toBe("bin/.cache/minibuild/qvm/src/qvm/main.cpp.o");
    });

    it("is the binary of an object target", [] {
      minibuild::Target const trg = minibuild::Target::object_create("main.cpp", {});
      expect(trg.object_path("src/main.cpp")).toBe("bin/main.o");
    });
  });

  describe("Target.object_command", [] {
    it("compiles one source into its object with its both and compile flags and a dependency file", [] {
      minibuild::Target const trg = minibuild::Target::program_create("main.cpp", {.trg = "qvm", .flags = minibuild::Flags({.both = {"-pthread"}, .compile = {"-O2", "-fno-rtti"}, .link = {"-lLLVM"}})});
      expect(trg.object_command("src/main.cpp").parts).toBe({
        "clang++", "-I", "bin/.lib", "-pthread", "-O2", "-fno-rtti", "-MD", "-MF", "bin/.cache/minibuild/qvm/src/main.cpp.o.d", "-c", "src/main.cpp", "-o", "bin/.cache/minibuild/qvm/src/main.cpp.o",
      });
    });

    it("compiles with the flags of its language when no flags are given", [] {
      minibuild::Target const trg = minibuild::Target::program_create("main.cpp", {.trg = "qvm"});
      std::vector<std::string> expected = {"clang++", "-I", "bin/.lib"};
      std::vector<std::string> const defaults = minibuild::Flags::defaults(minibuild::Language::cpp);
      expected.insert(expected.end(), defaults.begin(), defaults.end());
      expected.insert(expected.end(), {"-MD", "-MF", "bin/.cache/minibuild/qvm/src/main.cpp.o.d", "-c", "src/main.cpp", "-o", "bin/.cache/minibuild/qvm/src/main.cpp.o"});
      expect(trg.object_command("src/main.cpp").parts).toBe(expected);
    });

    it("compiles the sources of a dynamic library as position independent code", [] {
      minibuild::Target const trg = minibuild::Target::dynamic_create("main.cpp", {.trg = "tmove", .flags = minibuild::Flags({.compile = {"-O2"}})});
      expect(trg.object_command("src/main.cpp").parts).toBe({
        "clang++", "-I", "bin/.lib", "-fPIC", "-O2", "-MD", "-MF", "bin/.cache/minibuild/tmove/src/main.cpp.o.d", "-c", "src/main.cpp", "-o", "bin/.cache/minibuild/tmove/src/main.cpp.o",
      });
    });

    it("adds the source folder of every dependency to the include paths", [] {
      minibuild::Target const trg = minibuild::Target::program_create("main.cpp", {
        .trg   = "qvm",
        .flags = minibuild::Flags(),
        .deps  = {minibuild::Dependency::create("one", "url_one", {}), minibuild::Dependency::create("two", "url_two", {.src = "include"})},
      });
      expect(trg.object_command("src/main.cpp").parts).toBe({
        "clang++", "-I", "bin/.lib", "-I", "bin/.lib/one/src", "-I", "bin/.lib/two/include", "-MD", "-MF", "bin/.cache/minibuild/qvm/src/main.cpp.o.d", "-c", "src/main.cpp", "-o", "bin/.cache/minibuild/qvm/src/main.cpp.o",
      });
    });

    it("compiles c sources with clang", [] {
      expect(minibuild::Target::program_create("main.c", {.flags = minibuild::Flags()}).object_command("src/main.c").parts.at(0)).toBe("clang");
    });

    it("adds the target triple and the sysroot when cross compiling", [] {
      minibuild::System sys;
      sys.triple  = "x86_64-pc-windows-msvc";
      sys.sysroot = "bin/.sysroot/windows";
      std::vector<std::string> const parts = minibuild::Target::program_create("main.cpp", {.flags = minibuild::Flags(), .system = sys}).object_command("src/main.cpp").parts;
      expect(parts.at(1)).toBe("--target=x86_64-pc-windows-msvc");
      expect(parts.at(2)).toBe("--sysroot=bin/.sysroot/windows");
    });
  });

  describe("Target.link_command", [] {
    it("links the objects into the binary with lld and the both and link flags", [] {
      minibuild::Target const trg = minibuild::Target::program_create("main.cpp", {.trg = "qvm", .flags = minibuild::Flags({.both = {"-pthread"}, .compile = {"-O2", "-fno-rtti"}, .link = {"-lLLVM"}})});
      expect(trg.link_command({"a.o", "b.o"}).parts).toBe({"clang++", "-fuse-ld=lld", "-pthread", "a.o", "b.o", "-lLLVM", "-o", "bin/qvm"});
    });

    it("adds -shared for a dynamic library", [] {
      expect(minibuild::Target::dynamic_create("main.cpp", {.flags = minibuild::Flags()}).link_command({"a.o"}).parts).toBe({"clang++", "-shared", "-fuse-ld=lld", "a.o", "-o", "bin/main.so"});
    });

    it("adds the target triple and the sysroot when cross compiling", [] {
      minibuild::System sys;
      sys.triple  = "x86_64-pc-windows-msvc";
      sys.sysroot = "bin/.sysroot/windows";
      expect(minibuild::Target::program_create("main.cpp", {.flags = minibuild::Flags(), .system = sys}).link_command({"a.o"}).parts).toBe({
        "clang++", "--target=x86_64-pc-windows-msvc", "--sysroot=bin/.sysroot/windows", "-fuse-ld=lld", "a.o", "-o", "bin/main.exe",
      });
    });
  });

  describe("Target.message_build", [] {
    it("names the kind and the target", [] {
      expect(minibuild::Target::program_create("main.cpp", {.trg = "qvm"}).message_build()).toBe("Building Program: qvm ...");
    });

    it("names the triple when cross compiling", [] {
      minibuild::System sys;
      sys.triple = "x86_64-pc-windows-msvc";
      expect(minibuild::Target::program_create("main.cpp", {.trg = "qvm", .system = sys}).message_build()).toBe("Cross compiling Program for x86_64-pc-windows-msvc: qvm ...");
    });
  });

  describe("Target.message_run", [] {
    it("names the kind and the binary", [] {
      expect(minibuild::Target::unit_test_create("path.test.cpp", {.trg = "path"}).message_run()).toBe("Running unit_test binary: bin/path ...");
    });
  });

  describe("Target.paths_create", [] {
    it("creates the lib folder and the output folder", [] {
      minibuild::Config cfg = config_create("bin/.tests/target_paths_create");
      cfg.dir.lib = "bin/.tests/target_paths_create/bin/.lib";
      cfg.dir.sub = "sub";
      minibuild::Target::program_create("main.cpp", {.cfg = cfg}).paths_create();
      expect(std::filesystem::exists("bin/.tests/target_paths_create/bin/.lib")).toBe(true);
      expect(std::filesystem::exists("bin/.tests/target_paths_create/bin/sub")).toBe(true);
    });
  });

  describe("Target.build", [] {
    it("builds a program that runs", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_build");
      file_write("bin/.tests/target_build/src/main.cpp", "int value_get();\nint main() { return value_get(); }\n");
      file_write("bin/.tests/target_build/src/value.cpp", "int value_get();\nint value_get() { return 0; }\n");
      minibuild::Target trg = minibuild::Target::program_create("main.cpp", {.trg = "program", .src = {"value.cpp"}, .cfg = cfg, .flags = minibuild::Flags()});
      trg.build();
      bool failed = false;
      try {
        trg.run();
      } catch (std::runtime_error const&) {
        failed = true;
      }
      expect(failed).toBe(false);
    });

    it("places a cross compiled binary inside a folder named after its triple", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_build_cross");
      file_write("bin/.tests/target_build_cross/src/main.c", "int main(void) { return 0; }\n");
      minibuild::System sys;
      sys.triple = "wasm32-unknown-unknown";
      minibuild::Target trg = minibuild::Target::program_create("main.c", {
        .cfg = cfg, .flags = minibuild::Flags({.link = {"-nostdlib", "-Wl,--no-entry", "-Wl,--export-all"}}), .system = sys,
      });
      trg.build();
      expect(trg.binary()).toBe("bin/.tests/target_build_cross/bin/wasm32-unknown-unknown/main");
      expect(std::filesystem::exists(trg.binary())).toBe(true);
    });

    it("builds an object target into its binary", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_build_object");
      file_write("bin/.tests/target_build_object/src/value.c", "int value_get(void);\nint value_get(void) { return 0; }\n");
      minibuild::Target trg = minibuild::Target::object_create("value.c", {.cfg = cfg, .flags = minibuild::Flags()});
      trg.build();
      expect(std::filesystem::exists("bin/.tests/target_build_object/bin/value.o")).toBe(true);
    });

    it("builds a dynamic library into its binary", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_build_dynamic");
      file_write("bin/.tests/target_build_dynamic/src/value.c", "int value_get(void);\nint value_get(void) { return 0; }\nstatic int value_data = 0;\nint* value_data_get(void);\nint* value_data_get(void) { return &value_data; }\n");
      minibuild::Target trg = minibuild::dynamic("value.c", {.cfg = cfg, .flags = minibuild::Flags()});
      trg.build();
      expect(std::filesystem::exists("bin/.tests/target_build_dynamic/bin/value.so")).toBe(true);
    });

    it("downloads its dependencies and compiles with their headers", [] {
      std::string const remote = "bin/.tests/target_build_deps_remote";
      std::filesystem::remove_all(remote);
      file_write(remote + "/src/value.h", "#define VALUE 0\n");
      minibuild::Command({"git", "init", "-q", remote}).run();
      minibuild::Command({"git", "-C", remote, "add", "."}).run();
      minibuild::Command({"git", "-C", remote, "-c", "user.name=minibuild", "-c", "user.email=minibuild@localhost", "-c", "commit.gpgsign=false", "commit", "-q", "-m", "init"}).run();
      minibuild::Config cfg = config_create("bin/.tests/target_build_deps");
      cfg.dir.lib = "bin/.tests/target_build_deps/lib";
      file_write("bin/.tests/target_build_deps/src/main.c", "#include <value.h>\nint main(void) { return VALUE; }\n");
      minibuild::Target trg = minibuild::Target::program_create("main.c", {
        .cfg   = cfg,
        .flags = minibuild::Flags(),
        .deps  = {minibuild::Dependency::create("value", std::filesystem::absolute(remote).string(), {})},
      });
      trg.build();
      expect(std::filesystem::exists("bin/.tests/target_build_deps/lib/value/src/value.h")).toBe(true);
      bool failed = false;
      try {
        trg.run();
      } catch (std::runtime_error const&) {
        failed = true;
      }
      expect(failed).toBe(false);
    });

    it("compiles and links nothing when nothing changed", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_build_cached");
      file_write("bin/.tests/target_build_cached/src/main.c", "int main(void) { return 0; }\n");
      minibuild::Target first = minibuild::Target::program_create("main.c", {.cfg = cfg, .flags = minibuild::Flags()});
      first.build();
      std::string const object = first.object_path("bin/.tests/target_build_cached/src/main.c");
      file_age("bin/.tests/target_build_cached/src/main.c", 20);
      file_age(object, 10);
      file_age(first.binary(), 10);
      std::filesystem::file_time_type const object_time = file_time(object);
      std::filesystem::file_time_type const binary_time = file_time(first.binary());
      minibuild::Target second = minibuild::Target::program_create("main.c", {.cfg = cfg, .flags = minibuild::Flags()});
      second.build();
      expect(file_time(object) == object_time).toBe(true);
      expect(file_time(second.binary()) == binary_time).toBe(true);
    });

    it("recompiles a source when a header it includes changed", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_build_header");
      file_write("bin/.tests/target_build_header/src/value.h", "#define VALUE 0\n");
      file_write("bin/.tests/target_build_header/src/main.c", "#include \"value.h\"\nint main(void) { return VALUE; }\n");
      minibuild::Target first = minibuild::Target::program_create("main.c", {.cfg = cfg, .flags = minibuild::Flags()});
      first.build();
      std::string const object = first.object_path("bin/.tests/target_build_header/src/main.c");
      file_age(object, 10);
      std::filesystem::file_time_type const object_time = file_time(object);
      file_write("bin/.tests/target_build_header/src/value.h", "#define VALUE 3\n");
      minibuild::Target second = minibuild::Target::program_create("main.c", {.cfg = cfg, .flags = minibuild::Flags()});
      second.build();
      expect(file_time(object) != object_time).toBe(true);
      std::string message;
      try {
        second.run();
      } catch (std::runtime_error const& error) {
        message = error.what();
      }
      expect(message.find("exit code 3") != std::string::npos).toBe(true);
    });

    it("recompiles a source when its flags changed", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_build_flags");
      file_write("bin/.tests/target_build_flags/src/main.c", "int main(void) { return 0; }\n");
      minibuild::Target first = minibuild::Target::program_create("main.c", {.cfg = cfg, .flags = minibuild::Flags()});
      first.build();
      std::string const object = first.object_path("bin/.tests/target_build_flags/src/main.c");
      file_age(object, 10);
      std::filesystem::file_time_type const object_time = file_time(object);
      minibuild::Target second = minibuild::Target::program_create("main.c", {.cfg = cfg, .flags = minibuild::Flags({.compile = {"-O1"}})});
      second.build();
      expect(file_time(object) != object_time).toBe(true);
    });
  });

  describe("Target.run", [] {
    it("throws when the program fails", [] {
      minibuild::Config const cfg = config_create("bin/.tests/target_run_failure");
      file_write("bin/.tests/target_run_failure/src/main.c", "int main(void) { return 7; }\n");
      minibuild::Target trg = minibuild::Target::program_create("main.c", {.cfg = cfg, .flags = minibuild::Flags()});
      trg.build();
      std::string message;
      try {
        trg.run();
      } catch (std::runtime_error const& error) {
        message = error.what();
      }
      expect(message.find("exit code 7") != std::string::npos).toBe(true);
    });
  });
}
