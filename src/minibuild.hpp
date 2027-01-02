//:_____________________________________________________________
//  mini.build  |  Copyright (C) Ivan Mar (sOkam!)  |  MPL-2.0 :
//:_____________________________________________________________
#ifndef H_minibuild
#define H_minibuild
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#if defined(_WIN32)
#include <process.h>
#else
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#endif
#if defined(__APPLE__)
#include <crt_externs.h>
#endif

namespace minibuild {


//______________________________________
// @section Path
//____________________________
class Path {
 public:
  static std::string join (
    std::string const& path,
    std::string const& other
  ) {
    std::filesystem::path result(path);
    if (!other.empty()) result /= other;
    std::string text = result.lexically_normal().generic_string();
    if (text.size() > 1 && text.back() == '/') text.pop_back();
    return text;
  }

  struct glob_args {
    std::string              cwd       = "";
    bool                     recursive = false;
    std::vector<std::string> excludes  = {};
  };

  static bool glob_skip (
    std::string const& file,
    glob_args const&   arg
  ) {
    for (std::string const& exclude : arg.excludes) {
      if (Path::extension(file).ends_with(exclude)) return true;
    }
    return false;
  }

  static std::vector<std::string> glob (
    std::string const& dir,
    std::string const& ext
  ) {
    return Path::glob(dir, ext, glob_args{});
  }

  static std::vector<std::string> glob (
    std::string const& dir,
    std::string const& ext,
    glob_args const&   arg
  ) {
    std::vector<std::string> result;
    std::filesystem::path const root = Path::join(arg.cwd, dir);
    auto const entry_add = [&] (std::filesystem::directory_entry const& entry) {
      if (!entry.is_regular_file()) return;
      std::string const name = entry.path().filename().string();
      if (!Path::extension(name).ends_with(ext)) return;
      if (Path::glob_skip(name, arg)) return;
      result.push_back(Path::join(dir, std::filesystem::relative(entry.path(), root).string()));
    };
    if (arg.recursive) {
      for (std::filesystem::directory_entry const& entry : std::filesystem::recursive_directory_iterator(root)) entry_add(entry);
    }
    if (!arg.recursive) {
      for (std::filesystem::directory_entry const& entry : std::filesystem::directory_iterator(root)) entry_add(entry);
    }
    std::sort(result.begin(), result.end());
    return result;
  }

  static std::string name (
    std::string const& path
  ) {
    return std::filesystem::path(path).stem().string();
  }

  static std::string extension (
    std::string const& path
  ) {
    std::string const name = std::filesystem::path(path).filename().string();
    std::size_t const dot  = name.find('.');
    if (dot == std::string::npos) return "";
    return name.substr(dot);
  }
};


//______________________________________
// @section Language
//____________________________
enum class Language { c, cpp };

class Languages {
 public:
  static Language identify (
    std::vector<std::string> const& sources
  ) {
    if (sources.empty()) throw std::runtime_error("cannot identify the language of an empty source list");
    for (std::string const& source : sources) {
      std::string const source_extension = Path::extension(source);
      if (source_extension.ends_with(".cpp") || source_extension.ends_with(".cc") || source_extension.ends_with(".cxx")) return Language::cpp;
      if (!source_extension.ends_with(".c")) throw std::runtime_error("unknown language for source: " + source);
    }
    return Language::c;
  }
};


//______________________________________
// @section Flags
//____________________________
class Flags {
 public:
  struct create_args {
    std::vector<std::string> both    = {};
    std::vector<std::string> compile = {};
    std::vector<std::string> link    = {};
  };

  std::vector<std::string> both    = {};
  std::vector<std::string> compile = {};
  std::vector<std::string> link    = {};

  Flags () = default;

  explicit Flags (
    create_args const& arg
  )
    : both(arg.both)
    , compile(arg.compile)
    , link(arg.link) {}

  Flags merge (
    create_args const& arg
  ) const {
    Flags result = *this;
    result.both.insert(result.both.end(), arg.both.begin(), arg.both.end());
    result.compile.insert(result.compile.end(), arg.compile.begin(), arg.compile.end());
    result.link.insert(result.link.end(), arg.link.begin(), arg.link.end());
    return result;
  }

