# Project instructions

nomlib is a cross-platform game engine written primarily in C++14, developed
alongside `ttcards`, a remake of the Triple Triad side-game from *Final
Fantasy VIII*.

- https://github.com/i8degrees/nomlib.git
- https://github.com/i8degrees/ttcards.git

## Build and test

Make sure the build dependencies are installed:

| Platform | Tools |
|---|---|
| Linux | `cmake`, `git`, `clang++`, `vcpkg` |
| Windows | `cmake.exe`, `git.exe`, `vcpkg.exe`, `cl.exe` |
| macOS | `cmake`, `git`, `clang++`, `vcpkg`, `brew` |

All builds are configured from the repo root using CMake presets defined in
`CMakePresets.json`.

Debug build:

```shell
cmake -S . --preset debug -DNOM_USE_CCACHE=on
cmake --build build/debug --target all -j$(nproc)
```

Release build:

```shell
cmake -S . --preset release-dynamic -DNOM_USE_CCACHE=on -DNOM_INSTALL_GCDB=off
cmake --build build/release-dynamic --target all -j$(nproc)
```

Unit tests are enabled with `BUILD_TESTS=1`:

```shell
cmake -S . --preset debug -DNOM_USE_CCACHE=on -DBUILD_TESTS=1
cmake --build build/debug --target all -j$(nproc)
```

The test executables are written to `build/<preset>/opt`. Run them from that
directory, for example:

```shell
./ColorDatabaseTest
./ConsoleLoggerTest
./ConsoleOutputTest
./FileInterfaceTest
./NewConsoleOutputTest
./StateMachineTest
./VersionInfoTest
./ptree
```

Visual Unit Tests:

```shell
./BMFontTest --no-html
./BitmapFontTest --no-html
./GradientTest --no-html
./SpriteTest --no-html
./TrueTypeFontTest --no-html
./VisualUnitTestFrameworkTest -r --no-html
./VisualUnitTestFrameworkTest --no-html
```

To install the preset that you have built, `cmake --install <preset-build-dir>`:

```shell
cmake --install build/debug
```

### Example-specific testing

- `nom_app_ex`: potentially needs `SDL_VIDEODRIVER=wayland`
- `nom_jsonpp`: feed it every `.json` file copied into the build tree's `bin`
  directory (e.g. `build/<preset>/bin/*.json`), one per execution, except
  `auctions.json`. That file is 8 MB and on a debug build takes roughly 30 s
  to read and output; the release build takes about 10 s. Test `auctions.json`
  as a background task and report if the real time exceeds those figures.
  Report any non-zero exit from the other JSON files with the full shell
  output.

- `nom_font`: minimum invocation is
  `--text "Hello, world!" $(pwd)/build/release-dynamic/bin/OpenSans-Regular.ttf`.
  Both relative and absolute font file paths are accepted; the path is resolved
  before the engine changes the working directory. Additional resource files are
  available under `Resources` and in the build artifacts directory.

- `nom_astream` / `nom_aplay` / other OpenAL examples: run from the repo root
  so relative `Resources` paths resolve. To enable OpenAL Soft diagnostics,
  prefix the command with `ALSOFT_LOGLEVEL=3`:

  ```shell
  ALSOFT_LOGLEVEL=3 ./build/debug/bin/nom_astream
  ```
