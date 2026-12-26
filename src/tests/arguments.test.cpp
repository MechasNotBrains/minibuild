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

int main() {
  describe("Arguments", [] {
    it("keeps every argument after the program name", [] {
      std::vector<char const*> const argv = {"./bin/build", "test", "verbose"};
      int const argc = static_cast<int>(argv.size());
      expect(minibuild::Arguments(argc, argv.data()).list).toBe({"test", "verbose"});
    });

    it("is empty when only the program name is given", [] {
      std::vector<char const*> const argv = {"./bin/build"};
      int const argc = static_cast<int>(argv.size());
      expect(minibuild::Arguments(argc, argv.data()).list).toBe({});
    });
  });

  describe("Arguments.contains", [] {
    it("is true for a given argument", [] {
      std::vector<char const*> const argv = {"./bin/build", "verbose", "test"};
      int const argc = static_cast<int>(argv.size());
      expect(minibuild::Arguments(argc, argv.data()).contains("test")).toBe(true);
    });

    it("is false for an argument that was not given", [] {
      std::vector<char const*> const argv = {"./bin/build", "verbose"};
      int const argc = static_cast<int>(argv.size());
      expect(minibuild::Arguments(argc, argv.data()).contains("test")).toBe(false);
    });

    it("does not match the program name", [] {
      std::vector<char const*> const argv = {"test"};
      int const argc = static_cast<int>(argv.size());
      expect(minibuild::Arguments(argc, argv.data()).contains("test")).toBe(false);
    });
  });
}
