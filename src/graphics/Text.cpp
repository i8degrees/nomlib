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
#include "nomlib/graphics/Text.hpp"

// Private headers (third-party)
#include <SDL.h>
#include <SDL_ttf.h>

// Private headers
#include "nomlib/graphics/fonts/Glyph.hpp"
#include "nomlib/graphics/shapes/Rectangle.hpp"

// #define NOM_OLD_TEXT_RENDER

namespace nom {

namespace {

inline int hex_digit_value(char ch)
{
  if( ch >= '0' && ch <= '9' ) {
    return ch - '0';
  }
  if( ch >= 'a' && ch <= 'f' ) {
    return 10 + (ch - 'a');
  }
  if( ch >= 'A' && ch <= 'F' ) {
    return 10 + (ch - 'A');
  }
  return -1;
}

inline bool is_octal_digit(char ch)
{
  return ch >= '0' && ch <= '7';
}

inline bool is_valid_unicode_scalar(uint32 cp)
{
  return cp <= 0x10FFFFu && !(cp >= 0xD800u && cp <= 0xDFFFu);
}

void append_utf8(std::string& out, uint32 cp)
{
  if( cp <= 0x7Fu ) {
    out.push_back(static_cast<char>(cp));
  } else if( cp <= 0x7FFu ) {
    out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
    out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
  } else if( cp <= 0xFFFFu ) {
    out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
    out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
    out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
  } else if( cp <= 0x10FFFFu ) {
    out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
    out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
    out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
    out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
  }
}

/// Decode one UTF-8 codepoint starting at buf[index]. Advances `index` to the
/// last byte of the decoded sequence (so the caller's `++index` moves to the
/// next codepoint). If the byte(s) are not valid UTF-8, returns the raw byte
/// value without advancing `index`.
uint32 decode_utf8_codepoint(const std::string& buf,
                             nom::size_type& index,
                             bool* valid_utf8 = nullptr)
{
  const unsigned char b0 = static_cast<unsigned char>(buf[index]);
  if( b0 < 0x80u ) {
    if( valid_utf8 != nullptr ) {
      *valid_utf8 = true;
    }
    return b0;
  }

  nom::size_type extra = 0;
  uint32 cp = 0;
  uint32 min_cp = 0;

  if( (b0 & 0xE0u) == 0xC0u ) {
    extra = 1;
    cp = b0 & 0x1Fu;
    min_cp = 0x80u;
  } else if( (b0 & 0xF0u) == 0xE0u ) {
    extra = 2;
    cp = b0 & 0x0Fu;
    min_cp = 0x800u;
  } else if( (b0 & 0xF8u) == 0xF0u ) {
    extra = 3;
    cp = b0 & 0x07u;
    min_cp = 0x10000u;
  } else {
    if( valid_utf8 != nullptr ) {
      *valid_utf8 = false;
    }
    return b0;
  }

  if( index + extra >= buf.length() ) {
    if( valid_utf8 != nullptr ) {
      *valid_utf8 = false;
    }
    return b0;
  }

  for( nom::size_type k = 1; k <= extra; ++k ) {
    const unsigned char bk = static_cast<unsigned char>(buf[index + k]);
    if( (bk & 0xC0u) != 0x80u ) {
      if( valid_utf8 != nullptr ) {
        *valid_utf8 = false;
      }
      return b0;
    }
    cp = (cp << 6) | (bk & 0x3Fu);
  }

  if( cp < min_cp || !is_valid_unicode_scalar(cp) ) {
    if( valid_utf8 != nullptr ) {
      *valid_utf8 = false;
    }
    return b0;
  }

  index += extra;
  if( valid_utf8 != nullptr ) {
    *valid_utf8 = true;
  }
  return cp;
}

/// Core backslash-escape unescaper.
/// When `percent_b_mode` is true, octal escapes require a leading '0' (\0NNN,
/// 0-3 octal digits after the leading 0), matching POSIX/GNU printf(1) %b.
/// Sets `*stopped` to true if '\c' was encountered.
std::string unescape_impl(const std::string& text,
                          bool percent_b_mode,
                          bool* stopped)
{
  std::string out;
  out.reserve(text.length());
  if( stopped != nullptr ) {
    *stopped = false;
  }

  for( nom::size_type i = 0; i < text.length(); ++i ) {
    if( text[i] == '\\' && i + 1 < text.length() ) {
      const char next = text[i + 1];
      switch( next ) {
        case '"':
          out.push_back('"');
          ++i;
          break;
        case '\\':
          out.push_back('\\');
          ++i;
          break;
        case 'a':
          out.push_back('\a');
          ++i;
          break;
        case 'b':
          out.push_back('\b');
          ++i;
          break;
        case 'c':
          if( stopped != nullptr ) {
            *stopped = true;
          }
          return out;
        case 'e':
          out.push_back('\x1b');
          ++i;
          break;
        case 'f':
          out.push_back('\f');
          ++i;
          break;
        case 'n':
          out.push_back('\n');
          ++i;
          break;
        case 'r':
          out.push_back('\r');
          ++i;
          break;
        case 't':
          out.push_back('\t');
          ++i;
          break;
        case 'v':
          out.push_back('\v');
          ++i;
          break;
        case 'x': {
          const int h1 = (i + 2 < text.length())
            ? hex_digit_value(text[i + 2])
            : -1;
          if( h1 < 0 ) {
            out.push_back('\\');
            break;
          }
          uint32 val = static_cast<uint32>(h1);
          i += 2;
          if( i + 1 < text.length() ) {
            const int h2 = hex_digit_value(text[i + 1]);
            if( h2 >= 0 ) {
              val = (val << 4) | static_cast<uint32>(h2);
              ++i;
            }
          }
          out.push_back(static_cast<char>(val & 0xFFu));
          break;
        }
        case 'u':
        case 'U': {
          const nom::size_type needed = (next == 'u') ? 4u : 8u;
          if( i + 1 + needed >= text.length() ) {
            out.push_back('\\');
            break;
          }
          uint32 cp = 0;
          bool ok = true;
          for( nom::size_type k = 0; k < needed; ++k ) {
            const int d = hex_digit_value(text[i + 2 + k]);
            if( d < 0 ) {
              ok = false;
              break;
            }
            cp = (cp << 4) | static_cast<uint32>(d);
          }
          if( ok && is_valid_unicode_scalar(cp) ) {
            append_utf8(out, cp);
            i += 1 + needed;
          } else {
            out.push_back('\\');
          }
          break;
        }
        default: {
          if( is_octal_digit(next) && (!percent_b_mode || next == '0') ) {
            nom::size_type start = i + 1;
            if( percent_b_mode && next == '0' ) {
              ++start;
            }
            uint32 val = 0;
            nom::size_type count = 0;
            while( count < 3 && start + count < text.length() &&
                   is_octal_digit(text[start + count]) )
            {
              val = (val << 3) | static_cast<uint32>(text[start + count] - '0');
              ++count;
            }
            out.push_back(static_cast<char>(val & 0xFFu));
            i = start + count - 1;
          } else {
            out.push_back('\\');
          }
          break;
        }
      }
    } else {
      out.push_back(text[i]);
    }
  }

  return out;
}

inline bool is_shell_safe_ascii(unsigned char ch)
{
  return (ch >= 'A' && ch <= 'Z') ||
         (ch >= 'a' && ch <= 'z') ||
         (ch >= '0' && ch <= '9') ||
         ch == '_' || ch == '@' || ch == '%' || ch == '+' ||
         ch == '=' || ch == ':' || ch == ',' || ch == '.' ||
         ch == '/' || ch == '-';
}

inline bool is_control_codepoint(uint32 cp)
{
  return cp < 0x20u || cp == 0x7Fu || (cp >= 0x80u && cp <= 0x9Fu);
}

void append_octal_byte(std::string& out, unsigned char b)
{
  out.push_back('\\');
  out.push_back(static_cast<char>('0' + ((b >> 6) & 0x07u)));
  out.push_back(static_cast<char>('0' + ((b >> 3) & 0x07u)));
  out.push_back(static_cast<char>('0' + (b & 0x07u)));
}

} // namespace

Text::Text( void ) :
  Transformable(Point2i::zero, Size2i::null), // Base class
  text_size_ ( nom::DEFAULT_FONT_SIZE ),
  color_ ( Color4i::White ),
  style_ ( Text::Style::Normal ),
  interpret_escapes_(false),
  dirty_(false)
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);
}

