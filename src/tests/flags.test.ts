//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
import { describe, it, expect } from "bun:test"
import { flags_c, flags_cpp, flags_defaults, flags_safety } from "../minibuild"

describe("flags_defaults", () => {
  it("returns the c++ standard, the c++ warnings and the safety flags for cpp", () => {
    expect(flags_defaults("cpp")).toEqual([...flags_cpp.std, ...flags_cpp.all, ...flags_safety])
  })

  it("returns the c standard, the c warnings and the safety flags for c", () => {
    expect(flags_defaults("c")).toEqual([...flags_c.std, ...flags_c.all, ...flags_safety])
  })
})

describe("flags_safety", () => {
  it("traps on undefined behavior without a sanitizer runtime", () => {
    expect(flags_safety).toEqual(["-fsanitize=undefined", "-fsanitize-trap=undefined"])
  })
})
