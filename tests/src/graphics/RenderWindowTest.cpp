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
#include "gtest/gtest.h"

#include <nomlib/graphics.hpp>
#include <nomlib/system.hpp>

namespace nom {

class RenderWindowTest: public ::testing::Test
{
  public:
    RenderWindowTest( void )
    {
      // FIXME: I get "Invalid renderer" err logging from SDL2 when we enable
      // its logging.
      // This could possibly be the cause of the issue that causes test failures
      // under WindowsOS within RenderWindowTest::SetIcon?
      // nom::SDL2Logger::set_logging_priorities( nom::LogPriority::NOM_LOG_PRIORITY_DEBUG );
    }

    virtual ~RenderWindowTest( void )
    {
      // Nothing to clean up
    }

    virtual void SetUp( void )
    {
      const auto WINDOW_RESOLUTION = Size2i(320, 240);
      uint32 wflags = nom::WINDOW_HIDDEN;

      ASSERT_TRUE( this->window.create( "RenderWindowTest", WINDOW_RESOLUTION, wflags) == true );
    }

    virtual void TearDown( void )
    {
      // Nothing to clean up
    }

  protected:
    nom::RenderWindow window;
};

TEST_F( RenderWindowTest, CreateWindow )
{
  // The render window is created during ::SetUp at the start of each test
}

TEST_F( RenderWindowTest, SetIcon )
{
  Path p;
  File fp;

  NOM_DUMP_VAR( NOM_LOG_CATEGORY_TEST, "current directory path:", fp.currentPath() );

  std::string icon_path = fp.currentPath() + p.native() + "nomlib.png";
  // p = fp.resource_path( "org.i8degrees.nomlib" );
  // std::string icon_path = p.prepend("nomlib.png");

  ASSERT_TRUE( this->window.set_window_icon( icon_path ) == true );
}

TEST_F( RenderWindowTest, SetWindowTitle )
{
  this->window.set_window_title( "SetWindowTitle" );
  EXPECT_EQ( "SetWindowTitle", this->window.window_title() );
}

TEST_F(RenderWindowTest, DisplayModes)
{
  bool ret;
  DisplayModeList modes;

  ret = this->window.display_modes(modes);

  EXPECT_EQ(true, ret);
  EXPECT_NE(0, modes.size() );

  nom::size_type mode_idx = 0;
  for( auto itr = modes.begin(); itr != modes.end(); ++itr ) {
    NOM_LOG_INFO( NOM_LOG_CATEGORY_TEST,
                  "Mode", mode_idx,
                  (itr)->bounds.w, "x", (itr)->bounds.h,
                  "x", SDL_BITSPERPIXEL( (itr)->format ),
                  "@", (itr)->refresh_rate, "Hz" );
    ++mode_idx;
  }
}

TEST_F(RenderWindowTest, VerticalRefreshRate)
{
  int refresh_rate = -1;

  refresh_rate = this->window.refresh_rate();

  EXPECT_NE(-1, refresh_rate);
}

TEST_F(RenderWindowTest, RendererReadPixelsIntoImage)
{
  if( !this->window.caps().target_texture() ) {
    GTEST_SKIP() << "Renderer does not support render target textures";
  }

  const uint32 fmt = this->window.caps().optimal_texture_format();
  Texture target;
  ASSERT_TRUE(target.initialize(fmt, Texture::Access::RenderTarget, Size2i(16, 16)));

  Image dst;
  ASSERT_TRUE(dst.create(Size2i(16, 16), fmt));

  const Color4i fill_color(12, 34, 56, 255);
  ASSERT_TRUE(this->window.set_render_target(&target));
  ASSERT_TRUE(this->window.fill(fill_color));
  ASSERT_TRUE(this->window.read_pixels(dst));
  ASSERT_TRUE(this->window.reset_render_target());

  dst.lock();
  EXPECT_EQ(fill_color, dst.color4i_pixel(8, 8));
  dst.unlock();

  // Invalid destination image must fail cleanly.
  Image invalid_img;
  EXPECT_FALSE(this->window.read_pixels(invalid_img));
}

TEST_F(RenderWindowTest, ImageBlit)
{
  Image src;
  Image dst;
  ASSERT_TRUE(src.create(Size2i(4, 4), nom::PIXEL_FORMAT_ARGB8888));
  ASSERT_TRUE(dst.create(Size2i(8, 8), nom::PIXEL_FORMAT_ARGB8888));

  src.lock();
  for( int y = 0; y < 4; ++y ) {
    for( int x = 0; x < 4; ++x ) {
      src.set_pixel(x, y, Color4i::Red);
    }
  }
  src.unlock();

  dst.lock();
  for( int y = 0; y < 8; ++y ) {
    for( int x = 0; x < 8; ++x ) {
      dst.set_pixel(x, y, Color4i::Blue);
    }
  }
  dst.unlock();

  ASSERT_TRUE(src.blit(dst, Point2i(2, 2)));

  dst.lock();
  EXPECT_EQ(Color4i::Blue, dst.color4i_pixel(0, 0));
  EXPECT_EQ(Color4i::Red, dst.color4i_pixel(2, 2));
  EXPECT_EQ(Color4i::Red, dst.color4i_pixel(5, 5));
  EXPECT_EQ(Color4i::Blue, dst.color4i_pixel(6, 6));
  dst.unlock();

  Image invalid_img;
  EXPECT_FALSE(invalid_img.blit(dst));
  EXPECT_FALSE(src.blit(invalid_img));
}

TEST_F(RenderWindowTest, SetClipBounds)
{
  const IntRect clip(10, 20, 30, 40);
  ASSERT_TRUE(this->window.set_clip_bounds(clip));
  EXPECT_EQ(clip, this->window.clip_bounds());
  ASSERT_TRUE(this->window.set_clip_bounds(IntRect::null));
}

TEST_F(RenderWindowTest, TextInputHelpers)
{
  nom::start_text_input();
  EXPECT_TRUE(nom::is_text_input_active());
  nom::stop_text_input();
  EXPECT_FALSE(nom::is_text_input_active());
}

} // namespace nom

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  // Set the current working directory path to the path leading to this
  // executable file; used for unit tests that require file-system I/O.
  if( nom::init( argc, argv ) == false )
  {
    NOM_LOG_CRIT(NOM_LOG_CATEGORY_APPLICATION, "Could not initialize nomlib.");
    return NOM_EXIT_FAILURE;
  }
  atexit(nom::quit);

  // Disable verbose, debug output
  nom::ConsoleLogger::set_priority(  NOM_LOG_CATEGORY_TEST,
                                          nom::NOM_LOG_PRIORITY_CRITICAL );

  return RUN_ALL_TESTS();
}
