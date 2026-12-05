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
#ifndef NOMLIB_SYSTEM_ISTATE_HPP
#define NOMLIB_SYSTEM_ISTATE_HPP

#include "export.hpp"
#include "nomlib/config.hpp"

#include <string>

namespace nom {

/// Sentinel value for an undefined state or event symbol.
enum : uint32 { NO_STATE = 0 };

/// \brief Symbolic identifiers used for state and event names.
using StateSymbol = uint32;
using EventSymbol = uint32;

// Forward declarations
class RenderWindow;
class StateMachine;
struct Event;

/// \brief Abstract interface for game states
///
/// \remarks See also nom::StateMachine, nom::SDLApp
class NOM_EXPORT IState
{
  public:
    typedef std::unique_ptr<IState> unique_ptr;

    /// \brief Default constructor; initializes class variables to zero.
    IState( void );

    /// \brief Destructor; declared virtual for inheritance
    virtual ~IState( void );

    /// \brief Constructor for user-defined initialization of the class
    /// variable fields.
    ///
    /// \param id Unique identifier of the state
    IState( uint32 id );

    /// \brief Obtain the user-defined identifier of the state.
    ///
    /// \returns ID of the state
    ///
    /// \remarks It is not required that the state has an identifier set.
    uint32 id ( void ) const;

    /// \brief Obtain the stack symbol for this state.
    ///
    /// \returns The symbol used by nom::StateMachine to identify this state
    /// in its registered state table and transition table.
    ///
    /// \remarks Defaults to the state's id(). Override this in subclasses
    /// when the state identifier and stack symbol should differ.
    virtual StateSymbol symbol() const;

    /// \brief Obtain the recorded time stamp of the state.
    ///
    /// \returns Number of ticks recorded at the time of construction
    ///
    /// \remarks Value recorded is from the return value of nom::ticks
    uint32 timestamp ( void ) const;

    /// \brief The nom::InputStateMapper context key associated with this state.
    ///
    /// When a nom::StateMachine has an input mapper installed
    /// (see nom::StateMachine::set_input_mapper) and this key is not empty, the
    /// machine activates the context after on_init and on_resume, disables it
    /// after on_pause, and erases it after on_exit. An empty key (the default)
    /// opts the state out of automatic context management.
    ///
    /// \remarks The context must be inserted into the mapper (e.g. in the
    /// state's constructor or on_init) before the machine activates it;
    /// activation happens after on_init returns.
    virtual std::string input_context() const;

    /// \brief User-defined implementation of the state's event handling logic.
    ///
    /// \param ev The passed nom::Event object.
    ///
    /// \returns This method should return Boolean TRUE when the nom::Event
    /// object has been processed (think: consumed) by the user-implemented
    /// method, and boolean FALSE when the nom::Event object has not been
    /// processed (think: consumed). The default implementation returns false.
    ///
    /// \remarks The nom::StateMachine dispatches events to the states of its
    /// stack from the top-most state downwards, and stops at the first state
    /// that consumes the event.
    ///
    /// \see StateMachine::on_event
    virtual bool on_event(const nom::Event& ev);

    /// \brief User-defined implementation of the state's update logic.
    ///
    /// \param float User-defined; typically a delta time (change in time).
    ///
    /// \returns Boolean TRUE when the state wishes to receive updates from the
    /// states beneath it, and boolean FALSE when the state blocks them. The
    /// default implementation returns true.
    ///
    /// \remarks The nom::StateMachine updates the states of its stack from the
    /// top-most state downwards, and stops at the first state that returns
    /// FALSE. A transition overlay uses this to freeze the screens beneath it
    /// while the transition animation is running.
    virtual bool on_update ( float );

    /// User-defined implementation of the state's rendering logic
    ///
    /// \param IDrawable::RenderTarget Rendering target (nom::RenderWindow).
    ///
    /// \remarks When not defined, a do-nothing implementation is provided.
    ///
    /// \todo Consider removing RenderTarget argument; I *think* we can get
    /// away with this.
    virtual void on_draw ( RenderWindow& );

    /// \brief User-defined implementation of the state's initialization logic.
    ///
    /// \param void_ptr A void pointer to user-defined data
    ///
    /// \remarks When not defined, a do-nothing implementation is provided.
    virtual void on_init ( void_ptr );

    /// \brief User-defined implementation of the state's destruction logic.
    ///
    /// \param void_ptr A void pointer to user-defined data
    ///
    /// \remarks When not defined, a do-nothing implementation is provided.
    virtual void on_exit ( void_ptr );

    /// \brief User-defined implementation of the state's paused state logic.
    ///
    /// \param void_ptr A void pointer to user-defined data
    ///
    /// \remarks When not defined, a do-nothing implementation is provided.
    virtual void on_pause ( void_ptr );

    /// \brief User-defined implementation of the state's resume from pause
    /// state logic.
    ///
    /// \param void_ptr A void pointer to user-defined data
    ///
    /// \remarks When not defined, a do-nothing implementation is provided.
    virtual void on_resume ( void_ptr );

  private:
    /// \brief Unique identifier for the state
    uint32 id_;

    /// \brief Number of ticks recorded at the time of state's construction
    uint32 timestamp_;
};

} // namespace nom

#endif // include guard defined