Text::~Text( void )
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);
}

Text::Text  (
              const std::string& text,
              const Font& font,
              uint character_size,        // Default parameter
              const Color4i& text_color   // Default parameter
            )  :
  Transformable(Point2i::zero, Size2i::null), // Base class
  text_ ( text ),
  text_size_( character_size ),
  style_( Text::Style::Normal ),
  interpret_escapes_(false),
  dirty_(false)
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);

  this->set_font( font );
  this->set_color( text_color );
}

Text::Text  (
              const std::string& text,
              Font* font,
              uint character_size,        // Default parameter
              const Color4i& text_color   // Default parameter
            )  :
  Transformable(Point2i::zero, Size2i::null), // Base class
  text_ ( text ),
  text_size_( character_size ),
  style_( Text::Style::Normal ),
  interpret_escapes_(false),
  dirty_(false)
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);

  this->set_font( font );
  this->set_color( text_color );
}

Text::Text(const self_type& rhs) :
  Transformable( rhs.position(), rhs.size() ),
  font_(rhs.font_),
  glyphs_texture_(rhs.glyphs_texture_),
  text_(rhs.text_),
  text_size_(rhs.text_size_),
  color_(rhs.color_),
  style_(rhs.style_),
  interpret_escapes_(rhs.interpret_escapes_),
  dirty_(rhs.dirty_)
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);

  if( rhs.rendered_text_ != nullptr ) {
    this->rendered_text_.reset( new Texture(*rhs.rendered_text_) );
  }
}

