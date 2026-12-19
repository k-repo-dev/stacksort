# stacksort: notes for Claude

The 42 subject push_swap redone in C11 on top of libkit: sort integers with two
stacks and 11 operations in as few operations as possible. Three programs:
`push_swap`, `checker` and `visualizer`. The owner writes this to learn C and
agentic workflows. Keep every change small, easy to review, and in the style
already here.

## Build, test, format
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build
    ctest --test-dir build --output-on-failure
    # sanitizer build (CI runs it too)
    cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DPS_SANITIZE=ON
    cmake --build build-asan && ctest --test-dir build-asan --output-on-failure
    # formatting (pre-commit hook + CI)
    clang-format-18 --dry-run --Werror $(git ls-files '*.c' '*.h')
    # clang-tidy (CI, src/ only)
    clang-tidy-18 -p build $(git ls-files 'src/*.c')

- `-Wall -Wextra -Wpedantic -Werror` is on for every target, so any warning breaks
  the build.
- libkit comes through `FetchContent`, pinned to tag `v1.0.0`, linked as `kit::kit`.
- CI runs GCC, Clang and Clang + sanitizer on every PR, plus clang-format and
  clang-tidy. macOS runs after merging to `main`, or on a PR labeled `macos`.
- Enable the hook: `git config core.hooksPath .githooks`.

## Workflow
Follow the `issue-workflow` skill. Project-specific additions: none yet.

## Layout
- `src/core/` (`ps_core`, a static library) holds everything shared: stacks,
  operations, parsing, instruction reading.
- `src/push_swap/`, `src/checker/`, `src/visualizer/` each hold only that
  program's own logic.
- `tests/` holds the tests; each links `ps_core`.

## Conventions
- Internal names start with `ps_`. No global variables.
- One public function per file is not required, but keep files focused.
- Check every `malloc` and free everything on every path, including error paths.
- Errors: every program prints exactly `Error\n` to stderr and exits with status 1,
  after freeing everything. Normal output never mixes with it. `ps_core` functions
  report errors by return value (NULL or 0) and never print.
- Allowed external functions: `read`, `write`, `malloc`, `free`, `exit`, plus
  libkit.
- Exception, the visualizer only (`src/visualizer/`): its source files define
  `_POSIX_C_SOURCE 200809L` and may also use `open`, `close`, `isatty`,
  `tcgetattr`, `tcsetattr`, `ioctl`, `poll`, `sigaction` and `nanosleep`. Its
  `SIGINT` handler sets a file-scope `volatile sig_atomic_t` flag, the one allowed
  global variable.
- No comments except tool directives (`NOLINT`, shebangs) and the `// <name>` test
  section markers. Explain non-obvious choices in the PR.

## Tests
- No framework. `tests/ps_test.h` provides `CHECK_INT(actual, expected)`,
  `ps_test_failures` and `TEST_RESULT()`.
- One `tests/test_<topic>.c` per topic, registered with `ps_add_test(test_<topic>)`
  in `tests/CMakeLists.txt` (CTest, 10 s timeout). Each tested function gets a
  `// <name>` section in `main()`.
- Every feature adds tests. Free everything so the sanitizer build stays clean.

## Ground rules
- Change only what the issue needs. Don't reformat, rename or "tidy" existing code.
  Report problems you notice instead (they can become new issues).
- Keep diffs small enough to read in one sitting.
- Don't change CI, the hook, `.clang-format`, `.clang-tidy` or CMake options unless
  the issue asks.
