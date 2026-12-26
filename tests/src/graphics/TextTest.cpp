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
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include <SDL.h>

#include "gtest/gtest.h"

#include <nomlib/graphics.hpp>
#include <nomlib/system.hpp>

namespace nom {

namespace {

/// Count pixels with alpha > 0 inside [0, w) x [y_begin, y_end) after drawing
/// `text` onto a freshly cleared transparent target texture at `draw_pos`.
int count_drawn_pixels_in_band(RenderWindow& window,
                               Text& text,
                               const Point2i& draw_pos,
                               int target_w,
                               int target_h,
                               int y_begin,
                               int y_end)
{
  SDL_Renderer* renderer = window.renderer();
  if( renderer == nullptr || SDL_RenderTargetSupported(renderer) != SDL_TRUE ) {
    return -1;
  }

  std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> target(
    SDL_CreateTexture(renderer,
                      SDL_PIXELFORMAT_ARGB8888,
                      SDL_TEXTUREACCESS_TARGET,
                      target_w,
                      target_h),
    &SDL_DestroyTexture);
  if( target == nullptr ) {
    return -1;
  }

  SDL_SetTextureBlendMode(target.get(), SDL_BLENDMODE_BLEND);

  text.set_position(draw_pos);

  if( SDL_SetRenderTarget(renderer, target.get()) != 0 ) {
    return -1;
  }
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
  SDL_RenderClear(renderer);

  text.draw(window);

  std::vector<uint32> pixels(static_cast<std::size_t>(target_w * target_h), 0);
  const int pitch = target_w * static_cast<int>(sizeof(uint32));
  const int rc = SDL_RenderReadPixels(renderer,
                                      nullptr,
                                      SDL_PIXELFORMAT_ARGB8888,
                                      pixels.data(),
                                      pitch);
  SDL_SetRenderTarget(renderer, nullptr);

  if( rc != 0 ) {
    return -1;
  }

  int count = 0;
  for( int y = y_begin; y < y_end && y < target_h; ++y ) {
    for( int x = 0; x < target_w; ++x ) {
      const uint32 px = pixels[static_cast<std::size_t>(y * target_w + x)];
      const uint8 alpha = static_cast<uint8>((px >> 24) & 0xFF);
      if( alpha > 0 ) {
        ++count;
      }
    }
  }
  return count;
}

} // namespace

TEST(TextUnescapeTest, PlainStringUnchanged)
{
  EXPECT_EQ("Hello, world!", Text::unescape("Hello, world!"));
  EXPECT_EQ("", Text::unescape(""));
}

TEST(TextUnescapeTest, SupportedEscapeSequences)
{
  EXPECT_EQ("Line 1\nLine 2", Text::unescape("Line 1\\nLine 2"));
  EXPECT_EQ("Line 1\r\nLine 2", Text::unescape("Line 1\\r\\nLine 2"));
  EXPECT_EQ("Line 1\rLine 2", Text::unescape("Line 1\\rLine 2"));
  EXPECT_EQ("Col1\tCol2", Text::unescape("Col1\\tCol2"));
  EXPECT_EQ("Row1\vRow2", Text::unescape("Row1\\vRow2"));
  EXPECT_EQ("Page1\fPage2", Text::unescape("Page1\\fPage2"));
  EXPECT_EQ("Say \"hi\"", Text::unescape("Say \\\"hi\\\""));
  EXPECT_EQ(std::string("\a\b\x1b"), Text::unescape("\\a\\b\\e"));
  EXPECT_EQ("stop here", Text::unescape("stop here\\cignored"));
  EXPECT_EQ("C:\\new\\file", Text::unescape("C:\\\\new\\\\file"));
  EXPECT_EQ("Literal \\n here", Text::unescape("Literal \\\\n here"));
}

TEST(TextUnescapeTest, OctalAndHexByteEscapes)
{
  // \NNN (1-3 octal digits)
  EXPECT_EQ("A", Text::unescape("\\101"));
  EXPECT_EQ("A2", Text::unescape("\\1012"));
  EXPECT_EQ("\b8", Text::unescape("\\108"));
  EXPECT_EQ("\n", Text::unescape("\\12"));
  EXPECT_EQ("\n", Text::unescape("\\012"));
  EXPECT_EQ(" ", Text::unescape("\\40"));
  EXPECT_EQ(std::string(1, '\0'), Text::unescape("\\0"));
  EXPECT_EQ(std::string(1, '\0'), Text::unescape("\\400"));
  EXPECT_EQ(std::string(1, static_cast<char>(0xFF)), Text::unescape("\\377"));

  // \xHH (1-2 hex digits)
  EXPECT_EQ("A", Text::unescape("\\x41"));
  EXPECT_EQ("AZ", Text::unescape("\\x41Z"));
  EXPECT_EQ("\n", Text::unescape("\\x0a"));
  EXPECT_EQ("\n", Text::unescape("\\x0A"));
  EXPECT_EQ("\n", Text::unescape("\\xa"));
  EXPECT_EQ("\r\n", Text::unescape("\\x0d\\x0a"));
  EXPECT_EQ("\\xZZ", Text::unescape("\\xZZ"));
  EXPECT_EQ("\\x", Text::unescape("\\x"));
}

TEST(TextUnescapeTest, UnicodeEscapes)
{
  // \uHHHH (4 hex digits -> UTF-8)
  EXPECT_EQ("A", Text::unescape("\\u0041"));
  EXPECT_EQ("\xC3\xA9", Text::unescape("\\u00e9"));       // U+00E9 'é'
  EXPECT_EQ("\xC3\xA9", Text::unescape("\\u00E9"));
  EXPECT_EQ("\xE2\x82\xAC", Text::unescape("\\u20AC"));   // U+20AC '€'
  EXPECT_EQ("caf\xC3\xA9!", Text::unescape("caf\\u00e9!"));

  // \UHHHHHHHH (8 hex digits -> UTF-8)
  EXPECT_EQ("A", Text::unescape("\\U00000041"));
  EXPECT_EQ("\xC3\xA9", Text::unescape("\\U000000E9"));
  EXPECT_EQ("\xF0\x9F\x98\x80", Text::unescape("\\U0001F600")); // U+1F600

  // Incomplete, surrogate, or out-of-range escapes preserved verbatim
  EXPECT_EQ("\\u004", Text::unescape("\\u004"));
  EXPECT_EQ("\\u004G", Text::unescape("\\u004G"));
  EXPECT_EQ("\\uD800", Text::unescape("\\uD800"));
  EXPECT_EQ("\\uDFFF", Text::unescape("\\uDFFF"));
  EXPECT_EQ("\\U0001F60", Text::unescape("\\U0001F60"));
  EXPECT_EQ("\\U00110000", Text::unescape("\\U00110000"));
  EXPECT_EQ("\\U0000D800", Text::unescape("\\U0000D800"));
}

TEST(TextUnescapeTest, UnknownAndTrailingBackslashesPreserved)
{
  EXPECT_EQ("[\\]^_`", Text::unescape("[\\]^_`"));
  EXPECT_EQ("\\q\\z", Text::unescape("\\q\\z"));
  EXPECT_EQ("trailing\\", Text::unescape("trailing\\"));
}

TEST(TextShellQuoteTest, PrintfPercentQQuoting)
{
  EXPECT_EQ("''", Text::shell_quote(""));
  EXPECT_EQ("hello_world-1.2/3", Text::shell_quote("hello_world-1.2/3"));
  EXPECT_EQ("caf\xC3\xA9", Text::shell_quote("caf\xC3\xA9"));
  EXPECT_EQ("'hello world'", Text::shell_quote("hello world"));
  EXPECT_EQ("';b'", Text::shell_quote(";b"));
  EXPECT_EQ("'~foo'", Text::shell_quote("~foo"));
  EXPECT_EQ("'#bar'", Text::shell_quote("#bar"));
  EXPECT_EQ("\"it's\"", Text::shell_quote("it's"));
  EXPECT_EQ("'it'\\''s $5'", Text::shell_quote("it's $5"));
  EXPECT_EQ("$'line1\\nline2'", Text::shell_quote("line1\nline2"));
  EXPECT_EQ("$'a\\r\\nb'", Text::shell_quote("a\r\nb"));
  EXPECT_EQ("$'a\\tb\\vc'", Text::shell_quote("a\tb\vc"));
  EXPECT_EQ("$'\\a\\b\\033\\f\\001\\177'",
            Text::shell_quote(std::string("\a\b\x1b\f\x01\x7f")));
  EXPECT_EQ("$'it\\'s\\n\\\\new'", Text::shell_quote("it's\n\\new"));
}

TEST(TextShellQuoteTest, ExclamationMarkQuoting)
{
  EXPECT_EQ("'!'", Text::shell_quote("!"));
  EXPECT_EQ("'Hello, world!'", Text::shell_quote("Hello, world!"));
  // Single quotes combined with '!' must NOT fall back to double quotes
  // because interactive shells expand history on '!' inside "...".
  EXPECT_EQ("'it'\\''s!'", Text::shell_quote("it's!"));
  EXPECT_EQ("$'wow!\\nnext'", Text::shell_quote("wow!\nnext"));
  EXPECT_EQ("'Hello!'", Text::format("%q", {"Hello!"}));
}

TEST(TextShellQuoteTest, FormatSpecifiers)
{
  EXPECT_EQ("a ';b' $'c\\n'",
            Text::format("%q %q %q", {"a", ";b", "c\n"}));
  EXPECT_EQ("100% ok\n", Text::format("100%% %s\\n", {"ok"}));
  EXPECT_EQ("bar", Text::format("%bfoo", {"bar\\cbaz"}));
  EXPECT_EQ("A", Text::format("%b", {"\\0101"}));
  EXPECT_EQ("caf\xC3\xA9", Text::format("caf\\u00e9", {}));
}

class TextTest: public ::testing::Test
{
  public:
    virtual void SetUp() override
    {
      const Size2i resolution(320, 240);
      ASSERT_TRUE(this->window_.create("TextTest", resolution, SDL_WINDOW_HIDDEN));
      ASSERT_TRUE(this->font_.load("OpenSans-Regular.ttf"));
    }