Text::self_type& Text::operator =(const self_type& rhs)
{
  if( this == &rhs ) {
    return *this;
  }

  Transformable::set_position( rhs.position() );
  Transformable::set_size( rhs.size() );
  this->font_ = rhs.font_;
  this->glyphs_texture_ = rhs.glyphs_texture_;

  if( rhs.rendered_text_ != nullptr ) {
    this->rendered_text_.reset( new Texture(*rhs.rendered_text_) );
  } else {
    this->rendered_text_.reset();
  }

  this->text_ = rhs.text_;
  this->text_size_ = rhs.text_size_;
  this->color_ = rhs.color_;
  this->style_ = rhs.style_;
  this->interpret_escapes_ = rhs.interpret_escapes_;
  this->dirty_ = rhs.dirty_;

  return *this;
}

void Text::set_position(const Point2i& pos)
{
  Transformable::set_position(pos);

  if( this->rendered_text_ != nullptr &&
      this->rendered_text_->valid() == true )
  {
    this->rendered_text_->set_position( this->position() );
  }
}

Text* Text::clone() const
{
  return( new self_type(*this) );
}

ObjectTypeInfo Text::type( void ) const
{
  return NOM_OBJECT_TYPE_INFO( self_type );
}

const Font& Text::font() const
{
  return this->font_;
}

// NOTE: It is necessary to always return a new Texture instance because the
// stored texture may be reallocated at any time, i.e.: glyph rebuild from
// point size modification -- leaving the end-user with an invalid texture!
Texture* Text::clone_texture() const
{
  Texture* texture = new Texture();
  NOM_ASSERT(texture != nullptr);

  // Our cached texture dimensions should always be the same as the rendered
  // text's dimensions; if the rendered text appears cut off, the calculated
  // text width or height is likely to blame!
  Size2i texture_dims(Size2i::zero);
  texture_dims = this->size();
  // Padding
  // texture_dims.w += this->text_width(" ");

  RenderWindow* context = nom::render_interface();
  NOM_ASSERT(context != nullptr);
  if( context == nullptr ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION, "Could not update cache",
                  "invalid renderer." );
    NOM_DELETE_PTR(texture);
    return texture;
  }

  // Obtain the optimal pixel format for the platform
  RendererInfo caps = context->caps();

  if( texture->initialize( caps.optimal_texture_format(),
      SDL_TEXTUREACCESS_TARGET, texture_dims ) == false )
  {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update cache: failed texture creation." );
    NOM_DELETE_PTR(texture);
    return texture;
  }

  // Use an alpha channel; otherwise the text is rendered on a black
  // background!
  texture->set_blend_mode(SDL_BLENDMODE_BLEND);

  // Set the destination (screen) positioning of the rendered text
  texture->set_position( this->position() );

  if( context->set_render_target(texture) == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update cache: failed to set the rendering target." );
    NOM_DELETE_PTR(texture);
    return texture;
  }

  // Clear the rendering backdrop color to be fully transparent; this preserves
  // any existing alpha channel data from the rendered text
  if( context->fill(Color4i::Transparent) == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update cache:",
                  "failed to set the render target's color." );
    NOM_DELETE_PTR(texture);
    return texture;
  }

  this->render_text(*context);

  if( context->reset_render_target() == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update cache:",
                  "failed to reset the rendering target." );
    NOM_DELETE_PTR(texture);
    return texture;
  }

  return texture;
}

