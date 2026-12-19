# stacksort

stacksort sorts a list of integers using two stacks and a fixed set of 11
operations, with as few operations as possible. It is the 42 school project
push_swap, redone in C11 with CMake, tests and CI, and built on my own C library,
[libkit](https://github.com/k-repo-dev/libkit).

It has three programs: `push_swap` finds the operations, `checker` verifies them,
and `visualizer` lets you watch them run in the terminal.

## Example

```sh
$ ./push_swap 4 67 3 87 23
pb
sa
pb
rrr
pa
pa
$ ./push_swap 4 67 3 87 23 | ./checker 4 67 3 87 23
OK
```

## The puzzle

The numbers start in stack `a`, the first argument on top; stack `b` is empty. The
goal is `a` sorted with the smallest number on top, using only these operations:

| Operation | Effect |
|-----------|--------|
| `sa`, `sb`, `ss` | swap the top two elements of `a`, of `b`, or of both |
| `pa`, `pb` | move the top element of `b` onto `a`, or of `a` onto `b` |
| `ra`, `rb`, `rr` | rotate up: the top element goes to the bottom (`a`, `b`, both) |
| `rra`, `rrb`, `rrr` | rotate down: the bottom element goes to the top (`a`, `b`, both) |

The subject's targets for full marks: 100 random numbers in fewer than 700
operations, and 500 in at most 5,500.

## Building

Requires CMake 3.21 or newer and a C11 compiler (GCC or Clang). Tested on Linux
and macOS. libkit is downloaded automatically during configuration.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

`-DPS_SANITIZE=ON` builds everything with AddressSanitizer and
UndefinedBehaviorSanitizer.

## The programs

**`push_swap`** prints the operations, one per line. Numbers can be separate
arguments or quoted lists (`./push_swap "3 1" 2`). It prints nothing for no
arguments or an already sorted list. Anything that isn't a valid `int`, or a
duplicate, prints `Error` to stderr and exits with status 1.

**`checker`** takes the same arguments, reads operations from stdin, runs them,
and prints `OK` if `a` ends sorted with `b` empty, otherwise `KO`. An unknown or
malformed operation is an `Error`.

**`visualizer`** draws both stacks as coloured bars and plays the operations:

```sh
ARG="$(shuf -i 1-1000 -n 100 | tr '\n' ' ')"
./build/push_swap $ARG | ./build/visualizer $ARG
```

| Key | Action |
|-----|--------|
| space | play / pause |
| → / ← | one step forward / back |
| `+` / `-` | faster / slower |
| `q` | quit |

Stepping back applies the inverse operation (`pa` ↔ `pb`, `ra` ↔ `rra`, …), so no
history of states is stored. The visualizer needs a terminal; keys are read from
it directly, since stdin is the pipe.

## How it sorts

1. **Ranks.** The values are replaced by their ranks 0…n−1, which also finds
   duplicates. Everything after this works on ranks.
2. **Up to 5 numbers:** a breadth-first search over the possible states finds a
   shortest sequence.
3. **More than 5:** the longest increasing subsequence of `a` (taken as circular)
   stays in `a`, and everything else is pushed to `b`. Then, one at a time, the
   element of `b` that is cheapest to put in its place is moved back, combining
   the rotations of both stacks into `rr` / `rrr` where possible. Finally `a` is
   rotated so the smallest number is on top.
4. **Clean-up:** a pass merges and cancels neighbouring operations
   (`ra rb` → `rr`, `pb pa` → nothing) until nothing changes.
5. **Best of three:** push_swap also runs two simpler strategies, radix sort on
   the ranks and chunk-based sorting, on a simulated copy, and prints the shortest
   result.

## Results

From the included benchmark (`./build/tests/bench SIZE SEEDS`), over 200 random
inputs of 100 numbers and 100 inputs of 500:

| Strategy | 100: avg / max | 500: avg / max |
|----------|---------------:|---------------:|
| LIS + cheapest insertion | 524 / 611 | 4,431 / 4,682 |
| chunks | 764 / 861 | 7,483 / 7,854 |
| radix | 1,006 / 1,024 | 6,730 / 6,750 |
| **push_swap (best of all)** | **524 / 611** | **4,431 / 4,682** |

The cheapest-insertion strategy wins every time, well within both limits. The two
simple strategies are there for comparison: radix does the same amount of work
whatever the input (about n operations per bit of the largest rank), and chunks
spends long rotations finding each element on the way to `b` and back, so both
miss the limits. Each run takes a few milliseconds.

## How it is tested

- **Operations:** every operation is compared against a simple reference
  implementation on random states, and undoing each with its inverse must restore
  the state exactly.
- **Sorting:** every permutation of up to 5 numbers, and many seeded random
  inputs of other sizes, including 100 and 500, are checked to end sorted within
  the limits.
- **Clean-up pass:** on random operation sequences, the cleaned sequence must give
  the same final state and never be longer.
- **Programs:** command tests cover the subject's examples and the error cases.
- **Memory:** allocation failures are forced one by one, and CI runs every test
  under AddressSanitizer and UndefinedBehaviorSanitizer.
- **CI:** GCC and Clang on Linux, clang-format and clang-tidy on every pull
  request, and macOS after merging.

## How it was built

Like libkit, stacksort is a learning project in two ways: rebuilding a 42 subject
properly, and practising software development together with AI. I turned the
subject into a plan of GitHub issues, an AI agent (Claude Code) implemented them
one at a time following [CLAUDE.md](CLAUDE.md), and every change went through a
pull request, CI and my review before it was merged.

## Project layout

```
src/core/        stacks, operations, parsing, instruction reading (shared)
src/push_swap/   the sorting strategies and push_swap itself
src/checker/     checker
src/visualizer/  visualizer
tests/           tests and the benchmark, run with CTest
```

## License

MIT, see [LICENSE](LICENSE).
