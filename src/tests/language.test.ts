//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
import { describe, it, expect } from "bun:test"
import { language_identify } from "../minibuild"

describe("language_identify", () => {
  it("identifies cpp from .cpp, .cc and .cxx sources", () => {
    expect(language_identify(["main.cpp"])).toBe("cpp")
    expect(language_identify(["main.cc"])).toBe("cpp")
    expect(language_identify(["main.cxx"])).toBe("cpp")
  })

  it("identifies c from .c sources", () => {
    expect(language_identify(["main.c", "other.c"])).toBe("c")
  })

  it("identifies cpp when any source is cpp", () => {
    expect(language_identify(["main.c", "other.cpp"])).toBe("cpp")
  })

  it("throws for sources with no known extension", () => {
    expect(() => language_identify(["main.txt"])).toThrow("main.txt")
  })
})