bool Text::valid ( void ) const
{
  if( this->font() != nullptr ) {
    return this->font()->valid();
  }
  return false;
}

// enum IFont::FontType Text::font_type( void ) const
// {
//   if ( this->valid() ) return this->font()->type();

//   return IFont::FontType::NotDefined;
// }

std::string Text::unescape(const std::string& text)
{
  return unescape_impl(text, false, nullptr);
}

std::string Text::shell_quote(const std::string& text)
{
  if( text.empty() ) {
    return "''";
  }

  bool all_safe = true;
  bool has_non_printable = false;
  bool has_single_quote = false;
  bool has_double_quote_unsafe = false;

  for( nom::size_type i = 0; i < text.length(); ++i ) {
    bool valid_utf8 = false;
    const uint32 cp = decode_utf8_codepoint(text, i, &valid_utf8);

    if( !valid_utf8 || is_control_codepoint(cp) ) {
      has_non_printable = true;
      all_safe = false;
      continue;
    }

    if( cp < 0x80u ) {
      const unsigned char ch = static_cast<unsigned char>(cp);
      if( !is_shell_safe_ascii(ch) ) {
        all_safe = false;
      }
      if( ch == '\'' ) {
        has_single_quote = true;
      }
      if( ch == '"' || ch == '$' || ch == '`' || ch == '\\' || ch == '!' ) {
        has_double_quote_unsafe = true;
      }
    }
  }

  if( all_safe ) {
    return text;
  }

  if( !has_non_printable ) {
    if( !has_single_quote ) {
      std::string out;
      out.reserve(text.length() + 2);
      out.push_back('\'');
      out.append(text);
      out.push_back('\'');
      return out;
    }

    if( !has_double_quote_unsafe ) {
      std::string out;
      out.reserve(text.length() + 2);
      out.push_back('"');
      out.append(text);
      out.push_back('"');
      return out;
    }

    std::string out;
    out.reserve(text.length() + 8);
    out.push_back('\'');
    for( nom::size_type i = 0; i < text.length(); ++i ) {
      if( text[i] == '\'' ) {
        out.append("'\\''");
      } else {
        out.push_back(text[i]);
      }
    }
    out.push_back('\'');
    return out;
  }

  // Contains non-printable characters: emit POSIX $'...' syntax
  std::string out;
  out.reserve(text.length() + 8);
  out.append("$'");

  for( nom::size_type i = 0; i < text.length(); ++i ) {
    const nom::size_type start = i;
    bool valid_utf8 = false;
    const uint32 cp = decode_utf8_codepoint(text, i, &valid_utf8);

    if( !valid_utf8 ) {
      append_octal_byte(out, static_cast<unsigned char>(text[start]));
      continue;
    }

    if( cp < 0x80u ) {
      const unsigned char ch = static_cast<unsigned char>(cp);
      switch( ch ) {
        case '\a': out.append("\\a"); break;
        case '\b': out.append("\\b"); break;
        case '\f': out.append("\\f"); break;
        case '\n': out.append("\\n"); break;
        case '\r': out.append("\\r"); break;
        case '\t': out.append("\\t"); break;
        case '\v': out.append("\\v"); break;
        case '\'': out.append("\\'"); break;
        case '\\': out.append("\\\\"); break;
        default:
          if( ch < 0x20u || ch == 0x7Fu ) {
            append_octal_byte(out, ch);
          } else {
            out.push_back(static_cast<char>(ch));
          }
          break;
      }
    } else if( is_control_codepoint(cp) ) {
      for( nom::size_type k = start; k <= i; ++k ) {
        append_octal_byte(out, static_cast<unsigned char>(text[k]));
      }
    } else {
      out.append(text, start, i - start + 1);
    }
  }

  out.push_back('\'');
  return out;
}

