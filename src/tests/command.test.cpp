//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#include <minitest.hpp>
#include <stdexcept>
#include <string>
#include <vector>
#include "../minibuild.hpp"

using unittest::describe;
using unittest::expect;
using unittest::it;

int main() {
  describe("Command", [] {
    it("creates an empty command when no parts are given", [] {
      expect(minibuild::Command().parts).toBe({});
    });

    it("creates a command with the given parts", [] {
      expect(minibuild::Command({"clang", "-c"}).parts).toBe({"clang", "-c"});
    });
  });

  describe("Command.add", [] {
    it("appends one part at the end of the command", [] {
      minibuild::Command cmd({"clang"});
      cmd.add("-c");
      expect(cmd.parts).toBe({"clang", "-c"});
    });
  });

  describe("Command.add_many", [] {
    it("appends every part in order at the end of the command", [] {
      minibuild::Command cmd({"clang"});
      cmd.add_many({"-c", "main.c"});
      expect(cmd.parts).toBe({"clang", "-c", "main.c"});
    });
  });

  describe("Command.text", [] {
    it("joins the parts with spaces", [] {
      expect(minibuild::Command({"clang", "-c", "main.c"}).text()).toBe("clang -c main.c");
    });

    it("is empty for an empty command", [] {
      expect(minibuild::Command().text()).toBe("");
    });
  });

  describe("Command.run", [] {
    it("returns when the command exits with code 0", [] {
      bool failed = false;
      try {
        minibuild::Command({"sh", "-c", "exit 0"}).run();
      } catch (std::runtime_error const&) {
        failed = true;
      }
      expect(failed).toBe(false);
    });

    it("throws with the exit code when the command fails", [] {
      std::string message;
      try {
        minibuild::Command({"sh", "-c", "exit 3"}).run();
      } catch (std::runtime_error const& error) {
        message = error.what();
      }
      expect(message.find("exit code 3") != std::string::npos).toBe(true);
    });

    it("throws when the program does not exist", [] {
      bool failed = false;
      try {
        minibuild::Command({"minibuild_program_that_does_not_exist"}).run();
      } catch (std::runtime_error const&) {
        failed = true;
      }
      expect(failed).toBe(true);
    });
  });
}