- `nom_gamecontroller_ev`: run `scripts/virtual_gamepad.py` to exercise
  pause/resume, buttons, axes, and the d-pad using a virtual Logitech F310.
  Requires the `evdev` Python package (PyPI name `evdev`; upstream project
  `python-evdev`) and read/write access to `/dev/uinput` and the system input
  event nodes (root or membership in the `input` group).
  CTest registers this as `GameControllerVirtualInput` only when the test
  target is configured with both `BUILD_TESTS=ON` and `BUILD_EXAMPLES=ON`
  (presets such as `debug` set both), on Linux, with `evdev` importable and
  `/dev/uinput` access available; otherwise it is not registered.

  Set up a Python virtual environment from the repository root before
  configuring, so that `FindPython3` picks up the interpreter that has
  `evdev` installed:

  ```shell
  python3 -m venv .venv
  .venv/bin/python -m pip install --upgrade pip
  .venv/bin/python -m pip install evdev
  ```

  Activate the environment before configuring, so that CMake finds the
  interpreter inside it:

  ```shell
  . .venv/bin/activate
  cmake -S . --preset debug -DNOM_USE_CCACHE=on
  ```

  The only third-party dependency used by `scripts/virtual_gamepad.py` is
  `evdev`; everything else it imports (`os`, `signal`, `subprocess`, `sys`,
  `time`, `threading`) is in the standard library. `evdev` ships C extension
  modules, so a wheel is required for the running interpreter; otherwise a
  compiler and the Linux kernel headers are needed to build it from source.

  Run the harness with the venv interpreter, from the repository root:

  ```shell
  .venv/bin/python scripts/virtual_gamepad.py build/debug-dynamic/bin/nom_gamecontroller_ev
  ```

  `FindPython3` uses the virtual environment first by default
  (`Python3_FIND_VIRTUALENV=FIRST`), but the check that decides whether
  CTest registers the test runs while CMake configures: the venv must be
  active at configure time, not merely created. Verify the interpreter that
  CMake will use, and that it can import `evdev`:

  ```shell
  .venv/bin/python -c "import evdev"
  cd build/debug && ctest -R GameControllerVirtualInput
  ```


### Public API documentation

```shell
cmake -S . --preset <preset> -DBUILD_DOCS=1
cmake --build build/<preset> --target docs
```

Generated docs are in `build/<preset>/docs/html`; Doxygen creates that
directory itself, so it does not need to be created beforehand. LaTeX output
is disabled in `cmake/templates/Doxyfile.in` (`GENERATE_LATEX = NO`); enable
it there and create `build/<preset>/docs/latex` before building the `docs`
target if the LaTeX output is wanted.

## Conventions

- nomlib is split into these library targets, each under `src/<target>/CMakeLists.txt`:
  `nomlib-actions`, `nomlib-audio`, `nomlib-core`, `nomlib-file`, `nomlib-graphics`,
  `nomlib-gui`, `nomlib-math`, `nomlib-ptree`, `nomlib-serializers`, `nomlib-system`.

- `export.hpp` is generated by CMake in `src/core/CMakeLists.txt`. Earlier versions
  generated one per library, but this was reduced to the core unit to avoid
  repetitive configure output.

- Existing source files must compile as standard C++14 with the `clang`
  toolchain on Linux, macOS, and Windows.

- New source files may use C++17 without extensions, provided they do not break
  existing contracts or downstream users. The library targets are compiled as
  C++14 unless the build is configured with `-DNOM_USE_CXX17=ON`, which is
  experimental and switches every target to `cxx_std_17`.

- Windows 10 and 11 use Microsoft Visual C++ Build Tools 2022 with the
  `clang-cl` dialect. See `CMakePresets.json` for the general build environment.

- Keep public API changes backward-compatible at the source level.

- Auto-generated files must never be edited by hand:
  - `include/nomlib/config.hpp`
  - `include/nomlib/version.hpp`

- `include/nomlib/export.hpp` is generated by `generate_export_header` in
  `src/core/CMakeLists.txt` into `build/<preset>/src/core/export.hpp` (core's
  build tree) and installed to `<prefix>/include/nomlib/export.hpp`. There is
  no source-tree copy to edit.

- These paths are also off-limits:
  - `tmp`
  - `Resources` (append-only)
  - `docs` (generated docs)
  - `extra`
  - `build` / `build.*`

## git commits style

@.github/commit.md

## semantic versioning

@.github/version.md

## Release Preparation Workflow

When tasked with preparing a release, follow this GitFlow + Semantic Versioning workflow strictly. Rules in `@.github/version.md` and `@.github/commit.md` apply to every step.

### 1. Branch & State Verification