std::string Text::format(const std::string& fmt,
                         const std::vector<std::string>& args)
{
  std::string out;
  out.reserve(fmt.length());
  nom::size_type arg_idx = 0;

  for( nom::size_type i = 0; i < fmt.length(); ++i ) {
    if( fmt[i] == '\\' ) {
      // Collect contiguous non-'%' segment starting at '\\' or single escape
      nom::size_type seg_end = i + 1;
      while( seg_end < fmt.length() && fmt[seg_end] != '%' ) {
        ++seg_end;
      }
      bool stopped = false;
      out.append(unescape_impl(fmt.substr(i, seg_end - i), false, &stopped));
      if( stopped ) {
        return out;
      }
      i = seg_end - 1;
      continue;
    }

    if( fmt[i] == '%' && i + 1 < fmt.length() ) {
      const char spec = fmt[i + 1];
      if( spec == '%' ) {
        out.push_back('%');
        ++i;
        continue;
      }
      if( spec == 's' || spec == 'b' || spec == 'q' ) {
        const std::string arg = (arg_idx < args.size())
          ? args[arg_idx++]
          : std::string();
        ++i;
        if( spec == 's' ) {
          out.append(arg);
        } else if( spec == 'b' ) {
          bool stopped = false;
          out.append(unescape_impl(arg, true, &stopped));
          if( stopped ) {
            return out;
          }
        } else {
          out.append(Text::shell_quote(arg));
        }
        continue;
      }
    }

    out.push_back(fmt[i]);
  }

  return out;
}

int Text::text_width(const std::string& text_buffer) const
{
  // Ensure that our font pointer is still valid
  if( this->valid() == false ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Invalid font for width calculation" );
    return 0;
  }

  std::string unescaped;
  const std::string& buf = this->interpret_escapes_
    ? (unescaped = Text::unescape(text_buffer))
    : text_buffer;

  int line_width = 0;
  int max_text_width = 0;
  uint32 previous_char = 0;

  for( nom::size_type i = 0; i < buf.length(); ++i ) {
    const uint32 current_char = decode_utf8_codepoint(buf, i);

    if( current_char == '\r' ) {
      if( i + 1 < buf.length() && buf[i + 1] == '\n' ) {
        ++i;
      }
      max_text_width = std::max(max_text_width, line_width);
      line_width = 0;
      previous_char = 0;
      continue;
    }

    if( current_char == '\n' || current_char == '\v' || current_char == '\f' ) {
      max_text_width = std::max(max_text_width, line_width);
      line_width = 0;
      previous_char = 0;
      continue;
    }

    if( current_char == '\t' ) {
      line_width += this->font()->spacing( this->text_size() ) * 2;
      previous_char = 0;
      max_text_width = std::max(max_text_width, line_width);
      continue;
    }

    // Skip non-printable control characters (\0, \a, \b, \e, DEL, etc.)
    if( current_char < 0x20u || current_char == 0x7Fu ) {
      continue;
    }

    if( previous_char != 0 ) {
      const int kerning_offset =
        this->font()->kerning(previous_char, current_char, this->text_size());
      if( kerning_offset != nom::NOM_INT_MIN ) {
        line_width += kerning_offset;
      }
    }

    previous_char = current_char;

    if( current_char == ' ' ) {
      // ASCII 32; space glyph
      line_width += this->font()->spacing( this->text_size() );
    } else {
      line_width +=
        this->font()->glyph(current_char, this->text_size()).advance + 1;
    }

    max_text_width = std::max(max_text_width, line_width);
  }

  return max_text_width;
}

sint Text::text_height ( const std::string& text_string ) const
{
  sint text_height = 0;

  // Ensure that our font pointer is still valid
  if ( this->valid() == false )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Invalid font for height calculation" );
    return text_height;
  }

  std::string unescaped;
  const std::string& text_buffer = this->interpret_escapes_
    ? (unescaped = Text::unescape(text_string))
    : text_string;

  // Initialize our text string's height to be whatever the font's newline
  // metric was set to.
  const sint line_height = this->font()->newline ( this->text_size() );
  text_height = line_height;

  // Calculate the text string's height adding the font's newline metric onto
  // our text_height counter every time we find a line break (\r\n, \n, \r, \v, \f).
  //
  // If no line breaks are found, we fall back to returning our initialized
  // text height value.
  for ( nom::size_type pos = 0; pos < text_buffer.length(); ++pos )
  {
    const uint32 current_char = decode_utf8_codepoint(text_buffer, pos);

    if ( current_char == '\r' )
    {
      if ( pos + 1 < text_buffer.length() && text_buffer[pos + 1] == '\n' )
      {
        ++pos;
      }
      text_height += line_height;
    }
    else if ( current_char == '\n' || current_char == '\v' || current_char == '\f' ) // Multi-line case
    {
      text_height += line_height;
    }
  } // end for loop

  return text_height;
}

