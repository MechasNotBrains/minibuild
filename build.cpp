//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include "./src/minibuild.hpp"


//______________________________________
// @section Builder: Entry Point
//____________________________
int main () {
  // Configuration
  minibuild::Config cfg;
  cfg.dir.bin = "./bin/.tests";
  minibuild::Flags const flags = minibuild::Flags({.compile = minibuild::Flags::defaults(minibuild::Language::cpp)}).merge({.compile = {"-isystem", "bin/.lib/minitest/src"}});
  //__________________
  // Unit Tests
  for (std::string const& file : minibuild::Path::glob("tests", ".cpp", {.cwd= cfg.dir.src})) {
    minibuild::Target test = minibuild::unit_test(file, {
      .trg   = minibuild::Path::name(file),
      .cfg   = cfg,
      .flags = flags,
    });
    test.build();
    test.run();
  }
  return 0;
}

