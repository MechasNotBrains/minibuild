//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
// @deps std
import * as fs from "node:fs"
import * as path from "node:path"
import * as os from "node:child_process"


//______________________________________
// @section Shell Command
//____________________________
export type Command = {
  parts: string[]
}

export function command_create (parts: string[] = []): Command {
  return { parts: [...parts] }
}

export function command_add (cmd: Command, part: string): void {
  cmd.parts.push(part)
}

export function command_add_many (cmd: Command, parts: string[]): void {
  cmd.parts.push(...parts)
}

export function command_run (cmd: Command): void {
  const [program, ...rest] = cmd.parts
  if (program === undefined) throw new Error("cannot run an empty command")
  const result = os.spawnSync(program, rest, { stdio: "inherit" })
  if (result.error !== undefined) throw new Error(`cannot start ${program}: ${result.error.message}`)
  if (result.status === 0) return
  const status = result.status === null ? `signal ${String(result.signal)}` : `exit code ${String(result.status)}`
  throw new Error(`command failed with ${status}: ${cmd.parts.join(" ")}`)
}


//______________________________________
// @section Configuration
//____________________________
export type ConfigDirs = {
  src: string
  bin: string
  lib: string
  sub: string
}

export type Config = {
  dir: ConfigDirs
}

export const config_defaults = {
  dir: {
    src: "./src",
    bin: "./bin",
    lib: "./bin/.lib",
    sub: "",
  },
} as const

export function config_create (): Config {
  return { dir: { ...config_defaults.dir } }
}


//______________________________________
// @section Language
//____________________________
export type Language = "c" | "cpp"

const language_extensions_cpp = [".cpp", ".cc", ".cxx"]
const language_extensions_c   = [".c"]

export function language_identify (sources: string[]): Language {
  let result: Language | null = null
  for (const source of sources) {
    const extension = path.extname(source)
    if (language_extensions_cpp.includes(extension)) return "cpp"
    if (!language_extensions_c.includes(extension)) throw new Error(`unknown language for source: ${source}`)
    result = "c"
  }
  if (result === null) throw new Error("cannot identify the language of an empty source list")
  return result
}


//______________________________________
// @section Flags
//____________________________
const flags_compat = [
  "-Wno-c++98-c++11-c++14-c++17-compat", "-Wno-c++98-c++11-c++14-c++17-compat-pedantic", "-Wno-c++98-c++11-c++14-compat", "-Wno-c++98-c++11-c++14-compat-pedantic",
  "-Wno-c++98-c++11-compat",             "-Wno-c++98-c++11-compat-binary-literal",       "-Wno-c++98-c++11-compat-pedantic",
  "-Wno-c++98-compat",                   "-Wno-c++98-compat-bind-to-temporary-copy",     "-Wno-c++98-compat-extra-semi",     "-Wno-c++98-compat-local-type-template-args", "-Wno-c++98-compat-pedantic", "-Wno-c++98-compat-unnamed-type-template-args",
]

export const flags_c = {
  std: ["-std=c23"],
  all: [
    "-Weverything",
    "-Werror",
    "-pedantic",
    "-pedantic-errors",
    "-Wno-declaration-after-statement",
    "-Wno-covered-switch-default",
    "-Wno-error=vla",
    "-Wno-error=padded",
    "-Wno-error=pre-c2x-compat",
    "-Wno-error=#warnings",
    "-Wno-error=documentation",
    "-Wno-error=documentation-unknown-command",
    "-Wno-c++-keyword",
    "-Wno-tentative-definition-compat",
    "-Wno-implicit-int-enum-cast",
    "-Wno-unsafe-buffer-usage",
    ...flags_compat,
  ],
}

export const flags_cpp = {
  std: ["-std=c++20"],
  all: [
    "-Weverything",
    "-Werror",
    "-pedantic",
    "-pedantic-errors",
    "-Wno-declaration-after-statement",
    "-Wno-covered-switch-default",
    "-Wno-error=padded",
    "-Wno-error=pre-c2x-compat",
    "-Wno-error=#warnings",
    "-Wno-error=documentation",
    "-Wno-error=documentation-unknown-command",
    ...flags_compat,
    "-Wno-c++20-designator",
  ],
}

export const flags_safety = ["-fsanitize=undefined", "-fsanitize-trap=undefined"]

export function flags_defaults (lang: Language): string[] {
  if (lang === "c") return [...flags_c.std, ...flags_c.all, ...flags_safety]
  return [...flags_cpp.std, ...flags_cpp.all, ...flags_safety]
}


