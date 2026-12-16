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
#include "nomlib/system/StateMachine.hpp"

// Forward declarations
#include "nomlib/system/IState.hpp"
#include "nomlib/system/Event.hpp"
#include "nomlib/system/InputMapper/InputStateMapper.hpp"
#include "nomlib/graphics/RenderWindow.hpp"

namespace nom {

// TransitionTable implementation

void TransitionTable::add( StateSymbol active, EventSymbol event,
                             StateSymbol stack_top, const Transition& transition )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  this->transitions_[std::make_tuple( active, event, stack_top )] = transition;
}

void TransitionTable::add( StateSymbol active, EventSymbol event,
                             const Transition& transition )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  this->wildcards_[std::make_pair( active, event )] = transition;
}

Transition TransitionTable::query( StateSymbol active, EventSymbol event,
                                      StateSymbol stack_top ) const
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);

  auto exact = this->transitions_.find( std::make_tuple( active, event, stack_top ) );
  if( exact != this->transitions_.end() ) {
    return exact->second;
  }

  auto wildcard = this->wildcards_.find( std::make_pair( active, event ) );
  if( wildcard != this->wildcards_.end() ) {
    return wildcard->second;
  }

  return Transition {};
}

void TransitionTable::set_fallback( Callback callback )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  this->fallback_ = std::move( callback );
}

Transition TransitionTable::resolve( const IState& active, EventSymbol event,
                                     StateSymbol stack_top ) const
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  Transition transition = this->query( active.symbol(), event, stack_top );
  if( transition.action == TransitionAction::None && this->fallback_ ) {
    transition = this->fallback_( active, event, stack_top );
  }
  return transition;
}

// StateMachine implementation

StateMachine::StateMachine()
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
}

StateMachine::~StateMachine()
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
}

uint32 StateMachine::count() const
{
  return this->states_.size();
}

bool StateMachine::empty() const
{
  return this->states_.empty();
}

void StateMachine::set_input_mapper( InputStateMapper* mapper )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  this->input_mapper_ = mapper;
}

InputStateMapper* StateMachine::input_mapper() const
{
  return this->input_mapper_;
}

void StateMachine::activate_input_context( const IState& state )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  if( this->input_mapper_ == nullptr ) {
    return;
  }

  const std::string ctx = state.input_context();
  if( ctx.empty() ) {
    return;
  }

  this->input_mapper_->activate( ctx );
}

void StateMachine::disable_input_context( const IState& state )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  if( this->input_mapper_ == nullptr ) {
    return;
  }

  const std::string ctx = state.input_context();
  if( ctx.empty() ) {
    return;
  }

  this->input_mapper_->disable( ctx );
}

void StateMachine::erase_input_context( const IState& state )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  if( this->input_mapper_ == nullptr ) {
    return;
  }

  const std::string ctx = state.input_context();
  if( ctx.empty() ) {
    return;
  }

  this->input_mapper_->erase( ctx );
}

uint32 StateMachine::current_state_id( void ) const
{
  if( this->states_.empty() == true ) {
    return 0;
  }

  return this->states_.back()->id();
}

StateSymbol StateMachine::current_state_symbol() const
{
  if( this->states_.empty() ) {
    return NO_STATE;
  }

  return this->states_.back()->symbol();
}

IState::unique_ptr StateMachine::make_state( StateSymbol symbol, void_ptr data ) const
{
  auto it = this->registry_.find( symbol );
  if( it == this->registry_.end() ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not create state: symbol", symbol, "is not registered." );
    return nullptr;
  }

  NOM_ASSERT( it->second.factory );
  return it->second.factory( data );
}

bool StateMachine::can_push( StateSymbol child, StateSymbol parent ) const
{
  auto it = this->registry_.find( child );
  if( it == this->registry_.end() ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "push: symbol", child, "is not registered." );
    return false;
  }

  return it->second.parent == parent;
}

void StateMachine::register_state( const StateDescriptor& desc )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  NOM_ASSERT( desc.factory );
  this->registry_[desc.symbol] = desc;
}

void StateMachine::push( std::unique_ptr<IState> state, void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  NOM_ASSERT( state );

  PendingChange change;
  change.action = Action::Push;
  change.state = std::move( state );
  change.data = data;

  this->pending_.push_back( std::move( change ) );
}

void StateMachine::replace( std::unique_ptr<IState> state, void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  NOM_ASSERT( state );

  PendingChange change;
  change.action = Action::Replace;
  change.state = std::move( state );
  change.data = data;

  this->pending_.push_back( std::move( change ) );
}