const std::string& Text::text ( void ) const
{
  return this->text_;
}

uint Text::text_size ( void ) const
{
  return this->text_size_;
}

const Color4i& Text::color( void ) const
{
  return this->color_;
}

uint32 Text::style( void ) const
{
  return this->style_;
}

bool Text::interpret_escapes() const
{
  return this->interpret_escapes_;
}

void Text::set_font(const Font& font)
{
  this->font_ = font;

  this->set_text_size( this->text_size() );
}

void Text::set_font(Font* font)
{
  this->font_ = *font;

  this->set_text_size( this->text_size() );
}

void Text::set_text( const std::string& text )
{
  if( text != this->text() ) {
    this->text_ = text;

    this->dirty_ = true;
    this->update();
  }
}

void Text::set_text_size ( uint character_size )
{
  RenderWindow* context = nom::render_interface();

  // Default pixel format used when context is NULL
  uint32 pixel_format = SDL_PIXELFORMAT_ARGB8888;

  if ( this->valid() == false )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not set text size: the font is invalid." );
    return;
  }

  this->text_size_ = character_size;

  // Force a rebuild of the texture atlas at the specified point size
  this->font()->set_point_size( this->text_size() );

  if( context != nullptr ) {
    RendererInfo caps = context->caps();
    pixel_format = caps.optimal_texture_format();
  }

  // We can only (sanely) initialize our texture once we know the text size; we
  // will update this texture only as it becomes necessary (see ::update).
  if( this->glyphs_texture_.create( *this->font()->image( this->text_size() ), pixel_format, Texture::Access::Streaming ) == false ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not create texture atlas at point size:",
                  std::to_string( this->text_size() ) );
    return;
  }

  if( this->rendered_text_ == nullptr ) {
    this->rendered_text_.reset( new Texture() );
  }

  NOM_ASSERT(this->rendered_text_ != nullptr);
  if( this->rendered_text_ == nullptr ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not create texture cache:",
                  "failed to allocate texture memory." );
    return;
  }

  this->dirty_ = true;
  this->update();
}

void Text::set_color( const Color4i& color )
{
  if( color == this->color() )
  {
    return;
  }

  this->color_ = color;

  this->dirty_ = true;
  this->update();
}

void Text::set_style( uint32 style )
{
  if( this->style() == style )
  {
    return;
  }

  // Set new style if sanity checks pass
  this->style_ = style;

  this->dirty_ = true;
  this->update();
}

void Text::set_text_kerning(bool state)
{
  this->font()->set_font_kerning(state);

  this->dirty_ = true;
  this->update();
}

void Text::set_interpret_escapes(bool state)
{
  if( this->interpret_escapes_ == state ) {
    return;
  }

  this->interpret_escapes_ = state;

  this->dirty_ = true;
  this->update();
}

void Text::draw(RenderTarget& target) const
{

#if defined(NOM_OLD_TEXT_RENDER)
  if( this->valid() == true ) {
    this->render_text(target);
  }
#else
  if( this->rendered_text_ != nullptr &&
      this->rendered_text_->valid() == true )
  {
    this->rendered_text_->draw(target);
  }
#endif
}

// Private scope

