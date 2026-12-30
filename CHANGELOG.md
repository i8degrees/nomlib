# Change Log #

## v0.15.3 (2026-12-30) ##

### Fixed
* Upstreamed `001_vcpkg_fixes.patch` from `i8degrees/vcpkg-ports`:
  - Enabled `C` alongside `CXX` in `CMakeLists.txt` (`LANGUAGES CXX C`).
  - Derived `JSONCPP_SOURCE_DIR`, `JSONCPP_INCLUDE_DIR`, and
    `RAPIDXML_INCLUDE_DIR` in `vendor/CMakeLists.txt` from FetchContent's
    `${jsoncpp_SOURCE_DIR}` and `${rapidxml_SOURCE_DIR}` so
    `FETCHCONTENT_SOURCE_DIR_*` overrides work in hermetic builds.
* Applied `002_fix_headers.patch` on `master` to remove leftover `v0.14.0`
  merge residue in `include/nomlib/core/err.hpp`,
  `include/nomlib/core/unique_ptr.hpp`, and `include/nomlib/math/Point2.hpp`.
* Fixed Doxygen missing `README.md` as the main page in
  `cmake/templates/Doxyfile.in`, corrected `@PROJECT_VERSION_PATCH@`
  substitution and `PROJECT_LOGO` path, and expanded `FILE_PATTERNS` to
  include `*.c`, `*.cpp`, `*.md`, `*.markdown`, and `*.txt`.

### Changed
* Added `github-markdown-css` stylesheets and `highlight.js` assets under
  `Resources/doxygen/` and updated `Resources/doxygen/header.html` and
  `Resources/doxygen/footer.html`.
* Updated `AGENTS.md` with the full list of unit and visual test executables.

## v0.15.2 (2026-12-26) ##

### Fixed
* Fixed 2-argument string comparison overloads in `src/core/strings.cpp`
  (`compare_cstr_sensitive`, `compare_string_sensitive`,
  `compare_cstr_insensitive`, `compare_string_insensitive`) truncating
  comparisons to `min(len1, len2)`, which caused prefix collisions in
  `nom::VString` (`PropertyTreeTest.OperatorConstructObjectValues`) and
  `ActionTimingCurves`. Added prefix regression assertions in `StringTest`.
* Fixed inverted empty-string environment variable fallback checks in
  `src/system/unix/UnixFile.cpp` (`user_app_support_path`, `user_home_path`,
  `system_path`, `system_temp_path`) uncovered by the string comparison fix,
  and added regression coverage in `FileInterfaceTest`.
* Fixed `VisualUnitTest::on_run()` dropping the renderer's configured scale
  (e.g. `set_scale(2, 2)` in `GradientTest.Margins`) when switching to the
  offscreen `capture_target` render target.
* Updated `TrueTypeFontTest.LiberationSerifBold` expected text width from
  `239` to `247` to match FreeType 2.14.3 and the reference image.

### Changed
* Documented the GitFlow + SemVer Release Preparation Workflow in
  `AGENTS.md`.

## v0.15.1 (2026-12-25) ##

* Merged `feature/StateMachine-v2` into `dev` for the `0.15.1` release.

* Cleaned up `.github/commit.md` formatting (heading casing, fenced template
  with `<type>[optional scope]:` prefix, and standard `-` list spacing).

* Replaced all direct SDL2 usage in `examples/nom_paint/paint.cpp` with
  `nom::` APIs and added missing engine wrappers and fixes:
  - Added `nom::Key` and `nom::KeyMod` key/modifier definitions to
    `nomlib/system/Event.hpp` (compile-time verified against SDL2) and
    `nom::start_text_input()`, `nom::stop_text_input()`, and
    `nom::is_text_input_active()` to `nomlib/system/EventHandler.hpp`.
  - Added `nom::WindowFlags` (`WINDOW_RESIZABLE`, `WINDOW_HIDDEN`, etc.) to
    `nomlib/graphics/RenderWindow.hpp`, `Renderer::read_pixels(Image&)` to
    `nom::Renderer`, and `Image::blit(Image&)` to `nom::Image`.
  - Fixed a heap memory leak (`new SDL_Rect`) in `Renderer::set_clip_bounds()`
    and a null-dereference / double-free bug in `Image::set_colorkey()`.
  - Migrated `examples/nom_paint/paint.cpp` off `#include <SDL.h>` to
    `nom::PIXEL_FORMAT_ARGB8888`, `nom::WINDOW_RESIZABLE`, `nom::Key`,
    `nom::KeyMod`, `nom::start_text_input()` / `stop_text_input()`,
    `nom::sleep()`, `Image::blit()`, `Texture::Access::RenderTarget`, and
    `Renderer::read_pixels()`.
  - Added unit tests in `RenderWindowTest` (`RendererReadPixelsIntoImage`,
    `ImageBlit`, `SetClipBounds`, `TextInputHelpers`) and `TextTest`
    (`TextShellQuoteTest.ExclamationMarkQuoting`).