void StateMachine::pop( void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  if( this->states_.size() <= 1 ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not pop state: we are the only state in existence." );
    return;
  }

  this->queue( Action::Pop, NO_STATE, data );
}

void StateMachine::pop( StateSymbol parent, void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  if( this->states_.size() <= 1 ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "pop: not enough states to unwind." );
    return;
  }

  // The parent relationship is declared by the registered state descriptors;
  // validate that the requested parent is an ancestor of the active state
  // before unwinding the stack towards it.
  StateSymbol ancestor = this->current_state_symbol();
  while( ancestor != NO_STATE ) {
    if( ancestor == parent ) {
      this->queue( Action::PopToParent, parent, data );
      return;
    }

    auto it = this->registry_.find( ancestor );
    if( it == this->registry_.end() ) {
      break;
    }

    ancestor = it->second.parent;
  }

  NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "pop: symbol", parent, "is not a parent of the active state." );
}

void StateMachine::clear( void_ptr data )
{
  this->queue( Action::Clear, NO_STATE, data );
}

void StateMachine::replace_underlying( StateSymbol symbol, void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  this->queue( Action::ReplaceUnderlying, symbol, data );
}

void StateMachine::push_state( StateSymbol symbol, void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  if( this->registry_.find( symbol ) == this->registry_.end() ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "push: symbol", symbol, "is not registered." );
    return;
  }

  this->queue( Action::Push, symbol, data );
}

void StateMachine::push( StateSymbol child, void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  const StateSymbol parent = this->current_state_symbol();
  if( parent == NO_STATE ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "push requires an active parent state." );
    return;
  }

  if( ! this->can_push( child, parent ) ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "push: symbol", child, "is not declared as a child of", parent );
    return;
  }

  this->queue( Action::Push, child, data );
}

void StateMachine::replace( StateSymbol symbol, void_ptr data )
{
  this->queue( Action::Replace, symbol, data );
}

void StateMachine::add_transition( StateSymbol active, EventSymbol event,
                                   StateSymbol stack_top, const Transition& transition )
{
  this->transitions_.add( active, event, stack_top, transition );
}

void StateMachine::add_transition( StateSymbol active, EventSymbol event,
                                   const Transition& transition )
{
  this->transitions_.add( active, event, transition );
}

void StateMachine::set_transition_fallback( const TransitionTable::Callback& callback )
{
  this->transitions_.set_fallback( callback );
}

void StateMachine::on_event(const Event& ev)
{
  // Dispatch the event to the states of the stack from the top-most state
  // downwards; the first state that consumes the event stops the dispatch.
  for( auto it = this->states_.rbegin(); it != this->states_.rend(); ++it ) {
    if( (*it)->on_event( ev ) ) {
      break;
    }
  }

  this->update_state();
}

void StateMachine::on_event( EventSymbol event_symbol, const Event* ev )
{
  if( this->states_.empty() ) {
    return;
  }

  const IState& active = *this->states_.back();
  const StateSymbol stack_top = this->states_.size() >= 2 ?
                                  this->states_[this->states_.size() - 2]->symbol() :
                                  NO_STATE;

  Transition transition = this->transitions_.resolve( active, event_symbol, stack_top );

  switch( transition.action )
  {
    case TransitionAction::None:
    {
      if( ev != nullptr ) {
        this->on_event( *ev );
      }
      break;
    }

    case TransitionAction::Replace:
    {
      this->queue( Action::Replace, transition.target, transition.data );
      break;
    }

    case TransitionAction::Push:
    {
      this->queue( Action::Push, transition.target, transition.data );
      break;
    }

    case TransitionAction::Pop:
    {
      this->queue( Action::Pop, NO_STATE, transition.data );
      break;
    }

    case TransitionAction::PopToParent:
    {
      this->queue( Action::PopToParent, transition.target, transition.data );
      break;
    }
  }

  this->update_state();
}

void StateMachine::update( float delta )
{
  // Update the states of the stack from the top-most state downwards; the
  // first state that blocks the update stops the propagation.
  for( auto it = this->states_.rbegin(); it != this->states_.rend(); ++it ) {
    if( ! (*it)->on_update( delta ) ) {
      break;
    }
  }

  this->update_state();
}

void StateMachine::draw( RenderWindow& target )
{
  // Draw the states of the stack from the bottom-most state upwards, so that
  // the top-most state is drawn last and covers the states beneath it.
  for( auto& state : this->states_ ) {
    state->on_draw( target );
  }
}

