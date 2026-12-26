//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <string>
#include <vector>
#include "../minibuild.hpp"

using unittest::describe;
using unittest::expect;
using unittest::it;

static std::vector<std::string> flags_join (std::vector<std::vector<std::string>> const& lists) {
  std::vector<std::string> result;
  for (auto const& list : lists) result.insert(result.end(), list.begin(), list.end());
  return result;
}

int main() {
  describe("Flags", [] {
    it("keeps the given flags of each phase", [] {
      minibuild::Flags const flags({.both = {"-pthread"}, .compile = {"-fno-rtti"}, .link = {"-lLLVM"}});
      expect(flags.both).toBe({"-pthread"});
      expect(flags.compile).toBe({"-fno-rtti"});
      expect(flags.link).toBe({"-lLLVM"});
    });

    it("is empty when no flags are given", [] {
      minibuild::Flags const flags;
      expect(flags.both).toBe({});
      expect(flags.compile).toBe({});
      expect(flags.link).toBe({});
    });
  });

  describe("Flags.merge", [] {
    it("adds the given flags after the flags of each phase", [] {
      minibuild::Flags const flags({.both = {"-pthread"}, .compile = {"-fno-rtti"}, .link = {"-lLLVM"}});
      minibuild::Flags const merged = flags.merge({.both = {"-g"}, .compile = {"-isystem", "bin/.lib/minitest/src"}, .link = {"-lm"}});
      expect(merged.both).toBe({"-pthread", "-g"});
      expect(merged.compile).toBe({"-fno-rtti", "-isystem", "bin/.lib/minitest/src"});
      expect(merged.link).toBe({"-lLLVM", "-lm"});
    });

    it("does not change the flags it merges into", [] {
      minibuild::Flags const flags({.compile = {"-fno-rtti"}});
      static_cast<void>(flags.merge({.compile = {"-g"}}));
      expect(flags.compile).toBe({"-fno-rtti"});
    });
  });

  describe("Flags.defaults", [] {
    it("returns the c++ standard, the c++ warnings and the safety flags for cpp", [] {
      expect(minibuild::Flags::defaults(minibuild::Language::cpp)).toBe(flags_join({
        minibuild::Flags::cpp_std(), minibuild::Flags::cpp_all(), minibuild::Flags::safety(),
      }));
    });

    it("returns the c standard, the c warnings and the safety flags for c", [] {
      expect(minibuild::Flags::defaults(minibuild::Language::c)).toBe(flags_join({
        minibuild::Flags::c_std(), minibuild::Flags::c_all(), minibuild::Flags::safety(),
      }));
    });
  });

  describe("Flags.safety", [] {
    it("traps on undefined behavior without a sanitizer runtime", [] {
      expect(minibuild::Flags::safety()).toBe({"-fsanitize=undefined", "-fsanitize-trap=undefined"});
    });
  });

  describe("Flags.cpp_std", [] {
    it("uses c++23", [] {
      expect(minibuild::Flags::cpp_std()).toBe({"-std=c++23"});
    });
  });

  describe("Flags.c_std", [] {
    it("uses c23", [] {
      expect(minibuild::Flags::c_std()).toBe({"-std=c23"});
    });
  });

  describe("Flags.cpp_all", [] {
    it("turns every warning into an error", [] {
      std::vector<std::string> const all = minibuild::Flags::cpp_all();
      expect(all.at(0)).toBe("-Weverything");
      expect(all.at(1)).toBe("-Werror");
    });
  });

  describe("Flags.compat", [] {
    it("silences the c++98 compatibility warnings", [] {
      std::vector<std::string> const silenced = minibuild::Flags::compat();
      expect(silenced.front()).toBe("-Wno-c++98-c++11-c++14-c++17-compat");
      expect(silenced.back()).toBe("-Wno-c++98-compat-unnamed-type-template-args");
    });
  });

  describe("Flags.c_all", [] {
    it("turns every warning into an error", [] {
      std::vector<std::string> const all = minibuild::Flags::c_all();
      expect(all.at(0)).toBe("-Weverything");
      expect(all.at(1)).toBe("-Werror");
    });
  });
}
