//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <stdexcept>
#include <string>
#include "../minibuild.hpp"

using unittest::describe;
using unittest::expect;
using unittest::it;

int main() {
  describe("Languages.identify", [] {
    it("identifies cpp from .cpp, .cc and .cxx sources", [] {
      expect(minibuild::Languages::identify({"main.cpp"}) == minibuild::Language::cpp).toBe(true);
      expect(minibuild::Languages::identify({"main.cc"}) == minibuild::Language::cpp).toBe(true);
      expect(minibuild::Languages::identify({"main.cxx"}) == minibuild::Language::cpp).toBe(true);
    });

    it("identifies c from .c sources", [] {
      expect(minibuild::Languages::identify({"main.c", "other.c"}) == minibuild::Language::c).toBe(true);
    });

    it("identifies the language of a source with several dots from its last part", [] {
      expect(minibuild::Languages::identify({"codegen.test.cpp"}) == minibuild::Language::cpp).toBe(true);
      expect(minibuild::Languages::identify({"codegen.test.c"}) == minibuild::Language::c).toBe(true);
    });

    it("identifies cpp when any source is cpp", [] {
      expect(minibuild::Languages::identify({"main.c", "other.cpp"}) == minibuild::Language::cpp).toBe(true);
    });

    it("throws for sources with no known extension", [] {
      std::string message;
      try {
        static_cast<void>(minibuild::Languages::identify({"main.txt"}));
      } catch (std::runtime_error const& error) {
        message = error.what();
      }
      expect(message.find("main.txt") != std::string::npos).toBe(true);
    });

    it("throws for an empty source list", [] {
      bool failed = false;
      try {
        static_cast<void>(minibuild::Languages::identify({}));
      } catch (std::runtime_error const&) {
        failed = true;
      }
      expect(failed).toBe(true);
    });
  });
}
