//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
import { describe, it, expect } from "bun:test"
import { command_add, command_add_many, command_create, command_run } from "../minibuild"

describe("command_create", () => {
  it("creates an empty command when no parts are given", () => {
    expect(command_create().parts).toEqual([])
  })

  it("creates a command with the given parts", () => {
    expect(command_create(["clang", "-c"]).parts).toEqual(["clang", "-c"])
  })
})

describe("command_add", () => {
  it("appends one part at the end of the command", () => {
    const cmd = command_create(["clang"])
    command_add(cmd, "-c")
    expect(cmd.parts).toEqual(["clang", "-c"])
  })
})

describe("command_add_many", () => {
  it("appends every part in order at the end of the command", () => {
    const cmd = command_create(["clang"])
    command_add_many(cmd, ["-c", "main.c"])
    expect(cmd.parts).toEqual(["clang", "-c", "main.c"])
  })
})

describe("command_run", () => {
  it("returns when the command exits with code 0", () => {
    expect(() => { command_run(command_create([process.execPath, "-e", ""])) }).not.toThrow()
  })

  it("throws with the exit code when the command fails", () => {
    expect(() => { command_run(command_create([process.execPath, "-e", "process.exit(3)"])) }).toThrow("exit code 3")
  })

  it("throws for an empty command", () => {
    expect(() => { command_run(command_create()) }).toThrow("cannot run an empty command")
  })

  it("throws when the program cannot be started", () => {
    expect(() => { command_run(command_create(["minibuild_program_that_does_not_exist"])) }).toThrow("cannot start minibuild_program_that_does_not_exist")
  })

  it("throws with the signal when the command is killed", () => {
    expect(() => { command_run(command_create([process.execPath, "-e", "process.kill(process.pid, 'SIGKILL')"])) }).toThrow("signal SIGKILL")
  })
})