1. Ensure `git status` is clean with zero untracked or uncommitted files.
2. Sync `master` and `dev` with `origin`:

```shell
git checkout master && git pull origin master
git checkout dev && git pull origin dev
```

3. Inspect commits since the latest tag (`git describe --tags --abbrev=0`) to determine the next version (`MAJOR.MINOR.PATCH`) per `@.github/version.md`:

	- `feat!`: or `BREAKING CHANGE:` footer -> **MAJOR** (`X.0.0`) (*Note: public API changes in `nomlib` must remain source-compatible unless explicitly authorized*).
	- `feat:` -> **MINOR** (`x.Y.0`)
	- `fix:` / `perf:` -> **PATCH** (`x.y.Z`)

### 2. Cut Release Branch & Bump Version

1. Cut the release branch from `dev` without a `v` prefix:

```shell
git checkout -b release/X.Y.Z dev
```

2. Update the canonical version number in `cmake/project_version.cmake` so CMake propagates `X.Y.Z` across the build and generated headers.

	- **NEVER** edit `include/nomlib/version.hpp`, `include/nomlib/config.hpp`, or `build/<preset>/src/core/export.hpp` by hand.

3. Update `CHANGELOG.md` (if present) under `## [vX.Y.Z] - YYYY-MM-DD`, grouping commits by `Breaking Changes`, `Added`, `Fixed`, and `Changed`.

### 3. Build & Quality Gates (Mandatory)

Before committing or merging, configure and verify both debug and release presets using the vendored `vcpkg` toolchain:

```shell
cmake -S . --preset debug -DNOM_USE_CCACHE=on -DBUILD_TESTS=1
cmake --build build/debug --target all -j$(nproc)

cmake -S . --preset release-dynamic -DNOM_USE_CCACHE=on -DNOM_INSTALL_GCDB=off
cmake --build build/release-dynamic --target all -j$(nproc)
```

1. **Unit & Visual Tests**: Run `VersionInfoTest` first (to verify `cmake/project_version.cmake` propagated `X.Y.Z` into `version.hpp`), followed by the
remaining unit and visual tests in `build/debug/opt`:

```shell
(cd build/<preset>/opt &&
./ActionTimingCurvesTest
&& ./Audio2Test
&& ./BitmapFontTest
&& ./BMFontTest
&& ./ColorDatabaseTest
&& ./ConsoleLoggerTest
&& ./ConsoleOutputTest
&& ./FileInterfaceTest
&& ./FontCacheTest
&& ./GradientTest
&& ./ImageDiffTest
&& ./ImageTestSetTest
&& ./InitTest
&& ./JsonConfigFileTest
&& ./JsonCppDeserializerTest
&& ./JsonCppSerializerTest
&& ./libRocketDataGridTest
&& ./libRocketTest
&& ./MathTest
&& ./MiniHTMLTest
&& ./NewConsoleOutputTest
&& ./PlatformsTest
&& ./ptree
&& ./RapidXmlDeserializerTest
&& ./RapidXmlSerializerTest
&& ./RenderWindowTest
&& ./SDL2LoggerTest
&& ./SpriteTest
&& ./StateMachineTest
&& ./StringTest
&& ./TextTest
&& ./TimerTest
&& ./TrueTypeFontTest
&& ./UnitTestFrameworkTest
&& ./VersionInfoTest
&& ./VisualUnitTestFrameworkNonDefaultCtorTest
&& ./VisualUnitTestFrameworkTest
```

2. **Example Smoke Checks**: Verify `nom_jsonpp` across `build/release-dynamic/bin/*.json` (running `auctions.json` as a background task and verifying real time is ~10 s or less).

3. **Docs Check**: If public headers changed, verify Doxygen builds cleanly (`cmake -S . --preset release-dynamic -DBUILD_DOCS=1 && cmake --build build/release-dynamic --target docs`). Do not stage or commit anything inside `docs/` or `build/`.

### 4. Commit, Merge Locally & Tag

1. Commit the version bump and changelog on `release/X.Y.Z` following the
**50/72 rule** (`@.github/commit.md`):