void Text::render_text(RenderTarget& target) const
{
  int kerning_offset = 0;
  uint32 previous_char = 0;
  uint32 current_char = 0;

  // Our position should always start from zero, when rendering text to a
  // rendering target (glyphs_texture_ -> rendered_text_), so that updating
  // text positions only effect the rendered text.
#if defined(NOM_OLD_TEXT_RENDER)
  const int line_start_x = this->position().x;
  Point2i pos( this->position() );
#else
  const int line_start_x = 0;
  Point2i pos(Point2i::zero);
#endif
  // Additional rendering offsets; applicable to nom::BMFont
  Point2i glyph_offset(Point2i::zero);

  // Final rendering position
  Point2i tex_pos(Point2i::zero);

  double angle = 0;

  // No font has been loaded -- nothing to draw!
  if ( this->valid() == false )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Invalid Text font" );
    return;
  }

  std::string unescaped;
  const std::string& text_buffer = this->interpret_escapes_
    ? (unescaped = Text::unescape(this->text()))
    : this->text();

  if ( this->style() == Text::Style::Italic )
  {
    // angle = 12; // 12 degrees as per SDL2_ttf
  }

  for( nom::size_type i = 0; i < text_buffer.length(); ++i ) {

    current_char = decode_utf8_codepoint(text_buffer, i);

    if( current_char == '\r' )
    {
      if( i + 1 < text_buffer.length() && text_buffer[i + 1] == '\n' ) {
        ++i;
      }
      pos.y += this->font()->newline( this->text_size() );
      pos.x = line_start_x;
      previous_char = 0;
      continue;
    }

    if( current_char == '\n' || current_char == '\v' || current_char == '\f' ) // Vertical chars
    {
      // Move down and back over to the beginning of line
      pos.y += this->font()->newline ( this->text_size() );
      pos.x = line_start_x;
      previous_char = 0;
      continue;
    }

    if( current_char == '\t' ) // Tab character (we indent two spaces)
    {
      pos.x += this->font()->spacing ( this->text_size() ) * 2;
      previous_char = 0;
      continue;
    }

    // Skip non-printable control characters (\0, \a, \b, \e, DEL, etc.)
    if( current_char < 0x20u || current_char == 0x7Fu )
    {
      continue;
    }

    // Apply kerning offset
    if( previous_char != 0 ) {
      kerning_offset =
        this->font()->kerning( previous_char, current_char, this->text_size() );

      if( kerning_offset != nom::NOM_INT_MIN ) {
        pos.x += kerning_offset;
      }
    }

    previous_char = current_char;

    if ( current_char == ' ' ) // Space character
    {
      // Move over
      pos.x += this->font()->spacing ( this->text_size() );
    }
    else // The time to render is now!
    {
      const Glyph& glyph =
        this->font()->glyph( current_char, this->text_size() );
      glyph_offset = glyph.offset;
      IntRect glyph_bounds = glyph.bounds;

      Size2i tex_dims;
      tex_dims.w = glyph_bounds.w;
      tex_dims.h = glyph_bounds.h;

      // Apply rendering offsets; applicable to nom::BMFont glyphs
      tex_pos =
        Point2i(pos.x + glyph_offset.x, pos.y + glyph_offset.y);
      this->glyphs_texture_.set_position(tex_pos);

      this->glyphs_texture_.set_bounds(glyph_bounds);
      this->glyphs_texture_.set_size(tex_dims);

      this->glyphs_texture_.draw(target.renderer(), angle);

      // Move over the width of the character with one pixel of padding
      pos.x += glyph.advance + 1;

    } // end else
  } // end for loop

// Debugging overlay to show the bounds of the overall text rendering
#if 0
    IntRect text_overlay;
    text_overlay.x = this->position().x;
    text_overlay.y = this->position().y;
    text_overlay.w = this->size().w;
    text_overlay.h = this->size().h;
    Color4i text_overlay_color = Color4i(151, 161, 225, 128);
    Rectangle text_bounds(text_overlay, text_overlay_color);
    text_bounds.draw(target);
#endif
}

