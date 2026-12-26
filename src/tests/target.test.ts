//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
import { describe, it, expect } from "bun:test"
import { mkdirSync, rmSync, writeFileSync } from "node:fs"
import {
  config_create,
  flags_defaults,
  target_binary,
  target_build,
  target_command_create,
  target_create,
  target_create_withEntry,
  target_dynamic_create,
  target_object_create,
  target_out_bin,
  target_out_dir,
  target_paths_create,
  target_program_create,
  target_run,
} from "../minibuild"
import { existsSync } from "node:fs"

describe("target_create_withEntry", () => {
  it("puts the entry before the other sources", () => {
    expect(target_create_withEntry("program", "main.cpp", { src: ["other.cpp"] }).src).toEqual(["src/main.cpp", "src/other.cpp"])
  })

  it("names the target after the entry", () => {
    expect(target_create_withEntry("program", "qvm.cpp", { src: ["other.cpp"] }).trg).toBe("qvm")
  })
})

describe("target_out_dir", () => {
  it("joins the bin folder and the sub folder", () => {
    const cfg = config_create()
    cfg.dir.sub = "sub"
    expect(target_out_dir(target_program_create("main.cpp", { cfg }))).toBe("bin/sub")
  })
})

describe("target_out_bin", () => {
  it("is the target name with the extension of its kind", () => {
    expect(target_out_bin(target_dynamic_create("main.cpp", { trg: "qvm" }))).toBe("qvm.so")
  })
})

describe("target_paths_create", () => {
  it("creates the lib folder and the output folder", () => {
    const root = "bin/tmp/target_paths_create"
    rmSync(root, { recursive: true, force: true })
    const cfg = config_create()
    cfg.dir.bin = `${root}/bin`
    cfg.dir.lib = `${root}/bin/.lib`
    cfg.dir.sub = "sub"
    target_paths_create(target_program_create("main.cpp", { cfg }))
    expect(existsSync(`${root}/bin/.lib`)).toBe(true)
    expect(existsSync(`${root}/bin/sub`)).toBe(true)
  })
})

describe("target_create", () => {
  it("throws when no source is given", () => {
    expect(() => target_create("program", {})).toThrow("source")
  })

  it("names the target after its first source when no name is given", () => {
    expect(target_create("program", { src: ["qvm/main.cpp"] }).trg).toBe("main")
  })

  it("uses the given name", () => {
    expect(target_create("program", { trg: "qvm", src: ["qvm/main.cpp"] }).trg).toBe("qvm")
  })

  it("places every source inside the src folder", () => {
    expect(target_create("program", { src: ["qvm/main.cpp", "qvm/emit.cpp"] }).src).toEqual(["src/qvm/main.cpp", "src/qvm/emit.cpp"])
  })

  it("does not add the same source twice", () => {
    expect(target_create("program", { src: ["main.cpp", "main.cpp"] }).src).toEqual(["src/main.cpp"])
  })

  it("identifies the language from its sources", () => {
    expect(target_create("program", { src: ["main.c"] }).lang).toBe("c")
  })

  it("uses the default flags of its language when no flags are given", () => {
    expect(target_create("program", { src: ["main.cpp"] }).flags).toEqual(flags_defaults("cpp"))
  })

  it("uses the given flags instead of the defaults", () => {
    expect(target_create("program", { src: ["main.cpp"], flags: ["-O2"] }).flags).toEqual(["-O2"])
  })
})

describe("target_program_create", () => {
  it("creates a program with the entry as its first source", () => {
    const trg = target_program_create("main.cpp", { src: ["other.cpp"] })
    expect(trg.kind).toBe("program")
    expect(trg.src).toEqual(["src/main.cpp", "src/other.cpp"])
  })
})

describe("target_object_create", () => {
  it("creates an object from the entry", () => {
    expect(target_object_create("main.cpp", {}).kind).toBe("object")
  })
})

describe("target_dynamic_create", () => {
  it("creates a dynamic library from the entry", () => {
    expect(target_dynamic_create("main.cpp", {}).kind).toBe("dynamic")
  })
})

describe("target_binary", () => {
  it("places the binary inside the bin folder", () => {
    expect(target_binary(target_program_create("main.cpp", { trg: "qvm" }))).toBe("bin/qvm")
  })

  it("adds the extension of the target system", () => {
    expect(target_binary(target_object_create("main.cpp", {}))).toBe("bin/main.o")
  })

  it("places the binary inside the sub folder", () => {
    const cfg = config_create()
    cfg.dir.sub = "x86_64-linux-gnu"
    expect(target_binary(target_program_create("main.cpp", { trg: "qvm", cfg }))).toBe("bin/x86_64-linux-gnu/qvm")
  })
})

