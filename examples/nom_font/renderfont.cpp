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

#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include <nomlib/math.hpp>
#include <nomlib/graphics.hpp>
#include <nomlib/system.hpp>
#include <nomlib/system/filesystem.hpp>

using namespace nom;

/// Name of our application.
const std::string APP_NAME = "renderfont";

/// Width, in pixels, of our effective rendering surface.
const nom::int32 WINDOW_WIDTH = 640;

/// Height, in pixels, of our effective rendering surface.
const nom::int32 WINDOW_HEIGHT = 480;

const auto WINDOW_RESOLUTION = Size2i(WINDOW_WIDTH, WINDOW_HEIGHT);

/// Relative filename path to saved screenshot example
///
/// Default path should resolve to the same directory as the app example
/// executable
const std::string OUTPUT_SCREENSHOT_FILENAME = "screenshot.png";

/// \brief Defaults for text rendering.
///
/// \remarks See program usage by passing --help
struct AppFlags
{
  /// --text argument; optional
  std::string text = "!\"#$%&'()*+,-.\n//0123456789\n:;<=>?@\nABCDEFGHIJKLMNOPQRSTUVWXYZ\n[\\]^_`\nabcdefghijklmnopqrstuvwxyz\n{|}~";

  /// -b -i -s -u arguments; optional
  nom::uint32 style = nom::Text::Style::Normal;

  /// --type argument; optional
  // std::string type;
  // nom::IFont::FontType font_type = nom::IFont::FontType::NotDefined;

  /// --no-kerning
  bool use_kerning = true;

  /// --hinting
  bool use_hinting = false;

  /// --shell-quote (%q)
  bool shell_quote = false;

  /// last argument 1/2; required
  std::string filename;

  /// last argument 2/2; optional
  int pt_size = nom::DEFAULT_FONT_SIZE;
};

typedef std::vector<std::string> StringList;

/// \brief Text rendering with nom::Font
class FontRenderingApp: public nom::SDLApp
{
  public:
    FontRenderingApp(const AppFlags& opts)
    {
      NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE, nom::NOM_LOG_PRIORITY_VERBOSE);

      nom::ConsoleLogger::set_priority(NOM_LOG_CATEGORY_TEST, nom::NOM_LOG_PRIORITY_CRITICAL);

      NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST, "opts.style:", this->opts.style);
      // NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST, "opts.font_type:", this->opts.font_type);
      NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST, "opts.text:", this->opts.text);
      NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST, "opts.use_kerning:", this->opts.use_kerning);
      NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST, "opts.use_hinting:", this->opts.use_hinting);
      NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST, "opts.filename:", this->opts.filename);
      NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST, "opts.pt_size:", this->opts.pt_size);

      this->opts = opts;
    }

    virtual ~FontRenderingApp()
    {
      NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE, nom::NOM_LOG_PRIORITY_VERBOSE);
    }

    bool on_init() override
    {
      nom::uint32 window_flags = SDL_WINDOW_RESIZABLE;

      if ( nom::set_hint ( SDL_HINT_RENDER_VSYNC, "0" ) == false )
      {
        NOM_LOG_INFO ( NOM, "Could not disable vertical refresh." );
      }
/*
      if ( nom::set_hint ( SDL_HINT_RENDER_SCALE_QUALITY, "Nearest" ) == false )
      {
        NOM_LOG_INFO ( NOM, "Could not set scale quality." );
      }
*/
      if ( this->window.create (APP_NAME, WINDOW_RESOLUTION, window_flags) == false )
      {
        return false;
      }

      // Scale window contents up by the new width & height
      this->window.set_logical_size ( this->window.size() );

      // FIXME:
      // if ( this->window.set_window_icon ( RESOURCE_ICON ) == false )
      // {
      //   nom::DialogMessageBox ( APP_NAME, "Could not load window icon: " + RESOURCE_ICON );
      //   return false;
      // }

      SDLApp::set_event_handler(this->evt_handler);

      // Resolve the absolute font path so relative command-line arguments
      // survive nom::init changing the working directory to the executable's
      // parent directory.
      filesystem::path font_path( this->opts.filename );

      std::string font_root = font_path.parent_path().native();
      if ( font_root.empty() == false ) {
        font_root += filesystem::path::preferred_separator;
      } else {
        font_root = filesystem::current_path().native() + filesystem::path::preferred_separator;
      }

      // Used by nom::BMFont interface; this sets the relative file root for
      // filenames given in .FNT files to be loaded from, using the pages tag's
      // 'file' field.
      nom::set_file_root( font_root );

      if(this->load_font() == false) {
        exit(2); // ENOENT
      }

      return true;
    } // onInit

    nom::int32 Run ( void ) override
    {
      this->update.start();
      this->fps.start();

      // 1. Events
      // 2. Logic
      // 3. Render

      NOM_IGNORED_VARS(nom::Event ev);
      while( this->running() == true ) {

        nom::Event evt;
        while( this->evt_handler.poll_event(evt) == true ) {
          // NOTE: Pending events will be handled by the event listeners that
          // were given an EventHandler object via ::set_event_handler.
          //
          // Additional event processing done in here is still OK, too.
        }

        this->window.update();
        this->fps.update();

        // Refresh the frames per second at 1 second intervals
        if ( this->update.ticks() > 1000 )
        {
          if ( this->show_fps() == true )
          {
            this->window.set_window_title ( APP_NAME + " - " + this->fps.asString() + ' ' + "fps" );
          }
          else
          {
            this->window.set_window_title ( APP_NAME + " [" + std::to_string(this->window.window_id()) + "]" + " - " + "Display" + ' ' + std::to_string ( this->window.window_display_id() ) );
          }

          this->update.restart();
        } // end refresh cycle

        // Use a color slightly darker than anything we might be using for
        // a color key, so that rendering problems will bleed through for us
        this->window.fill( nom::Color4i::SkyBlue - nom::Color4i(10,10,10,255) );

        if( this->rendered_text.valid() ) {
          this->rendered_text.draw(this->window);
        }

      } // end while SDLApp::running() is true
      return NOM_EXIT_SUCCESS;
    } // Run

  private:
    AppFlags opts;

    /// \brief The default event handler for input events.
    void on_input_event(const nom::Event& ev) override
    {
      if( ev.type != Event::KEY_PRESS ) {
        return;
      }

      switch(ev.key.sym)
      {
        default: break;

        // Use inherited SDLApp::on_app_quit method -- you may also provide your
        // own event handler for this.
        case SDLK_ESCAPE:
        case SDLK_q: this->on_app_quit( ev ); break;

        case SDLK_BACKSLASH:
        {
          if ( this->toggle_fps() )
          {
            // Stub for doing something cool here
          }
          else
          {
            // Stub for doing something cool here
          }
          break;
        }

        case SDLK_F1:
        {
          if ( this->window.save_screenshot( OUTPUT_SCREENSHOT_FILENAME ) == false )
          {
            nom::DialogMessageBox( APP_NAME,  "Could not save screenshot");
          }
          break;
        }

        case SDLK_f:
        {
          this->window.toggle_fullscreen();
        }
        break;
      } // end switch key
    } // onKeyDown

  private:
    /// Window handle
    nom::RenderWindow window;

    nom::EventHandler evt_handler;

    /// Interval at which we refresh the frames per second counter
    nom::Timer update;

    /// Timer for tracking frames per second
    nom::FPS fps;

    nom::Font font;
    nom::Text rendered_text;

    bool load_font()
    {
      if( this->font.load(this->opts.filename) == false ) {

        nom::DialogMessageBox(  APP_NAME,
                                "Could not load font file:" +
                                this->opts.filename );
        return false;
      }

      // TODO: support additional hinting types; see TrueTypeFont.hpp
      // FIXME: Not working; methinks the problem might be in TrueTypeFont
      // class, although it would not hurt to verify SDL2_ttf functionality
      // using the included 'showfont' binary.
      // if( this->opts.use_hinting == true ) {
      //   this->font->set_hinting(TTF_HINTING_LIGHT);
      // }

      this->rendered_text.set_font(this->font);
      this->rendered_text.set_position( nom::Point2i(0,0) );
      if( this->opts.shell_quote ) {
        const std::string quoted =
          nom::Text::shell_quote(nom::Text::unescape(this->opts.text));
        std::cout << quoted << '\n';
        this->rendered_text.set_interpret_escapes(false);
        this->rendered_text.set_text(quoted);
      } else {
        this->rendered_text.set_interpret_escapes(true);
        this->rendered_text.set_text(this->opts.text);
      }
      this->rendered_text.set_text_size(this->opts.pt_size);
      this->rendered_text.set_style(this->opts.style);
      this->rendered_text.set_text_kerning(this->opts.use_kerning);

      // TODO:
      //this->rendered_text.set_color( nom::Color4i(195,209,228) );

      nom::set_alignment( &this->rendered_text, this->rendered_text.position(),
                          this->window.size(), nom::Anchor::MiddleCenter );

      return true;
    }
}; // end class FontRenderingApp

/// \brief Resolve a relative or absolute font path to an absolute path.
///
/// This must be evaluated before nom::init changes the working directory to
/// the executable's parent directory.
filesystem::path resolve_font_path( const std::string& filename )
{
  filesystem::path p( filename );

  if ( p.is_absolute() == true ) {
    return p;
  }

  return filesystem::current_path() / p;
}

void print_font_usage( std::ostream& out,
                       const std::vector<CommandLineOption>& options )
{
  out << "Usage: nom_font [options] <font>.[png|fnt|ttf] [pt size]\n"
         "Options:\n";
  nom::print_options_help( out, options );
}