void Text::update()
{
  uint32 style = this->style();
  uint32 e_style = 0;

  if( this->dirty_ == false ) {
    return;
  }

  this->dirty_ = false;

  // No font has been loaded -- nothing to draw!
  if( this->valid() == false ) {
    return;
  }

  e_style = this->font()->font_style();

  if( style & Text::Style::Bold ) {
    e_style |= TTF_STYLE_BOLD;
  }

  if( style & Text::Style::Italic ) {
    e_style |= TTF_STYLE_ITALIC;
  }

  if( style & Text::Style::Underline ) {
    e_style |= TTF_STYLE_UNDERLINE;
  }

  if( style & Text::Style::Strikethrough ) {
    e_style |= TTF_STYLE_STRIKETHROUGH;
  }

  // Expensive call
  if( ! (style & Text::Style::Normal) ) {
    this->font()->set_font_style(e_style);
  }

  // Compute text bounds first so fonts that rasterize non-ASCII Unicode glyphs
  // on demand (e.g. TrueTypeFont) populate the glyph atlas before we upload it.
  this->set_size( Size2i( this->width(), this->height() ) );

  // Update the texture atlas; this is necessary anytime we rebuild the font's
  // glyphs cache, such as when we change the text's font point size, rendering
  // style, or rasterize new Unicode glyphs.
  // This is an expensive call.
  const Image* source = this->font()->image( this->text_size() );

  NOM_ASSERT(source != nullptr);
  if( source->valid() == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update glyphs texture: invalid image source." );
    return;
  }

  const Size2i actual_atlas_size( glyphs_texture_.valid() ? glyphs_texture_.width() : 0,
                                  glyphs_texture_.valid() ? glyphs_texture_.height() : 0 );
  if( actual_atlas_size != source->size() ) {
    RenderWindow* context = nom::render_interface();
    uint32 pixel_format = SDL_PIXELFORMAT_ARGB8888;
    if( context != nullptr ) {
      pixel_format = context->caps().optimal_texture_format();
    }
    if( glyphs_texture_.create( *source, pixel_format, Texture::Access::Streaming ) == false ) {
      NOM_LOG_ERR( NOM_LOG_CATEGORY_APPLICATION,
                   "Could not recreate glyphs texture after atlas resize." );
      return;
    }
  } else if( glyphs_texture_.lock() == true ) {
    glyphs_texture_.copy_pixels( source->pixels(), source->pitch() * source->height() );
    glyphs_texture_.unlock();
  } else {
    NOM_LOG_ERR( NOM_LOG_CATEGORY_APPLICATION,
                "Could not update glyphs texture: could not lock texture." );
    return;
  }

  // NOTE: By **not** preserving the alpha channel here, we introduce a bug that
  // can clip off the edges of certain glyphs when using kerning -- as can be
  // seen in the letter 'A' of the 'Kerning' tests of BMFont and TrueTypeFont.
  //
  // The downside to blending is that we lose the original pixel data around the
  // edges of text; the input color gets blended in with the destination color.
  this->glyphs_texture_.set_blend_mode(SDL_BLENDMODE_BLEND);

  // Update the font's text color.
  this->glyphs_texture_.set_color_modulation( this->color() );

#if ! defined(NOM_OLD_TEXT_RENDER)
  if( this->size().w > 0 && this->size().h > 0 ) {
    // Expensive call
    this->update_cache();
  } else if( this->rendered_text_ != nullptr ) {
    this->rendered_text_.reset( new Texture() );
  }
#endif
}

int Text::width() const
{
  return this->text_width( this->text() );
}

int Text::height() const
{
  return this->text_height( this->text() );
}

bool Text::update_cache()
{
  // Our cached texture dimensions should always be the same as the rendered
  // text's dimensions; if the rendered text appears cut off, the calculated
  // text width or height is likely to blame!
  Size2i texture_dims(Size2i::zero);
  texture_dims = this->size();
  // Padding
  // texture_dims.w += this->text_width(" ");

  RenderWindow* context = nom::render_interface();
  NOM_ASSERT(context != nullptr);
  if( context == nullptr ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION, "Could not update cache",
                  "invalid renderer." );
    return false;
  }

  // Obtain the optimal pixel format for the platform
  RendererInfo caps = context->caps();

  if( this->rendered_text_->size() != texture_dims ) {

    // Poor man's counter of how often we are re-allocating this texture
    // NOM_LOG_TRACE(NOM_LOG_CATEGORY_RENDER, NOM_LOG_PRIORITY_DEBUG);
    // NOM_LOG_DEBUG(  NOM_LOG_CATEGORY_RENDER,
    //                 "old_size:", this->rendered_text_->size(),
    //                 "new_size:", texture_dims );

    if( this->rendered_text_->initialize( caps.optimal_texture_format(),
        SDL_TEXTUREACCESS_TARGET, texture_dims ) == false )
    {
      NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                    "Could not update cache: failed texture creation." );
      return false;
    }
  }

  // Use an alpha channel; otherwise the text is rendered on a black
  // background!
  this->rendered_text_->set_blend_mode(SDL_BLENDMODE_BLEND);

  // Set the destination (screen) positioning of the rendered text
  this->rendered_text_->set_position( this->position() );

  if( context->set_render_target( this->rendered_text_.get() ) == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update cache: render targets not supported." );
    return false;
  }

  // Clear the rendering backdrop color to be fully transparent; this preserves
  // any existing alpha channel data from the rendered text
  if( context->fill(Color4i::Transparent) == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update cache:",
                  "failed to set the render target's color." );
    return false;
  }

  this->render_text(*context);

  if( context->reset_render_target() == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Could not update cache:",
                  "failed to reset the rendering target." );
    return false;
  }

  return true;
}

} // namespace nom
