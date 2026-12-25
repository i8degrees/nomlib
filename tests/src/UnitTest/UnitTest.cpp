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
#include "nomlib/tests/UnitTest/UnitTest.hpp"

#include <cstdlib>
#include <cstring>
#include <sstream>

// Private headers (third-party)
#include "tclap/CmdLine.h"    // TCLAP command line parser

// Private headers
#include "nomlib/version.hpp"       // nom::revision
#include "nomlib/system/Path.hpp"
#include "nomlib/system/File.hpp"

namespace nom {

namespace priv {

// Static initializations
UnitTestFlags test_flags = UnitTestFlags();

} // namespace priv

// Static initializations
std::string test_output_directory = "\0";

namespace {

priv::UnitTestFlags default_test_flags()
{
  priv::UnitTestFlags flags;
  flags.interactive = false;
  flags.disable_comparison = false;
  flags.reference_screenshot = false;
  flags.test_comment = "";
  flags.comparison_dir = "Reference";
  flags.no_html_output = false;
  flags.force_overwrite = false;
  return flags;
}

void print_test_version( std::ostream& out )
{
  std::string build_version = nom::NOM_VERSION.version_string();
  std::string build_vcs = nom::revision();
  std::string build_type = "DYNAMIC";
  std::string postfix = "RELEASE";
#if !defined(NDEBUG)
  postfix = "DEBUG";
#endif
#if defined(NOM_STATIC_DEFINE)
  build_type = "STATIC";
#endif
  out << "nomlib v" << build_version << " git #" << build_vcs << ' '
      << postfix << '|' << build_type << "\n";
}

} // namespace

void print_test_help( std::ostream& out, const TCLAPArgs& add_args )
{
  out << "\n"
         "nom::UnitTest / nom::VisualUnitTest options (NOM_TEST_FLAG):\n"
         "  -h, --help                     Show this help and exit successfully.\n"
         "      --version                  Show version information and exit successfully.\n"
         "  -i, --interactive              Run test interactively; do not auto-terminate main loop.\n"
         "  -r, --reference                Generate a reference image set.\n"
         "  -d, --disable-comparison       Suppress image set comparison and reference generation.\n"
         "      --no-html                  Suppress HTML test results output.\n"
         "  -c, --compare DIR              Select image set directory to compare against\n"
         "      --compare=DIR              (default: Reference; not yet implemented).\n"
         "  -m, --message TEXT             Add an optional comment to info.json and HTML results.\n"
         "      --message=TEXT\n"
         "  -f, --force                    Overwrite existing reference image set.\n";

  if( !add_args.empty() )
  {
    out << "\nTest-specific options:\n";
    for( auto itr = add_args.begin(); itr != add_args.end(); ++itr )
    {
      if( *itr == nullptr )
      {
        continue;
      }
      const TCLAP::Arg* arg = *itr;
      out << "  ";
      if( !arg->getFlag().empty() )
      {
        out << "-" << arg->getFlag() << ", ";
      }
      else
      {
        out << "    ";
      }
      out << "--" << arg->getName();
      if( arg->isValueRequired() )
      {
        out << " VALUE";
      }
      out << "\n";
      if( !arg->getDescription().empty() )
      {
        out << "                                 " << arg->getDescription() << "\n";
      }
    }
  }
}

InitResult parse_test_command_line( int argc, char** argv,
                                    std::ostream& out,
                                    std::ostream& err,
                                    const TCLAPArgs& add_args )
{
  if( argc < 0 || ( argc > 0 && argv == nullptr ) )
  {
    err << "Invalid command-line arguments.\n";
    return InitResult::Error;
  }

  bool wants_help = false;
  bool wants_version = false;

  std::vector<std::string> filtered_storage;
  filtered_storage.reserve( static_cast<std::size_t>( argc > 0 ? argc : 1 ) );
  if( argc > 0 && argv[0] != nullptr )
  {
    filtered_storage.push_back( argv[0] );
  }
  else
  {
    filtered_storage.push_back( "nom_unit_test" );
  }

  for( int idx = 1; idx < argc; ++idx )
  {
    const char* argument = argv[idx];
    if( argument == nullptr )
    {
      continue;
    }
    if( std::strcmp( argument, "--" ) == 0 )
    {
      break;
    }

    if( std::strcmp( argument, "-h" ) == 0 ||
        std::strcmp( argument, "--help" ) == 0 )
    {
      wants_help = true;
      continue;
    }
    if( std::strcmp( argument, "--version" ) == 0 )
    {
      wants_version = true;
      continue;
    }

    // Ignore engine-level flags already handled by nom::init() so both
    // parsers compose cleanly on the same argv.
    if( std::strcmp( argument, "--no-ratelimit" ) == 0 ||
        std::strncmp( argument, "--priority=", 11 ) == 0 ||
        std::strncmp( argument, "--ratelimit=", 12 ) == 0 )
    {
      continue;
    }
    if( std::strcmp( argument, "--priority" ) == 0 ||
        std::strcmp( argument, "--ratelimit" ) == 0 )
    {
      if( idx + 1 < argc && argv[idx + 1] != nullptr &&
          std::strcmp( argv[idx + 1], "--" ) != 0 )
      {
        ++idx;
      }
      continue;
    }

    // Accept --option=value syntax for NOM_TEST_FLAG value arguments alongside
    // TCLAP's space-delimited form.
    if( std::strncmp( argument, "--compare=", 10 ) == 0 )
    {
      filtered_storage.push_back( "--compare" );
      filtered_storage.push_back( argument + 10 );
      continue;
    }
    if( std::strncmp( argument, "--message=", 10 ) == 0 )
    {
      filtered_storage.push_back( "--message" );
      filtered_storage.push_back( argument + 10 );
      continue;
    }

    filtered_storage.push_back( argument );
  }

  if( wants_help )
  {
    print_test_help( out, add_args );
    return InitResult::Help;
  }

  if( wants_version )
  {
    print_test_version( out );
    return InitResult::Version;
  }

  std::vector<char*> filtered_argv;
  filtered_argv.reserve( filtered_storage.size() );
  for( auto& item : filtered_storage )
  {
    filtered_argv.push_back( &item[0] );
  }

  priv::UnitTestFlags parsed = default_test_flags();

  try
  {
    // Documentation: http://tclap.sourceforge.net/manual.html
    TCLAP::CmdLine cmd(
      "nom::VisualUnitTest framework; a wrapper for Google Test integration",
      ' ',
      nom::revision(),
      false // Help and version are handled directly above
    );
    cmd.setExceptionHandling( false );

    TCLAP::SwitchArg interactive(
      "i",
      "interactive",
      "Run test interactively; do not auto-terminate main loop",
      cmd,
      parsed.interactive
    );

    TCLAP::SwitchArg reference_screenshot(
      "r",
      "reference",
      "Generate a reference image set",
      cmd,
      parsed.reference_screenshot
    );

    TCLAP::SwitchArg disable_comparison(
      "d",
      "disable-comparison",
      "Suppress image set comparison",
      cmd,
      parsed.disable_comparison
    );

    TCLAP::SwitchArg no_html_output(
      "",
      "no-html",
      "Suppress HTML test results output",
      cmd,
      parsed.no_html_output
    );

    TCLAP::ValueArg<std::string> comparison_dir(
      "c",
      "compare",
      "Select which image set you wish to compare against this test run",
      false,
      parsed.comparison_dir,
      "Image set to compare against",
      cmd
    );

    TCLAP::ValueArg<std::string> test_comment(
      "m",
      "message",
      "Add an optional comment to be associated with the generated image set",
      false,
      parsed.test_comment,
      "message",
      cmd
    );

    TCLAP::SwitchArg force_overwrite(
      "f",
      "force",
      "Overwrite existing reference image set",
      cmd,
      parsed.force_overwrite
    );

    // Append additional arguments; conflicts will result in an err being
    // thrown
    for( auto itr = add_args.begin(); itr != add_args.end(); ++itr )
    {
      NOM_ASSERT( *itr != nullptr );
      if( *itr != nullptr )
      {
        cmd.add( *itr );
      }
    }

    cmd.parse( static_cast<int>( filtered_argv.size() ), filtered_argv.data() );

    parsed.interactive = interactive.getValue();
    parsed.reference_screenshot = reference_screenshot.getValue();
    parsed.test_comment = test_comment.getValue();
    parsed.comparison_dir = comparison_dir.getValue();
    parsed.disable_comparison = disable_comparison.getValue();
    parsed.no_html_output = no_html_output.getValue();
    parsed.force_overwrite = force_overwrite.getValue();

    if( parsed.comparison_dir != "Reference" )
    {
      err << "--compare is not implemented.\n";
      return InitResult::Error;
    }
  }
  catch( TCLAP::ArgException& e )
  {
    err << e.error() << " for arg " << e.argId() << '\n';
    return InitResult::Error;
  }

  nom::priv::test_flags = parsed;

  if( NOM_TEST_FLAG( force_overwrite ) == true )
  {
    if( ConsoleLogger::priority( NOM_LOG_CATEGORY_TEST ) > NOM_LOG_PRIORITY_INFO )
    {
      ConsoleLogger::set_priority( NOM_LOG_CATEGORY_TEST, NOM_LOG_PRIORITY_INFO );
    }
    ConsoleLogger::set_rate_limit( 0 );

    NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST,
                  "Notice: -f/--force enabled; existing output files will be overwritten." );
  }

