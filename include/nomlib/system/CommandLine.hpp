/******************************************************************************

  nomlib - C++11 cross-platform game engine

Copyright (c) 2013, 2014 Jeffrey Carpenter <i8degrees@gmail.com>
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

******************************************************************************/
#ifndef NOMLIB_SYSTEM_COMMAND_LINE_HPP
#define NOMLIB_SYSTEM_COMMAND_LINE_HPP

#include <functional>
#include <ostream>
#include <string>
#include <vector>

#include "export.hpp"
#include "nomlib/system/init.hpp"

namespace nom {

/// \brief Descriptor for a single command-line switch or value option.
struct CommandLineOption
{
  /// \brief Optional single-character short flag (e.g. 'r' for -r), or '\0'.
  char short_name = '\0';

  /// \brief Long option name without leading dashes (e.g. "reference").
  std::string long_name;

  /// \brief Value placeholder for help output (e.g. "TEXT"); leave empty for
  /// a boolean switch that takes no argument.
  std::string value_name;

  /// \brief Human-readable description shown in help output.
  std::string description;

  /// \brief Callback invoked when the option is encountered.
  ///
  /// For switches (`value_name.empty()`), \p value is nullptr.
  /// For value options, \p value is a non-null C string.
  /// Return false (after writing a diagnostic to \p err) to fail parsing.
  std::function<bool( const char* value, std::ostream& err )> handler;

  /// \brief Returns true if this option expects an argument value.
  bool takes_value() const
  {
    return !this->value_name.empty();
  }
};

/// \brief Check whether argv[idx] is an engine option consumed by nom::init()
/// (`--priority`, `--ratelimit`, `--no-ratelimit`).
///
/// Advances \p idx past a space-separated value when present.
NOM_EXPORT bool skip_init_option( int argc, char* argv[], int& idx );

/// \brief Format option descriptions in nomlib's standard CLI help style.
NOM_EXPORT void print_options_help(
  std::ostream& out,
  const std::vector<CommandLineOption>& options );

/// \brief Parse command-line arguments against \p options.
///
/// Handles `-h`/`--help` (returns `InitResult::Help`), `--version` (returns
/// `InitResult::Version`; `--help` takes precedence over `--version`), `--`
/// (remaining arguments are treated as positionals), engine flags handled by
/// `nom::init()` (skipped automatically), combined short switches (`-rf`),
/// `-o VALUE`, `-oVALUE`, `--opt VALUE`, and `--opt=VALUE`.
///
/// Option handlers are invoked only when parsing succeeds without a help or
/// version request, so `--help`, `--version`, and syntax errors never mutate
/// caller state.
///
/// If \p positionals is nullptr and \p ignore_unknown is false, positional
/// arguments are reported as errors.
NOM_EXPORT InitResult parse_command_line_options(
  int argc,
  char* argv[],
  const std::vector<CommandLineOption>& options,
  std::vector<std::string>* positionals,
  std::ostream& err,
  bool ignore_unknown = false );

} // namespace nom

#endif // include guard defined