// ./renderfont --text 'Hello, World!' ~/Projects/nomlib.git/Resources/tests/graphics/BitmapFontTest/VIII.png 72
// ./renderfont --text 'Hello, World!' ~/Projects/nomlib.git/Resources/tests/graphics/TrueTypeFontTest/OpenSans-Regular.ttf 72
// ./renderfont --text 'Hello, World!' ~/Projects/nomlib.git/Resources/tests/graphics/BMFontTest/gameover.fnt 72
// ./renderfont --text 'WAV' --no-kerning ~/Library/Fonts/OpenSans-Regular.ttf 72
nom::int32 main ( nom::int32 argc, char* argv[] )
{
  AppFlags opts;

  if( argc < 0 ) {
    return NOM_EXIT_FAILURE;
  }

  std::vector<CommandLineOption> options;
  options.push_back( CommandLineOption{
    'b',
    "bold",
    "",
    "Render bold text.",
    [&opts]( const char*, std::ostream& ) {
      opts.style |= nom::Text::Style::Bold;
      return true;
    }
  } );
  options.push_back( CommandLineOption{
    'i',
    "italics",
    "",
    "Render italicized text.",
    [&opts]( const char*, std::ostream& ) {
      opts.style |= nom::Text::Style::Italic;
      return true;
    }
  } );
  options.push_back( CommandLineOption{
    'u',
    "underline",
    "",
    "Render underlined text.",
    [&opts]( const char*, std::ostream& ) {
      opts.style |= nom::Text::Style::Underline;
      return true;
    }
  } );
  options.push_back( CommandLineOption{
    's',
    "strikethrough",
    "",
    "Render strikethrough text.",
    [&opts]( const char*, std::ostream& ) {
      opts.style |= nom::Text::Style::Strikethrough;
      return true;
    }
  } );
  options.push_back( CommandLineOption{
    '\0',
    "no-kerning",
    "",
    "Disable font kerning (enabled by default).",
    [&opts]( const char*, std::ostream& ) {
      opts.use_kerning = false;
      return true;
    }
  } );
  options.push_back( CommandLineOption{
    '\0',
    "hinting",
    "",
    "FIXME: Enable use of font hinting (disabled by default).",
    [&opts]( const char*, std::ostream& ) {
      opts.use_hinting = true;
      return true;
    }
  } );
  options.push_back( CommandLineOption{
    '\0',
    "text",
    "TEXT",
    "Text string to render (supports printf(1) escapes: \\n, \\r\\n, \\t, \\v, \\NNN, \\xHH, \\uHHHH, \\UHHHHHHHH, \\\\).",
    [&opts]( const char* value, std::ostream& ) {
      if( value != nullptr && *value != '\0' ) {
        opts.text = value;
      }
      return true;
    }
  } );
  options.push_back( CommandLineOption{
    'q',
    "shell-quote",
    "",
    "Format the text with printf(1) %q shell-reusable quoting and print it.",
    [&opts]( const char*, std::ostream& ) {
      opts.shell_quote = true;
      return true;
    }
  } );

  StringList positionals;
  const InitResult cli_result =
    nom::parse_command_line_options( argc, argv, options, &positionals, std::cerr );

  if( cli_result == InitResult::Help ) {
    print_font_usage( std::cout, options );
    std::ostringstream engine_out;
    nom::parse_command_line( argc, argv, engine_out, std::cerr );
    if( !engine_out.str().empty() ) {
      std::cout << '\n' << engine_out.str();
    }
    return NOM_EXIT_SUCCESS;
  }

  if( cli_result == InitResult::Version ) {
    nom::parse_command_line( argc, argv, std::cout, std::cerr );
    return NOM_EXIT_SUCCESS;
  }

  if( cli_result != InitResult::Ready ) {
    print_font_usage( std::cerr, options );
    return NOM_EXIT_FAILURE;
  }

  if( positionals.empty() ) {
    std::cerr << "Required argument missing: <font>.[png|fnt|ttf]\n";
    print_font_usage( std::cerr, options );
    return NOM_EXIT_FAILURE;
  }

  opts.filename = positionals[0];
  if( positionals.size() >= 2 ) {
    const std::string& size_str = positionals.back();
    char* end = nullptr;
    errno = 0;
    const long pt_size_arg = std::strtol( size_str.c_str(), &end, 10 );
    if( errno != 0 || end == size_str.c_str() || *end != '\0' ||
        pt_size_arg <= 0 || pt_size_arg > std::numeric_limits<int>::max() ) {
      std::cerr << "Invalid font point size: " << size_str << '\n';
      print_font_usage( std::cerr, options );
      return NOM_EXIT_FAILURE;
    }
    opts.pt_size = static_cast<int>( pt_size_arg );
  }

  // Resolve relative paths before nom::init changes the working directory.
  opts.filename = resolve_font_path( opts.filename ).native();

  // Engine init
  const auto init_result = nom::init( argc, argv, std::cout, std::cerr );
  if( init_result != nom::InitResult::Ready ) {
    return init_result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }

  atexit(nom::quit);

  FontRenderingApp app(opts);

  if( app.on_init() == false ) {
    nom::DialogMessageBox ( APP_NAME, "Could not initialize application." );
    return NOM_EXIT_FAILURE;
  }

  return app.Run();

  // ...Goodbye cruel world..!
}
