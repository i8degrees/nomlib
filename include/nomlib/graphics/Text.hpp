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
#ifndef NOMLIB_GRAPHICS_TEXT_HPP
#define NOMLIB_GRAPHICS_TEXT_HPP

#include <iostream>
#include <string>
#include <vector>

#include "export.hpp"
#include "nomlib/config.hpp"
#include "nomlib/graphics/IDrawable.hpp"
#include "nomlib/math/Transformable.hpp"
#include "nomlib/math/Point2.hpp"
#include "nomlib/math/Size2.hpp"
#include "nomlib/graphics/Texture.hpp"
#include "nomlib/graphics/fonts/Font.hpp"

namespace nom {

class NOM_EXPORT Text: public Transformable
{
  public:
    typedef Text self_type;
    typedef Transformable derived_type;

    /// \brief Font face style; multiple styles can be combined from bitwise
    /// masks.
    ///
    /// \remarks Styles are only available with TrueType fonts. No action will
    /// result from using these styles with a bitmap font.
    ///
    /// \fixme Implement styles for BitmapFont objects.
    enum Style: uint32
    {
      Normal = 0,         /// Default
      Bold = 2,
      Italic = 4,
      Underline = 8,
      Strikethrough = 16
    };

    /// Default constructor
    Text( void );

    /// Destructor
    ~Text( void );

    /// \brief Construct a Text, initializing it with a text string, a nom::Font
    /// object reference and character size.
    Text (
            const std::string& text,
            const Font& font,
            uint character_size = nom::DEFAULT_FONT_SIZE,
            const Color4i& text_color = Color4i::White
          );

    /// \brief Construct a Text, initializing it with a text string, a nom::Font
    /// object pointer and character size.
    Text (
            const std::string& text,
            Font* font,
            uint character_size = nom::DEFAULT_FONT_SIZE,
            const Color4i& text_color = Color4i::White
          );

    /// \brief Copy constructor.
    ///
    /// \internal
    /// \remarks This is necessary for the std::unique_ptr instance we use for
    /// the cached texture.
    /// \endinternal
    Text(const self_type& rhs);

    /// \brief Copy assignment operator.
    ///
    /// \internal
    /// \remarks This is necessary for the std::unique_ptr instance we use for
    /// the cached texture.
    /// \endinternal
    self_type& operator =(const self_type& rhs);

    /// \brief Set the position of the rendered text.
    ///
    /// \remarks Re-implements Transformable::set_position.
    virtual void set_position(const Point2i& pos) override;

    /// \brief Implements the required IDrawable::clone method.
    Text* clone() const;

    /// \brief Re-implements the IObject::type method.
    ///
    /// \remarks This uniquely identifies the object's type.
    ObjectTypeInfo type() const override;

    const Font& font() const;

    /// \brief Get a deep-copy instance of the underlying texture used for the
    /// text rendering.
    ///
    /// \returns A raw pointer to a new nom::Texture instance of the rendered
    /// text. The returned pointer is owned by the caller.
    Texture* clone_texture() const;

    /// Obtain validity of the Text object
    bool valid ( void ) const;

    // enum IFont::FontType font_type( void ) const;

    /// \brief Obtain the text width (in pixels) of the set text
    ///
    /// \remarks  This calculation should mimic the rendering calculations
    ///           precisely.
    ///
    /// \returns  Non-negative integer value of the object's text string width,
    ///           in pixels, on success. Zero (0) integer value on failure;
    ///           a possible combination of: no font, bad font, no text string
    ///           etc.
    int text_width(const std::string& text_buffer) const;

    /// \brief Obtain the text height in pixels of the set text
    ///
    /// \remarks  This calculation should mimic the rendering calculations
    ///           precisely.
    ///
    /// \returns  Non-negative integer value of the object's text string height,
    ///           in pixels, on success. Zero (0) integer value on failure;
    ///           a possible combination of: no font, bad font, no text string
    ///           etc.
    sint text_height ( const std::string& text_string ) const;

    /// Get text string
    const std::string& text ( void ) const;

    /// Get text color
    const Color4i& color( void ) const;

    /// Get text style
    uint32 style( void ) const;

    /// Get text character size (in pixels?)
    uint text_size ( void ) const;

    /// \brief Query whether printf(1)-style escape sequences (such as "\\n",
    /// "\\r\\n", "\\t", "\\v", "\\NNN", "\\xHH", "\\uHHHH", "\\UHHHHHHHH", and
    /// "\\\\") are interpreted when measuring and rendering text.
    ///
    /// \returns Boolean TRUE when escape sequences are interpreted, and FALSE
    /// when backslashes are rendered literally (the default).
    bool interpret_escapes() const;

