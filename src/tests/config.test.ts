//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
import { describe, it, expect } from "bun:test"
import { config_create } from "../minibuild"

describe("config_create", () => {
  it("uses the default folders", () => {
    expect(config_create().dir).toEqual({
      src: "./src",
      bin: "./bin",
      lib: "./bin/.lib",
      sub: "",
    })
  })
})
