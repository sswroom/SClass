# Project: API framework
​
This is a C++ framework support multi-platform and minimum dependencies.
​
## Structure
- `build/` - Build configurations:
  - Native build directories (e.g., Linux_dbg_x64, Windows_x64) for building and running on the same platform
  - Cross-compile directories (e.g., cc_windows_x64, cc_Linux_ARM) where you build on one platform to run on another
  - Native build directories contain both Makefile and SMake.cfg
  - Cross-compile directories contain SMake.cfg only (Makefiles in cc_* directories are old residuals and not maintained)
  - Makefile in native build directories is used to build applications with smake, and can also build smake itself with "make smake"
- `header/` - Header files
- `src/` - Source files (including platform-specific code in subsystem/*_xxx.cpp or subsystem/*_xxx.asm where _xxx represents subsystem/device names like Win64, SysV64, MT7620, etc.)
- `Java/` - Java sources for Java platform
- `main/` - Source files for each program entry point (executables)
- `startup/` - Platform entry point code
- `ThirdParty/` - Embedded third-party libraries
​
## Conventions
- *_C.h are files with C-style function syntax_
- *.hpp are files with function body in headers
- build/Linux_dbg_x64 is the default build and test environment
​- Do not declare pointer (*) in header or use raw pointer parameters in new code. Use NN<> for a non-null object, Optional<> for a nullable object, UnsafeArray<> for a non-null array, UnsafeArrayOpt<> for a nullable array, and OutParam<> for an output value.
- Keep function declarations in headers in the same order as their definitions in source files.
- Use private static class methods for class-specific helpers that do not need instance state.
- Use framework abstractions instead of external APIs such as `<chrono>` in portable application and shared code. Platform-specific framework implementations may use the platform APIs they wrap.
- Do not use WChar I/O in application code; use UTF-8 APIs.
- Do not use `ICaseStringMapNN`; use `FastICaseStringMapNN` for case-insensitive string maps.
- Do not use lambda syntax.
- Do not std::vector unless calling required third-party functions. Use ArrayList* instead.
- Do not use `throw`; follow the framework's existing non-exception error-handling patterns.
- Do not use `new` or `delete` directly. Use framework allocation and object creation macros such as `MemAllocArr`/`MemFreeArr` and `NEW_CLASSNN`.
- Do not use pass-by-reference parameters for output or mutation. Use `OutParam<>` for output values and `InOutParam<>` for values that are both read and written.
- Keep foundational framework classes independent of direct external or platform-specific C runtime headers (such as `<stdlib.h>`). Prefer existing cross-platform framework wrappers, such as those provided by `Math_C.h`.

## Commands
* smake all: Build all programs and run all self-tests
* smake console: Build console programs and run all self-tests
* smake test: Build and run all self-tests

## Build System
The build system uses `smake` which loads `SMake.cfg` in the current directory first, then includes other files specified in it.
The two key configuration files are `smake_common` and `smake_objects` (typically found in `build/inc/` and included via the SMake.cfg chain).
- Objects are only compiled if referenced in code or explicitly requested via `smake ObjectName`

### smake_common
- Contains header file declarations
- Format:
  ```
  Path/Header.h:
  @ObjectName.o
  ```

### smake_objects  
- Contains source-to-object mapping with dependencies
- Format:
  ```
  ObjectName.o: ../../src/Path/Source.cpp
  $`pkg-config --cflags libpq`
  !`pkg-config --libs libpq`
  ```
- Libraries are specified with `!` prefix

### Adding new source files:
1. Add header declaration to `smake_common`
2. Add build rule to `smake_objects` including any dependencies
3. Objects are only compiled if referenced in code or explicitly requested via `smake ObjectName`

## Testing
* Programs listed under `test:` in `build/inc/smake_common` are self-tests. They must take no arguments, must not read specific files or paths, should not print status messages, and must return a non-zero exit code on failure.
* Run `smake test`, `smake console`, or `smake all` to compile and run all self-tests.
* After building, programs are located at ./bin/, object files are located at ./obj/ (relative to the build directory)
* Individual test programs can be run directly from the ./bin/ directory after building