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
  describe("Log.line", [] {
    it("prefixes the message with the minibuild tag", [] {
      expect(minibuild::Log::line("Done building.")).toBe("[minibuild] Done building.");
    });
  });
}