describe("target_command_create", () => {
  it("compiles a cpp program with clang++, its flags, its sources and its output", () => {
    const trg = target_program_create("main.cpp", { trg: "qvm", src: ["emit.cpp"], flags: ["-O2"] })
    expect(target_command_create(trg).parts).toEqual([
      "clang++", "-fuse-ld=lld", "-I", "bin/.lib", "-O2", "src/main.cpp", "src/emit.cpp", "-o", "bin/qvm",
    ])
  })

  it("compiles a c program with clang", () => {
    expect(target_command_create(target_program_create("main.c", { flags: [] })).parts[0]).toBe("clang")
  })

  it("adds -c for an object and does not link", () => {
    expect(target_command_create(target_object_create("main.cpp", { flags: [] })).parts).toEqual([
      "clang++", "-I", "bin/.lib", "-c", "src/main.cpp", "-o", "bin/main.o",
    ])
  })

  it("adds -shared for a dynamic library", () => {
    expect(target_command_create(target_dynamic_create("main.cpp", { flags: [] })).parts).toEqual([
      "clang++", "-shared", "-fuse-ld=lld", "-I", "bin/.lib", "src/main.cpp", "-o", "bin/main.so",
    ])
  })

  it("adds the target triple and the sysroot when cross compiling", () => {
    const system = { triple: "x86_64-pc-windows-msvc", sysroot: "bin/.sysroot/windows" }
    expect(target_command_create(target_program_create("main.cpp", { flags: [], system })).parts).toEqual([
      "clang++", "--target=x86_64-pc-windows-msvc", "--sysroot=bin/.sysroot/windows", "-fuse-ld=lld", "-I", "bin/.lib", "src/main.cpp", "-o", "bin/main.exe",
    ])
  })

  it("adds the user args after the flags", () => {
    expect(target_command_create(target_program_create("main.cpp", { flags: ["-O2"], args: ["-lm"] })).parts).toEqual([
      "clang++", "-fuse-ld=lld", "-I", "bin/.lib", "-O2", "-lm", "src/main.cpp", "-o", "bin/main",
    ])
  })
})

describe("target_build", () => {
  it("builds a program that runs", () => {
    const root = "bin/tmp/target_build"
    rmSync(root, { recursive: true, force: true })
    mkdirSync(`${root}/src`, { recursive: true })
    writeFileSync(`${root}/src/main.cpp`, "int value_get();\nint main() { return value_get(); }\n")
    writeFileSync(`${root}/src/value.cpp`, "int value_get() { return 0; }\n")
    const cfg = config_create()
    cfg.dir.src = `${root}/src`
    cfg.dir.bin = `${root}/bin`
    const trg = target_program_create("main.cpp", { trg: "program", src: ["value.cpp"], cfg, flags: [] })
    target_build(trg)
    expect(() => { target_run(trg) }).not.toThrow()
  })

  it("places a cross compiled binary inside a folder named after its triple", () => {
    const root = "bin/tmp/target_build_cross"
    rmSync(root, { recursive: true, force: true })
    mkdirSync(`${root}/src`, { recursive: true })
    writeFileSync(`${root}/src/main.c`, "int main(void) { return 0; }\n")
    const cfg = config_create()
    cfg.dir.src = `${root}/src`
    cfg.dir.bin = `${root}/bin`
    const system = { triple: "wasm32-unknown-unknown", sysroot: null }
    const trg = target_program_create("main.c", { cfg, system, flags: [], args: ["-nostdlib", "-Wl,--no-entry", "-Wl,--export-all"] })
    target_build(trg)
    expect(target_binary(trg)).toBe(`${root}/bin/wasm32-unknown-unknown/main`)
  })
})

describe("target_run", () => {
  it("throws when the program fails", () => {
    const root = "bin/tmp/target_run_failure"
    rmSync(root, { recursive: true, force: true })
    mkdirSync(`${root}/src`, { recursive: true })
    writeFileSync(`${root}/src/main.c`, "int main(void) { return 7; }\n")
    const cfg = config_create()
    cfg.dir.src = `${root}/src`
    cfg.dir.bin = `${root}/bin`
    const trg = target_program_create("main.c", { cfg, flags: [] })
    target_build(trg)
    expect(() => { target_run(trg) }).toThrow("exit code 7")
  })
})
