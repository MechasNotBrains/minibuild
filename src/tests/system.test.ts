//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
import { describe, it, expect } from "bun:test"
import { system_cross, system_extension, system_flags, system_host, system_name } from "../minibuild"

describe("system_name", () => {
  it("is the triple of a cross system", () => {
    expect(system_name({ triple: "x86_64-pc-windows-msvc", sysroot: null })).toBe("x86_64-pc-windows-msvc")
  })

  it("is the platform of the host system", () => {
    expect(system_name(system_host())).toBe(process.platform)
  })
})

describe("system_host", () => {
  it("has no triple and no sysroot", () => {
    expect(system_host()).toEqual({ triple: null, sysroot: null })
  })
})

describe("system_cross", () => {
  it("is false for the host system", () => {
    expect(system_cross(system_host())).toBe(false)
  })

  it("is true when the system has a triple", () => {
    expect(system_cross({ triple: "x86_64-linux-gnu", sysroot: null })).toBe(true)
  })
})

describe("system_flags", () => {
  it("is empty for the host system", () => {
    expect(system_flags(system_host())).toEqual([])
  })

  it("passes the triple to clang", () => {
    expect(system_flags({ triple: "x86_64-linux-gnu", sysroot: null })).toEqual(["--target=x86_64-linux-gnu"])
  })

  it("passes the triple and the sysroot to clang", () => {
    expect(system_flags({ triple: "x86_64-linux-gnu", sysroot: "bin/.sysroot/x86_64-linux-gnu" })).toEqual([
      "--target=x86_64-linux-gnu", "--sysroot=bin/.sysroot/x86_64-linux-gnu",
    ])
  })
})

describe("system_extension", () => {
  it("uses no extension, .so and .o on linux", () => {
    const linux = { triple: "x86_64-linux-gnu", sysroot: null }
    expect(system_extension(linux, "program")).toBe("")
    expect(system_extension(linux, "dynamic")).toBe(".so")
    expect(system_extension(linux, "object")).toBe(".o")
  })

  it("uses .exe, .dll and .obj on windows", () => {
    const windows = { triple: "x86_64-pc-windows-msvc", sysroot: null }
    expect(system_extension(windows, "program")).toBe(".exe")
    expect(system_extension(windows, "dynamic")).toBe(".dll")
    expect(system_extension(windows, "object")).toBe(".obj")
  })

  it("uses no extension, .dylib and .o on macos", () => {
    const macos = { triple: "arm64-apple-macos11", sysroot: null }
    expect(system_extension(macos, "program")).toBe("")
    expect(system_extension(macos, "dynamic")).toBe(".dylib")
    expect(system_extension(macos, "object")).toBe(".o")
  })
})