  return InitResult::Ready;
}

InitResult init_test_env( int argc, char** argv,
                          std::ostream& out,
                          std::ostream& err,
                          const TCLAPArgs& add_args )
{
  std::ostringstream engine_out;
  const InitResult init_result = nom::init( argc, argv, engine_out, err );
  if( init_result == InitResult::Help )
  {
    nom::print_test_help( out, add_args );
    out << "\n" << engine_out.str();
    return InitResult::Help;
  }

  out << engine_out.str();
  if( init_result != InitResult::Ready )
  {
    return init_result;
  }

  std::atexit( nom::quit );
  return nom::init_test( argc, argv, out, err, add_args );
}

InitResult init_test( int argc, char** argv,
                      std::ostream& out,
                      std::ostream& err,
                      const TCLAPArgs& add_args )
{
  const InitResult parsed =
    parse_test_command_line( argc, argv, out, err, add_args );
  if( parsed != InitResult::Ready )
  {
    return parsed;
  }

  Path p;
  File fp;
  Path user_docs_path = fp.user_documents_path();

  if( user_docs_path.path().empty() )
  {
    err << "Could not determine the user's documents directory path.\n";
    err << "Please fix this issue before running these tests.\n";
    return InitResult::Error;
  }

  Path nomlib_tests_path = user_docs_path.path() + p.native() + "nomlib" + p.native() + "tests";

  if( fp.exists( nomlib_tests_path.path() ) == false )
  {
    if( fp.recursive_mkdir( nomlib_tests_path.path() ) == false )
    {
      err << "Could not create directory path for tests: " << nomlib_tests_path.path() << '\n';
      err << "Please create these directories before running these tests.\n";
      return InitResult::Error;
    }
  }

  // OSX: /Users/jeff/Documents/nomlib/tests
  // Windows: C:\Users\jeff\Documents\nomlib\tests
  // POSIX: /home/jeff/Documents/nomlib/tests
  nom::test_output_directory = nomlib_tests_path.path();

  return InitResult::Ready;
}

