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
#include <SDL.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <string>

#include <nomlib/core.hpp>
#include <nomlib/graphics.hpp>
#include <nomlib/math.hpp>
#include <nomlib/system.hpp>

namespace {

/// \brief Name of our application.
const std::string APP_NAME = "nomlib | State Transition";

/// \brief Width, in pixels, of our effective rendering surface.
const nom::int32 WINDOW_WIDTH = 640;

/// \brief Height, in pixels, of our effective rendering surface.
const nom::int32 WINDOW_HEIGHT = 360;

/// \brief Duration, in seconds, of a complete fade transition.
const float FADE_DURATION = 0.6f;

/// \brief A screen of the example.
///
/// \remarks The screens do not know that a transition overlay exists; they
/// simply draw themselves.
class ScreenState: public nom::IState
{
  public:
    ScreenState( nom::StateMachine& machine, std::string title,
                 nom::Color4i color ) :
      nom::IState( 0 ),
      machine_{ machine },
      title_{ std::move( title ) },
      color_{ color }
    {
    }

    void on_draw( nom::RenderWindow& target ) override
    {
      target.set_color( this->color_ );
      target.clear();
    }

    std::string title() const { return this->title_; }

  protected:
    nom::StateMachine& machine_;
    std::string title_;
    nom::Color4i color_;
};

/// \brief The first screen of the example.
class FirstScreen: public ScreenState
{
  public:
    FirstScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "First screen", nom::Color4i::Blue )
    {
    }
};

/// \brief The second screen of the example.
class SecondScreen: public ScreenState
{
  public:
    SecondScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "Second screen", nom::Color4i::Green )
    {
    }
};

class AnotherScreen: public ScreenState
{
  public:
    AnotherScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "Another screen", nom::Color4i::Magenta )
    {
        //frame_timer.pause();
    }
};

/// \brief A fade transition overlay.
///
/// \remarks The overlay is pushed on top of the state stack. It swallows
/// input, freezes the updates of the screens beneath it, replaces those
/// screens at the midpoint of the animation, and pops itself once the fade
/// has completed.
class FadeTransitionState: public nom::IState
{
  public:
    /// \brief Action performed at the midpoint of the fade.
    using TransitionAction = std::function<void(nom::StateMachine&)>;

    FadeTransitionState( nom::StateMachine& machine, float duration,
                         TransitionAction midpoint_action ) :
      nom::IState( 0 ),
      machine_{ machine },
      half_duration_{ duration * 0.5f },
      midpoint_action_{ std::move( midpoint_action ) }
    {
    }

    /// \brief Swallow every event while the transition is running.
    bool on_event( const nom::Event& ) override
    {
      return true;
    }

    /// \brief Drive the fade; freeze the screens beneath the overlay.
    bool on_update( float delta ) override
    {
      this->timer_ += delta;

      if( ! this->midpoint_triggered_ && this->timer_ >= this->half_duration_ ) {
        this->midpoint_triggered_ = true;

        // Swap the screens underneath while the overlay is fully opaque.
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
      const float progress = this->timer_ / this->half_duration_;
      float alpha = ( progress <= 1.0f ) ? progress : ( 2.0f - progress );
      alpha = std::max( 0.0f, std::min( 1.0f, alpha ) );

      SDL_Renderer* renderer = target.renderer();
      if( renderer == nullptr ) {
        return;
      }

      SDL_SetRenderDrawBlendMode( renderer, SDL_BLENDMODE_BLEND );
      SDL_SetRenderDrawColor(
        renderer,
        0, 0, 0,
        static_cast<Uint8>( alpha * 255.0f )
      );
      SDL_RenderFillRect( renderer, nullptr );
    }

  private:
    nom::StateMachine& machine_;
    float half_duration_;
    float timer_ = 0.0f;
    bool midpoint_triggered_ = false;
    TransitionAction midpoint_action_;
};

/// \brief The example application.
class App: public nom::SDLApp
{
  public:
    App() :
      nom::SDLApp()
    {
    }

    ~App()
    {
    }

    bool on_init() override
    {
      if( this->window_.create( APP_NAME,
                               nom::Point2i( 0, 0 ), 0,
                               nom::Size2i( WINDOW_WIDTH, WINDOW_HEIGHT ),
                               SDL_WINDOW_RESIZABLE ) == false )
      {
        return false;
      }

      this->machine_.push<FirstScreen>();
      this->machine_.update( 0.0f );

      return true;
    }

    int Run() override
    {
      nom::EventHandler evt_handler;
      this->set_event_handler( evt_handler );

      this->set_event_handler( evt_handler );

      nom::HighResolutionTimer frame_timer;
      frame_timer.start();

      while( this->running() == true )
      {
        nom::Event evt;
        while( this->running() && evt_handler.poll_event( evt ) )
        {
          this->on_input_event( evt );
        }


        if( !this->running() ) {
          break;
        }

        const auto delta = static_cast<float>( frame_timer.to_seconds() );
        frame_timer.restart();
        this->on_update( delta );

        this->window_.fill( nom::Color4i::Black );
        this->on_draw( this->window_ );
        this->window_.update();
      }

      return NOM_EXIT_SUCCESS;
    }

    void on_update( float delta ) override
    {
      this->machine_.update( delta );
    }

    void on_draw( nom::RenderWindow& target ) override
    {
      this->machine_.draw( target );
    }

    void on_input_event( const nom::Event& ev ) override
    {
      if( ev.type == nom::Event::KEY_PRESS )
      {
        switch( ev.key.sym )
        {
          default: break;

          case SDLK_ESCAPE:
          {
            this->quit();
            return;
          }

          case SDLK_RETURN:
          {
            if( !ev.key.repeat && this->machine_.count() == 1 ) {
              this->pause_transition();
            }
            return;
          }

          case SDLK_SPACE:
          {
            if( !ev.key.repeat && this->machine_.count() == 1 ) {
              this->start_transition();
            }
            return;
          }
        }
      }

      this->machine_.on_event( ev );
    }

  private:
    /// \brief Start a fade transition to the other screen.
    void pause_transition()
    {
      // The overlay is pushed on top of the stack; it replaces the screens
      // underneath itself at the midpoint of the fade.
      this->machine_.push<FadeTransitionState>(
        FADE_DURATION,
        [this]( nom::StateMachine& machine ) {
          machine.replace_underlying<AnotherScreen>();
        }
      );
    }
    /// \brief Start a fade transition to the other screen.
    void start_transition()
    {
      // The overlay is pushed on top of the stack; it replaces the screens
      // underneath itself at the midpoint of the fade.
      this->machine_.push<FadeTransitionState>(
        FADE_DURATION,
        [this]( nom::StateMachine& machine ) {
          machine.replace_underlying<SecondScreen>();
        }
      );
    }

    nom::RenderWindow window_;
    nom::StateMachine machine_;
};

} // namespace

int main( int argc, char* argv[] )
{
  if( nom::init( argc, argv ) == false )
  {
    return NOM_EXIT_FAILURE;
  }

  atexit( nom::quit );

  App app;
  if( !app.on_init() ) {
    return NOM_EXIT_FAILURE;
  }

  return app.Run();
}
