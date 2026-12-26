/******************************************************************************

  nomlib - C++11 cross-platform game engine

Copyright (c) 2013, 2014 Jeffrey Carpenter <[REDACTED]>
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
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

******************************************************************************/
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits.h>
#include <string>
#include <utility>
#include <vector>

#include <nomlib/core.hpp>
#include <nomlib/graphics.hpp>
#include <nomlib/math.hpp>
#include <nomlib/system.hpp>

namespace {

const std::string APP_NAME = "nomlib | State Transition";
const nom::int32 WINDOW_WIDTH = 640;
const nom::int32 WINDOW_HEIGHT = 360;
const nom::real32 FADE_DURATION = 1.5f;
std::string RESOURCE_STATIC_IMAGE;

const nom::KeyboardAction ESCAPE_KEY( '\x1b' );
const nom::KeyboardAction RETURN_KEY( '\r' );
const nom::KeyboardAction SPACE_KEY( ' ' );

/// \brief Return the parent directory of the executable, resolving symlinks
/// and launcher-relative argv[0] values where possible.
nom::filesystem::path exe_parent_dir( const char* argv0 )
{
#if defined( NOM_PLATFORM_POSIX )
  char resolved[PATH_MAX];
  if( ::realpath( argv0, resolved ) != nullptr ) {
    return nom::filesystem::path( resolved ).parent_path();
  }
#endif

  nom::filesystem::path argv_path( argv0 );
  if( argv_path.is_absolute() ) {
    return argv_path.parent_path();
  }

  return ( nom::filesystem::current_path() / argv_path ).parent_path();
}

/// Resolve the resource directory relative to the executable.
///
/// Candidate layouts include:
///   - <exe>/Resources/examples/app
///   - <exe>/../Resources/examples/app             (macOS bundle)
///   - <exe>/../../Resources/examples/app            (development build/<cfg>)
///   - <exe>/../../../Resources/examples/app          (CMake build/<cfg>/bin)
///   - <exe>/../share/nomlib/Resources/examples/app   (installed prefix layout)
nom::filesystem::path find_resource_dir( const char* argv0 )
{
  nom::filesystem::path exe_dir = exe_parent_dir( argv0 );

  const std::vector<nom::filesystem::path> candidates = {
    exe_dir / "Resources" / "examples" / "nom_state_transition",
    exe_dir / ".." / "Resources" / "examples" / "nom_state_transition",
    exe_dir / ".." / ".." / "Resources" / "examples" / "nom_state_transition",
    exe_dir / ".." / ".." / ".." / "Resources" / "examples" / "nom_state_transition",
    exe_dir / ".." / "share" / "nomlib" / "Resources" / "examples" / "nom_state_transition",
  };

  for( const auto& c : candidates ) {
    if( nom::filesystem::is_directory( c ) ) {
      return c;
    }
  }

  // Preserve the preferred fallback even when nothing exists.
  return candidates.at(0);
}

/// Initialize resource paths using the executable's filesystem location.
void init_resource_paths( const char* argv0 )
{
  nom::filesystem::path base = find_resource_dir( argv0 );
  //nom::filesystem::path tests = find_tests_resource_dir( argv0 );

  //RESOURCE_ICON = ( base / "icon.png" ).native();
  RESOURCE_STATIC_IMAGE = ( base / "board.png" ).native();
}

bool matches_key( const nom::Event& event,
                  const nom::KeyboardAction& action )
{
  return event.type == nom::Event::KEY_PRESS &&
         event.key.sym == action.event().key.sym;
}

/// A screen that knows nothing about transition overlays.
class ScreenState: public nom::IState
{
  public:
    ScreenState( nom::StateMachine& machine, const std::string& title,
                 const nom::Color4i& color ) :
      nom::IState( 0 ),
      machine_{ machine },
      title_{ title },
      color_{ color }
    {
    }

    void on_draw( nom::RenderWindow& target ) override
    {
      if(this->color_ != nom::Color4i::null) {
        target.fill( this->color_ );
      }
    }

  protected:
    nom::StateMachine& machine_;
    std::string title_;
    nom::Color4i color_;
};

class FirstScreen: public ScreenState
{
  public:
    explicit FirstScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "First screen", nom::Color4i::null )
    {
    }
};

class SecondScreen: public ScreenState
{
  public:
    explicit SecondScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "Second screen", nom::Color4i::null )
    {
    }
};

class ThirdScreen: public ScreenState
{
  public:
    explicit ThirdScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "Third screen", nom::Color4i::Black )
    {
    }
};

/// Fade overlay that blocks input and underlying updates while it runs.
class FadeTransitionState: public nom::IState
{
  public:
    using TransitionAction = std::function<void(nom::StateMachine&)>;

