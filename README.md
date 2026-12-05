# Advent of Code 2026 – C++23 + Qt

One `.cpp` file per day. The Qt GUI and the command line runner find every day
automatically – you only write the puzzle code.

```
2026/
├─ days/            ← YOUR CODE: day01.cpp, day02.cpp, ...
├─ inputs/          ← your puzzle inputs: day01.txt, day02.txt, ... (not for git)
├─ templates/       ← day.cpp.in – the template for new days
├─ tools/           ← new_day.ps1 – creates days/dayNN.cpp from the template
├─ core/            ← framework: day registry, runner, parse helpers (aoc::lines, ...)
├─ gui/             ← Qt Widgets runner (aoc_gui)
├─ cli/             ← command line runner (aoc_cli)
└─ CMakeLists.txt, CMakePresets.json, .vscode/
```

## One-time setup (Windows + VS Code)

1. **MSVC compiler** – in the *Visual Studio Installer*, make sure Visual Studio 2022
   has the workload **"Desktop development with C++"** (includes CMake and Ninja).
2. **Qt** – install with the [Qt Online Installer](https://www.qt.io/download-qt-installer-oss)
   (free Qt account needed). Choose a current **Qt 6** release (6.5 or newer, an LTS such as 6.8 is a good pick)
   and in it only the component **"MSVC 2022 64-bit"**. Keep the default folder `C:\Qt` –
   the build then finds Qt by itself.
   - Installed somewhere else? Create a `CMakeUserPresets.json` (ignored by git) or set the
     environment variable `CMAKE_PREFIX_PATH` to e.g. `D:/Qt/6.8.3/msvc2022_64`.
   - Without Qt the CLI still builds; CMake prints a warning that the GUI is skipped.
3. **VS Code extensions** – first rename the folder `vscode` to **`.vscode`** (with the dot;
   it holds the build/debug/task settings). Then open the folder in VS Code and install the recommended
   extensions when asked (*C/C++* and *CMake Tools*).
4. **Configure** – CMake Tools asks for a configure preset: choose **Debug (MSVC)**.
   (Later: status bar or `Ctrl+Shift+P` → *CMake: Select Configure Preset*.)
5. **Run** – press **F5** and choose **AoC GUI**. This builds everything and starts the GUI.

If CMake Tools says it cannot find CMake: `winget install Kitware.CMake`, then restart VS Code.
After installing Qt later: `Ctrl+Shift+P` → *CMake: Delete Cache and Reconfigure*.

## Daily workflow

1. `Ctrl+Shift+P` → **Tasks: Run Task** → **AoC: new day** → enter the day number.
   This creates and opens `days/dayNN.cpp`. (Or: `powershell -ExecutionPolicy Bypass -File tools/new_day.ps1 -Day 6`)
2. In the new file: set `.title`, paste the example(s) from the puzzle text into `.examples`
   together with the expected answers.
3. Start the GUI (**F5**), select the day, click **Save clipboard as input** after copying your
   puzzle input from the website (or save it yourself as `inputs/dayNN.txt`).
4. Write `part1()`, check against the example (**Check examples** / F6, or choose *Example 1* as
   source and **Run Part 1**), then run on the puzzle input.

That is all – no CMake, GUI or registration changes needed. New files in `days/` are picked up
on the next build.

## Writing a solution – what the framework gives you

A day file looks like this (see `templates/day.cpp.in`):

```cpp
namespace {

aoc::Answer part1(std::string_view input)
{
    ...
    return total;        // any integer type, or a std::string / "text"
}

aoc::Answer part2(std::string_view input)
{
    return {};           // {} means "not implemented yet"
}

const aoc::Registrar registrar{{
    .number = 6,
    .title = "Some Title",
    .part1 = part1,
    .part2 = part2,
    .examples = {
        { .input = R"(
example line 1
example line 2
)", .part1 = 42, .part2 = {} },
    },
}};

} // namespace
```

- **`input`** is the whole puzzle input as one `std::string_view` (newlines are always `\n`).
- **Parse helpers** in `aoc/parse.hpp` (generic text utilities, nothing puzzle specific):
  - `aoc::lines(text)` – vector of lines (no extra empty line at the end)
  - `aoc::split(text, ",")` / `aoc::split(text, ',')` – split at a delimiter (keeps empty parts)
  - `aoc::words(text)` – split at whitespace, drops empty parts
  - `aoc::trim(text)` – remove surrounding whitespace
  - `aoc::to_int(text)` / `aoc::to_int<int>(text)` – text → integer, throws on garbage
- **Debug output**: write to `std::cout` (e.g. `std::cout << std::format("x = {}\n", x);` or
  `std::println(std::cout, "x = {}", x);`). The GUI shows it in the *Output* panel.
  Plain `std::println("...")` (without `std::cout`) goes to stdout and only shows in the CLI.
- **Exceptions** thrown by your code (e.g. from `.at()` or `aoc::to_int`) are caught and shown in
  the GUI – the app does not crash. Real crashes (bad pointer, endless recursion) do end the
  app; use the debugger for those (see below).
- **Endless loop?** Closing the window asks whether to kill the running solver.
- The examples' raw strings: paste the example *not indented*; a newline directly after
  `R"(` is ignored, so the layout above works.

## Debugging and speed

- Set a breakpoint in your day file and start **AoC GUI** with F5 – the debugger stops there.
- Easier for stepping through: **AoC CLI (asks for day)** runs one day in the terminal, no GUI.
- **Debug** builds check things like out-of-range vector access (you get an assertion dialog
  instead of silent garbage) but are much slower. If a solution takes too long, switch the
  preset to **Release (MSVC)**.

## Command line

```
build/debug/bin/aoc_cli --list
build/debug/bin/aoc_cli 6                    # both parts on inputs/day06.txt
build/debug/bin/aoc_cli 6 --part 2
build/debug/bin/aoc_cli 6 --example 1        # run on an example from .examples
build/debug/bin/aoc_cli 6 --input other.txt
build/debug/bin/aoc_cli --check-examples     # all days; also what `ctest` runs
```

## How it works (if you are curious)

- `aoc::Registrar` objects in the day files run **before `main()`** and put their `aoc::Day`
  into a registry (`core/src/registry.cpp`). The GUI and CLI just read that registry.
- `days/` is built as a CMake **OBJECT library**: object files are linked straight into the
  executables, so the linker cannot throw away day files that "nobody references".
- The GUI runs solvers with `QtConcurrent::run` on a worker thread and continues with
  `QFuture::then` on the GUI thread, so the window never freezes.
- Advent of Code asks not to publish puzzle inputs, so `inputs/` is in `.gitignore`.