  static std::vector<std::string> compat () {
    return {
      "-Wno-c++98-c++11-c++14-c++17-compat",
      "-Wno-c++98-c++11-c++14-c++17-compat-pedantic",
      "-Wno-c++98-c++11-c++14-compat",
      "-Wno-c++98-c++11-c++14-compat-pedantic",
      "-Wno-c++98-c++11-compat",
      "-Wno-c++98-c++11-compat-binary-literal",
      "-Wno-c++98-c++11-compat-pedantic",
      "-Wno-c++98-compat",
      "-Wno-c++98-compat-bind-to-temporary-copy",
      "-Wno-c++98-compat-extra-semi",
      "-Wno-c++98-compat-local-type-template-args",
      "-Wno-c++98-compat-pedantic",
      "-Wno-c++98-compat-unnamed-type-template-args",
    };
  }

  static std::vector<std::string> c_std () { return { "-std=c23" }; }

  static std::vector<std::string> c_all () {
    std::vector<std::string> result = {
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
    };
    std::vector<std::string> const silenced = Flags::compat();
    result.insert(result.end(), silenced.begin(), silenced.end());
    return result;
  }

  static std::vector<std::string> cpp_std () { return { "-std=c++23" }; }

  static std::vector<std::string> cpp_all () {
    std::vector<std::string> result = {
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
    };
    std::vector<std::string> const silenced = Flags::compat();
    result.insert(result.end(), silenced.begin(), silenced.end());
    result.push_back("-Wno-c++20-designator");
    return result;
  }

  static std::vector<std::string> safety () { return { "-fsanitize=undefined", "-fsanitize-trap=undefined" }; }

  static std::vector<std::string> defaults (
    Language lang
  ) {
    std::vector<std::string>       result = lang == Language::c ? Flags::c_std() : Flags::cpp_std();
    std::vector<std::string> const all    = lang == Language::c ? Flags::c_all() : Flags::cpp_all();
    std::vector<std::string> const safe   = Flags::safety();
    result.insert(result.end(), all.begin(), all.end());
    result.insert(result.end(), safe.begin(), safe.end());
    return result;
  }
};


//______________________________________
// @section Build Kind
//____________________________
enum class Kind { program, object, dynamic, unit_test };

class Kinds {
 public:
  static std::string name (
    Kind kind
  ) {
    if (kind == Kind::object) return "Object";
    if (kind == Kind::dynamic) return "DynamicLibrary";
    if (kind == Kind::unit_test) return "UnitTest";
    return "Program";
  }

  static std::string tag (
    Kind kind
  ) {
    if (kind == Kind::object) return "object";
    if (kind == Kind::dynamic) return "dynamic";
    if (kind == Kind::unit_test) return "unit_test";
    return "program";
  }
};


//______________________________________
// @section System
//____________________________
class System {
 public:
  std::optional<std::string> triple  = std::nullopt;
  std::optional<std::string> sysroot = std::nullopt;

  static System host () { return System{}; }

  bool cross () const { return triple.has_value(); }

  unsigned threads () const { return std::max(1u, std::thread::hardware_concurrency()); }

  std::vector<std::string> flags () const {
    std::vector<std::string> result;
    if (!triple.has_value()) return result;
    result.push_back("--target=" + *triple);
    if (!sysroot.has_value()) return result;
    result.push_back("--sysroot=" + *sysroot);
    return result;
  }

  std::string name () const {
    if (triple.has_value()) return *triple;
#if defined(_WIN32)
    return "windows";
#elif defined(__APPLE__)
    return "macos";
#else
    return "linux";
#endif
  }

  std::string extension (
    Kind kind
  ) const {
    std::string const system_name = name();
    bool const        windows     = system_name.find("windows") != std::string::npos;
    bool const        macos =
      system_name.find("apple") != std::string::npos || system_name.find("darwin") != std::string::npos || system_name.find("macos") != std::string::npos;
    if (kind == Kind::object) return windows ? ".obj" : ".o";
    if (kind == Kind::dynamic && windows) return ".dll";
    if (kind == Kind::dynamic && macos) return ".dylib";
    if (kind == Kind::dynamic) return ".so";
    return windows ? ".exe" : "";
  }
};


//______________________________________
// @section Configuration
//____________________________
class Dirs {
 public:
  std::string src   = "./src";
  std::string bin   = "./bin";
  std::string lib   = "./bin/.lib";
  std::string cache = "./bin/.cache";
  std::string sub   = "";
};

class Config {
 public:
  Dirs dir = {};
};


//______________________________________
// @section Shell Command
//____________________________
class Command {
 public:
  std::vector<std::string> parts = {};

