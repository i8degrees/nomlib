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
#include <iostream>
#include <string>
#include <cstdlib>
#include <cassert>
#include <climits>
#include <limits.h>

// Pubic nomlib interface headers
#include <nomlib/math.hpp>
#include <nomlib/system.hpp>
#include <nomlib/serializers.hpp>
#include <nomlib/graphics.hpp>
#include <nomlib/actions.hpp>
#include <nomlib/gui.hpp>

using namespace nom;

/// \brief Name of our application.
const std::string APP_NAME = "nomlib Demo | Multiple Windows";

/// \brief Width, in pixels, of our effective rendering surface.
const nom::int32 WINDOW_WIDTH = 768;

/// \brief Height, in pixels, of our effective rendering surface.
const nom::int32 WINDOW_HEIGHT = 448;

const auto WINDOW_RESOLUTION = Size2i(WINDOW_WIDTH/2, WINDOW_HEIGHT);

/// \brief Maximum number of active windows we will attempt to spawn in this example
const nom::int32 MAXIMUM_WINDOWS = 3;

/// \brief Position & size declarations for our info_box object
const nom::Size2i INFO_BOX_SIZES[2] = {
                                        nom::Size2i(200, 48),
                                        nom::Size2i(300,48)
                                      };

const nom::Point2i INFO_BOX_ORIGINS[2] =  {
                                            nom::Point2i(
                                            ( WINDOW_WIDTH/2 - INFO_BOX_SIZES[0].w ) / 2,
                                            ( WINDOW_HEIGHT - INFO_BOX_SIZES[0].h ) / 2
                                                        ),
                                            nom::Point2i(
                                            ( (WINDOW_WIDTH/2) - INFO_BOX_SIZES[1].w ) / 2,
                                            ( (WINDOW_HEIGHT - 100) - INFO_BOX_SIZES[1].h )
                                                        )
                                          };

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

/// Resolve the nom_app_ex resource directory relative to the executable.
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
    exe_dir / "Resources" / "tests" / "gui",
    exe_dir / ".." / "Resources" / "tests" / "gui",
    exe_dir / ".." / ".." / "Resources" / "tests" / "gui",
    exe_dir / ".." / ".." / ".." / "Resources" / "tests" / "gui",
    exe_dir / ".." / "share" / "nomlib" / "Resources" / "tests" / "gui",
  };

  for( const auto& c : candidates ) {
    if( filesystem::is_directory( c ) ) {
      return c;
    }
  }

  // Preserve the preferred fallback even when nothing exists.
  return candidates.at(0);
}

/// Resolve the nom_app_ex resource directory relative to the executable.
///
/// Candidate layouts include:
///   - <exe>/Resources/examples/app
///   - <exe>/../Resources/examples/app             (macOS bundle)
///   - <exe>/../../Resources/examples/app            (development build/<cfg>)
///   - <exe>/../../../Resources/examples/app          (CMake build/<cfg>/bin)
///   - <exe>/../share/nomlib/Resources/examples/app   (installed prefix layout)
filesystem::path find_resource_dir( const char* argv0 )
{
  filesystem::path exe_dir = exe_parent_dir( argv0 );

  const std::vector<filesystem::path> candidates = {
    exe_dir / "Resources" / "examples" / "app",
    exe_dir / ".." / "Resources" / "examples" / "app",
    exe_dir / ".." / ".." / "Resources" / "examples" / "app",
    exe_dir / ".." / ".." / ".." / "Resources" / "examples" / "app",
    exe_dir / ".." / "share" / "nomlib" / "Resources" / "examples" / "app",
  };

  for( const auto& c : candidates ) {
    if( filesystem::is_directory( c ) ) {
      return c;
    }
  }

  // Preserve the preferred fallback even when nothing exists.
  return candidates.at(0);
}

/// \brief Resource path helpers; populated at runtime from executable location.
std::string RESOURCE_ICON;

std::string RESOURCE_SPRITE_SHEET;

/// Copyright (c) 2013 Fielding Johnston. All rights reserved.
std::string RESOURCE_STATIC_IMAGE;

