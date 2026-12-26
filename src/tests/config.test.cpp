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
  describe("Config", [] {
    it("uses ./src as the source folder", [] {
      expect(minibuild::Config().dir.src).toBe("./src");
    });

    it("uses ./bin as the binary folder", [] {
      expect(minibuild::Config().dir.bin).toBe("./bin");
    });

    it("uses ./bin/.lib as the library folder", [] {
      expect(minibuild::Config().dir.lib).toBe("./bin/.lib");
    });

    it("uses ./bin/.cache as the cache folder", [] {
      expect(minibuild::Config().dir.cache).toBe("./bin/.cache");
    });

    it("uses no sub folder", [] {
      expect(minibuild::Config().dir.sub).toBe("");
    });
  });
}
