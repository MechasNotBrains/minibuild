//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <string>
#include <thread>
#include "../minibuild.hpp"

using unittest::describe;
using unittest::expect;
using unittest::it;

static minibuild::System system_create (std::string const& triple) {
  minibuild::System result;
  result.triple = triple;
  return result;
}

int main() {
  describe("System.host", [] {
    it("has no triple and no sysroot", [] {
      minibuild::System const host = minibuild::System::host();
      expect(host.triple.has_value()).toBe(false);
      expect(host.sysroot.has_value()).toBe(false);
    });
  });

  describe("System.cross", [] {
    it("is false for the host system", [] {
      expect(minibuild::System::host().cross()).toBe(false);
    });

    it("is true when the system has a triple", [] {
      expect(system_create("x86_64-linux-gnu").cross()).toBe(true);
    });
  });

  describe("System.flags", [] {
    it("is empty for the host system", [] {
      expect(minibuild::System::host().flags()).toBe({});
    });

    it("passes the triple to clang", [] {
      expect(system_create("x86_64-linux-gnu").flags()).toBe({"--target=x86_64-linux-gnu"});
    });

    it("passes the triple and the sysroot to clang", [] {
      minibuild::System sys = system_create("x86_64-linux-gnu");
      sys.sysroot = "bin/.sysroot/x86_64-linux-gnu";
      expect(sys.flags()).toBe({"--target=x86_64-linux-gnu", "--sysroot=bin/.sysroot/x86_64-linux-gnu"});
    });
  });

  describe("System.name", [] {
    it("is the triple of a cross system", [] {
      expect(system_create("x86_64-pc-windows-msvc").name()).toBe("x86_64-pc-windows-msvc");
    });

    it("is the operating system of the host", [] {
      expect(minibuild::System::host().name()).toBe("linux");
    });
  });

  describe("System.threads", [] {
    it("is the number of hardware threads of the host", [] {
      unsigned const hardware = std::thread::hardware_concurrency();
      if (hardware == 0) return;
      expect(minibuild::System::host().threads()).toBe(hardware);
    });

    it("is at least one", [] {
      expect(minibuild::System::host().threads() >= 1).toBe(true);
    });
  });

  describe("System.extension", [] {
    it("uses no extension, .so and .o on linux", [] {
      minibuild::System const linux_system = system_create("x86_64-linux-gnu");
      expect(linux_system.extension(minibuild::Kind::program)).toBe("");
      expect(linux_system.extension(minibuild::Kind::unit_test)).toBe("");
      expect(linux_system.extension(minibuild::Kind::dynamic)).toBe(".so");
      expect(linux_system.extension(minibuild::Kind::object)).toBe(".o");
    });

    it("uses .exe, .dll and .obj on windows", [] {
      minibuild::System const windows = system_create("x86_64-pc-windows-msvc");
      expect(windows.extension(minibuild::Kind::program)).toBe(".exe");
      expect(windows.extension(minibuild::Kind::unit_test)).toBe(".exe");
      expect(windows.extension(minibuild::Kind::dynamic)).toBe(".dll");
      expect(windows.extension(minibuild::Kind::object)).toBe(".obj");
    });

    it("uses no extension, .dylib and .o on macos", [] {
      minibuild::System const macos = system_create("arm64-apple-macos11");
      expect(macos.extension(minibuild::Kind::program)).toBe("");
      expect(macos.extension(minibuild::Kind::dynamic)).toBe(".dylib");
      expect(macos.extension(minibuild::Kind::object)).toBe(".o");
    });
  });
}