//______________________________________
// @section System
//____________________________
export type System = {
  triple: string | null
  sysroot: string | null
}

export type Kind = "program" | "object" | "dynamic"

export function system_host (): System {
  return { triple: null, sysroot: null }
}

export function system_cross (sys: System): boolean {
  return sys.triple !== null
}

export function system_flags (sys: System): string[] {
  if (sys.triple === null) return []
  if (sys.sysroot === null) return [`--target=${sys.triple}`]
  return [`--target=${sys.triple}`, `--sysroot=${sys.sysroot}`]
}

export function system_name (sys: System): string {
  if (sys.triple !== null) return sys.triple
  return process.platform
}

export function system_extension (sys: System, kind: Kind): string {
  const name    = system_name(sys)
  const windows = name.includes("windows") || name === "win32"
  const macos   = name.includes("apple") || name.includes("darwin") || name.includes("macos")
  if (kind === "object") return windows ? ".obj" : ".o"
  if (kind === "dynamic" && windows) return ".dll"
  if (kind === "dynamic" && macos) return ".dylib"
  if (kind === "dynamic") return ".so"
  return windows ? ".exe" : ""
}


//______________________________________
// @section Build Target
//____________________________
export type Target = {
  kind: Kind
  cfg: Config
  trg: string
  lang: Language
  src: string[]
  flags: string[]
  args: string[]
  system: System
}

export type target_create_args = {
  trg?: string
  cfg?: Config
  src?: string[]
  flags?: string[]
  args?: string[]
  lang?: Language
  system?: System
}

export function target_create (kind: Kind, arg: target_create_args): Target {
  const sources = arg.src ?? []
  const first   = sources[0]
  if (first === undefined) throw new Error("a target needs at least one source file")
  const cfg  = arg.cfg ?? config_create()
  const src  = [...new Set(sources.map((source) => path.join(cfg.dir.src, source)))]
  const lang = arg.lang ?? language_identify(src)
  return {
    kind,
    cfg,
    trg:    arg.trg ?? path.basename(first, path.extname(first)),
    lang,
    src,
    flags:  arg.flags ?? flags_defaults(lang),
    args:   arg.args ?? [],
    system: arg.system ?? system_host(),
  }
}

export function target_create_withEntry (kind: Kind, entry: string, arg: target_create_args): Target {
  return target_create(kind, { ...arg, src: [entry, ...(arg.src ?? [])] })
}

export function target_program_create (entry: string, arg: target_create_args): Target {
  return target_create_withEntry("program", entry, arg)
}

export function target_object_create (entry: string, arg: target_create_args): Target {
  return target_create_withEntry("object", entry, arg)
}

export function target_dynamic_create (entry: string, arg: target_create_args): Target {
  return target_create_withEntry("dynamic", entry, arg)
}

export function target_out_dir (trg: Target): string {
  return path.join(trg.cfg.dir.bin, trg.cfg.dir.sub)
}

export function target_out_bin (trg: Target): string {
  return `${trg.trg}${system_extension(trg.system, trg.kind)}`
}

export function target_binary (trg: Target): string {
  return path.join(target_out_dir(trg), target_out_bin(trg))
}

export function target_command_create (trg: Target): Command {
  const result = command_create([trg.lang === "c" ? "clang" : "clang++"])
  if (trg.kind === "dynamic") command_add(result, "-shared")
  command_add_many(result, system_flags(trg.system))
  if (trg.kind !== "object") command_add(result, "-fuse-ld=lld")
  command_add_many(result, ["-I", path.join(trg.cfg.dir.lib)])
  command_add_many(result, trg.flags)
  command_add_many(result, trg.args)
  if (trg.kind === "object") command_add(result, "-c")
  command_add_many(result, trg.src)
  command_add_many(result, ["-o", target_binary(trg)])
  return result
}

export function target_paths_create (trg: Target): void {
  fs.mkdirSync(trg.cfg.dir.lib, { recursive: true })
  fs.mkdirSync(target_out_dir(trg), { recursive: true })
}

export function target_build (trg: Target): void {
  if (system_cross(trg.system) && trg.system.triple !== null) trg.cfg.dir.sub = path.join(trg.system.triple, trg.cfg.dir.sub)
  target_paths_create(trg)
  command_run(target_command_create(trg))
}

export function target_run (trg: Target): void {
  command_run(command_create([target_binary(trg)]))
}