* Fixed `nom::TrueTypeFont` shared-font point-size clobbering and added
  UTF-8 / `printf(1)`-style escape support to `nom::Text`:
  - Stored per-point-size `FontMetrics` in `nom::FontPage` and cached
    `std::shared_ptr<TTF_Font>` handles per size in `nom::TrueTypeFont`, so
    `newline(character_size)`, `kerning(..., character_size)`, and on-demand
    Unicode glyph rasterization no longer get overwritten when multiple
    `nom::Text` instances share one `nom::Font` at different sizes.
  - Updated `TrueTypeFont::glyph_rect()` to treat `Texture::maximum_size() <= 0`
    (e.g. SDL2's software renderer) as uncapped up to 16384px, and fixed
    `Text::update()` to check actual `glyphs_texture_` width/height instead
    of the last-glyph `size()` to avoid recreating the atlas texture on
    every update.
  - Added opt-in `printf(1)` escape interpretation
    (`Text::set_interpret_escapes()`, `Text::unescape()`,
    `Text::shell_quote()`, `Text::format()`) and on-demand UTF-8 / Unicode
    glyph rasterization (`\uHHHH`, `\UHHHHHHHH`), with unit test coverage
    in `TextTest` (including `SharedFontIndependentPointSizes`).

* Updated `nom_paint` and `nom_font` text handling:
  - Raised `MAX_TOOL_SIZE` in `examples/nom_paint/paint.cpp` from `40` to
    `96`, mapped text point size directly (`8..96pt`), added live
    `Ctrl+-`/`Ctrl+=` text resizing and `Shift+Enter` newlines while typing,
    enabled escape interpretation, cached HUD `Text` instances, and hardened
    the brush, rectangle outline, and circle outline tools/previews for
    sizes up to `96`.
  - Enabled escape interpretation and added `-q`/`--shell-quote` (`%q`) to
    `examples/nom_font/renderfont.cpp`.

## v0.15.0 (2026-12-25) ##

* Added GIMP palette (`.gpl`) importing and JSON exporting to
  `nom::ColorDatabase`:
  - Implemented `load_gpl()` (filename and `std::istream` overloads) with
    `GIMP Palette` header validation, `Name:` and `Columns:` metadata,
    comment/whitespace/CRLF handling, unnamed `#rrggbb` fallback, and
    duplicate-key disambiguation while preserving existing entries on failure.
  - Added insertion-order preservation (`entries()`), `clear()`, `size()`,
    `empty()`, `colors()`, `name()`, `columns()`, and `color_to_hex()`.
  - Implemented `export_json()` (`std::string`, `std::ostream`, and filename
    overloads) emitting `{"color": "#rrggbb", ...}` with RFC 8259 string
    escaping, plus unit test coverage in `ColorDatabaseTest`.

* Overhauled the `nom_paint` example (`examples/nom_paint`):
  - Added `--palette=<file.gpl>` CLI loading and JSON palette export via
    `--export-palette=<file.json>` or the `E` hotkey (`palette.json`), with
    dynamic swatch grid layout, color-name tooltips, and active color display.
  - Fixed undo/redo deep-copy snapshots and history count tracking, live
    pencil/eraser texture updates, canvas alignment and pixel format
    consistency, `nom::Line`/`nom::Rectangle` drawing helpers, hollow thick
    circle outlines, flood-fill visited/gradient region tracking, text tool
    input isolation and offscreen render-target stamping onto the canvas,
    non-overlapping status panel layout, 256 unique default swatches, resize
    logical scaling, window close handling, and frame pacing.
  - Cleaned up `examples/nom_paint/CMakeLists.txt` (fixed `CURR_YEAR`,
    version string, duplicate `POST_BUILD`, `set_rpath()`, and
    `copy_framework_dep()`).

* Replaced the third-party TCLAP dependency with a shared internal C++14
  command-line parser in `nomlib-system` (`CommandLineOption`,
  `parse_command_line_options()`, `print_options_help()`,
  `skip_init_option()`):
  - Migrated `nom::UnitTest` / `nom::VisualUnitTest` (`TestArgs`),
    `ActionTest`, and `examples/nom_font` (`renderfont.cpp`) off TCLAP,
    preserving pre-init relative font path resolution, strict numeric
    validation, and combined `--help`/`--version` output.
  - Added parser unit tests to `InitTest` and `TestArgs` coverage to
    `UnitTestFrameworkTest`.
  - Removed TCLAP from `vendor/CMakeLists.txt`, all target CMake files,
    `README.md`, `LICENSES.md`, `third-party/README.md`, and `AGENTS.md`.

* Implemented `--help`/`-h`/`--version` and `InitResult`-based CLI parsing
  for all `NOM_TEST_FLAG` parameters in `nom::UnitTest` /
  `nom::VisualUnitTest` (modeled after `src/system/init.cpp`):
  - Added `print_test_help()`, `parse_test_command_line()`, `InitResult`-
    returning `init_test()`, and `init_test_env()` (preserving the legacy
    `void init_test()` wrapper), listing every `NOM_TEST_FLAG` option plus
    any test-specific `TCLAPArgs` (such as `ActionTest`'s flags).
  - Placed the `NOM_TEST_FLAG` help section directly below Google Test's
    usage output and above `nom::init()`'s `Usage: nomlib` output.
  - Added `--compare=DIR` / `--message=TEXT` support and ignored engine
    flags (`--priority`, `--ratelimit`, `--no-ratelimit`) in the test parser
    so engine and test flags compose cleanly.
  - Updated `main()` across all unit and visual test executables to use
    `nom::init_test_env()` and exit `0` on `--help`/`--version`, with unit
    test coverage in `UnitTestFrameworkTest`.

* Hardened visual unit test screenshot capture, image diffing, and overwrite
  logging:
  - `VisualUnitTest::on_run()` now renders frames into a fixed-size off-screen
    `SDL_TEXTUREACCESS_TARGET` texture matching `this->resolution()` (when
    supported) before capturing screenshots and blits the result to the
    window, preventing tiling window managers from resizing captured PNGs.
  - Added `Renderer::pixels(Size2i* out_size)` and updated
    `RenderWindow::save_png_file()` / `save_screenshot()` to capture the
    pixel buffer and output dimensions atomically in one `output_size()`
    query.
  - `ImageDiff::comparison_algorithm()` now logs mismatched or invalid image
    dimensions and fails the test cleanly (`results.passed = false`) instead
    of aborting on `NOM_ASSERT`, with regression coverage in `ImageDiffTest`.
  - Switched `-f`/`--force` overwrite notices in `UnitTest.cpp` and
    `VisualUnitTest.cpp` from `std::cout` to
    `NOM_LOG_INFO(NOM_LOG_CATEGORY_TEST, ...)`, ensuring INFO priority and
    disabling console rate-limiting so every overwrite notice is printed.

* Added `platform_stamp` metadata rows (`OS Name`, `OS Version`,
  `Architecture`, `Hostname`) below `Comment` in `HTMLTestResultWriter` info
  tables whenever a loaded `ImageTestSet` includes a non-empty stamp (omitting
  them for legacy `info.json` files), with unit test coverage in
  `ImageTestSetTest`.

* Fixed a static initialization order fiasco where `NOM_VERSION` evaluated to
  `0.0.0` during static construction (such as `VisualUnitTest::visual_test_`,
  causing `0.0.0-<sha>` in `info.json` and HTML reports): made `VersionInfo`
  constructors `constexpr` with a defaulted destructor so `NOM_VERSION` is
  constant-initialized, and backed `nom::revision()` with `constexpr`
  `priv::short_git_revision`.

* Added console notices when `-f`/`--force` is used in visual unit tests:
  `nom::init_test()` prints a startup notice that existing output files will
  be overwritten, and `VisualUnitTest::on_frame_end()` prints each existing
  output image path as it is overwritten.

* Fixed `VisualUnitTest::~VisualUnitTest()` aborting on the `info.json`
  assertion when re-running visual unit tests with `-r` against an already
  populated `Reference/` directory without `-f`/`--force`. It now logs an
  error instructing the user to pass `-f`/`--force` and reserves the
  assertion for genuinely orphaned `info.json` files or unexpected `info.json`
  files in comparison runs.

* Added a `platform_stamp` object (`os_name`, `os_version`, `architecture`,
  `hostname`) to `ImageTestSet` so every saved `info.json` (including `-r`
  reference image sets) records host platform metadata via
  `nom::get_system_info()`, with backward-compatible loading for legacy
  `info.json` files and unit test coverage in `ImageTestSetTest`.

* Moved `include/nomlib/platforms.hpp` to `include/nomlib/core/platforms.hpp`
  and `src/platforms.cpp` to `src/core/platforms.cpp`, and implemented
  `nom::SystemInfo` / `nom::get_system_info()` backed by split platform
  translation units (`src/core/platforms/{windows,darwin,unix}/sys_info.cpp`).
  Updated `nom_devinfo` to print the new OS name, OS version, architecture,
  and hostname fields under system RAM, and added `PlatformsTest`.

* Finished removing the legacy `revision.hpp` / `revision.cpp` setup: deleted
  `include/nomlib/revision.hpp`, removed its redundant `#include` from
  `src/version.cpp` (`GIT_REVISION` is generated directly in
  `include/nomlib/version.hpp`), updated the stale comment in
  `src/CMakeLists.txt`, and cleaned up remaining entries in `.gitignore`,
  `nomlib.sublime-project`, and `AGENTS.md`.

* Added positional file-path CLI support to `nom_astream`
  (`nom_astream [options] [path/file.ogg]`) and `nom_aplay`
  (`nom_aplay [options] [path/file.wav]`), displaying the active filename in
  the window title, validating file existence/format, and printing usage and
  controls on `--help` while preserving the default bundled demo tracks when
  no path is given. Gave `nom_aplay` full interactive control parity with
  `nom_astream` (`k` pause/resume, `m` mute, `UP`/`DOWN` volume, `LEFT`/`j`
  and `RIGHT`/`l` seek, `Shift+N`/`Shift+P` jump with EOF replay), skipped
  caching failed opens in `SoundManager::add_sound()`, and preserved
  pre-attach seek offsets in `ALSoundSource::attach_source()`.

* Added master mute (`mute()`, `unmute()`, `muted()`) and playback state /
  pause controls (`SoundSourceState`, `playback_state()`,
  `set_playback_state()`, `pause()`, `paused()`) to `nomlib-audio`, wired into
  `nom_astream` (`m` mute, `k` pause/resume, `Shift+N`/`Shift+P` jump to
  start/end, `j`/`l` seek, with EOF replay). Also hardened `nomlib-audio` by
  initializing `SoundFileReader::fp_` and `OggSound::sfp_`, removing
  `OggSound::stream__()`, fixing non-streaming `AL_SEC_OFFSET` and duplicate
  `alSourcePlay()`, fixing `ALAudioRenderer` source-priority slicing,
  `alGenSources` error checking, and the `AL_FORMAT_MONO16` typo, reducing
  sample buffer over-allocation in `Sound`/`StreamSound`, freeing sounds in
  `SoundManager::remove_sound()`, and adding mute and pause/resume tests to
  `Audio2Test`.

* Hardened the logging subsystem across `ConsoleLogger`, `SDL2Logger`,
  `ConsoleOutput`, `NOM_LOG_*` macros, and CLI initialization:
  - `--priority DEBUG` and `--priority VERBOSE` now automatically disable
    console rate limiting unless `--ratelimit` is explicitly given, so debug
    and verbose logs are no longer silently dropped. Added `--no-ratelimit` to
    disable rate limiting for any priority level.
  - Messages at `ERROR` and `CRITICAL` priority now write to `std::cerr`
    instead of `std::cout` in both `ConsoleLogger` and `SDL2Logger`.
  - Made category priorities atomic and serialized console output writes
    across threads; guarded `SDL2Logger::initialize()` with `std::call_once`.
  - Added bounds checks on priority prefix lookups, null-string guards,
    positive window validation in `LogRateLimiter`, and removed the duplicate
    newline in `SDL2Logger`.
  - Short-circuited `NOM_LOG_MESSAGE` on priority before evaluating arguments
    and wrapped logging macros in `do { ... } while (0)`.
  - Fixed `ConsoleOutput` default construction, stream-matched ANSI/console
    color output and TTY detection on Unix and Windows, and skipped backend
    allocation when color is disabled.

* Added source-aware seeking (`playback_position()` and `seek()` on
  `ISoundSource`/`ALSoundSource`, `playback_position()` and `seek_sound()` on
  `IAudioDevice`/`ALAudioRenderer`) that flushes queued OpenAL stream buffers,
  refills from the new offset, and keeps `stream_pos_`/`time_left_` in sync.
  Updated `nom_astream` to filter `KEY_PRESS` events, use true frame-delta
  audio updates, refresh on window expose/resize, print clamped master volume,
  and bind `UP`/`k`, `DOWN`/`j`, `LEFT`/`a`, and `RIGHT`/`d`. Added seek
  regression coverage to `Audio2Test`.

* Added virtual `position()` and `seek()` methods to `nom::audio::Sound`,
  implemented for `OggSound` and `StreamSound`. Updated `nom_astream` with
  playback seek controls (`LEFT`/`a` rewinds 4 seconds, `RIGHT`/`s` seeks
  forward 4 seconds) and `j`/`k` volume shortcuts.

* Fixed OpenAL teardown errors on `Sound` destruction at exit in `nom_aplay`,
  `nom_astream`, and `Audio2Test`. `nom::audio::shutdown_audio()` now releases
  audio sources first, frees cached `Sound` buffers while the OpenAL context
  is still active, and destroys the context and device last. Also fixed
  `ALAudioRenderer::release()` / `ALAudioContext::release()` idempotency,
  removed the null-context `AL_CLEAR_ERR()` before `alcCloseDevice()`, fixed
  mismatched `delete` vs `delete[]` for `Sound::samples_`, and added
  `AudioDeviceLocator::initialized()` plus shutdown regression tests.

* Add getter to master gain level on audio device so we can implement basic
volume control actions in the `nom_astream` example. The `UP` and `DOWN` arrow
keys will let you adjust the gain level by its normal, `0.0f` to `1.0f`.

* Fix resource path use in `JsonConfigFileTest` by updating its file API use
to nom::filesystem era. This test can now be ran to completion. This grants
me being able to remove copy of resources to the test dir on every cmake 
build.

* `nom_aplay` and `nom_astream` open windows titled with their example names.
  Close the window or press Ctrl+C in the terminal to end playback.

* Added `--ratelimit SECONDS` and `--ratelimit=SECONDS` to configure the
  shared console-log rolling window from 1 to 999 seconds. The default is 60
  seconds; the existing message cap is unchanged. Invalid values are rejected
  before initialization.

* Fixed JSON serialization of top-level object members, including scalar and
  null values.

* Added `SerializerOptions::HumanInline` for readable JSON with source-order
  object members, inline openings, and no whitespace-only lines.

* Moved `nom_cursors` cursor and mouse state diagnostics to INFO level.

* Fixed visual-test output directory initialization on Unix. The Documents
  path now honors `XDG_DOCUMENTS_DIR` and falls back to `$HOME/Documents`;
  missing output directories are created by the test framework.

* Fixed a shutdown crash with verbose logging, including in
  `nom_state_transition`. Console rate limiting remains available to traces
  emitted by global destructors.

* Limited console logging, including traces through WARN, to three messages
  per rolling minute across categories and console backends. ERROR and
  CRITICAL bypass the cap. Configure it with `ConsoleLogger::set_rate_limit`
  or `SDL2Logger::set_rate_limit`; zero disables limiting.

* Updated `nom_state_transition` to render its fade overlay with nomlib's
  `Rectangle` and `Color4i` APIs and handle controls through nomlib events.
  Removed the direct SDL header and API calls. The example measures elapsed
  frame time, presents after drawing, dispatches events once, and reports
  application initialization failures. Space and Return retain their green
  and magenta screen transitions.

* Added a board image resource and two fade-transition destinations to
  `nom_state_transition`. The `return` and `space` keys select black and white 
  screens; resource lookup is relative to the executable.

* Restored the existing numeric logging category IDs and appended the new
  categories after the legacy custom-category value. State-machine traces now
  use the dedicated state-tracing category for independent filtering.

* Added a status-returning engine initialization interface for help, version,
  and errors. Command-line parsing completes before directory changes or
  third-party initialization, and help/version requests return control to the
  application. Application-specific arguments remain available to their own
  parsers.

* Refactored `nom::StateMachine` onto an explicit stack model. Stack
  operations are now queued and applied when the pending changes are flushed,
  so a state may request a transition from within its own event or update
  handler without destroying itself while its handler is still running. Added
  `nom::StateMachine::push`, `replace`, `pop`, `clear` and `replace_underlying`,
  plus the `push<T>(args...)` and `replace_underlying<T>(args...)` factory
  templates. Events are dispatched from the top-most state downwards and stop
  at the first state that consumes the event; updates are dispatched from the
  top-most state downwards and stop at the first state that returns `FALSE`;
  every state of the stack is drawn from the bottom-most state upwards, so the
  top-most state covers the states beneath it.

  Removed the deferred-state API (`nom::StateMachine::set_deferred_state`,
  `nom::StateMachine::next_state_id`), the `nom::IState::Flags::OpaqueUpdate`
  and `nom::IState::Flags::OpaqueRender` flags and their `BackUpdate` and
  `BackRender` aliases, and the `nom::IState::Type` slot types.
  `nom::IState::on_update` now returns `BOOL`.

  Added the `nom_state_transition` example, which demonstrates a fade
  transition overlay that replaces the screens beneath itself at the midpoint
  of the animation.

* Added `nom::ConsoleLogger`, an SDL-independent category and priority based
  console logger that derives from `nom::ConsoleOutput` and mirrors SDL2's
  logging API. Categories and priorities now live in the SDL-free
  `LogTypes.hpp`, with values matching SDL2's enums and compile-time parity
  checks in `SDL2Logger.hpp`. `ConsoleLogger` owns its own category priority
  table, so nomlib's custom categories are not limited by SDL's fixed-size
  table. `NOM_LOG_*` macros now use `ConsoleLogger` by default; define
  `NOM_USE_SDL2_LOGGER` to keep using `SDL2Logger`. Added
  `ConsoleLoggerTest` with six tests covering default priorities, per-category
  and global priority changes, reset, prefix output, filtering and `uint8_t`
  handling. `nom::init` now accepts `--priority LEVEL` or `--priority=LEVEL`
  to set every category's logging priority.

* Replaced the compile-time `DEBUG` and `VERBOSE` guards in `src/audio` and
  their direct `std::cout` / `std::cerr` debug output with `NOM_LOG_DEBUG` and
  `NOM_LOG_VERBOSE` calls under `NOM_LOG_CATEGORY_AUDIO`. Removed the
  corresponding `target_compile_definitions` from `src/audio/CMakeLists.txt`;
  filtering is now controlled at runtime through the logger's category
  priorities. `Sound::filename_` is no longer conditional on `DEBUG`.

* Unified function tracing under `NOM_LOG_TRACE(category, priority)`, replacing
  `NOM_LOG_TRACE_PRIO` and converting all one-argument call sites to pass
  `NOM_LOG_PRIORITY_DEBUG` explicitly. Audio tracing uses
  `NOM_LOG_CATEGORY_AUDIO`, so it follows the audio category's runtime
  filtering.

* Disabled internal logging in `examples/nom_astream` by setting all logger
  category priorities to `NOM_LOG_PRIORITY_CRITICAL`.

* Migrated example and test call sites from `SDL2Logger::set_logging_priority`
  to `ConsoleLogger::set_priority` so runtime filtering applies to the default
  backend. `SDL2LoggerTest` remains unchanged and continues to exercise the
  SDL2 path.

* Added repository-root `.clang-format` and `.clang-tidy` specifications
  derived from `.github/cpp_style_guide.md`, and un-ignored both files in
  `.gitignore`. The formatter encodes the 78-column limit, two-space indent,
  brace and parenthesis spacing, left-bound pointer alignment and access
  modifier indentation. The tidy config enables the guide's mechanical checks
  and treats warnings as errors. Neither is run by CI; apply them to new code
  and to files you already touch.

* Lowered the documented line length limit from 80 to 78 characters.

* Documented the project's commit conventions and versioning policy in
  `AGENTS.md`: the 50/72 rule for commit messages, the commit template, the
  conventional commit types and how to mark breaking changes, and the
  Semantic Versioning specification along with the rule that MAJOR, MINOR, and
  PATCH increments follow incompatible API changes, new backward compatible
  functionality, and backward compatible bug fixes respectively.

* Documented in `AGENTS.md` how to set up a Python virtual environment for
  the `nom_gamecontroller_ev` example: the harness at
  `scripts/virtual_gamepad.py` needs the `evdev` package (the PyPI
  distribution name; the upstream project is `python-evdev`) and nothing else
  outside the standard library. The instructions note that the environment
  must be active when CMake configures, because the check that registers the
  `GameControllerVirtualInput` test runs at configure time.

* Corrected the project instructions in `AGENTS.md`: the public API
  documentation section now shows the `docs` target build step, and notes that
  Doxygen creates `build/<preset>/docs/html` itself while LaTeX output is
  disabled; the C++17 convention now records that the library targets are
  built as C++14 unless `-DNOM_USE_CXX17=ON` is given.

* Added `.venv/` and `venv/` to `.gitignore`.

* Fixed `examples/nom_devinfo/device_info.cpp`. The SDL2 version string was
  assembled with the comma operator and an omitted `+`, which assigned an `int`
  to `std::string` and broke the build. The OpenGL version was printed as a
  single character read through `*glGetString()` without a null check; it is
  now reported as the full string. The platform report labeled the CPU cache
  line size as an L1 size and SDL's MiB system-RAM value as bytes. The example
  also includes the standard library headers it uses (`<iostream>`, `<string>`,
  `<cstdlib>`) instead of relying on transitive includes, and no longer has an
  unused `SDL_revision.h` include or an empty `#else` branch.

* Corrected the project instructions in `AGENTS.md`: `export.hpp` is generated
  into `build/<preset>/src/core/export.hpp` and installed to
  `<prefix>/include/nomlib/export.hpp`, so it no longer appears in the list of
  hand-editable source files; `src/revision.cpp` was added to that list.

* Renamed the `nom::StateMachine` PDA transition methods: `pop_to_parent()` is
  now `pop()`, `push_child()` is now `push()`, `replace_state()` is now
  `replace()`, and the private `can_push_child()` helper is now `can_push()`.
  The behavior of each method is unchanged. The
  `nom::TransitionAction::PopToParent` enumeration member is unchanged, as it
  names a distinct action from `TransitionAction::Pop` (which pops a single
  state). Updated the call sites in
  `examples/nom_gamecontroller_ev/gamecontroller_events.cpp` and
  `tests/src/system/StateMachineTest.cpp`.

* Fixed `cmake --install` failing due to a missing `licenses` directory by
  installing `LICENSES.md` from the project root instead.

* Fixed the installed header layout for `nomlib-audio`. The `FILE_SET HEADERS`
  `BASE_DIRS` entries for the OpenAL and OggSound headers now use
  `${HDR_BASE}` instead of `${HDR_BASE}/audio`, so the headers install under
  the correct `nomlib/` prefix. `include/nomlib/system/filesystem.hpp` now
  includes the generated `export.hpp` as `"export.hpp"`, matching every other
  public header.

* Corrected the example- and test-related instructions in `AGENTS.md`: the
  CTest `GameControllerVirtualInput` registration requires `BUILD_EXAMPLES=ON`
  and `BUILD_TESTS=ON` on Linux with `python-evdev` and `/dev/uinput` access;
  new tests should target the bundled Google Test v1.11.0 rather than v10.x;
  and the `nom_jsonpp` example's input files are scoped to the build tree's
  `bin` directory (e.g. `build/<preset>/bin/*.json`) so the third-party
  fixtures fetched into `_deps` are not part of the check.

* Documented in `AGENTS.md` that the dependencies declared in
  `vendor/CMakeLists.txt` are fetched with CMake's FetchContent, including the
  `gamecontroller_db` (SDL_GameControllerDB) download that happens on every
  configure — `NOM_INSTALL_GCDB` no longer gates it.

* Pointed the `VCPKG_ROOT` environment variable at the `vendor/vcpkg` git
  submodule in `CMakePresets.json`.

* Fixed `nom::StateMachine` stack-predecessor semantics and state id queries.
  The predecessor update/render flags are now named `OpaqueUpdate` and
  `OpaqueRender` and still target the immediate predecessor state
  (`states_[size() - 2]`). The old `BackUpdate` and `BackRender` names remain
  as deprecated aliases for source compatibility. Added
  `StateMachine::empty()` and made `current_state_id()` return `0` on an empty
  stack instead of asserting. `next_state_id()` now reports the deferred
  transition target while one is queued.

* Extended `tests/src/system/StateMachineTest.cpp` with regression tests for
  the predecessor update/render behavior, empty-stack id accessors, and
  `next_state_id()` deferred transitions. Replaced the wall-clock sleeps in
  `SixConcurrentStates` with deterministic `update(1.0f)` calls.

* Added event-driven pushdown-automaton support to `nom::StateMachine`.
  Introduced `StateSymbol`, `EventSymbol`, `TransitionAction`, `Transition`,
  `StateDescriptor`, `TransitionTable`, and `IState::symbol()` / `set_type()`.
  Added `register_state()`, `push_state()`, `push()`, `pop_state()`,
  `pop()`, `replace()`, `current_state_symbol()`, and
  overloads for event-driven transitions with
  `on_event(EventSymbol, const Event*)`. Implemented hierarchy validation
  for `push()`, exact/wildcard transition lookups, optional fallback
  resolver, and multi-pop `pop()` in `update()`.

* Extended `tests/src/system/StateMachineTest.cpp` with PDA regression tests
  covering replace/push/pop transitions, multi-pop `pop()`,
  hierarchy-validated `push()`, and wildcard transitions.

* Changed `StateDescriptor::factory` to `std::function<IState::unique_ptr(void*)>`
  so registered state factories can receive per-instance data from
  `push_state()`, `push()`, and `replace()`.

* Refactored `examples/nom_gamecontroller_ev/gamecontroller_events.cpp` to
  use the new PDA API. `WaitingState` and `PlayingState` are now registered
  via `register_state()` and transitioned with `push_state()`,
  `push()`, `pop()`, and `replace()`. Device IDs are
  passed to the `PlayingState` factory through the user-data pointer. Added a
  `PauseState` overlay pushed by the start button from `PlayingState` and
  popped back to `PlayingState` with the start button, demonstrating the
  `push`/`pop` stack pattern.

* Fixed `examples/nom_gamecontroller_ev` pause/resume overlay. Merged
  `PlayingState` input actions into a single `input_context()` ("playing")
  so the state machine disables all action bindings when `PauseState` is
  pushed, preventing the start button from re-triggering the pause overlay.
  Also made `PlayingState` and `PauseState` bind their actions for every
  connected game controller instead of just the active one.

* Fixed `examples/nom_gamecontroller_ev` controller reconnection when a
  controller is removed while another remains. `Run()` now queues the
  reconnect until after `pop(STATE_WAITING)` completes, rather
  than calling `on_game_controller_add()` directly from the removal event.

* Added per-game-controller colors to `examples/nom_gamecontroller_ev`.
  `App` now stores a color per button and axis rectangle; the input callbacks
  update the color based on the joystick instance ID that produced the event,
  so each player's input is visually distinct.

* Added `NOM_GC_VERBOSE` environment variable to
  `examples/nom_gamecontroller_ev/gamecontroller_events.cpp`. When set to `1`,
  the example logs every game controller button press and axis motion event
  for end-to-end verification.

* Added `scripts/virtual_gamepad.py`, a python-evdev harness that creates a
  virtual Logitech F310 controller and exercises pause/resume, each button,
  each analog axis, and the d-pad in `nom_gamecontroller_ev`.

* Added an optional CTest integration test `GameControllerVirtualInput` in
  `tests/CMakeLists.txt` that runs `scripts/virtual_gamepad.py` against the
  built `nom_gamecontroller_ev` executable on Linux systems with
  python-evdev installed.

* Fixed `release-dynamic` and install generation missing CMake resource helpers.
  Added `install_resource_dir()` and `install_resource_file()` to
  `cmake/functions.cmake`, defined `NOMLIB_RESOURCES_DIR` and
  `NOM_EXAMPLES_RESOURCES_DIR` in `CMakeLists.txt`, and corrected a typo in
  `examples/nom_jsonpp/CMakeLists.txt` (`list(SET SHARED_ASSETS ...)` →
  `set(SHARED_ASSETS ...)`). `cmake --install` now succeeds and emits
  `libnomlib-*.so.0.14.0` plus headers, resources, pkg-config and CMake
  config files.

## v0.14.0 (2026-11-18) ##

* Merged `feature/AudioEngine-v2` into `dev` for the `0.14.0` release.
  This consolidates the new libsndfile-based audio2 subsystem,
  `nom::filesystem` enhancements, `nom::StateMachine` / `nom::InputStateMapper`
  integration, and the `nom_paint`, `nom_app_ex`, `nom_gamecontroller_ev`
  example updates.

* Added `nom::filesystem::path::lexically_normal()` plus free
  `nom::filesystem::absolute()`, `canonical()`, and `weakly_canonical()`.
  These mirror `std::filesystem`'s path resolution operations:
  `lexically_normal()` collapses `.` and `..` syntactically,
  `canonical()` resolves symlinks and normalizes existing paths, and
  `weakly_canonical()` canonicalizes the existing prefix while preserving
  missing trailing components. POSIX implementations use `realpath()`;
  Windows implementations use `GetFinalPathNameByHandleW()`.

* Fixed `nom::EventHandler::remove_event_watch` matching by using
  `std::function::target_type()` instead of the broken `target<event_filter>()`
  comparison. Distinct lambda-backed watchers are now removed precisely.

* Added `nom::InputStateMapper::remove_event_handler()` and made
  `set_event_handler()` idempotent. Installing the same handler twice is now
  a no-op, and calling `set_event_handler()` with a different handler detaches
  the previous watch first.

* Added `nom::IState::input_context()` hook so states can declare a
  `nom::InputStateMapper` context key.

* Extended `nom::StateMachine` with `set_input_mapper()` / `input_mapper()`
  and automatic per-state input context lifecycle management: contexts are
  activated after `on_init` and `on_resume`, disabled after `on_pause`, and
  erased after `on_exit`. Also fixed the pop/resume branch to clear
  `next_state_.deferred` / `next_state_.data`, preventing double-pops.

* Added `tests/src/system/StateMachineTest.cpp` with `StateMachineTest`
  covering keyboard, mouse button, joystick button, and game controller button
  input callbacks triggering deferred state transitions, plus
  `EventHandler`/`InputStateMapper` lifecycle tests.

* Rewrote `examples/nom_gamecontroller_ev/gamecontroller_events.cpp` to use
  `nom::StateMachine` and per-state input contexts for keyboard, game controller
  button, and game controller axis mappings. Controller connection/disconnection
  now transitions between `WaitingState` and `PlayingState`, with contexts
  managed automatically by the state machine.

* Added `examples/nom_paint`, a pixel paint program using `nom::Image`, `nom::Texture`, and `nom::EventHandler`. Features include pencil, eraser, outline and filled rectangles and circles, flood fill with optional vertical gradient, and text stamping; a left-hand toolbar with shape icons and hover tooltips; a 16×16 color palette grid built from the 16 basic HTML colors with white at the first swatch and black at the last; per-tool size control from 1 to 40 pixels; undo/redo history; and PNG save/load.

* Reworked nomlib-audio streaming to use `nom::StreamSound` backed by
  `libsndfile` for all streamed audio (OGG, WAV, FLAC, etc.). Fixed buffer
  size/duration accounting, removed the hardcoded compressed-bitrate divisor,
  and aligned chunk size with the previous `OggSound` implementation,
  eliminating the periodic static/click. Removed the `LOAD_WAV` compile
  definition; libsndfile is now linked unconditionally while `USE_LIBOGG`
  and the `OggSound` path remain in place.

* Fixed streaming audio temporary-emitter cleanup so emitters are deleted once
  playback finishes, using `time_left_` instead of the `state_` workaround.
  Streaming sources now track remaining playback time via per-buffer
  durations consumed by OpenAL.

* Made `ISoundSource::set_volume` virtual and added an `ALSoundSource`
  override that applies the OpenAL `AL_GAIN` immediately, removing the latency
  previously observed when changing a streaming source's volume.

* Fetched `SDL_GameControllerDB` unconditionally in `vendor/CMakeLists.txt`
  so the community game controller mapping database is always available to
  examples. The `master` download is now pinned to commit
  `9d63598d49a62b19580fc63aed6cdf906be8e1d6` with an updated SHA512 hash.

* Refactored `examples/nom_gamecontroller_ev` resource handling to resolve
  `Resources/SharedSupport` at runtime relative to the executable, matching
  `examples/GameOfLife`. Development builds now copy `gamecontrollerdb.txt`
  into `<build>/bin/Resources/SharedSupport`, and the executable directory is
  normalized with `realpath()` to survive unusual relative `argv[0]` values and
  launcher paths.

* Added `nom::filesystem::directory_entry` and `nom::filesystem::directory_iterator`
  for POSIX directory iteration (Windows via `FindFirstFileW`). Includes range-based
  `for` support and skips `.` and `..` entries, matching the Boost.Filesystem
  `tut3.cpp` behavior.

* Extended `nom::filesystem::path` with element iterators (`begin`, `end`) and
  `make_preferred()`, allowing paths to be decomposed element-by-element and to
  normalize separators to the platform's preferred form.

* Added `tests/src/system/FileInterfaceTest.cpp` cases for status queries
  (`exists`, `is_regular_file`, `is_directory`, `file_size`), directory
  iteration, directory contents sorted by filename (mirroring Boost.Filesystem
  `tut4.cpp`), empty directories, missing directories, file sizes, and Unicode
  path constructors (mirroring Boost.Filesystem `tut2.cpp`, `tut3.cpp`,
  `tut4.cpp`, and `tut5.cpp`).

* Hardened `nom::filesystem` based on code review: fixed the Windows build
  (`to_wide_path` helper ordering and `<cwchar>` include), fixed doubled-separator
  output when appending to a path with a trailing separator, made `remove()`
  use `lstat` on POSIX so symlinks to directories are unlinked, switched
  Windows `file_size()` to `_wstat64`, corrected `is_absolute()` after a
  root-name-preserving append, and made `stem()`/`extension()` treat `.` and
  `..` as extension-less. Also improved test isolation in
  `FileInterfaceTest.cpp` and removed the `/tmp`-deletion risk in the
  recursive-directory test.

* Fixed `nom::filesystem::directory_iterator` and `nom::filesystem::path::iterator`
  equality so that two non-end iterators over different sequences compare unequal.

* Added lexical normalization of `.` and `..` to `nom::filesystem::path`:
  trailing `..` walks up relative paths, absolute paths cannot escape the root,
  and `.` segments are discarded. This removes a directory-traversal vector
  identified in the security review.

* Refactored `examples/nom_app_ex` resource handling to match `GameOfLife` and
  `nom_gamecontroller_ev`: executable directory is normalized with `realpath()`
  on POSIX, CMake copies `Resources/examples/app` and `Resources/tests/gui`
  next to the built binary, and assets are listed as target sources. Also fixed
  the libRocket file-interface root to be the `Resources/tests/gui` directory
  (with trailing separator), migrated the second `info_box` document load to
  `MESSAGEBOX_RML`, resolved the sprite sheet image path relative to the JSON
  file parent directory, corrected install destination directories to match the
  runtime search layout, and fixed a double-semicolon log statement.

* Refactored `examples/nom_font/renderfont.cpp` to use `nom::filesystem`
  instead of `nom::File`/`nom::Path`. The font path is now resolved to an
  absolute path before engine initialization, so `nom_font` accepts both
  relative and absolute font file paths. The BMFont file root is set to the
  absolute parent directory of the resolved font file.

* Added `nom::filesystem::filesystem_error` exception type mirroring the
  Boost.Filesystem interface: stores the error code and up to two
  involved paths, and `what()` includes the original message, path(s), and
  system error text. `nom::filesystem::current_path()` operations now
  report failures by throwing `filesystem_error` instead of failing silently.

* Fixed a segmentation fault in `examples/nom_devinfo`: `OpenAL_version()`
  assigned the result of `alGetString()` directly to `std::string` members, but
  those calls return `nullptr` when no OpenAL context is active. The values are
  now only assigned when the pointer is non-null, preserving the existing
  "N/A" default.

* Added `nom::audio::OggSound::vorbis_version_string()` and wired
  `examples/nom_devinfo` to log the linked libvorbis version when
  `USE_LIBOGG` is enabled.

* Fixed `examples/nom_devinfo` so it initializes an OpenAL context before
  querying `alGetString()`. The example now prints the real OpenAL version,
  renderer, vendor, and extension list when the audio unit is built.

* Renamed `USE_LIBOGG` to `NOM_USE_LIBOGG` across the build system and
  source so the macro follows the project's namespacing convention. The
  CMake flag in `src/audio/CMakeLists.txt` and the conditional compilation in
  `src/audio/SoundManager.cpp` and `examples/nom_devinfo` now use
  `NOM_USE_LIBOGG`.

* Refactored `examples/nom_app_ex` for per-window rendering passes. Each
  window now gets its own `make_current()` / clear / draw / present cycle
  inside the main loop, and the blinking cursor sprite has been moved from
  the primary window to the background window (`window[1]`). The animated
  cursor texture is loaded while `window[1]` is current so it belongs to that
  window's `SDL_Renderer`. Also added `src/graphics/scout_findings.md`
  documenting the current multi-window capabilities and blockers in
  `nom::RenderWindow` / `nom::Renderer`.

* Fixed `examples/nom_app_ex` spawning all windows on the same display.
  The requested `display_index` is now wrapped modulo the number of available
  displays, and after each window is created it is explicitly centered on its
  target display using `RenderWindow::display_bounds()` and
  `RenderWindow::set_position()` so the compositor cannot ignore the
  per-display hint.

* Integrated `nom::InputStateMapper` with `nom::StateMachine` and fixed the
  event-watch plumbing that previously prevented safe per-state input contexts.
  `EventHandler::remove_event_watch` now matches by
  `std::function::target_type()`; `InputStateMapper::set_event_handler` /
  `remove_event_handler` are idempotent and detachable; `IState` exposes a
  `virtual input_context()` key; and `StateMachine` auto-activates,
  disables, and erases that context across on_init / on_pause / on_resume /
  on_exit. Also fixed the `StateMachine::update()` pop/resume branch so it
  resets `next_state_`, preventing a double-pop on subsequent updates. A new
  unit test, `StateMachineTest`, exercises all six scenarios plus a
  `SixConcurrentStates` case in which six stacked child states print their
  first counter at one-second intervals while being popped back down.

* Updated `AGENTS.md` to document installing a preset with `cmake --install`
  and to note that `examples/nom_font` accepts both relative and absolute
  font file paths.

* Updated `AGENTS.md` to document `scripts/virtual_gamepad.py` for testing
  `nom_gamecontroller_ev`, and moved subagent artifact-reporting instructions
  into a new `AI Runtime Artifacts` section.

* Added symlink-aware filesystem query functions to `nom::filesystem`:
  `is_symlink`, `exists_symlink`, `is_symlink_directory`,
  `is_symlink_regular_file`, and `file_size_symlink`. These use `lstat` where
  available and do not follow symbolic links.

* Added `nom::filesystem::valid_utf8()` for explicitly validating UTF-8
  strings. On Windows, `to_wide_path()` now throws `filesystem_error` if the
  path contains invalid UTF-8, instead of silently producing a malformed wide
  string.

* Improved `examples/nom_font` startup: failure to load the requested font
  now terminates the example with a non-zero exit code instead of continuing
  with an invalid font.

* Switched `FileInterfaceTest` file creation to a platform-aware
  `open_output_stream()` helper so UTF-8 filenames use the wide-character
  `ofstream` constructor on Windows.

* Fixed `examples/GameOfLife/CMakeLists.txt` missing `STATIC_ASSETS` definition
  and using an undefined `${STATIC_ASSETS}` variable in its target sources and
  post-build copy command.

* Fixed `examples/GameOfLife/game.cpp` duplicate global definitions of
  `IMG_CREEP`, `BG_LIGHT`, and `BG_DARK` that caused a build failure.

* Changed `examples/GameOfLife/game.cpp` resource paths to be resolved at
  runtime. The example now locates its `Resources/GameOfLife` directory
  relative to the executable, supporting multiple build, install, and bundle
  layouts.

* Removed the old `nomlib-audio` (v1) implementation. The new audio
  subsystem previously under `nomlib-audio2` has taken its place as
  `nomlib-audio` in both include paths and CMake target names.

* Renamed `include/nomlib/audio2/` to `include/nomlib/audio/` and
  `src/audio2/` to `src/audio/`. All public headers are now under
  `nomlib/audio/`.

* Added a C++14-compatible `nom::filesystem` layer compatible with the
  ISO/IEC TS 18822:2015 (N4100) / Boost.Filesystem path model.

* Rewrote `nom::Path` as a thin wrapper around `nom::filesystem::path`.

* Refactored `nom::File`, `nom::UnixFile`, and `nom::WinFile` to use
  `nom::filesystem` for path decomposition and file system queries.

* Updated `nomlib-file` to build `src/system/filesystem.cpp` and install the
  public header `include/nomlib/system/filesystem.hpp`.

* Rewrote `examples/nom_aplay` and `examples/nom_astream` to use the new
  `nom::filesystem::path` API for path composition and extension queries.

* Extended `nom::filesystem::path` with UTF-8 / UTF-16 / wide string support
  matching the ISO/IEC TS 18822:2015 (N4100) / Boost.Filesystem interface:
  added `u8string_type`, `u16string_type`, `u8string()`, `u16string()`,
  `wstring()`, and their `generic_*` aliases, plus constructors and
  assignment operators from `std::u16string` and `std::wstring`.

* Added internal UTF-8 / UTF-16 / UTF-32 conversion helpers used by the new
  `nom::filesystem::path` string accessors.

* Switched the Windows `nom::filesystem` operational functions to use the
  wide Windows APIs (`_wstat`, `CreateDirectoryW`, `RemoveDirectoryW`,
  `DeleteFileW`, `_wgetcwd`, `_wchdir`) so UTF-8 paths round-trip correctly.

* Fixed `nom::filesystem::file_size()` on POSIX to return `st.st_size`
  instead of the previous accidental `st.st_mode`.

* Expanded `tests/src/system/FileInterfaceTest.cpp` with unit tests covering
  `nom::filesystem::path` construction, decomposition, UTF-8 / UTF-16 /
  wide-string round-trips, `operator/` / `operator+=` composition, and the
  `create_directory`, `create_directories`, `exists`, `is_directory`,
  `is_regular_file`, `remove`, `file_size`, and `current_path` operations.

* Switched the GameOfLife example from C++17 `std::filesystem` to the new
  C++14 `nom::filesystem` implementation and removed the target-specific
  C++17 requirement.

* Added `tests/src/audio/Audio2Test.cpp` as a unit test for the new
  `nomlib-audio` API. The test exercises initialization, `SoundManager`
  lookup, WAV metadata accessors, `IAudioDevice::play_sound`, and renderer
  updates. A streaming test case mirrors `examples/nom_astream`.

* Disabled the old v1 audio actions (`FadeAudioGainBy`, `PlayAudioSource`)
  in `src/actions/CMakeLists.txt` and `include/nomlib/actions.hpp` pending
  migration to the new audio API.

* Removed the old audio subsystem example stubs in `examples/nom_aplay`.

* Fixed `SoundManager::free_sounds()` to erase entries while iterating,
  removing stale pointers after deleting cached `Sound` objects.

* Fixed `nom::audio::shutdown_audio()` to release the active audio renderer
  before freeing cached `Sound` objects, preventing use-after-free during
  shutdown.

* Fixed `nom::audio::ISoundFileReader.hpp` to wrap its interface in the
  `nom::audio` namespace so that `SoundFileReader` can correctly implement
  the abstract base class.

## nom::SpriteSheet Sheets ##

## v0.2.0 ##

* nomlib no longer uses json_spirit for its JSON input and output; we now use the jsoncpp library.

* Comments -- // and /* */ styles -- are not allowed anymore; this was a decision I made to ensure a greater level of compatibility with JSON parsers. Use _comment fields.

* Sorting order is alphabetical now; This is believed to be due to jsoncpp using std::map in its implementation.

* The ID field is now all lowercase: id.

## v0.1.0 ##

* Initial release
