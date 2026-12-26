//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <string>
#include "../minibuild.hpp"

using unittest::describe;
using unittest::expect;
using unittest::it;

int main() {
  describe("Kinds.name", [] {
    it("names every kind of target", [] {
      expect(minibuild::Kinds::name(minibuild::Kind::program)).toBe("Program");
      expect(minibuild::Kinds::name(minibuild::Kind::object)).toBe("Object");
      expect(minibuild::Kinds::name(minibuild::Kind::dynamic)).toBe("DynamicLibrary");
      expect(minibuild::Kinds::name(minibuild::Kind::unit_test)).toBe("UnitTest");
    });
  });

  describe("Kinds.tag", [] {
    it("is the lowercase name of every kind of target", [] {
      expect(minibuild::Kinds::tag(minibuild::Kind::program)).toBe("program");
      expect(minibuild::Kinds::tag(minibuild::Kind::object)).toBe("object");
      expect(minibuild::Kinds::tag(minibuild::Kind::dynamic)).toBe("dynamic");
      expect(minibuild::Kinds::tag(minibuild::Kind::unit_test)).toBe("unit_test");
    });
  });
}
