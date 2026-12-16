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
#include <functional>
#include <iostream>
#include <string>
#include <utility>

#include <nomlib/core.hpp>
#include <nomlib/graphics.hpp>
#include <nomlib/math.hpp>
#include <nomlib/system.hpp>

namespace {

const std::string APP_NAME = "nomlib | State Transition";
const nom::int32 WINDOW_WIDTH = 640;
const nom::int32 WINDOW_HEIGHT = 360;
const nom::real32 FADE_DURATION = 0.6f;

const nom::KeyboardAction ESCAPE_KEY( '\x1b' );
const nom::KeyboardAction RETURN_KEY( '\r' );
const nom::KeyboardAction SPACE_KEY( ' ' );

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
      target.fill( this->color_ );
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
      ScreenState( machine, "First screen", nom::Color4i::Blue )
    {
    }
};

class SecondScreen: public ScreenState
{
  public:
    explicit SecondScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "Second screen", nom::Color4i::Green )
    {
    }
};

/// A third screen reached by the Return key.
class AnotherScreen: public ScreenState
{
  public:
    explicit AnotherScreen( nom::StateMachine& machine ) :
      ScreenState( machine, "Another screen", nom::Color4i::Magenta )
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

        this->window_.fill( nom::Color4i::Black );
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
          this->start_transition<AnotherScreen>();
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
