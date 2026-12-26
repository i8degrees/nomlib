#ifndef NOMLIB_CORE_LOG_RATE_LIMITER_HPP
#define NOMLIB_CORE_LOG_RATE_LIMITER_HPP

#include <chrono>
#include <cstddef>
#include <mutex>
#include <vector>

#include "nomlib/core/LogTypes.hpp"

namespace nom {
namespace priv {

// Stores accepted message times for a configurable rolling window.
class LogRateLimiter
{
  public:
    using Clock = std::chrono::steady_clock;

    explicit LogRateLimiter( std::size_t limit = 3,
                             std::chrono::seconds window = std::chrono::minutes( 1 ) ) :
      timestamps_( limit ),
      window_( window > std::chrono::seconds::zero() ? window : std::chrono::minutes( 1 ) )
    {
    }

    void set_limit( std::size_t limit )
    {
      this->timestamps_.resize( limit );
      this->next_ = 0;
      this->count_ = 0;
    }

    std::size_t limit() const { return this->timestamps_.size(); }

    void set_window( std::chrono::seconds window )
    {
      if( window <= std::chrono::seconds::zero() ) {
        return;
      }
      this->window_ = window;
      this->next_ = 0;
      this->count_ = 0;
    }

    std::chrono::seconds window() const { return this->window_; }

    bool allow( Clock::time_point now )
    {
      if( this->timestamps_.empty() ) {
        return true;
      }
      if( this->count_ == this->limit() &&
          now - this->timestamps_[this->next_] < this->window_ ) {
        return false;
      }
      this->timestamps_[this->next_] = now;
      this->next_ = ( this->next_ + 1 ) % this->limit();
      if( this->count_ < this->limit() ) {
        ++this->count_;
      }
      return true;
    }

  private:
    std::vector<Clock::time_point> timestamps_;
    std::chrono::seconds window_;
    std::size_t next_ = 0;
    std::size_t count_ = 0;
};

// Shared by ConsoleLogger and SDL2Logger's built-in console callback.
bool allow_console_message( LogPriority priority );

// Shared output mutex so concurrent console log lines and ANSI escapes do not interleave.
std::mutex& console_output_mutex();

} // namespace priv
} // namespace nom

#endif