  Command () = default;
  explicit Command (
    std::vector<std::string> start
  )
    : parts(std::move(start)) {}

  void add (
    std::string part
  ) {
    parts.push_back(std::move(part));
  }

  void add_many (
    std::vector<std::string> const& more
  ) {
    parts.insert(parts.end(), more.begin(), more.end());
  }

  std::string text () const {
    std::string result;
    for (std::string const& part : parts) result += (result.empty() ? "" : " ") + part;
    return result;
  }

  void run () const {
    if (parts.empty()) throw std::runtime_error("cannot run an empty command");
    std::vector<std::string> arguments = parts;
    std::vector<char*>       argv;
    argv.reserve(arguments.size() + 1);
    for (std::string& argument : arguments) argv.push_back(argument.data());
    argv.push_back(nullptr);
    std::string const line = text();
#if defined(_WIN32)
    intptr_t const spawned = _spawnvp(_P_WAIT, argv.front(), argv.data());
    if (spawned == -1) throw std::runtime_error("could not start command: " + line);
    int const code = static_cast<int>(spawned);
#else
#if defined(__APPLE__)
    char** const environment = *_NSGetEnviron();
#else
    char** const environment = environ;
#endif
    pid_t process = 0;
    if (posix_spawnp(&process, argv.front(), nullptr, nullptr, argv.data(), environment) != 0) throw std::runtime_error("could not start command: " + line);
    int status = 0;
    if (waitpid(process, &status, 0) == -1) throw std::runtime_error("could not wait for command: " + line);
    int code = 1;
    if (WIFEXITED(status)) code = WEXITSTATUS(status);
    if (WIFSIGNALED(status)) code = 128 + WTERMSIG(status);
#endif
    if (code == 0) return;
    throw std::runtime_error("command failed with exit code " + std::to_string(code) + ": " + line);
  }
};


//______________________________________
// @section Logging
//____________________________
class Log {
 public:
  static std::string line (
    std::string const& message
  ) {
    return "[minibuild] " + message;
  }

  static void info (
    std::string const& message
  ) {
    std::cout << Log::line(message) << std::endl;
  }
};


//______________________________________
// @section Cache
//____________________________
class Cache {
 public:
  static std::vector<std::string> parse (
    std::string const& text
  ) {
    std::size_t start = 0;
    while (start < text.size()) {
      std::size_t const colon = text.find(':', start);
      if (colon == std::string::npos) return {};
      start = colon + 1;
      if (start >= text.size() || text.at(start) == ' ' || text.at(start) == '\n' || text.at(start) == '\r' || text.at(start) == '\t') break;
    }
    std::vector<std::string> result;
    std::string              current;
    for (std::size_t id = start; id < text.size(); ++id) {
      char const character = text.at(id);
      bool const escaped   = character == '\\' && id + 1 < text.size();
      if (escaped && text.at(id + 1) == ' ') {
        current += ' ';
        ++id;
        continue;
      }
      if (escaped && (text.at(id + 1) == '\n' || text.at(id + 1) == '\r')) {
        ++id;
        continue;
      }
      bool const separator = character == ' ' || character == '\n' || character == '\r' || character == '\t';
      if (!separator) {
        current += character;
        continue;
      }
      if (current.empty()) continue;
      result.push_back(current);
      current.clear();
    }
    if (!current.empty()) result.push_back(current);
    return result;
  }

  static std::vector<std::string> read (
    std::string const& path
  ) {
    std::ifstream file(path);
    if (!file) return {};
    std::string const text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return Cache::parse(text);
  }

  static void stamp_write (
    std::string const& output,
    std::string const& line
  ) {
    std::ofstream file(output + ".cmd");
    file << line;
  }

  static bool stale (
    std::string const&              output,
    std::string const&              line,
    std::vector<std::string> const& inputs
  ) {
    if (!std::filesystem::exists(output)) return true;
    std::ifstream stamp(output + ".cmd");
    if (!stamp) return true;
    std::string const stored((std::istreambuf_iterator<char>(stamp)), std::istreambuf_iterator<char>());
    if (stored != line) return true;
    std::filesystem::file_time_type const built = std::filesystem::last_write_time(output);
    for (std::string const& input : inputs) {
      if (!std::filesystem::exists(input)) return true;
      if (std::filesystem::last_write_time(input) > built) return true;
    }
    return false;
  }
};


//______________________________________
// @section Arguments
//____________________________
class Arguments {
 public:
  std::vector<std::string> list;

