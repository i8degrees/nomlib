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
#ifndef NOMLIB_SYSTEM_COLOR_DB_HPP
#define NOMLIB_SYSTEM_COLOR_DB_HPP

#include <iosfwd>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "export.hpp"
#include "nomlib/config.hpp"
#include "nomlib/math/Color4.hpp"

namespace nom {

/// \brief Container for accessing colors by name (string)
///
/// \see Inspired by http://docs.wxwidgets.org/trunk/classwx_colour_database.html
class NOM_EXPORT ColorDatabase
{
  public:
    typedef ColorDatabase self_type;

    typedef std::pair<std::string, Color4i> pair;
    typedef std::map<std::string, Color4i> value_type;
    typedef std::vector<pair> entries_type;

    /// \brief Default constructor.
    ColorDatabase( void );

    /// \brief Destructor.
    ~ColorDatabase( void );

    const Color4i& find_color( const std::string& key ) const;

    bool append_color( const std::string& key, const Color4i& c );

    void erase_color( const std::string& key );

    /// \brief Remove all stored colors and palette metadata.
    void clear( void );

    /// \brief Return the number of stored colors.
    nom::size_type size( void ) const;

    /// \brief Return true if the database contains no colors.
    bool empty( void ) const;

    /// \brief Return the underlying map of color names to values.
    const value_type& colors( void ) const;

    /// \brief Return all stored colors in insertion order.
    entries_type entries( void ) const;

    /// \brief Optional palette name parsed from a GIMP palette (.gpl) header.
    const std::string& name( void ) const;

    /// \brief Optional column count parsed from a GIMP palette (.gpl) header.
    int columns( void ) const;

    /// \brief Format a Color4i value as a hex string (`#rrggbb`, or `#rrggbbaa`
    /// when non-opaque).
    static std::string color_to_hex( const Color4i& c );

    /// \brief Import colors from a GIMP Palette (.gpl) file.
    ///
    /// Existing entries with matching keys are updated; duplicate or unnamed
    /// entries within the file are disambiguated so no swatches are lost.
    /// On failure, the database is left unmodified.
    bool load_gpl( const std::string& filename );

    /// \brief Import colors from a GIMP Palette (.gpl) input stream.
    bool load_gpl( std::istream& in );

    /// \brief Export all stored colors as a JSON object mapping each color
    /// name to its hex color string (`{"color": "#rrggbb", ...}`).
    std::string export_json( void ) const;

    /// \brief Write the JSON representation of the palette to an output stream.
    bool export_json( std::ostream& out ) const;

    /// \brief Write the JSON representation of the palette to a file.
    bool export_json( const std::string& filename ) const;

  private:
    value_type colors_;
    std::vector<std::string> order_;
    std::string name_;
    int columns_;
};

} // namespace nom

#endif // include guard defined