  protected:
    RenderWindow window_;
    Font font_;
};

TEST_F(TextTest, EscapesDisabledByDefault)
{
  Text label;
  label.set_font(this->font_);
  label.set_text_size(24);

  EXPECT_FALSE(label.interpret_escapes());

  const int line_h = this->font_->newline(24);
  ASSERT_GT(line_h, 0);

  label.set_text("Hello\\nWorld");
  EXPECT_EQ(line_h, label.size().h);
  EXPECT_GT(label.size().w, label.text_width("Hello"));

  label.set_text("Hello\\r\\nWorld");
  EXPECT_EQ(line_h, label.size().h);
  EXPECT_GT(label.size().w, label.text_width("Hello\\nWorld"));
}

TEST_F(TextTest, RealNewlinesAndCRLF)
{
  Text label;
  label.set_font(this->font_);
  label.set_text_size(24);

  const int line_h = this->font_->newline(24);
  ASSERT_GT(line_h, 0);

  label.set_text("Hello\nWorld!");
  const Size2i lf_size = label.size();
  EXPECT_EQ(line_h * 2, lf_size.h);
  EXPECT_EQ(std::max(label.text_width("Hello"), label.text_width("World!")),
            lf_size.w);

  // Windows CRLF (\r\n) must count as a single line break with no extra CR width
  label.set_text("Hello\r\nWorld!");
  EXPECT_EQ(lf_size, label.size());

  // Multiple CRLF breaks
  label.set_text("One\r\nTwo\r\nThree");
  EXPECT_EQ(line_h * 3, label.size().h);

  // Standalone CR and vertical tab
  label.set_text("Hello\rWorld!");
  EXPECT_EQ(lf_size, label.size());

  label.set_text("Hello\vWorld!");
  EXPECT_EQ(lf_size, label.size());
}

TEST_F(TextTest, OptInEscapeInterpretation)
{
  Text label;
  label.set_font(this->font_);
  label.set_text_size(24);

  const int line_h = this->font_->newline(24);
  ASSERT_GT(line_h, 0);

  label.set_text("Hello\nWorld!");
  const Size2i real_multiline_size = label.size();

  // Setting text before enabling interpret_escapes must still update on toggle
  label.set_text("Hello\\nWorld!");
  EXPECT_EQ(line_h, label.size().h);
  EXPECT_EQ("Hello\\nWorld!", label.text());

  label.set_interpret_escapes(true);
  EXPECT_TRUE(label.interpret_escapes());
  EXPECT_EQ("Hello\\nWorld!", label.text());
  EXPECT_EQ(real_multiline_size, label.size());

  // Escaped Windows CRLF (\r\n) must produce one line break, not two
  label.set_text("Hello\\r\\nWorld!");
  EXPECT_EQ(real_multiline_size, label.size());

  // Escaped backslash before 'n' renders literal "\n" on a single line
  label.set_text("Hello\\\\nWorld!");
  EXPECT_EQ(line_h, label.size().h);

  // Toggling back off restores literal rendering
  label.set_text("Hello\\nWorld!");
  label.set_interpret_escapes(false);
  EXPECT_FALSE(label.interpret_escapes());
  EXPECT_EQ(line_h, label.size().h);
}

TEST_F(TextTest, MultilineRendersAllLinesWhenPositionIsNonZero)
{
  Text label;
  label.set_font(this->font_);
  label.set_text_size(24);
  label.set_color(Color4i::White);
  label.set_interpret_escapes(true);

  // Set a non-zero position BEFORE set_text() to exercise cached-texture
  // line-start X handling (regression test for pos.x = position().x bug).
  label.set_position(Point2i(180, 90));
  label.set_text("AAA\\r\\nBBB");

  const int line_h = this->font_->newline(24);
  ASSERT_EQ(line_h * 2, label.size().h);
  ASSERT_GT(label.size().w, 0);

  const int target_w = label.size().w + 8;
  const int target_h = label.size().h + 8;

  const int line1_pixels = count_drawn_pixels_in_band(
    this->window_, label, Point2i(0, 0), target_w, target_h, 0, line_h);
  const int line2_pixels = count_drawn_pixels_in_band(
    this->window_, label, Point2i(0, 0), target_w, target_h, line_h, line_h * 2);

  ASSERT_GE(line1_pixels, 0) << "SDL render target or pixel readback failed";
  EXPECT_GT(line1_pixels, 0) << "First line was not rendered";
  EXPECT_GT(line2_pixels, 0) << "Second line was clipped or missing";
}

TEST_F(TextTest, EmptyTextClearsCachedTexture)
{
  Text label;
  label.set_font(this->font_);
  label.set_text_size(24);
  label.set_color(Color4i::White);
  label.set_text("Visible");

  const Size2i non_empty_size = label.size();
  ASSERT_GT(non_empty_size.w, 0);
  ASSERT_GT(non_empty_size.h, 0);

  label.set_text("");
  EXPECT_EQ(0, label.size().w);

  const int pixels = count_drawn_pixels_in_band(
    this->window_,
    label,
    Point2i(0, 0),
    non_empty_size.w + 8,
    non_empty_size.h + 8,
    0,
    non_empty_size.h + 8);
  ASSERT_GE(pixels, 0);
  EXPECT_EQ(0, pixels) << "Stale cached texture was drawn after set_text(\"\")";
}

TEST_F(TextTest, CopyPreservesEscapeSetting)
{
  Text original;
  original.set_font(this->font_);
  original.set_text_size(24);
  original.set_interpret_escapes(true);
  original.set_text("One\\nTwo");

  Text copied(original);
  EXPECT_TRUE(copied.interpret_escapes());
  EXPECT_EQ(original.size(), copied.size());
  EXPECT_EQ(original.text(), copied.text());

  Text assigned;
  assigned = original;
  EXPECT_TRUE(assigned.interpret_escapes());
  EXPECT_EQ(original.size(), assigned.size());
  EXPECT_EQ(original.text(), assigned.text());
}

TEST_F(TextTest, TabVerticalTabHexOctalAndUnicodeRendering)
{
  Text label;
  label.set_font(this->font_);
  label.set_text_size(24);
  label.set_color(Color4i::White);
  label.set_interpret_escapes(true);

  const int line_h = this->font_->newline(24);
  const int space_w = this->font_->spacing(24);
  ASSERT_GT(line_h, 0);
  ASSERT_GT(space_w, 0);

  // Horizontal tab (\t) indents two spaces
  label.set_text("\\t");
  EXPECT_EQ(space_w * 2, label.size().w);
  EXPECT_EQ(line_h, label.size().h);

  // Vertical tab (\v) advances to a new line
  label.set_text("Top\\vBottom");
  EXPECT_EQ(line_h * 2, label.size().h);

  // Hex (\xHH) and octal (\NNN) byte escapes match literal "A\nB"
  label.set_text("A\nB");
  const Size2i ab_size = label.size();

  label.set_text("\\x41\\x0a\\x42");
  EXPECT_EQ(ab_size, label.size());

  label.set_text("\\101\\012\\102");
  EXPECT_EQ(ab_size, label.size());

  // Unicode (\uHHHH and \UHHHHHHHH) rasterize on demand in TrueTypeFont
  label.set_text("\\u00E9"); // 'é'
  const Size2i eacute_size = label.size();
  EXPECT_GT(eacute_size.w, 0);
  EXPECT_EQ(line_h, eacute_size.h);

  const int eacute_pixels = count_drawn_pixels_in_band(
    this->window_,
    label,
    Point2i(0, 0),
    eacute_size.w + 8,
    eacute_size.h + 8,
    0,
    eacute_size.h + 8);
  ASSERT_GE(eacute_pixels, 0);
  EXPECT_GT(eacute_pixels, 0) << "Unicode glyph U+00E9 did not render pixels";

  label.set_text("\\U000000E9");
  EXPECT_EQ(eacute_size, label.size());

  label.set_text("\\u00A9"); // '©'
  EXPECT_GT(label.size().w, 0);
}

TEST_F(TextTest, SharedFontIndependentPointSizes)
{
  Text large_label;
  large_label.set_font(this->font_);
  large_label.set_text_size(48);
  large_label.set_color(Color4i::White);
  large_label.set_text("H");

  const int h48 = this->font_->newline(48);
  const int kern48 = this->font_->kerning('W', 'A', 48);
  ASSERT_GT(h48, 40);
  EXPECT_EQ(h48, large_label.size().h);

  // Another Text sharing the same Font at a smaller HUD size must not clobber
  // the 48pt page's line height or kerning metrics.
  Text small_label("HUD status text", this->font_, 13, Color4i::White);
  const int h13 = this->font_->newline(13);
  ASSERT_GT(h13, 0);
  ASSERT_LT(h13 * 2, h48);
  EXPECT_EQ(h13, small_label.size().h);
  EXPECT_EQ(h48, this->font_->newline(48));
  EXPECT_EQ(kern48, this->font_->kerning('W', 'A', 48));

  // Updating large_label text without re-calling set_text_size must still
  // allocate its rendered_text_ viewport at 48pt height (not 13pt).
  large_label.set_text("WAV|");
  EXPECT_EQ(h48, large_label.size().h);

  const int lower_band_pixels = count_drawn_pixels_in_band(
    this->window_,
    large_label,
    Point2i(0, 0),
    large_label.size().w + 8,
    h48 + 8,
    h13 + 4,
    h48);
  ASSERT_GE(lower_band_pixels, 0);
  EXPECT_GT(lower_band_pixels, 0)
    << "48pt Text viewport was clipped to the smaller shared-font height";

  // Verify 96pt text also stays unclipped after an 8pt label uses the font.
  large_label.set_text_size(96);
  const int h96 = this->font_->newline(96);
  ASSERT_GT(h96, h48);

  Text tiny_label("tiny", this->font_, 8, Color4i::White);
  const int h8 = this->font_->newline(8);
  ASSERT_GT(h8, 0);
  ASSERT_LT(h8 * 4, h96);

  large_label.set_text("HI");
  EXPECT_EQ(h96, large_label.size().h);

  const int large_lower_pixels = count_drawn_pixels_in_band(
    this->window_,
    large_label,
    Point2i(0, 0),
    large_label.size().w + 8,
    h96 + 8,
    h8 + 16,
    h96);
  ASSERT_GE(large_lower_pixels, 0);
  EXPECT_GT(large_lower_pixels, 0)
    << "96pt Text viewport was clipped after rendering an 8pt label";
}

} // namespace nom

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  if( nom::init( argc, argv ) == false )
  {
    NOM_LOG_CRIT(NOM_LOG_CATEGORY_APPLICATION, "Could not initialize nomlib.");
    return NOM_EXIT_FAILURE;
  }
  atexit(nom::quit);

  nom::ConsoleLogger::set_priority( NOM_LOG_CATEGORY_TEST,
                                    nom::NOM_LOG_PRIORITY_CRITICAL );

  return RUN_ALL_TESTS();
}