/// \brief libRocket GUI resource files (document markup)
std::string MESSAGEBOX_RML;
/// \brief libRocket GUI resource files (font)
std::string DELICIOUS_FONT; 
/// \brief libRocket GUI resource files (font)
std::string OPENSANS_FONT_REG;
/// \brief libRocket GUI resource files (font)
std::string OPENSANS_FONT_BOLD;
 
/// Initialize resource paths using the executable's filesystem location.
void init_resource_paths( const char* argv0 )
{
  filesystem::path base = find_resource_dir( argv0 );
  filesystem::path tests = find_tests_resource_dir( argv0 );

  RESOURCE_ICON = ( base / "icon.png" ).native();
  RESOURCE_SPRITE_SHEET = ( base / "cursors.json" ).native();
  RESOURCE_STATIC_IMAGE = ( base / "boardoutline.png" ).native();

  MESSAGEBOX_RML = ( tests / "messagebox.rml" ).native();
  DELICIOUS_FONT = ( tests / "Delicious-Bold.otf" ).native();
  OPENSANS_FONT_REG = ( tests / "OpenSans-Regular.ttf" ).native();
  OPENSANS_FONT_BOLD = ( tests / "OpenSans-Bold.ttf" ).native();
}

/// \brief Relative filename path to saved screen shot example
///
/// Default path should resolve to the same directory as the app example
/// executable
const std::string OUTPUT_SCREENSHOT_FILENAME = "screenshot.png";

/// \brief Text string displayed on our message boxes
const std::string RESOURCE_INFO_BOX_TITLE_STRINGS[2] = { "INFO.", "INFO." };
const std::string RESOURCE_INFO_BOX_TEXT_STRINGS[4] = {
                                                        "I am a Bitmap Font!", // 0
                                                        "Use the arrow keys to update me...",
                                                        "Yeah Buddy!!!",
                                                        "...Light weight!" // 3
                                                      };

const int MIN_FONT_POINT_SIZE = 9;
const int MAX_FONT_POINT_SIZE = 41;

/// \brief Usage example
class App: public nom::SDLApp
{
  public:
    App ( nom::int32 argc, char* argv[] ) :
      // Do not initialize engine fonts (we want to manually use this
      // functionality in this example). The reasoning for disabling the feature
      // is solely to cut down on the amount of debug logging.
      SDLApp( OSX_DISABLE_MINIMIZE_ON_LOSS_FOCUS | OSX_DISABLE_FULLSCREEN_SPACES ),
      sprite_angle(-90.0f),
      selected_font_size(nom::DEFAULT_FONT_SIZE),  // Font's size (in pixels)
      selected_text_string(2)  // "Yeah Buddy!!!"
    {
      NOM_LOG_TRACE( NOM_LOG_CATEGORY_TRACE, nom::LogPriority::NOM_LOG_PRIORITY_INFO );
    } // App

    ~App ( void )
    {
      NOM_LOG_TRACE( NOM_LOG_CATEGORY_TRACE, nom::LogPriority::NOM_LOG_PRIORITY_INFO );

      this->desktop.shutdown();
      nom::shutdown_librocket();

    } // ~App

    bool on_init ( void ) override
    {
      nom::uint32 window_flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;
      nom::uint32 render_flags = SDL_RENDERER_ACCELERATED;
      int render_driver = -1;

#if 0
      nom::SearchPath res, res_gui;
      std::string res_file = "app.json";
      // Determine our resources path based on several possible locations;
      // this is dependent upon the build environment
      if( res.load_file(res_file,"resources") == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION,
                     "Could not determine the resource path for", res_file );
        return false;
      }
#endif
#if 0
      if( res_gui.load_file(res_file,"gui") == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION,
                      "Could not determine the resource path for",
                      res_file );
        return false;
      }
