#include <iostream>
#include <string>

#include "gtest/gtest.h"

#include <nomlib/config.hpp>
#include <nomlib/system/init.hpp>
#include <nomlib/system/filesystem.hpp>
#include <nomlib/serializers.hpp>

namespace nom {

std::string RESOURCE_JSON_CONFIG;

/// \brief Return the parent directory of the executable, resolving symlinks
/// and launcher-relative argv[0] values where possible.
filesystem::path exe_parent_dir( const char* argv0 )
{
#if defined( NOM_PLATFORM_POSIX )
  char resolved[PATH_MAX];
  if( ::realpath( argv0, resolved ) != nullptr ) {
    return filesystem::path( resolved ).parent_path();
  }
#endif

  filesystem::path argv_path( argv0 );
  if( argv_path.is_absolute() ) {
    return argv_path.parent_path();
  }

  return ( filesystem::current_path() / argv_path ).parent_path();
}

/// Resolve the resource directory relative to the executable.
///
/// Candidate layouts include:
///   - <exe>/Resources/tests/gui
///   - <exe>/../Resources/tests/gui                (macOS bundle)
///   - <exe>/../../Resources/tests/gui            (development build/<cfg>)
///   - <exe>/../../../Resources/tests/gui          (CMake build/<cfg>/bin)
///   - <exe>/../share/nomlib/Resources/tests/gui   (installed prefix layout)
filesystem::path find_tests_resource_dir( const char* argv0 )
{
  filesystem::path exe_dir = exe_parent_dir( argv0 );

  const std::vector<filesystem::path> candidates = {
    exe_dir / "Resources" / "tests" / "json",
    exe_dir / ".." / "Resources" / "tests" / "json",
    exe_dir / ".." / ".." / "Resources" / "tests" / "json",
    exe_dir / ".." / ".." / ".." / "Resources" / "tests" / "json",
    exe_dir / ".." / "share" / "nomlib" / "Resources" / "tests" / "json",
  };

  for( const auto& c : candidates ) {
    if( filesystem::is_directory( c ) ) {
      return c;
    }
  }

  // Preserve the preferred fallback even when nothing exists.
  return candidates.at(0);
}

/// Initialize resource paths using the executable's filesystem location.
void init_resource_paths( const char* argv0 )
{
  filesystem::path base = find_tests_resource_dir( argv0 );

  RESOURCE_JSON_CONFIG = ( base / "config.json" ).native();
  std::cout << "RES: " << RESOURCE_JSON_CONFIG << "\n";
}

class JsonConfigFileTest: public ::testing::Test
{
  public:
    JsonConfigFileTest( void ) :
      cfg{ new JsonConfigFile() }
    {
      // TTcards config copied to build/tests/Debug.
      cfg->set_filename( RESOURCE_JSON_CONFIG );
    }

    ~JsonConfigFileTest( void )
    {
    }

  protected:
    IConfigFile::unique_ptr cfg;
};

/// \brief Load an existing configuration file and write two new properties to
/// that same file. This is the expected API usage of the class.
TEST_F( JsonConfigFileTest, LoadExistingConfigFile )
{
  // Automatically done for us
  // ASSERT_TRUE( cfg->load() );

  EXPECT_EQ( "icon.png", cfg->get_string( "APP_ICON", "" ) );
  EXPECT_EQ( "images/board.png", cfg->get_string( "BOARD_BACKGROUND", "" ) );
  EXPECT_EQ( "images/game-over_background.png", cfg->get_string( "GAMEOVER_BACKGROUND", "" ) );
  EXPECT_EQ( "cards.json", cfg->get_string( "CARDS_DB", "" ) );

  cfg->set_property( "WINDOW_WIDTH", 384 );
  cfg->set_property( "WINDOW_HEIGHT", 224 );
  cfg->set_property( "SCALE_FACTOR", 2 );

  ASSERT_TRUE( cfg->erase( "SCALE_FACTOR" ) );

  EXPECT_EQ( 384, cfg->get_int( "WINDOW_WIDTH", 384 ) );
  EXPECT_EQ( 224, cfg->get_int( "WINDOW_HEIGHT", 224 ) );

  // Should never be found (erased).
  EXPECT_EQ( -1, cfg->get_int( "SCALE_FACTOR", -1 ) );
}

/// \brief Load a new configuration file and write two new properties to the
/// file.
TEST_F( JsonConfigFileTest, LoadNewConfigFile )
{
  cfg->set_filename( "config_new.json" );
  EXPECT_EQ( "config_new.json", cfg->filename() );

  cfg->set_property( "APP_ICON", "icon.png" );
  cfg->set_property( "WINDOW_WIDTH", 384 );
  cfg->set_property( "WINDOW_HEIGHT", 224 );
  cfg->set_property( "SCALE_FACTOR", 2 );

  ASSERT_TRUE( cfg->erase( "SCALE_FACTOR" ) );

  EXPECT_EQ( "icon.png", cfg->get_string( "APP_ICON", "" ) );
  EXPECT_EQ( 384, cfg->get_int( "WINDOW_WIDTH", 384 ) );
  EXPECT_EQ( 224, cfg->get_int( "WINDOW_HEIGHT", 224 ) );

  // Should never be found (erased).
  EXPECT_EQ( -1, cfg->get_int( "SCALE_FACTOR", -1 ) );
}

/// \brief Save as new file support testing; the file should be output as
/// config2.json to the working directory of this executable.
TEST_F( JsonConfigFileTest, SaveLoadedConfigFile )
{
  // Output new file to working dir
  cfg->set_filename( "config2.json" );

  cfg->set_property( "WINDOW_WIDTH", 384 );

  ASSERT_TRUE( cfg->save() );
}

/// \brief Automatic save support testing; the file should be output as
/// config3.json upon destruction of cfg.
TEST_F( JsonConfigFileTest, SaveConfigFileOnDestruct )
{
  cfg->set_filename( "config3.json" ); // output to working directory
  cfg->set_property( "WINDOW_WIDTH", 384 );
  cfg->set_property( "WINDOW_HEIGHT", 224 );
  cfg->set_property( "APP_ICON", "icon.png" );

  EXPECT_EQ( 384, cfg->get_int( "WINDOW_WIDTH", -1 ) );
  EXPECT_EQ( 224, cfg->get_int( "WINDOW_HEIGHT", -1 ) );
  EXPECT_EQ( "icon.png", cfg->get_string( "APP_ICON", "" ) );
}

/// \brief Type safety tests
TEST_F( JsonConfigFileTest, IConfigFileSerializerType )
{
  JsonCppDeserializer* fp_loader = NOM_DYN_PTR_CAST( JsonCppDeserializer*, cfg->deserializer() );
  JsonCppSerializer* fp_saver = NOM_DYN_PTR_CAST( JsonCppSerializer*, cfg->serializer() );

  ASSERT_TRUE( fp_loader != nullptr );
  ASSERT_TRUE( fp_saver != nullptr );
}

} // namespace nom

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  // Locate resources before nom::init changes the working directory.
  nom::init_resource_paths( argv[0] );

  // Set the current working directory path to the path leading to this
  // executable file; used for unit tests that require file-system I/O.
  const auto result = nom::init(argc, argv, std::cout, std::cerr, nom::InitHints::NO_CHDIR);
  if(result != nom::InitResult::Ready) {
    return result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }
#if 0
  if( nom::init( argc, argv ) == false ) {
    NOM_LOG_CRIT(NOM_LOG_CATEGORY_APPLICATION, "Could not initialize nomlib.");
    return NOM_EXIT_FAILURE;
  }
#endif
  atexit(nom::quit);

  return RUN_ALL_TESTS();
}