    FadeTransitionState( nom::StateMachine& machine, nom::real32 duration,
                         TransitionAction midpoint_action ) :
      nom::IState( 0 ),
      machine_{ machine },
      half_duration_{ duration * 0.5f },
      midpoint_action_{ std::move( midpoint_action ) }
    {
    }

    bool on_event( const nom::Event& ) override
    {
      return true;
    }

    bool on_update( float delta ) override
    {
      this->timer_ += delta;

      if( !this->midpoint_triggered_ && this->timer_ >= this->half_duration_ ) {
        this->midpoint_triggered_ = true;
        if( this->midpoint_action_ ) {
          this->midpoint_action_( this->machine_ );
        }
      }

      if( this->timer_ >= this->half_duration_ * 2.0f ) {
        this->machine_.pop();
      }

      return false;
    }

    void on_draw( nom::RenderWindow& target ) override
    {
      const nom::real32 progress = this->timer_ / this->half_duration_;
      const nom::real32 alpha = std::max(
        0.0f, std::min( 1.0f, progress <= 1.0f ? progress : 2.0f - progress ) );
      const nom::int16 alpha_value = static_cast<nom::int16>( alpha * 255.0f );
      const auto previous_blend_mode = target.blend_mode();

      target.set_blend_mode( nom::SDL_blend_mode( nom::BlendMode::BLEND_MODE_BLEND ) );
      const nom::Rectangle overlay(
        nom::IntRect( 0, 0, target.size().w, target.size().h ),
        nom::Color4i( 0, 0, 0, alpha_value ) );
      overlay.draw( target );
      target.set_blend_mode( previous_blend_mode );
    }

  private:
    nom::StateMachine& machine_;
    nom::real32 half_duration_;
    nom::real32 timer_ = 0.0f;
    bool midpoint_triggered_ = false;
    TransitionAction midpoint_action_;
};

class App: public nom::SDLApp
{
  public:
    bool on_init() override
    {

      if( !this->window_.create(
            APP_NAME,
            nom::Point2i( 0, 0 ),
            0,
            nom::Size2i( WINDOW_WIDTH, WINDOW_HEIGHT ),
            nom::RenderWindow::DEFAULT_WINDOW_FLAGS ) )
      {
        return false;
      }

      if( this->background.load(RESOURCE_STATIC_IMAGE) == false ) {
        nom::DialogMessageBox(  APP_NAME,
                                "Could not load image file: " +
                                RESOURCE_STATIC_IMAGE );
        return false;
      }

      this->background.set_position(nom::Point2i(0,0));
      this->background.set_size(nom::Size2i(WINDOW_WIDTH, WINDOW_HEIGHT));

      this->machine_.push<FirstScreen>();
      this->machine_.update( 0.0f );
      return true;
    }

    nom::sint Run() override
    {
      nom::EventHandler event_handler;
      this->set_event_handler( event_handler );

      nom::HighResolutionTimer frame_timer;
      frame_timer.start();

      while( this->running() ) {
        nom::Event event;
        while( event_handler.poll_event( event ) ) {
        }

        if( !this->running() ) {
          break;
        }

        const nom::real32 delta =
          static_cast<nom::real32>( frame_timer.to_seconds() );
        frame_timer.restart();
        this->machine_.update( delta );

        this->background.draw( this->window_ );
        this->machine_.draw( this->window_ );
        this->window_.update();
      }

      return NOM_EXIT_SUCCESS;
    }

    void on_input_event( const nom::Event& event ) override
    {
      if( matches_key( event, ESCAPE_KEY ) ) {
        this->quit();
        return;
      }

      if( matches_key( event, RETURN_KEY ) ) {
        if( !event.key.repeat && this->machine_.count() == 1 ) {
          this->start_transition<ThirdScreen>();
        }
        return;
      }

      if( matches_key( event, SPACE_KEY ) ) {
        if( !event.key.repeat && this->machine_.count() == 1 ) {
          this->start_transition<SecondScreen>();
        }
        return;
      }

      this->machine_.on_event( event );
    }

  private:
    /// Texture used as a static background image
    nom::Texture background;
    template <typename NextScreen>
    void start_transition()
    {
      this->machine_.push<FadeTransitionState>(
        FADE_DURATION,
        []( nom::StateMachine& machine ) {
          machine.replace_underlying<NextScreen>();
        } );
    }
    nom::RenderWindow window_;
    nom::StateMachine machine_;
};

} // namespace

int main( int argc, char* argv[] )
{
  // Locate resources before nom::init changes the working directory.
  init_resource_paths( argv[0] );

  const auto init_result = nom::init( argc, argv, std::cout, std::cerr );
  if( init_result != nom::InitResult::Ready ) {
    return init_result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }
  atexit( nom::quit );

  App app;
  if( !app.on_init() ) {
    return NOM_EXIT_FAILURE;
  }

  return app.Run();
}