#endif
      if ( nom::set_hint ( SDL_HINT_RENDER_VSYNC, "0" ) == false )
      {
        NOM_LOG_INFO ( NOM, "Could not disable vertical refresh." );
      }

      // Best quality is Nearest rescaling for low resolution artwork, such as
      // our bitmap fonts!
      if ( nom::set_hint ( SDL_HINT_RENDER_SCALE_QUALITY, "Nearest" ) == false )
      {
        NOM_LOG_INFO ( NOM, "Could not set scale quality to " + std::string ( "nearest" ) );
      }

      // Required as per our libRocket implementation
      render_driver = nom::available_render_driver("opengl");
      if( render_driver == -1 )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION,
                      "Could not find an OpenGL rendering driver." );
        return false;
      }

      auto num_video_displays =
        RenderWindow::num_video_displays();
      nom::size_type display_index = 0;
      for( auto idx = 0; idx != MAXIMUM_WINDOWS; ++idx ) {

        if( this->window[idx].create( APP_NAME,
            RenderWindow::WINDOW_POS_CENTERED, display_index, WINDOW_RESOLUTION,
            window_flags, render_driver, render_flags) == false )
        {
          return false;
        }

        // Make sure the window is really centered on the target display. Some
        // compositors / drivers ignore the display hinted during creation, so we
        // use SDL_GetDisplayBounds + SDL_SetWindowPosition explicitly.
        auto bounds = this->window[idx].display_bounds();
        auto win_size = this->window[idx].size();
        nom::Point2i center_pos;
        center_pos.x = bounds.x + ( bounds.w - win_size.w ) / 2;
        center_pos.y = bounds.y + ( bounds.h - win_size.h ) / 2;
        this->window[idx].set_position( center_pos );

        if( this->window[idx].set_window_icon(RESOURCE_ICON ) == false ) {
          nom::DialogMessageBox(  APP_NAME,
                                  "Could not load window icon: " +
                                  RESOURCE_ICON );
          return false;
        }

        if( num_video_displays > 0 ) {
          display_index = ( display_index + 1 ) % num_video_displays;
        }
      }

      if( nom::RocketSDL2RenderInterface::gl_init( this->window[0].size().w, this->window[0].size().h ) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION, "Could not initialize OpenGL for libRocket." );
        return false;
      }

      // Allow for automatic rescaling of the output window based on aspect
      // ratio (i.e.: handle fullscreen resizing); this will use letterboxing
      // when the aspect ratio is greater than what is available, or side-bars
      // when the aspect ratio is less than.
      this->window[0].set_logical_size( this->window[0].size() );

      // Use no pixel unit scaling; this gives us one to one pixel ratio
      this->window[0].set_scale( nom::Point2f(1,1) );

      SDLApp::set_event_handler(this->evt_handler);

      // Initialize the core of libRocket; these are the core dependencies that
      // libRocket depends on for successful initialization.
      Rocket::Core::FileInterface* fs =
        new nom::RocketFileInterface( filesystem::path(MESSAGEBOX_RML).parent_path().native() + "/" );

      Rocket::Core::SystemInterface* sys =
        new nom::RocketSDL2SystemInterface();

      if( nom::init_librocket( fs, sys ) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION, "Could not initialize libRocket." );
        return false;
      }

      Rocket::Core::RenderInterface* renderer =
        new nom::RocketSDL2RenderInterface( &this->window[0] );

      // Initialize libRocket's debugger as early as possible, so we get visual
      // logging
      this->desktop.enable_debugger();
      if( this->desktop.create_context( "default", this->window[0].size(), renderer ) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION, "Could not initialize libRocket context." );
        return false;
      }

      this->desktop.set_event_handler(this->evt_handler);

      if( this->desktop.load_font(DELICIOUS_FONT) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION, "Could not load font file:", DELICIOUS_FONT);
        return false;
      }

      if( this->desktop.load_font(OPENSANS_FONT_REG) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION, "Could not load font file:", OPENSANS_FONT_REG);
        return false;
      }

      if( this->desktop.load_font(OPENSANS_FONT_BOLD) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION, "Could not load font file:", OPENSANS_FONT_BOLD);
        return false;
      }

      // Load custom decorators for nomlib
      Rocket::Core::DecoratorInstancer* decorator0 = new nom::DecoratorInstancerFinalFantasyFrame();
      Rocket::Core::Factory::RegisterDecoratorInstancer("final-fantasy-theme", decorator0 );
      decorator0->RemoveReference();

      this->window[0].make_current();

      nom::SpriteSheet sprite_frames;

      // Load a sprite sheet, using the sheet_filename as the base path to load
      // the image file from disk
      if( sprite_frames.load_file(RESOURCE_SPRITE_SHEET) == false ) {
        nom::DialogMessageBox(  APP_NAME,
                                "Could not load sprite sheet: " +
                                RESOURCE_SPRITE_SHEET);
        return false;
      }

      const std::string sheet_img =
        ( filesystem::path( RESOURCE_SPRITE_SHEET ).parent_path()
          / sprite_frames.sheet_filename() ).native();

      if( this->sprite_tex.load( sheet_img, false,
          nom::Texture::Access::Streaming ) == false )
      {
        nom::DialogMessageBox(  APP_NAME,
                                "Could not load sprite texture: " +
                                sheet_img );
        return false;
      }

      this->sprite.set_texture(sprite_tex);
      this->sprite.set_sprite_sheet(sprite_frames);
      this->sprite_tex.resize(nom::Texture::ResizeAlgorithm::scale2x);
      this->sprite.set_frame(1); // Left-pointing cursor hand

      // The background window (window[1]) gets its own cursor sprite.
      // Textures are tied to the SDL_Renderer they are created with, so we must
      // load it after making window[1] current.
      if ( MAXIMUM_WINDOWS > 1 )
      {
        this->window[1].make_current();
        if( this->background.load(RESOURCE_STATIC_IMAGE) == false ) {
          nom::DialogMessageBox(  APP_NAME,
                                  "Could not load image file: " +
                                  RESOURCE_STATIC_IMAGE );
          return false;
        }

        auto ani_sprite_tex = std::make_shared<nom::Texture>();
        NOM_ASSERT(ani_sprite_tex != nullptr);

        if( ani_sprite_tex->load( sheet_img ) == false )
        {
          nom::DialogMessageBox(  APP_NAME,
                                  "Could not load sprite texture: " +
                                  sheet_img );
          return false;
        }

        this->ani_sprite = std::make_shared<nom::SpriteBatch>();
        NOM_ASSERT(this->ani_sprite != nullptr);
        this->ani_sprite->set_texture(ani_sprite_tex);
        this->ani_sprite->set_sprite_sheet(sprite_frames);
        this->ani_sprite->set_frame(0);

        // 100ms blink (~10 fps)
        auto sprite_action =
          nom::create_action<nom::SpriteBatchAction>(this->ani_sprite, 0.100f);
        NOM_ASSERT(sprite_action != nullptr);

        auto blinking_sprite_action =
          nom::create_action<nom::RepeatForeverAction>(sprite_action);
        NOM_ASSERT(blinking_sprite_action != nullptr);
        blinking_sprite_action->set_name("blinking_cursor");

        this->actions.run_action(blinking_sprite_action);
      }

      this->window[0].make_current();

      // info_box[0]
      this->info_box[0].set_context(&this->desktop);
      if( this->info_box[0].load_document_file(MESSAGEBOX_RML) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION,
                      "UIMessageBox should not be invalid; is the context and document file valid?" );
        return false;
      }

      this->info_box[0].set_position( INFO_BOX_ORIGINS[0] );
      this->info_box[0].set_size( INFO_BOX_SIZES[0] );
      this->info_box[0].set_title_text( RESOURCE_INFO_BOX_TITLE_STRINGS[0] );
      this->info_box[0].set_message_text( RESOURCE_INFO_BOX_TEXT_STRINGS[0] );
      this->info_box[0].show();

      // info_box[1]
      this->info_box[1].set_context(&this->desktop);
      if( this->info_box[1].load_document_file(MESSAGEBOX_RML) == false )
      {
        NOM_LOG_CRIT( NOM_LOG_CATEGORY_APPLICATION,
                      "UIMessageBox should not be invalid; is the context and document file valid?" );
        return false;
      }

      this->info_box[1].set_position( INFO_BOX_ORIGINS[1] );
      this->info_box[1].set_size( INFO_BOX_SIZES[1] );
      this->info_box[1].set_title_text( RESOURCE_INFO_BOX_TITLE_STRINGS[1] );
      this->info_box[1].set_message_text( RESOURCE_INFO_BOX_TEXT_STRINGS[1] );
      this->info_box[1].show();

      this->sprite.set_position( nom::Point2i(this->info_box[0].position().x - this->sprite.size().w, this->info_box[0].position().y) );

      if ( MAXIMUM_WINDOWS > 1 && this->ani_sprite != nullptr && this->ani_sprite->valid() == true )
      {
        // Place the animated cursor in the upper-left corner of the background window.
        this->ani_sprite->set_position( nom::Point2i(0, 0) );
      }

      return true;
    } // onInit

    nom::int32 Run ( void ) override
    {
      for ( auto idx = 0; idx < MAXIMUM_WINDOWS; idx++ )
      {
        this->update[idx].start();
        this->fps[idx].start();
      }

      // 1. Events
      // 2. Logic
      // 3. Render

      while( this->running() == true ) {

        // Process the single SDL event queue once per frame. The event
        // listeners registered with EventHandler receive all events; per-window
        // dispatching is done below by rendering/updating each window in turn.
        nom::Event evt;
        while( this->evt_handler.poll_event(evt) == true ) {
          // NOTE: Pending events will be handled by the event listeners that
          // were given an EventHandler object via ::set_event_handler.
        }

        // Update shared animations once per frame.
        this->actions.update(0);

        // Compute rotation angle to pass to renderer
        this->sprite_angle += 4.0f;
        if ( this->sprite_angle > 360.0f ) this->sprite_angle -= 360.0f;

        // Render each window in its own pass. This gives every window an
        // independent clear/draw/present cycle inside the same frame.
        for( auto idx = 0; idx < MAXIMUM_WINDOWS; idx++ ) {

          this->window[idx].make_current();
          this->fps[idx].update();

          // Refresh the frames per second at 1 second intervals
          if ( this->update[idx].ticks() > 1000 ) {

            auto fps_str = this->fps[idx].asString();
            std::stringstream window_str;
            auto window_id_str =
              std::to_string( this->window[idx].window_id() );
            auto window_display_id =
              std::to_string( this->window[idx].window_display_id() );

            window_str << "WID: " << window_id_str << " - Display ID: "
            << window_display_id << " - " << fps_str << " fps";

            this->window[idx].set_window_title( window_str.str() );

            this->update[idx].restart();
          } // end refresh cycle

          switch( idx ) {
            default:
            {
              if( idx >= 3 )
              {
                // Choose a random color for filling the window with as a backdrop
                // when MAXIMUM_WINDOWS is greater than 3
                nom::int32 random_color = nom::uniform_int_rand<nom::int32>(1, 11);
                switch( random_color )
                {
                  default: this->window[idx].fill ( nom::Color4i::Black ); break;
                  case 1: this->window[idx].fill ( nom::Color4i::White ); break;
                  case 2: this->window[idx].fill ( nom::Color4i::Red ); break;
                  case 3: this->window[idx].fill ( nom::Color4i::Green ); break;
                  case 4: this->window[idx].fill ( nom::Color4i::Blue ); break;
                  case 5: this->window[idx].fill ( nom::Color4i::Yellow ); break;
                  case 6: this->window[idx].fill ( nom::Color4i::Magenta ); break;
                  case 7: this->window[idx].fill ( nom::Color4i::Cyan ); break;
                  case 8: this->window[idx].fill ( nom::Color4i::Orange ); break;
                  case 9: this->window[idx].fill ( nom::Color4i::LightGray ); break;
                  case 10: this->window[idx].fill ( nom::Color4i::SkyBlue ); break;
                  case 11: this->window[idx].fill ( nom::Color4i::Magenta ); break;
                }
              }
              break;
            }

            case 0:
            {
              this->window[idx].fill( nom::Color4i::SkyBlue );
              this->desktop.update();
              this->desktop.draw();
              this->sprite.draw( this->window[idx], this->sprite_angle );
              break;
            }

            case 1:
            {
              this->window[idx].fill( nom::Color4i::Black );
              this->background.draw( this->window[idx] );
              if( this->ani_sprite != nullptr && this->ani_sprite->valid() == true ) {
                this->ani_sprite->draw( this->window[idx] );
              }
              break;
            }

            case 2:
            {
              this->window[idx].fill( nom::Color4i::Magenta );
              break;
            }
          } // end switch(idx)

          this->window[idx].update();

        } // end for MAXIMUM_WINDOWS render loop

      } // end while SDLApp::running() is true

      return NOM_EXIT_SUCCESS;
    } // Run

  private:
    void increase_font_size( nom::uint point_size )
    {
      // Cap our maximal font point size (defaults is 41) -- this is done
      // because this is the maximum size that can fit inside our info box.
      if( this->selected_font_size < MAX_FONT_POINT_SIZE )
      {
        this->info_box[1].set_message_font_size( this->selected_font_size += point_size );
      }
    }

    void decrease_font_size( nom::uint point_size )
    {
      // Cap our minimal font point size (defaults is 9)
      if( this->selected_font_size >= MIN_FONT_POINT_SIZE )
      {
        this->info_box[1].set_message_font_size( this->selected_font_size -= point_size );
      }
    }

    /// \brief The default event handler for input events.
    void on_input_event(const nom::Event& ev) override
    {
      switch(ev.type)
      {
        default: break;

        case nom::Event::KEY_PRESS:
        {
          this->on_key_down(ev);
        } break;

        case nom::Event::MOUSE_WHEEL:
        {
          this->on_mouse_wheel(ev);
        } break;
      } // end switch key
    } // onKeyDown

    void on_key_down(const nom::Event& ev)
    {
      switch(ev.key.sym)
      {
        default: break;

        // Use inherited SDLApp::on_app_quit() method -- you may also provide
        // your own event handler for this.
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

        case SDLK_EQUALS:
        {
          if( ev.key.mod == KMOD_ALT )
          {
            this->increase_font_size( 4 );
          }
          else
          {
            this->increase_font_size( 1 );
          }
          break;
        }

        case SDLK_MINUS:
        {
          if( ev.key.mod == KMOD_ALT )
          {
            this->decrease_font_size( 4 );
          }
          else
          {
            this->decrease_font_size( 1 );
          }
          break;
        }

        case SDLK_0:
        {
          if( ev.key.mod == KMOD_LSHIFT )
          {
            this->selected_font_size = 14;
            this->info_box[1].set_message_font_size( this->select_font_size() );
            break;
          }
          else if( ev.key.mod == KMOD_LCTRL )
          {
            this->selected_text_string = 0;
            this->info_box[1].set_message_text( this->select_text_string() );
            break;
          }
          break;
        }

        case SDLK_1:
        {
          if( ev.key.mod == KMOD_LCTRL )
          {
            this->selected_text_string = 1;
            this->info_box[1].set_message_text( this->select_text_string() );
            break;
          }
          break;
        }

        case SDLK_2:
        {
          if( ev.key.mod == KMOD_LCTRL )
          {
            this->selected_text_string = 2;
            this->info_box[1].set_message_text( this->select_text_string() );
            break;
          }
          break;
        }

        case SDLK_3:
        {
          if( ev.key.mod == KMOD_LCTRL )
          {
            this->selected_text_string = 3;
            this->info_box[1].set_message_text( this->select_text_string() );
            break;
          }
          break;
        }

        case SDLK_UP:
        {
          // Do something cool
          break;
        }

        case SDLK_DOWN:
        {
          // Do something cool
          break;
        }

        case SDLK_LEFT:
        {
          if( ev.key.mod == KMOD_LSHIFT )
          {
            // this->selected_font = 0; // nom::TrueTypeFont
            this->selected_font_size = 24;
          }
          // this->info_box[1].set_message_font( this->select_font() );
          this->info_box[1].set_message_font_size( this->select_font_size() );
          break;
        }

        case SDLK_RIGHT:
        {
          if( ev.key.mod == KMOD_LSHIFT )
          {
            // this->selected_font = 1; // nom::BitmapFont
          }
          // this->info_box[1].set_message_font( this->select_font() );
          break;
        }

        case SDLK_F1:
        {
          if( this->window[ev.key.window_id - 1].window_id() == ev.key.window_id )
          {
            if( this->window[ev.key.window_id - 1].save_screenshot( OUTPUT_SCREENSHOT_FILENAME ) == false )
            {
              nom::DialogMessageBox( APP_NAME, "Could not save screenshot");
              break;
            } // end save_screenshot err check
          } // end window_id check
          break;
        }

        case SDLK_f:
        {
          if ( this->window[ev.key.window_id - 1].window_id() == ev.key.window_id )
          {
            this->window[ev.key.window_id - 1].toggle_fullscreen();
          } // end window_id match
          break;
        } // end SDLK_f
      }
    }

    void on_mouse_wheel(const nom::Event& ev)
    {
      if( ev.wheel.y > 0 ) {
        // Up
        this->increase_font_size(1);
      } else if( ev.wheel.y < 0 ) {
        // Down
        this->decrease_font_size(1);
      }
    }

  private:
    /// Window handles
    ///
    /// \todo Use std::vector
    nom::RenderWindow window[MAXIMUM_WINDOWS];

    nom::UIContext desktop;

    nom::EventHandler evt_handler;

    /// Interval at which we refresh the frames per second counter
    nom::Timer update[MAXIMUM_WINDOWS];

    /// Timer for tracking frames per second
    nom::FPS fps[MAXIMUM_WINDOWS];

    /// Utilize one of nomlib's advanced class object types -- the dialog
    /// message box; this is a part of an interface kit with game interfacing in
    /// mind.
    nom::UIMessageBox info_box[2];

    /// Texture used as a static background image
    nom::Texture background;

    /// Our spiffy sprites
    nom::Texture sprite_tex;
    nom::SpriteBatch sprite;
    double sprite_angle;
    std::shared_ptr<nom::SpriteBatch> ani_sprite;

    // Animations queue
    nom::ActionPlayer actions;

    int selected_font_size;
    nom::sint selected_text_string;

    nom::sint select_font_size ( void )
    {
      return this->selected_font_size;
    }

    const std::string& select_text_string ( void )
    {
      switch ( this->selected_text_string )
      {
        default:
        case 0: return RESOURCE_INFO_BOX_TEXT_STRINGS[0]; break;
        case 1: return RESOURCE_INFO_BOX_TEXT_STRINGS[1]; break;
        case 2: return RESOURCE_INFO_BOX_TEXT_STRINGS[2]; break;
        case 3: return RESOURCE_INFO_BOX_TEXT_STRINGS[3]; break;
      }
    }
}; // class App