    /// \brief Translate printf(1)-style escape sequences in a text string into
    /// their corresponding bytes or UTF-8 encoded Unicode characters.
    ///
    /// \remarks Supported sequences (per POSIX / GNU printf(1)):
    ///   - '\"', '\\', '\a', '\b', '\c' (stop output), '\e', '\f', '\n', '\r',
    ///     '\t', '\v'
    ///   - '\NNN' (1-3 octal digits, byte value)
    ///   - '\xHH' (1-2 hexadecimal digits, byte value)
    ///   - '\uHHHH' (4 hexadecimal digits, ISO/IEC 10646 Unicode -> UTF-8)
    ///   - '\UHHHHHHHH' (8 hexadecimal digits, ISO/IEC 10646 Unicode -> UTF-8)
    /// Unrecognized, incomplete, or out-of-range sequences and a trailing
    /// backslash are preserved verbatim.
    static std::string unescape(const std::string& text);

    /// \brief Format a string in a shell-reusable form matching printf(1) %q,
    /// escaping non-printable characters with POSIX $'...' syntax.
    static std::string shell_quote(const std::string& text);

    /// \brief Format a printf(1)-style format string with string arguments,
    /// interpreting backslash escapes in \p fmt along with '%%', '%s', '%b',
    /// and '%q' conversion specifiers.
    static std::string format(const std::string& fmt,
                              const std::vector<std::string>& args);

    /// \brief Set the font to use in rendering text.
    ///
    /// \remarks You must ensure that you are passing a valid nom::Font object
    /// that has been loaded into memory with its appropriate ::load call.
    void set_font(const Font& font);

    /// \brief Set the font to use in rendering text.
    ///
    /// \remarks This method exists for the convenience of direct interfacing
    /// with the nom::IFont interface. You must ensure that you are passing a
    /// valid nom::IFont-derived object that has been loaded into memory with
    /// its appropriate ::load call.
    ///
    /// \note This method is used by nom::FontCache.
    void set_font(Font* font);

    /// \brief Set the text string to be rendered.
    void set_text( const std::string& text );

    /// \brief Set the text's font point size.
    ///
    /// \remarks This method rebuilds the texture atlas when the point size
    /// differs from the current set point size, and may be an expensive
    /// operation.
    ///
    /// \note The text's font must be set for this method call to succeed.
    void set_text_size ( uint character_size );

    /// \brief Set text's font color.
    void set_color( const Color4i& text_color );

    /// \brief Set the text's rendering style for the font.
    ///
    /// \see The nom::Text::Style enumeration.
    void set_style( uint32 style );

    /// \brief Set the use of rendering glyphs with respect to kerning offsets,
    /// when supported by the underlying font type.
    void set_text_kerning(bool state);

    /// \brief Enable or disable interpretation of printf(1)-style escape
    /// sequences ("\\n", "\\r\\n", "\\r", "\\t", "\\v", "\\NNN", "\\xHH",
    /// "\\uHHHH", "\\UHHHHHHHH", "\\\\") during text layout and rendering.
    ///
    /// \remarks Disabled (false) by default for backward compatibility with
    /// strings containing literal backslashes. Actual control characters
    /// ('\n', "\r\n", '\r', '\v', '\f', '\t') are always handled regardless of
    /// this setting.
    void set_interpret_escapes(bool state);

    /// Render text to a target
    ///
    /// \todo Test horizontal tabbing '\t'
    void draw(RenderTarget& target) const override;

  private:
    void render_text(RenderTarget& target) const;

    /// \brief Apply requested transformations, styles, etc
    ///
    /// \remarks This internal method takes care of updating the properties of
    /// the font in the correct order, so that the end-user (developer) does not
    /// need to worry about using the API in a particular order.
    ///
    /// \note Implements nom::IDrawable::update.
    void update() override;

    /// \brief Get the current text width.
    int width() const;

    /// \brief Get the current text height.
    int height() const;

    bool update_cache();

    Font font_;

    /// \brief A texture atlas created from the nom::Font instance that is
    /// referred to in rendering a text.
    ///
    /// \see ::set_text_size, ::update, ::render_text
    mutable Texture glyphs_texture_;

    /// \brief The texture containing the rendered text.
    ///
    /// \see ::update_cache, ::texture, ::draw
    std::unique_ptr<Texture> rendered_text_;

    /// Holds contents of text as a string buffer
    std::string text_;
    uint text_size_;
    Color4i color_;

    /// Current text effect set
    uint32 style_;

    /// Whether C-style backslash escape sequences are interpreted
    bool interpret_escapes_;

    /// \see nom::Text::update
    bool dirty_;
};

} // namespace nom

#endif // include guard defined

/// \class nom::Text
/// \ingroup graphics
///
///     [TODO: DESCRIPTION]
///
/// \code
///
/// #include <iostream>
/// #include <nomlib/graphics.hpp>
///
/// // Declarations
/// std::string file_path = "absolute_path_to_truetype_font.ttf";
/// bool running = true;
/// nom::RenderWindow window;
/// nom::Font font;
/// nom::Text label;
///
/// // Initialization
/// if( font.load( file_path ) == false )
/// {
///   // Handle Err
/// }
///
/// label.set_font( font );
/// label.set_position( nom::Point2i( 25, 25 );
/// label.set_text( "Hello, world!" );
/// label.set_color( nom::Color4i::Orange );
/// label.set_text_size( 24 );
///
/// while( running == true )
/// {
///   label.draw( window );
/// }
///
/// \endcode
///