  Arguments (
    int const          argc,
    char const* const* argv
  )
    : list() {
#pragma clang unsafe_buffer_usage begin
    std::span<char const* const> const input(argv, static_cast<std::size_t>(argc));
#pragma clang unsafe_buffer_usage end
    for (char const* argument : input.subspan(1)) list.emplace_back(argument);
  }

  bool contains (
    std::string const& argument
  ) const {
    return std::find(list.begin(), list.end(), argument) != list.end();
  }
};


//______________________________________
// @section Dependency
//____________________________
struct Dependency {
  struct create_args {
    std::string                src    = "src";
    std::optional<std::string> branch = std::nullopt;
    std::vector<Dependency>    deps   = {};
  };

  std::string                name;
  std::string                url;
  std::string                src;
  std::optional<std::string> branch;
  std::vector<Dependency>    deps;

  static Dependency create (
    std::string const& dep_name,
    std::string const& dep_url,
    create_args const& arg
  ) {
    return Dependency{ .name = dep_name, .url = dep_url, .src = arg.src, .branch = arg.branch, .deps = arg.deps };
  }

  std::string path (
    Config const& cfg
  ) const {
    return Path::join(cfg.dir.lib, name);
  }

  std::string path_src (
    Config const& cfg
  ) const {
    return Path::join(path(cfg), src);
  }

  Command download_command (
    Config const& cfg
  ) const {
    Command result({ "git", "clone" });
    if (branch.has_value()) result.add_many({ "-b", *branch });
    result.add_many({ "--recurse-submodules", url, path(cfg) });
    return result;
  }

  void download (
    Config const& cfg
  ) const {
    for (Dependency const& sub : deps) sub.download(cfg);
    if (std::filesystem::exists(path(cfg))) return;
    Log::info("Downloading dependency: " + name + " ...");
    download_command(cfg).run();
  }
};


//______________________________________
// @section Build Target
//____________________________
struct Glob {
  std::string              dir       = "";
  std::string              ext       = "";
  bool                     recursive = false;
  std::vector<std::string> excludes  = {};
};

class Target {
 public:
  class create_args {
   public:
    std::optional<std::string> trg    = std::nullopt;
    std::vector<std::string>   src    = {};
    std::vector<Glob>          globs  = {};
    std::optional<Config>      cfg    = std::nullopt;
    std::optional<Flags>       flags  = std::nullopt;
    std::vector<Dependency>    deps   = {};
    std::optional<Language>    lang   = std::nullopt;
    std::optional<System>      system = std::nullopt;
  };

  Kind                     kind;
  Language                 lang;
  Config                   cfg;
  std::string              trg;
  std::vector<std::string> src;
  Flags                    flags;
  std::vector<Dependency>  deps;
  System                   system;

  Target (
    Kind               target_kind,
    create_args const& arg
  )
    : kind(target_kind)
    , lang(Language::c)
    , cfg(arg.cfg.value_or(Config{}))
    , trg()
    , src()
    , flags()
    , deps(arg.deps)
    , system(arg.system.value_or(System::host())) {
    if (arg.src.empty()) throw std::runtime_error("a target needs at least one source file");
    for (std::string const& source : arg.src) {
      std::string const path = Path::join(cfg.dir.src, source);
      if (std::find(src.begin(), src.end(), path) != src.end()) continue;
      src.push_back(path);
    }
    for (Glob const& glob : arg.globs) {
      for (std::string const& path : Path::glob(glob.dir, glob.ext, { .recursive = glob.recursive, .excludes = glob.excludes })) {
        if (std::find(src.begin(), src.end(), path) != src.end()) continue;
        src.push_back(path);
      }
    }
    trg  = arg.trg.has_value() ? *arg.trg : Path::name(arg.src.front());
    lang  = arg.lang.has_value() ? *arg.lang : Languages::identify(src);
    flags = arg.flags.has_value() ? *arg.flags : Flags({ .compile = Flags::defaults(lang) });
  }

  static Target create_withEntry (
    Kind               target_kind,
    std::string const& entry,
    create_args        arg
  ) {
    arg.src.insert(arg.src.begin(), entry);
    return Target(target_kind, arg);
  }

  static Target program_create (
    std::string const& entry,
    create_args const& arg
  ) {
    return Target::create_withEntry(Kind::program, entry, arg);
  }

  static Target object_create (
    std::string const& entry,
    create_args const& arg
  ) {
    return Target::create_withEntry(Kind::object, entry, arg);
  }