nom::int32 main ( nom::int32 argc, char* argv[] )
{
  // FIXME: This must be done before calling nom::init because of a
  // dependency on SDL's video subsystem being initialized first.
  // nom::init_third_party should be made explicit (by the end-user).
  if( nom::set_hint( SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES, "0" ) == false )
  {
    NOM_LOG_INFO( NOM_LOG_CATEGORY_APPLICATION,
                  "Could not disable Spaces support." );
  }

  // Locate the nom_app_ex resources relative to the executable before
  // nom::init changes the working directory.
  init_resource_paths( argv[0] );

  // nom::init sets the working directory to this executable's directory
  // path
  const auto init_result = nom::init( argc, argv, std::cout, std::cerr );
  if( init_result != nom::InitResult::Ready ) {
    return init_result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }

  atexit(nom::quit);

  // nom::ConsoleLogger::set_priority( NOM_LOG_CATEGORY_TRACE, nom::NOM_LOG_PRIORITY_INFO );
  // nom::ConsoleLogger::set_priority( NOM_LOG_CATEGORY_GUI, nom::NOM_LOG_PRIORITY_INFO );

  App game ( argc, argv );

  if ( game.on_init() == false )
  {
    nom::DialogMessageBox ( APP_NAME, "Could not initialize application." );
    return NOM_EXIT_FAILURE;
  }

  return game.Run();

  // ...Goodbye cruel world..!
}