```shell
git add cmake/project_version.cmake CHANGELOG.md
git commit -m "chore(release): prepare vX.Y.Z"
```

2. Merge `release/X.Y.Z` locally into `master` with `--no-ff` and create an **annotated** `v`-prefixed tag:

```shell
git checkout master
git merge --no-ff release/X.Y.Z -m "chore(release): merge release/X.Y.Z into master"
git tag -a vX.Y.Z -m "Release vX.Y.Z"
```

3. Back-merge `release/X.Y.Z` locally into `dev` so `dev` receives the updated `cmake/project_version.cmake` and changelog, then delete the temporary release branch:

```shell
git checkout dev
git merge --no-ff release/X.Y.Z -m "chore(release): back-merge release/X.Y.Z into dev"
git branch -d release/X.Y.Z
```

4. Push `master`, `dev`, and the `vX.Y.Z` tag **only when explicitly authorized by the user**:

```shell
git push origin master dev --follow-tags
```

### 5. Release Guardrails

- **Off-Limits Paths**: Never stage or commit changes in `tmp`, `docs`, `extra`, `build*`, `vcpkg_installed`, or `wiki.git`.

- **Runtime Reports**: Save any release verification or audit notes to `.omp/reports/` (gitignored) rather than leaving scratch files in the repo.

- **Immutability**: Never delete, move, or force-push an existing tag (`@.github/version.md` §3).

## Third-party dependencies

- The `vcpkg_installed` directory is managed by vcpkg and must not be edited
  manually. Dependency manifests are `vcpkg.json` and
  `vcpkg-configuration.json`; some dependencies are FetchContent'd (below).

- CMake-managed dependencies are FetchContent'd in `vendor/CMakeLists.txt`:
  - `gtest` — required for unit tests, including `VisualUnitTest`.
  - `jsoncpp`, `rapidxml` — header-only or near-header-only;
    used by `nomlib-serializers`, examples, and unit tests.
  - `gamecontroller_db` (SDL_GameControllerDB) — downloaded on every
    configure; `NOM_INSTALL_GCDB` no longer gates the download.

- Third-party library details and historical notes are in `third-party/README.md`,
  or at https://nomlib.479831.xyz/frs/README.md if the local file is missing.
  Do not assume the versions listed there are current.

## Project wiki

nomlib has a wiki at https://github.com/i8degrees/nomlib/wiki, also available
as the `wiki.git` submodule in the repo root. It is a collection of notes,
ideas, and experiments; treat it as read-only unless asked to review it.

## Test policy

Before finishing a change, run the narrowest test or example that exercises
it. If no existing test covers the new path, create one under `tests/src/<test_name>`
and put headers under `tests/include/nomlib/<test_name>`. Tests must follow
the Google Test v1.11.0 API bundled with the project (see the `GTEST_TAG`
setting in `vendor/CMakeLists.txt`).

## AI Runtime Artifacts

Whenever a subagent finishes or you complete a review pass, immediately
write the output to disk using the `write` tool:

- **Scout findings & observations:** Save to `.omp/reports/scout/<YYYY-MM-DD>-<topic>.md`
- **Security reviews:** Save to `.omp/reports/security/<YYYY-MM-DD>-<scope>.md`
- **General architectural observations:** Save to `.omp/reports/observations/<YYYY-MM-DD>-<topic>.md`

These directories are gitignored runtime scratch; the artifacts are not
expected to be committed.

## vcpkg

- This repository checks out the latest version of `vcpkg` via git submodule
at `vendor/vcpkg`. Even if you find another existing copy of `vcpkg`, i.e.:
`VCPKG_ROOT`, you must disregard this and use the vendored version supplied
here.

- bootstrap of vcpkg goes like this -- from this project's repository root:

```bash
git submodule sync
git submodule update --init
vendor/vcpkg/bootstrap-vcpkg.sh
```
Use vcpkg like this:

```bash
vendor/vcpkg/vcpkg version
```