  static Target dynamic_create (
    std::string const& entry,
    create_args const& arg
  ) {
    return Target::create_withEntry(Kind::dynamic, entry, arg);
  }

  static Target unit_test_create (
    std::string const& entry,
    create_args const& arg
  ) {
    return Target::create_withEntry(Kind::unit_test, entry, arg);
  }

  std::string out_dir () const { return Path::join(cfg.dir.bin, cfg.dir.sub); }

  std::string out_bin () const { return trg + system.extension(kind); }

  std::string binary () const { return Path::join(out_dir(), out_bin()); }

  std::string compiler () const { return lang == Language::c ? "clang" : "clang++"; }

  std::string object_path (
    std::string const& source
  ) const {
    if (kind == Kind::object) return binary();
    std::string const dir = Path::join(Path::join(Path::join(cfg.dir.cache, "minibuild"), cfg.dir.sub), trg);
    return Path::join(dir, source) + system.extension(Kind::object);
  }

  Command object_command (
    std::string const& source
  ) const {
    std::string const object = object_path(source);
    Command           result({ compiler() });
    result.add_many(system.flags());
    result.add_many({ "-I", Path::join(cfg.dir.lib, "") });
    for (Dependency const& dep : deps) result.add_many({ "-I", dep.path_src(cfg) });
    if (kind == Kind::dynamic) result.add("-fPIC");
    result.add_many(flags.both);
    result.add_many(flags.compile);
    result.add_many({ "-MD", "-MF", object + ".d", "-c", source, "-o", object });
    return result;
  }

  Command link_command (
    std::vector<std::string> const& objects
  ) const {
    Command result({ compiler() });
    if (kind == Kind::dynamic) result.add("-shared");
    result.add_many(system.flags());
    result.add("-fuse-ld=lld");
    result.add_many(flags.both);
    result.add_many(objects);
    result.add_many(flags.link);
    result.add_many({ "-o", binary() });
    return result;
  }

  void object_build (
    std::string const& source
  ) const {
    std::string const object = object_path(source);
    Command const     cmd    = object_command(source);
    std::string const line   = cmd.text();
    if (std::filesystem::exists(object + ".d") && !Cache::stale(object, line, Cache::read(object + ".d"))) return;
    Log::info("Compiling " + source + " ...");
    std::filesystem::create_directories(std::filesystem::path(object).parent_path());
    cmd.run();
    Cache::stamp_write(object, line);
  }

  void binary_link (
    std::vector<std::string> const& objects
  ) const {
    Command const     cmd  = link_command(objects);
    std::string const line = cmd.text();
    if (!Cache::stale(binary(), line, objects)) return;
    Log::info("Linking " + binary() + " ...");
    cmd.run();
    Cache::stamp_write(binary(), line);
  }

  std::string message_build () const {
    if (system.triple.has_value()) return "Cross compiling " + Kinds::name(kind) + " for " + *system.triple + ": " + trg + " ...";
    return "Building " + Kinds::name(kind) + ": " + trg + " ...";
  }

  std::string message_run () const { return "Running " + Kinds::tag(kind) + " binary: " + binary() + " ..."; }

  void paths_create () const {
    std::filesystem::create_directories(cfg.dir.lib);
    std::filesystem::create_directories(out_dir());
  }

  void build () {
    if (system.triple.has_value()) cfg.dir.sub = Path::join(*system.triple, cfg.dir.sub);
    Log::info(message_build());
    paths_create();
    for (Dependency const& dep : deps) dep.download(cfg);
    if (kind == Kind::object) {
      object_build(src.front());
      Log::info("Done building.");
      return;
    }
    std::vector<std::string> objects;
    for (std::string const& source : src) {
      object_build(source);
      objects.push_back(object_path(source));
    }
    binary_link(objects);
    Log::info("Done building.");
  }

  void run () const {
    Log::info(message_run());
    Command({ binary() }).run();
    Log::info("Done running.");
  }
};

inline Target program (
  std::string const&         entry,
  Target::create_args const& arg
) {
  return Target::program_create(entry, arg);
}

inline Target dynamic (
  std::string const&         entry,
  Target::create_args const& arg
) {
  return Target::dynamic_create(entry, arg);
}

inline Target unit_test (
  std::string const&         entry,
  Target::create_args const& arg
) {
  return Target::unit_test_create(entry, arg);
}

}  // namespace minibuild
#endif