// Private scope

void StateMachine::queue( Action action, StateSymbol symbol, void_ptr data )
{
  PendingChange change;
  change.action = action;
  change.symbol = symbol;
  change.data = data;

  this->pending_.push_back( std::move( change ) );
}

void StateMachine::queue( Action action,
                          std::function<IState::unique_ptr()> factory,
                          void_ptr data )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);
  PendingChange change;
  change.action = action;
  change.factory = std::move( factory );
  change.data = data;

  this->pending_.push_back( std::move( change ) );
}

void StateMachine::update_state()
{
  // Move the pending changes into a local container before applying them, so
  // that a lifecycle hook which queues another change cannot invalidate the
  // iteration. The changes queued during this flush are applied by the next
  // flush.
  std::vector<PendingChange> changes;
  changes.swap( this->pending_ );

  for( auto& change : changes )
  {
    switch( change.action )
    {
      case Action::Push:
      {
        IState::unique_ptr state = this->make_change_state( change );
        if( ! state ) {
          break;
        }

        if( ! this->states_.empty() ) {
          this->states_.back()->on_pause( change.data );
          this->disable_input_context( *this->states_.back() );
        }

        this->states_.push_back( std::move( state ) );
        this->states_.back()->on_init( change.data );
        this->activate_input_context( *this->states_.back() );
        break;
      }

      case Action::Replace:
      {
        IState::unique_ptr state = this->make_change_state( change );
        if( ! state ) {
          break;
        }

        if( ! this->states_.empty() ) {
          this->states_.back()->on_exit( change.data );
          this->erase_input_context( *this->states_.back() );
          this->states_.pop_back();
        }

        this->states_.push_back( std::move( state ) );
        this->states_.back()->on_init( change.data );
        this->activate_input_context( *this->states_.back() );
        break;
      }

      case Action::Pop:
      {
        if( this->states_.size() <= 1 ) {
          break;
        }

        this->states_.back()->on_exit( change.data );
        this->erase_input_context( *this->states_.back() );
        this->states_.pop_back();

        this->states_.back()->on_resume( change.data );
        this->activate_input_context( *this->states_.back() );
        break;
      }

      case Action::PopToParent:
      {
        while( this->states_.size() > 1 &&
               this->states_.back()->symbol() != change.symbol )
        {
          this->states_.back()->on_exit( change.data );
          this->erase_input_context( *this->states_.back() );
          this->states_.pop_back();
        }

        if( ! this->states_.empty() ) {
          this->states_.back()->on_resume( change.data );
          this->activate_input_context( *this->states_.back() );
        }
        break;
      }

      case Action::Clear:
      {
        while( ! this->states_.empty() ) {
          this->states_.back()->on_exit( change.data );
          this->erase_input_context( *this->states_.back() );
          this->states_.pop_back();
        }
        break;
      }

      case Action::ReplaceUnderlying:
      {
        IState::unique_ptr state = this->make_change_state( change );
        if( ! state ) {
          break;
        }

        // Detach the top-most state without exiting it; it is typically a
        // transition overlay that covers the screens being replaced.
        IState::unique_ptr overlay;
        if( ! this->states_.empty() ) {
          overlay = std::move( this->states_.back() );
          this->states_.pop_back();
        }

        // Tear down the states underneath the overlay cleanly, top to bottom.
        while( ! this->states_.empty() ) {
          this->states_.back()->on_exit( change.data );
          this->erase_input_context( *this->states_.back() );
          this->states_.pop_back();
        }

        this->states_.push_back( std::move( state ) );
        this->states_.back()->on_init( change.data );
        this->activate_input_context( *this->states_.back() );

        if( overlay ) {
          // The overlay still covers the new state; pause it until the
          // overlay is popped.
          this->states_.back()->on_pause( change.data );
          this->disable_input_context( *this->states_.back() );

          this->states_.push_back( std::move( overlay ) );
        }
        break;
      }
    }
  }
}

IState::unique_ptr StateMachine::make_change_state( PendingChange& change )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_STATES, NOM_LOG_PRIORITY_VERBOSE);

  if( change.state ) {
    return std::move( change.state );
  }

  if( change.factory ) {
    return change.factory();
  }

  if( change.symbol == NO_STATE ) {
    return nullptr;
  }

  return this->make_state( change.symbol, change.data );
}

} // namespace nom