void init_test(int argc, char** argv, const std::vector<TCLAP::Arg*>& add_args)
{
  if( argc < 0 )
  {
    nom::priv::test_flags = default_test_flags();
    return;
  }

  const InitResult result = init_test( argc, argv, std::cout, std::cerr, add_args );
  if( result == InitResult::Help || result == InitResult::Version )
  {
    std::exit( NOM_EXIT_SUCCESS );
  }
  if( result == InitResult::Error )
  {
    std::exit( NOM_EXIT_FAILURE );
  }
}

UnitTest::UnitTest( void ) :
  app_state_{ true }
{
  // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);

  // Ensure that nom::init_test has been called before using nomlib's
  // integration framework. Otherwise, we crash if any of our code tries to
  // inspect or set any of our unit test state flags (generally specified via
  // command line).
  // if( priv::test_flags == nullptr )
  // {
    // Did you forget to call nom::init_test inside the main function before
    // running tests?
    // NOM_LOG_ERR( NOM, "This program must initialize with nom::init_test before calling any of its methods." );
    // exit( NOM_EXIT_FAILURE );
  // }

  ::testing::UnitTest* unit_test = ::testing::UnitTest::GetInstance();
  if( unit_test != nullptr )
  {
    const ::testing::TestCase* test_case = unit_test->current_test_case();
    const ::testing::TestInfo* test_info = unit_test->current_test_info();

    if( test_case != nullptr )
    {
      this->set_test_set( test_case->name() );
    }
    else
    {
    }

    if( test_info != nullptr )
    {
      this->set_test_name( test_info->name() );
    }
    else
    {
    }
  }
}

UnitTest::~UnitTest( void )
{
  // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);
}

bool UnitTest::app_state( void ) const
{
  return this->app_state_;
}

void UnitTest::set_app_state( bool state )
{
  this->app_state_ = state;
}

void UnitTest::quit( void )
{
  this->app_state_ = false;
}

const std::string& UnitTest::test_name( void )
{
  return this->test_name_;
}

const std::string& UnitTest::test_set( void )
{
  return this->test_set_;
}

const std::string& UnitTest::test_case()
{
  return this->test_set();
}

int UnitTest::total_test_count() const
{
  ::testing::UnitTest* unit_test = ::testing::UnitTest::GetInstance();

  NOM_ASSERT( unit_test != nullptr );

  if( unit_test != nullptr )
  {
    return unit_test->total_test_count();
  }

  return -1;
}

int UnitTest::failed_test_count() const
{
  ::testing::UnitTest* unit_test = ::testing::UnitTest::GetInstance();

  NOM_ASSERT( unit_test != nullptr );

  if( unit_test != nullptr )
  {
    return unit_test->failed_test_count();
  }

  return -1;
}

void UnitTest::set_test_name( const std::string& name )
{
  this->test_name_ = name;
}

void UnitTest::set_test_set( const std::string& name )
{
  this->test_set_ = name;
}

} // namespace nom
