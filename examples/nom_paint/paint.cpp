/******************************************************************************

  nomlib - C++11 cross-platform game engine

  paint.cpp

  A minimal pixel paint program demonstrating nomlib's RenderWindow, Image,
  Texture, event handling and font rendering.

  Tools: pixel pencil, eraser, outline and filled rectangles, outline and
  filled circles, flood fill (with optional two-point gradient), and a text
  stamp tool.

  Palette: 256 swatches shown as a horizontal grid at the bottom-left of the
  window by default, or any GIMP palette (.gpl) loaded via --palette=<file.gpl>
  (left-click selects primary color, right-click selects secondary gradient
  color).

  Command-line options:
    --palette=FILE          Load a GIMP palette (.gpl) file
    --export-palette=FILE   Export the active palette as JSON and exit

  Shortcuts:
    1-8          Select tool
    [ / -        Decrease brush / outline / text size (1..96)
    ] / =        Increase brush / outline / text size (1..96)
    Ctrl+- / =   Live resize text while typing
    Left click   Apply tool / start drag / pick primary color
    Right click  Pick secondary color (for gradient flood fill)
    Release      Finish shape drag
    S            Save canvas.png
    L            Load canvas.png
    E            Export active palette to palette.json
    C            Clear canvas
    G            Toggle gradient flood fill
    Z / Ctrl+Z   Undo
    Y / Ctrl+Y   Redo
    Esc          Quit (or cancel text entry while typing)
    Backspace    Delete last typed character while the text tool is active
    Shift+Return Insert newline while typing text
    Return       Commit text stamp onto the canvas

  Copyright (c) 2013, 2014 Jeffrey Carpenter <i8degrees@gmail.com>
  All rights reserved.

  Redistribution and use in source and binary forms, with or without
  modification, are permitted provided that the following conditions are met:

  1. Redistributions of source code must retain the above copyright notice, this
     list of conditions and the following disclaimer.
  2. Redistributions in binary form must reproduce the above copyright notice,
     this list of conditions and the following disclaimer in the documentation
     and/or other materials provided with the distribution.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE
  FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
  OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
  USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

******************************************************************************/

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <SDL.h>

#include "nomlib/core.hpp"
#include "nomlib/math.hpp"
#include "nomlib/system.hpp"
#include "nomlib/system/filesystem.hpp"
#include "nomlib/graphics.hpp"

using namespace nom;

namespace {

const std::string APP_NAME = "nom_paint";
const std::string SAVE_FILENAME = "canvas.png";
const std::string PALETTE_EXPORT_FILENAME = "palette.json";
const nom::int32 WINDOW_WIDTH = 1024;
const nom::int32 WINDOW_HEIGHT = 768;
const nom::int32 TOOLBAR_WIDTH = 112;
const nom::int32 TOOLBAR_BUTTON_HEIGHT = 40;
const nom::int32 PALETTE_SWATCH_SIZE = 16;
const nom::int32 PALETTE_COLS = 32;
const nom::int32 PALETTE_ROWS = 8;
const nom::int32 PALETTE_AREA_WIDTH = PALETTE_COLS * PALETTE_SWATCH_SIZE;
const nom::int32 PALETTE_AREA_HEIGHT = PALETTE_ROWS * PALETTE_SWATCH_SIZE;
const nom::int32 MIN_TOOL_SIZE = 1;
const nom::int32 MAX_TOOL_SIZE = 96;
const nom::int32 MIN_TEXT_SIZE = 8;
const double NOM_PI = 3.14159265358979323846;
const nom::int32 CANVAS_WIDTH = WINDOW_WIDTH - TOOLBAR_WIDTH;
const nom::int32 CANVAS_HEIGHT = WINDOW_HEIGHT - PALETTE_AREA_HEIGHT;
const nom::uint32 FRAME_DELAY_MS = 16;

nom::int32 text_size_for_tool(nom::int32 tool_size)
{
  return std::max(MIN_TEXT_SIZE, std::min(MAX_TOOL_SIZE, tool_size));
}

enum class Tool {
  Pencil = 0,
  Eraser,
  Rectangle,
  FilledRectangle,
  Circle,
  FilledCircle,
  FillBucket,
  Text
};

// ---------------------------------------------------------------------------
// Canvas history node (owns a deep-copied Image snapshot)
// ---------------------------------------------------------------------------
struct HistoryNode {
  HistoryNode* prev = nullptr;
  std::unique_ptr<HistoryNode> next;
  Image image;
};

Image deep_copy_image(const Image& src)
{
  Image copy;
  if( src.valid() ) {
    copy.initialize(src.clone());
  }
  return copy;
}

// ---------------------------------------------------------------------------
// Screen drawing helpers (nom::Line takes absolute endpoints x2, y2 in w, h;
// nom::Rectangle always draws a filled rect)
// ---------------------------------------------------------------------------
void draw_screen_line(RenderWindow& target,
                      nom::int32 x1, nom::int32 y1,
                      nom::int32 x2, nom::int32 y2,
                      const Color4i& color)
{
  Line line(IntRect(x1, y1, x2, y2), color);
  line.draw(target);
}

void draw_rect_frame(RenderWindow& target,
                     const IntRect& bounds,
                     const Color4i& color,
                     nom::int32 thickness = 1)
{
  if( bounds.w <= 0 || bounds.h <= 0 ) return;

  const nom::int32 t = std::max(1, thickness);

  // If opposite borders meet or overlap (including odd-sized rects), fill solid.
  if( t * 2 >= bounds.w || t * 2 >= bounds.h ) {
    Rectangle solid(bounds, color);
    solid.draw(target);
    return;
  }

  // Top & bottom edges
  Rectangle top(IntRect(bounds.x, bounds.y, bounds.w, t), color);
  top.draw(target);
  Rectangle bottom(IntRect(bounds.x, bounds.y + bounds.h - t, bounds.w, t), color);
  bottom.draw(target);

  // Left & right edges (between top and bottom)
  const nom::int32 inner_h = bounds.h - 2 * t;
  if( inner_h > 0 ) {
    Rectangle left(IntRect(bounds.x, bounds.y + t, t, inner_h), color);
    left.draw(target);
    Rectangle right(IntRect(bounds.x + bounds.w - t, bounds.y + t, t, inner_h), color);
    right.draw(target);
  }
}

void draw_circle_icon(RenderWindow& target, nom::int32 cx, nom::int32 cy,
                      nom::int32 r, const Color4i& color, bool filled)
{
  if( r <= 0 ) return;

  if( filled ) {
    const int64_t r2 = static_cast<int64_t>(r) * static_cast<int64_t>(r);
    for( nom::int32 dy = -r; dy <= r; ++dy ) {
      const int64_t dy2 = static_cast<int64_t>(dy) * static_cast<int64_t>(dy);
      const nom::int32 dx = static_cast<nom::int32>(std::sqrt(static_cast<double>(r2 - dy2)));
      draw_screen_line(target, cx - dx, cy + dy, cx + dx, cy + dy, color);
    }
    return;
  }

  const int segs = 24;
  Point2i prev(cx + r, cy);
  for( int i = 1; i <= segs; ++i ) {
    const double t = static_cast<double>(i) / segs * 2.0 * NOM_PI;
    const nom::int32 x = cx + static_cast<nom::int32>(std::round(std::cos(t) * r));
    const nom::int32 y = cy + static_cast<nom::int32>(std::round(std::sin(t) * r));
    draw_screen_line(target, prev.x, prev.y, x, y, color);
    prev = Point2i(x, y);
  }
}

void draw_circle_outline_preview(RenderWindow& target,
                                 nom::int32 cx, nom::int32 cy,
                                 nom::int32 r, nom::int32 thickness,
                                 const Color4i& color)
{
  if( r <= 0 ) return;
  if( thickness <= 1 ) {
    draw_circle_icon(target, cx, cy, r, color, false);
    return;
  }

  const nom::int32 inner = std::max(0, r - thickness);
  if( inner == 0 ) {
    draw_circle_icon(target, cx, cy, r, color, true);
    return;
  }

  const int64_t outer2 = static_cast<int64_t>(r) * static_cast<int64_t>(r);
  const int64_t inner2 = static_cast<int64_t>(inner) * static_cast<int64_t>(inner);

  for( nom::int32 dy = -r; dy <= r; ++dy ) {
    const int64_t dy2 = static_cast<int64_t>(dy) * static_cast<int64_t>(dy);
    const nom::int32 outer_dx = static_cast<nom::int32>(std::sqrt(static_cast<double>(outer2 - dy2)));
    if( dy2 >= inner2 ) {
      draw_screen_line(target, cx - outer_dx, cy + dy, cx + outer_dx, cy + dy, color);
    } else {
      const nom::int32 inner_dx = static_cast<nom::int32>(std::sqrt(static_cast<double>(inner2 - dy2)));
      draw_screen_line(target, cx - outer_dx, cy + dy, cx - inner_dx, cy + dy, color);
      draw_screen_line(target, cx + inner_dx, cy + dy, cx + outer_dx, cy + dy, color);
    }
  }
}

// ---------------------------------------------------------------------------
// Pixel helpers operating on a locked nom::Image
// ---------------------------------------------------------------------------
bool inside_canvas(const Image& img, nom::int32 x, nom::int32 y)
{
  return x >= 0 && y >= 0 && x < img.width() && y < img.height();
}

Point2i screen_to_canvas(const Point2i& p)
{
  return Point2i(p.x - TOOLBAR_WIDTH, p.y);
}

Point2i canvas_to_screen(const Point2i& p)
{
  return Point2i(p.x + TOOLBAR_WIDTH, p.y);
}

bool same_color(const Color4i& a, const Color4i& b)
{
  return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

void put_pixel(Image& img, nom::int32 x, nom::int32 y, const Color4i& color)
{
  if( inside_canvas(img, x, y) ) {
    img.set_pixel(x, y, color);
  }
}

void draw_circle(Image& img, nom::int32 cx, nom::int32 cy, nom::int32 r,
                 const Color4i& color, bool filled);

void draw_brush(Image& img, nom::int32 cx, nom::int32 cy, nom::int32 size,
                const Color4i& color)
{
  const nom::int32 radius = size / 2;
  if( radius < 1 ) {
    put_pixel(img, cx, cy, color);
  } else {
    draw_circle(img, cx, cy, radius, color, true);
  }
}

void draw_brush_line(Image& img, nom::int32 x0, nom::int32 y0,
                     nom::int32 x1, nom::int32 y1,
                     nom::int32 size, const Color4i& color)
{
  const float dx = static_cast<float>(x1 - x0);
  const float dy = static_cast<float>(y1 - y0);
  const float dist = std::sqrt(dx * dx + dy * dy);
  const float radius = static_cast<float>(size) / 2.0f;
  const float step = std::max(1.0f, dist / std::max(1.0f, radius * 0.25f));
  const int steps = static_cast<int>(step);

  for( int i = 0; i <= steps; ++i ) {
    const float t = (steps == 0) ? 0.0f : static_cast<float>(i) / static_cast<float>(steps);
    const nom::int32 x = static_cast<nom::int32>(std::round(static_cast<float>(x0) + dx * t));
    const nom::int32 y = static_cast<nom::int32>(std::round(static_cast<float>(y0) + dy * t));
    draw_brush(img, x, y, size, color);
  }
}

void draw_rect_filled(Image& img, nom::int32 x0, nom::int32 y0,
                      nom::int32 x1, nom::int32 y1, const Color4i& color)
{
  const nom::int32 min_x = std::max(0, std::min(x0, x1));
  const nom::int32 max_x = std::min(img.width() - 1, std::max(x0, x1));
  const nom::int32 min_y = std::max(0, std::min(y0, y1));
  const nom::int32 max_y = std::min(img.height() - 1, std::max(y0, y1));

  for( nom::int32 y = min_y; y <= max_y; ++y ) {
    for( nom::int32 x = min_x; x <= max_x; ++x ) {
      img.set_pixel(x, y, color);
    }
  }
}

void draw_rect_outline_thick(Image& img, nom::int32 x0, nom::int32 y0,
                             nom::int32 x1, nom::int32 y1,
                             nom::int32 thickness, const Color4i& color)
{
  const nom::int32 min_x = std::min(x0, x1);
  const nom::int32 max_x = std::max(x0, x1);
  const nom::int32 min_y = std::min(y0, y1);
  const nom::int32 max_y = std::max(y0, y1);
  const nom::int32 w = max_x - min_x + 1;
  const nom::int32 h = max_y - min_y + 1;
  const nom::int32 t = std::max(1, thickness);

  // If opposite borders meet or overlap (including odd-sized rects), fill solid.
  if( t * 2 >= w || t * 2 >= h ) {
    draw_rect_filled(img, min_x, min_y, max_x, max_y, color);
    return;
  }

  // Top and bottom bars.
  draw_rect_filled(img, min_x, min_y, max_x, min_y + t - 1, color);
  draw_rect_filled(img, min_x, max_y - t + 1, max_x, max_y, color);

  // Left and right bars.
  if( min_y + t <= max_y - t ) {
    draw_rect_filled(img, min_x, min_y + t, min_x + t - 1, max_y - t, color);
    draw_rect_filled(img, max_x - t + 1, min_y + t, max_x, max_y - t, color);
  }
}

void draw_circle(Image& img, nom::int32 cx, nom::int32 cy, nom::int32 r,
                 const Color4i& color, bool filled)
{
  if( r <= 0 ) {
    put_pixel(img, cx, cy, color);
    return;
  }

  if( filled ) {
    // Distance-based fill avoids scanline gaps; clamp to canvas bounds.
    const int64_t r2 = static_cast<int64_t>(r) * static_cast<int64_t>(r);
    const nom::int32 y_min = std::max(0, cy - r);
    const nom::int32 y_max = std::min(img.height() - 1, cy + r);
    for( nom::int32 y = y_min; y <= y_max; ++y ) {
      const int64_t dy = static_cast<int64_t>(y - cy);
      const nom::int32 dx_limit = static_cast<nom::int32>(
        std::sqrt(static_cast<double>(r2 - dy * dy)));
      const nom::int32 x_min = std::max(0, cx - dx_limit);
      const nom::int32 x_max = std::min(img.width() - 1, cx + dx_limit);
      for( nom::int32 x = x_min; x <= x_max; ++x ) {
        img.set_pixel(x, y, color);
      }
    }
    return;
  }

  // 1px outline using the midpoint circle algorithm.
  nom::int32 x = 0;
  nom::int32 y = r;
  nom::int32 d = 3 - 2 * r;

  auto draw_octants = [&]() {
    put_pixel(img, cx + x, cy + y, color);
    put_pixel(img, cx - x, cy + y, color);
    put_pixel(img, cx + x, cy - y, color);
    put_pixel(img, cx - x, cy - y, color);
    put_pixel(img, cx + y, cy + x, color);
    put_pixel(img, cx - y, cy + x, color);
    put_pixel(img, cx + y, cy - x, color);
    put_pixel(img, cx - y, cy - x, color);
  };

  draw_octants();

  while( y >= x ) {
    ++x;
    if( d > 0 ) {
      --y;
      d = d + 4 * (x - y) + 10;
    } else {
      d = d + 4 * x + 6;
    }
    draw_octants();
  }
}

void draw_circle_outline_thick(Image& img, nom::int32 cx, nom::int32 cy,
                               nom::int32 r, nom::int32 thickness,
                               const Color4i& color)
{
  if( thickness <= 1 ) {
    draw_circle(img, cx, cy, r, color, false);
    return;
  }

  const nom::int32 outer = r;
  const nom::int32 inner = std::max(0, r - thickness);
  if( inner == 0 ) {
    draw_circle(img, cx, cy, outer, color, true);
    return;
  }

  const int64_t outer2 = static_cast<int64_t>(outer) * static_cast<int64_t>(outer);
  const int64_t inner2 = static_cast<int64_t>(inner) * static_cast<int64_t>(inner);
  const nom::int32 y_min = std::max(0, cy - outer);
  const nom::int32 y_max = std::min(img.height() - 1, cy + outer);

  for( nom::int32 y = y_min; y <= y_max; ++y ) {
    const int64_t dy = static_cast<int64_t>(y - cy);
    const int64_t dy2 = dy * dy;
    const nom::int32 max_dx = static_cast<nom::int32>(
      std::sqrt(static_cast<double>(outer2 - dy2)));
    const nom::int32 x_min = std::max(0, cx - max_dx);
    const nom::int32 x_max = std::min(img.width() - 1, cx + max_dx);
    for( nom::int32 x = x_min; x <= x_max; ++x ) {
      const int64_t dx = static_cast<int64_t>(x - cx);
      const int64_t dist2 = dx * dx + dy2;
      if( dist2 >= inner2 && dist2 <= outer2 ) {
        img.set_pixel(x, y, color);
      }
    }
  }
}

// ---------------------------------------------------------------------------
// Flood fill with optional two-point linear gradient (only recolors visited
// region pixels and marks each pixel before pushing to bound stack size)
// ---------------------------------------------------------------------------
void flood_fill(Image& img, nom::int32 sx, nom::int32 sy,
                const Color4i& fill_color, const Color4i& grad_end_color,
                bool use_gradient)
{
  if( !inside_canvas(img, sx, sy) ) return;

  const Color4i target = img.color4i_pixel(sx, sy);
  if( same_color(target, fill_color) &&
      (!use_gradient || same_color(fill_color, grad_end_color)) )
  {
    return;
  }

  const nom::int32 w = img.width();
  const nom::int32 h = img.height();
  std::vector<uint8_t> visited(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 0);

  nom::int32 min_y = sy;
  nom::int32 max_y = sy;

  std::vector<Point2i> stack;
  stack.reserve(1024);

  auto try_push = [&](nom::int32 x, nom::int32 y) {
    if( !inside_canvas(img, x, y) ) return;
    const std::size_t idx = static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                            static_cast<std::size_t>(x);
    if( visited[idx] != 0 ) return;
    if( !same_color(img.color4i_pixel(x, y), target) ) return;
    visited[idx] = 1;
    stack.emplace_back(x, y);
  };

  try_push(sx, sy);

  std::vector<Point2i> filled_pixels;
  if( use_gradient ) {
    filled_pixels.reserve(1024);
  }

  while( !stack.empty() ) {
    const Point2i p = stack.back();
    stack.pop_back();

    img.set_pixel(p.x, p.y, fill_color);
    if( use_gradient ) {
      filled_pixels.push_back(p);
      min_y = std::min(min_y, p.y);
      max_y = std::max(max_y, p.y);
    }

    try_push(p.x + 1, p.y);
    try_push(p.x - 1, p.y);
    try_push(p.x, p.y + 1);
    try_push(p.x, p.y - 1);
  }

  // Apply vertical gradient strictly to the pixels filled in pass 1.
  if( use_gradient && !filled_pixels.empty() ) {
    const nom::int32 span_y = std::max(1, max_y - min_y);
    for( const Point2i& p : filled_pixels ) {
      float t = static_cast<float>(p.y - min_y) / static_cast<float>(span_y);
      t = std::min(1.0f, std::max(0.0f, t));

      const uint8 r = static_cast<uint8>(
        (1.0f - t) * fill_color.r + t * grad_end_color.r);
      const uint8 g = static_cast<uint8>(
        (1.0f - t) * fill_color.g + t * grad_end_color.g);
      const uint8 b = static_cast<uint8>(
        (1.0f - t) * fill_color.b + t * grad_end_color.b);
      const uint8 a = static_cast<uint8>(
        (1.0f - t) * fill_color.a + t * grad_end_color.a);

      img.set_pixel(p.x, p.y, Color4i(r, g, b, a));
    }
  }
}

// ---------------------------------------------------------------------------
// Palette generation: 16 classic HTML colors + 16 grayscale ramp + 224 HSV
// swatches (256 unique swatches total; index 0 = white, index 255 = black)
// ---------------------------------------------------------------------------
Color4i hsv_to_rgb(float h_deg, float s, float v)
{
  const float c = v * s;
  const float h_prime = std::fmod(h_deg / 60.0f, 6.0f);
  const float x = c * (1.0f - std::fabs(std::fmod(h_prime, 2.0f) - 1.0f));
  const float m = v - c;

  float r = 0.0f, g = 0.0f, b = 0.0f;
  if( h_prime < 1.0f )      { r = c; g = x; b = 0.0f; }
  else if( h_prime < 2.0f ) { r = x; g = c; b = 0.0f; }
  else if( h_prime < 3.0f ) { r = 0.0f; g = c; b = x; }
  else if( h_prime < 4.0f ) { r = 0.0f; g = x; b = c; }
  else if( h_prime < 5.0f ) { r = x; g = 0.0f; b = c; }
  else                      { r = c; g = 0.0f; b = x; }

  return Color4i(static_cast<uint8>(std::round((r + m) * 255.0f)),
                 static_cast<uint8>(std::round((g + m) * 255.0f)),
                 static_cast<uint8>(std::round((b + m) * 255.0f)),
                 255);
}

void populate_default_palette(ColorDatabase& db)
{
  struct NamedRgb {
    const char* name;
    uint8 r;
    uint8 g;
    uint8 b;
  };

  const std::array<NamedRgb, 16> html_colors = {{
    {"White",   255, 255, 255},
    {"Silver",  192, 192, 192},
    {"Gray",    128, 128, 128},
    {"Black",     0,   0,   0},
    {"Red",     255,   0,   0},
    {"Maroon",  128,   0,   0},
    {"Yellow",  255, 255,   0},
    {"Olive",   128, 128,   0},
    {"Lime",      0, 255,   0},
    {"Green",     0, 128,   0},
    {"Aqua",      0, 255, 255},
    {"Teal",      0, 128, 128},
    {"Blue",      0,   0, 255},
    {"Navy",      0,   0, 128},
    {"Fuchsia", 255,   0, 255},
    {"Purple",  128,   0, 128}
  }};

  db.clear();

  // Row 0, left half: 16 classic HTML colors
  for( const auto& c : html_colors ) {
    db.append_color(c.name, Color4i(c.r, c.g, c.b, 255));
  }

  // Row 0, right half: 16-step grayscale ramp (white -> black)
  for( int i = 0; i < 16; ++i ) {
    const uint8 gray = static_cast<uint8>(255 - (i * 255) / 15);
    db.append_color("Grayscale_" + std::to_string(i),
                    Color4i(gray, gray, gray, 255));
  }

  // Rows 1..7 (7 rows x 32 columns = 224 swatches): hue across columns,
  // lightness/saturation bands down rows
  const std::array<std::pair<float, float>, 7> sv_bands = {{
    {0.30f, 1.00f},
    {0.60f, 1.00f},
    {1.00f, 1.00f},
    {1.00f, 0.82f},
    {1.00f, 0.64f},
    {0.85f, 0.46f},
    {0.75f, 0.28f}
  }};

  for( std::size_t row = 0; row < sv_bands.size(); ++row ) {
    for( int col = 0; col < PALETTE_COLS; ++col ) {
      const float hue = (static_cast<float>(col) / static_cast<float>(PALETTE_COLS)) * 360.0f;
      const Color4i swatch = (row + 1 == sv_bands.size() && col + 1 == PALETTE_COLS)
                             ? Color4i(0, 0, 0, 255)
                             : hsv_to_rgb(hue, sv_bands[row].first, sv_bands[row].second);
      db.append_color("HSV_" + std::to_string(row) + "_" + std::to_string(col), swatch);
    }
  }
}

filesystem::path resolve_cli_path(const std::string& filename)
{
  filesystem::path p(filename);
  if( p.is_absolute() ) {
    return p;
  }
  return filesystem::current_path() / p;
}

void print_paint_usage(std::ostream& out,
                       const std::vector<CommandLineOption>& options)
{
  out << "Usage: nom_paint [options]\n"
         "Options:\n";
  nom::print_options_help(out, options);
}

const char* tool_name(Tool t)
{
  switch( t ) {
    case Tool::Pencil: return "Pencil";
    case Tool::Eraser: return "Eraser";
    case Tool::Rectangle: return "Rectangle";
    case Tool::FilledRectangle: return "Filled Rectangle";
    case Tool::Circle: return "Circle";
    case Tool::FilledCircle: return "Filled Circle";
    case Tool::FillBucket: return "Flood Fill";
    case Tool::Text: return "Text";
  }
  return "";
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// Application
// ---------------------------------------------------------------------------
class App: public SDLApp
{
  public:
    explicit App(const std::string& palette_path = std::string());
    ~App() override;

    bool on_init() override;
    void on_update(float delta) override;
    void on_draw(RenderWindow& target) override;

    RenderWindow& window() { return this->window_; }
    bool is_running() const { return this->running_; }

  private:
    bool has_font() const { return this->font_ != nullptr && this->font_->valid(); }
    const Color4i& active_color() const { return this->palette_entries_[this->active_color_index_].second; }
    const Color4i& secondary_color() const { return this->palette_entries_[this->secondary_color_index_].second; }
    void compute_palette_layout();
    void process_events();
    void handle_key_event(const Event& ev);
    void handle_mouse_event(const Event& ev);
    void commit_shape();
    bool stamp_text_to_canvas(const std::string& text,
                              const Point2i& canvas_pos,
                              const Color4i& color,
                              nom::int32 size);
    void take_snapshot();
    void undo();
    void redo();
    void refresh_texture();
    void update_texture_from_canvas();
    void draw_toolbar(RenderWindow& target);
    void draw_palette(RenderWindow& target);
    void draw_status_panel(RenderWindow& target);
    void draw_tooltip(RenderWindow& target);

    bool running_ = true;
    std::string palette_path_;
    RenderWindow window_;
    EventHandler evt_handler_;
    uint32 pixel_format_ = SDL_PIXELFORMAT_ARGB8888;

    Image canvas_;
    Texture canvas_texture_;

    Color4i background_color_ = Color4i::White;
    ColorDatabase palette_db_;
    ColorDatabase::entries_type palette_entries_;
    nom::int32 palette_cols_ = PALETTE_COLS;
    nom::int32 palette_rows_ = PALETTE_ROWS;
    nom::int32 palette_swatch_size_ = PALETTE_SWATCH_SIZE;
    nom::size_type active_color_index_ = 0;
    nom::size_type secondary_color_index_ = 0;
    bool use_gradient_fill_ = false;

    Tool active_tool_ = Tool::Pencil;
    nom::int32 tool_size_ = 2; // 1..96; brush/outline/text size

    bool dragging_ = false;
    nom::int32 hovered_tool_ = -1;
    nom::int32 hovered_swatch_ = -1;
    Point2i drag_start_;
    Point2i drag_end_;
    Point2i mouse_pos_;
    Point2i last_pencil_;

    std::unique_ptr<HistoryNode> history_head_;
    HistoryNode* history_current_ = nullptr;
    std::size_t history_size_ = 0;
    static constexpr std::size_t MAX_HISTORY = 50;

    Font font_;
    Text text_overlay_;
    Text toolbar_text_icon_;
    Text status_tool_label_;
    Text status_size_label_;
    Text status_row1_label_;
    Text status_row2_label_;
    Text tooltip_label_;
    bool typing_text_ = false;
    std::string typed_text_;
    Point2i text_origin_;
};

App::App(const std::string& palette_path) :
  palette_path_(palette_path)
{
  NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);
}

App::~App()
{
  if( this->typing_text_ ) {
    SDL_StopTextInput();
  }
  NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);
}

void App::compute_palette_layout()
{
  const nom::int32 count = static_cast<nom::int32>(this->palette_entries_.size());
  if( count <= 0 ) {
    this->palette_cols_ = PALETTE_COLS;
    this->palette_rows_ = PALETTE_ROWS;
    this->palette_swatch_size_ = PALETTE_SWATCH_SIZE;
    return;
  }

  // Respect explicit Columns header from a GIMP palette when it fits nicely.
  const int gpl_cols = this->palette_db_.columns();
  if( gpl_cols > 0 && gpl_cols <= count ) {
    const nom::int32 cols = static_cast<nom::int32>(gpl_cols);
    const nom::int32 rows = (count + cols - 1) / cols;
    const nom::int32 sz = std::min(PALETTE_AREA_WIDTH / cols,
                                   PALETTE_AREA_HEIGHT / rows);
    if( sz >= 8 ) {
      this->palette_cols_ = cols;
      this->palette_rows_ = rows;
      this->palette_swatch_size_ = std::min(sz, 64);
      return;
    }
  }

  nom::int32 best_cols = 1;
  nom::int32 best_rows = 1;
  nom::int32 best_size = 0;

  const nom::int32 max_rows = std::min(count, PALETTE_AREA_HEIGHT / 4);
  for( nom::int32 rows = 1; rows <= max_rows; ++rows ) {
    const nom::int32 cols = (count + rows - 1) / rows;
    if( cols <= 0 ) continue;
    const nom::int32 sz = std::min(PALETTE_AREA_WIDTH / cols,
                                   PALETTE_AREA_HEIGHT / rows);
    if( sz > best_size ) {
      best_size = sz;
      best_cols = cols;
      best_rows = rows;
    }
  }

  this->palette_cols_ = best_cols;
  this->palette_rows_ = best_rows;
  this->palette_swatch_size_ = std::max(4, std::min(best_size, 64));
}

bool App::on_init()
{
  if( !this->window_.create(APP_NAME,
                            Size2i(WINDOW_WIDTH, WINDOW_HEIGHT),
                            SDL_WINDOW_RESIZABLE) )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION, "Failed to create window");
    return false;
  }

  // Keep layout & mouse coordinates consistent when the window is resized.
  this->window_.set_logical_size(Size2i(WINDOW_WIDTH, WINDOW_HEIGHT));
  this->pixel_format_ = this->window_.caps().optimal_texture_format();

  if( !this->canvas_.create(Size2i(CANVAS_WIDTH, CANVAS_HEIGHT), this->pixel_format_) ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION, "Failed to create canvas");
    return false;
  }

  if( !this->palette_path_.empty() ) {
    if( !this->palette_db_.load_gpl(this->palette_path_) ) {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION,
                  "Failed to load GIMP palette:", this->palette_path_);
      return false;
    }
    SystemColors::colors().load_gpl(this->palette_path_);
    this->palette_entries_ = this->palette_db_.entries();
    this->active_color_index_ = 0;
    this->secondary_color_index_ = (this->palette_entries_.size() > 1) ? 1 : 0;
    NOM_LOG_INFO(NOM_LOG_CATEGORY_APPLICATION,
                 "Loaded GIMP palette:", this->palette_path_,
                 "(", std::to_string(this->palette_entries_.size()), "colors )");
  } else {
    populate_default_palette(this->palette_db_);
    this->palette_entries_ = this->palette_db_.entries();
    this->active_color_index_ = 3;    // Black
    this->secondary_color_index_ = 4; // Red
  }

  this->compute_palette_layout();

  // Clear canvas to background color (white).
  this->canvas_.lock();
  draw_rect_filled(this->canvas_, 0, 0,
                   this->canvas_.width() - 1, this->canvas_.height() - 1,
                   this->background_color_);
  this->canvas_.unlock();

  std::string font_path = "Resources/OpenSans-Regular.ttf";
  if( !this->font_.load(font_path) ) {
    font_path = "../Resources/tests/gui/OpenSans-Regular.ttf";
    if( !this->font_.load(font_path) ) {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION,
                  "Failed to load font; text tool and HUD labels unavailable");
    }
  }

  if( this->has_font() ) {
    this->text_overlay_.set_font(this->font_);
    this->text_overlay_.set_interpret_escapes(true);
    this->text_overlay_.set_text_size(static_cast<nom::uint>(text_size_for_tool(this->tool_size_)));
    this->text_overlay_.set_color(Color4i::Black);

    this->toolbar_text_icon_.set_font(this->font_);
    this->toolbar_text_icon_.set_text_size(22);
    this->toolbar_text_icon_.set_text("A");

    this->status_tool_label_.set_font(this->font_);
    this->status_tool_label_.set_text_size(15);
    this->status_tool_label_.set_color(Color4i::White);

    this->status_size_label_.set_font(this->font_);
    this->status_size_label_.set_text_size(15);
    this->status_size_label_.set_color(Color4i(255, 255, 160, 255));

    this->status_row1_label_.set_font(this->font_);
    this->status_row1_label_.set_text_size(13);
    this->status_row1_label_.set_color(Color4i(200, 200, 200, 255));
    this->status_row1_label_.set_text("1-8: Tools   [-]/[=]: Size   LMB/RMB: Primary/Secondary Color");

    this->status_row2_label_.set_font(this->font_);
    this->status_row2_label_.set_text_size(13);
    this->status_row2_label_.set_color(Color4i(200, 200, 200, 255));

    this->tooltip_label_.set_font(this->font_);
    this->tooltip_label_.set_text_size(14);
    this->tooltip_label_.set_color(Color4i::White);
  }

  this->take_snapshot();
  this->refresh_texture();

  return true;
}

void App::on_update(float /*delta*/)
{
  this->process_events();
}

void App::on_draw(RenderWindow& target)
{
  target.fill(Color4i(40, 40, 40, 255));

  this->canvas_texture_.draw(target);

  // Live preview for rectangle / circle tools while dragging.
  if( this->dragging_ ) {
    const Color4i active_color = this->active_color();

    if( this->active_tool_ == Tool::Rectangle ||
        this->active_tool_ == Tool::FilledRectangle )
    {
      const nom::int32 min_x = std::min(this->drag_start_.x, this->drag_end_.x);
      const nom::int32 min_y = std::min(this->drag_start_.y, this->drag_end_.y);
      const nom::int32 w = std::abs(this->drag_end_.x - this->drag_start_.x) + 1;
      const nom::int32 h = std::abs(this->drag_end_.y - this->drag_start_.y) + 1;
      const IntRect preview_rect(min_x, min_y, w, h);

      if( this->active_tool_ == Tool::FilledRectangle ) {
        Rectangle preview(preview_rect, active_color);
        preview.draw(target);
      } else {
        draw_rect_frame(target, preview_rect, active_color, this->tool_size_);
      }
    }
    else if( this->active_tool_ == Tool::Circle ||
             this->active_tool_ == Tool::FilledCircle )
    {
      const float cx = static_cast<float>(this->drag_start_.x + this->drag_end_.x) / 2.0f;
      const float cy = static_cast<float>(this->drag_start_.y + this->drag_end_.y) / 2.0f;
      const float rx = static_cast<float>(std::abs(this->drag_end_.x - this->drag_start_.x)) / 2.0f;
      const float ry = static_cast<float>(std::abs(this->drag_end_.y - this->drag_start_.y)) / 2.0f;
      const nom::int32 r = static_cast<nom::int32>(std::max(rx, ry));

      if( this->active_tool_ == Tool::FilledCircle ) {
        draw_circle_icon(target,
                         static_cast<nom::int32>(cx),
                         static_cast<nom::int32>(cy),
                         r,
                         active_color,
                         true);
      } else {
        draw_circle_outline_preview(target,
                                    static_cast<nom::int32>(cx),
                                    static_cast<nom::int32>(cy),
                                    r,
                                    this->tool_size_,
                                    active_color);
      }
    }
  }

  // Live text preview anchored at text_origin_ (the exact commit position).
  if( this->typing_text_ && this->has_font() ) {
    const nom::uint text_size =
      static_cast<nom::uint>(text_size_for_tool(this->tool_size_));
    if( this->text_overlay_.text_size() != text_size ) {
      this->text_overlay_.set_text_size(text_size);
    }
    this->text_overlay_.set_text(this->typed_text_ + "|");
    this->text_overlay_.set_position(canvas_to_screen(this->text_origin_));
    this->text_overlay_.set_color(this->active_color());
    this->text_overlay_.draw(target);
  }

  this->draw_toolbar(target);
  this->draw_palette(target);
  this->draw_status_panel(target);
  this->draw_tooltip(target);

  target.update();
}

void App::process_events()
{
  Event ev;
  while( this->evt_handler_.poll_event(ev) ) {
    if( ev.type == Event::QUIT_EVENT ||
        (ev.type == Event::WINDOW_EVENT && ev.window.event == WindowEvent::CLOSE) )
    {
      this->running_ = false;
    }
    else if( ev.type == Event::KEY_PRESS ) {
      this->handle_key_event(ev);
    }
    else if( ev.type == Event::MOUSE_MOTION ) {
      this->mouse_pos_.x = ev.motion.x;
      this->mouse_pos_.y = ev.motion.y;
      this->drag_end_ = this->mouse_pos_;

      const nom::int32 toolbar_bottom = 8 * TOOLBAR_BUTTON_HEIGHT;
      if( ev.motion.x >= 0 && ev.motion.x < TOOLBAR_WIDTH &&
          ev.motion.y >= 0 && ev.motion.y < toolbar_bottom )
      {
        this->hovered_tool_ = ev.motion.y / TOOLBAR_BUTTON_HEIGHT;
      } else {
        this->hovered_tool_ = -1;
      }

      if( ev.motion.y >= CANVAS_HEIGHT && ev.motion.y < WINDOW_HEIGHT &&
          ev.motion.x >= 0 && ev.motion.x < PALETTE_AREA_WIDTH )
      {
        const nom::int32 col = ev.motion.x / this->palette_swatch_size_;
        const nom::int32 row = (ev.motion.y - CANVAS_HEIGHT) / this->palette_swatch_size_;
        if( col >= 0 && col < this->palette_cols_ &&
            row >= 0 && row < this->palette_rows_ )
        {
          const nom::size_type idx =
            static_cast<nom::size_type>(row * this->palette_cols_ + col);
          this->hovered_swatch_ = (idx < this->palette_entries_.size())
                                  ? static_cast<nom::int32>(idx)
                                  : -1;
        } else {
          this->hovered_swatch_ = -1;
        }
      } else {
        this->hovered_swatch_ = -1;
      }

      if( this->dragging_ &&
          (this->active_tool_ == Tool::Pencil ||
           this->active_tool_ == Tool::Eraser) )
      {
        const Color4i color = (this->active_tool_ == Tool::Eraser)
                              ? this->background_color_
                              : this->active_color();
        const Point2i cur = screen_to_canvas(this->mouse_pos_);
        const Point2i prev = screen_to_canvas(this->last_pencil_);
        this->canvas_.lock();
        draw_brush_line(this->canvas_, prev.x, prev.y, cur.x, cur.y,
                        this->tool_size_, color);
        this->canvas_.unlock();
        this->update_texture_from_canvas();
        this->last_pencil_ = this->mouse_pos_;
      }
    }
    else if( ev.type == Event::MOUSE_BUTTON_CLICK ) {
      this->handle_mouse_event(ev);
    }
    else if( ev.type == Event::MOUSE_BUTTON_RELEASE ) {
      if( this->dragging_ ) {
        this->commit_shape();
        this->dragging_ = false;
      }
    }
    else if( ev.type == Event::TEXT_INPUT ) {
      if( this->typing_text_ ) {
        this->typed_text_.append(ev.text.text);
      }
    }
  }
}

void App::handle_key_event(const Event& ev)
{
  const SDL_Keycode key = static_cast<SDL_Keycode>(ev.key.sym);
  const uint16 mod = ev.key.mod;
  const bool ctrl = (mod & KMOD_CTRL) != 0;

  // Handle text-entry keys FIRST so typing letters never triggers global
  // single-key shortcuts (s, l, c, g, z, y, 1-8, etc.).
  if( this->typing_text_ ) {
    const bool shift = (mod & KMOD_SHIFT) != 0;
    if( key == SDLK_RETURN || key == SDLK_KP_ENTER ) {
      if( shift ) {
        this->typed_text_.push_back('\n');
      } else {
        if( !this->typed_text_.empty() ) {
          const nom::int32 text_size = text_size_for_tool(this->tool_size_);
          this->stamp_text_to_canvas(this->typed_text_,
                                     this->text_origin_,
                                     this->active_color(),
                                     text_size);
        }
        this->typing_text_ = false;
        this->typed_text_.clear();
        SDL_StopTextInput();
      }
    }
    else if( ctrl && (key == SDLK_MINUS || key == SDLK_KP_MINUS) ) {
      this->tool_size_ = std::max(MIN_TOOL_SIZE, this->tool_size_ - 1);
    }
    else if( ctrl && (key == SDLK_EQUALS || key == SDLK_PLUS || key == SDLK_KP_PLUS) ) {
      this->tool_size_ = std::min(MAX_TOOL_SIZE, this->tool_size_ + 1);
    }
    else if( key == SDLK_BACKSPACE && !this->typed_text_.empty() ) {
      this->typed_text_.pop_back();
    }
    else if( key == SDLK_ESCAPE ) {
      this->typing_text_ = false;
      this->typed_text_.clear();
      SDL_StopTextInput();
    }
    return;
  }

  // Tool selection
  if( key == SDLK_1 ) this->active_tool_ = Tool::Pencil;
  else if( key == SDLK_2 ) this->active_tool_ = Tool::Eraser;
  else if( key == SDLK_3 ) this->active_tool_ = Tool::Rectangle;
  else if( key == SDLK_4 ) this->active_tool_ = Tool::FilledRectangle;
  else if( key == SDLK_5 ) this->active_tool_ = Tool::Circle;
  else if( key == SDLK_6 ) this->active_tool_ = Tool::FilledCircle;
  else if( key == SDLK_7 ) this->active_tool_ = Tool::FillBucket;
  else if( key == SDLK_8 ) this->active_tool_ = Tool::Text;

  // Tool size (1..96)
  else if( key == SDLK_LEFTBRACKET || key == SDLK_MINUS || key == SDLK_KP_MINUS ) {
    this->tool_size_ = std::max(MIN_TOOL_SIZE, this->tool_size_ - 1);
  }
  else if( key == SDLK_RIGHTBRACKET || key == SDLK_EQUALS || key == SDLK_PLUS || key == SDLK_KP_PLUS ) {
    this->tool_size_ = std::min(MAX_TOOL_SIZE, this->tool_size_ + 1);
  }

  // Undo / redo
  else if( (ctrl && key == SDLK_z) || key == SDLK_z ) this->undo();
  else if( (ctrl && key == SDLK_y) || key == SDLK_y ) this->redo();

  // Save / load canvas & export palette
  else if( key == SDLK_s ) {
    if( this->canvas_.save_png(SAVE_FILENAME) ) {
      NOM_LOG_INFO(NOM_LOG_CATEGORY_APPLICATION, "Saved", SAVE_FILENAME);
    } else {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION, "Failed to save", SAVE_FILENAME);
    }
  }
  else if( key == SDLK_e ) {
    if( this->palette_db_.export_json(PALETTE_EXPORT_FILENAME) ) {
      NOM_LOG_INFO(NOM_LOG_CATEGORY_APPLICATION, "Exported palette to",
                   PALETTE_EXPORT_FILENAME);
    } else {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION, "Failed to export palette to",
                  PALETTE_EXPORT_FILENAME);
    }
  }
  else if( key == SDLK_l ) {
    Image loaded;
    if( loaded.load(SAVE_FILENAME, this->pixel_format_) ) {
      // Blit loaded image onto a fresh CANVAS_WIDTH x CANVAS_HEIGHT canvas so
      // canvas bounds remain consistent regardless of the file's dimensions.
      Image fresh;
      if( fresh.create(Size2i(CANVAS_WIDTH, CANVAS_HEIGHT), this->pixel_format_) ) {
        fresh.lock();
        draw_rect_filled(fresh, 0, 0,
                         fresh.width() - 1, fresh.height() - 1,
                         this->background_color_);
        fresh.unlock();
        SDL_BlitSurface(loaded.image(), nullptr, fresh.image(), nullptr);
        this->canvas_ = fresh;
        this->take_snapshot();
        this->refresh_texture();
        NOM_LOG_INFO(NOM_LOG_CATEGORY_APPLICATION, "Loaded", SAVE_FILENAME);
      }
    } else {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION, "Failed to load", SAVE_FILENAME);
    }
  }

  // Clear canvas
  else if( key == SDLK_c ) {
    this->canvas_.lock();
    draw_rect_filled(this->canvas_, 0, 0,
                     this->canvas_.width() - 1, this->canvas_.height() - 1,
                     this->background_color_);
    this->canvas_.unlock();
    this->take_snapshot();
    this->update_texture_from_canvas();
  }

  // Gradient toggle
  else if( key == SDLK_g ) {
    this->use_gradient_fill_ = !this->use_gradient_fill_;
  }
  else if( key == SDLK_ESCAPE ) {
    this->running_ = false;
  }
}

void App::handle_mouse_event(const Event& ev)
{
  const Point2i screen_pos(ev.mouse.x, ev.mouse.y);

  // Left toolbar click
  if( ev.mouse.x >= 0 && ev.mouse.x < TOOLBAR_WIDTH &&
      ev.mouse.y >= 0 && ev.mouse.y < CANVAS_HEIGHT )
  {
    const nom::size_type idx = static_cast<nom::size_type>(ev.mouse.y / TOOLBAR_BUTTON_HEIGHT);
    if( idx < 8 ) {
      if( this->typing_text_ ) {
        this->typing_text_ = false;
        this->typed_text_.clear();
        SDL_StopTextInput();
      }
      this->active_tool_ = static_cast<Tool>(idx);
    }
    this->dragging_ = false;
    return;
  }

  // Bottom-left palette click
  if( ev.mouse.y >= CANVAS_HEIGHT && ev.mouse.y < WINDOW_HEIGHT &&
      ev.mouse.x >= 0 && ev.mouse.x < PALETTE_AREA_WIDTH )
  {
    const nom::int32 col = ev.mouse.x / this->palette_swatch_size_;
    const nom::int32 row = (ev.mouse.y - CANVAS_HEIGHT) / this->palette_swatch_size_;
    if( col >= 0 && col < this->palette_cols_ &&
        row >= 0 && row < this->palette_rows_ )
    {
      const nom::size_type idx =
        static_cast<nom::size_type>(row * this->palette_cols_ + col);
      if( idx < this->palette_entries_.size() ) {
        if( ev.mouse.button == nom::RIGHT_MOUSE_BUTTON ) {
          this->secondary_color_index_ = idx;
        } else if( ev.mouse.button == nom::LEFT_MOUSE_BUTTON ) {
          this->active_color_index_ = idx;
        }
      }
    }
    return;
  }

  // Ignore clicks outside the canvas area
  if( ev.mouse.x < TOOLBAR_WIDTH || ev.mouse.y < 0 || ev.mouse.y >= CANVAS_HEIGHT ) {
    return;
  }

  if( ev.mouse.button != nom::LEFT_MOUSE_BUTTON ) return;

  const Point2i canvas_pos = screen_to_canvas(screen_pos);

  if( this->active_tool_ == Tool::Text ) {
    if( !this->has_font() ) {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION, "Text tool unavailable: no font loaded");
      return;
    }
    this->typing_text_ = true;
    this->typed_text_.clear();
    this->text_origin_ = canvas_pos;
    this->mouse_pos_ = screen_pos;
    SDL_StartTextInput();
    this->dragging_ = false;
    return;
  }

  this->dragging_ = true;
  this->drag_start_ = screen_pos;
  this->drag_end_ = screen_pos;
  this->last_pencil_ = screen_pos;

  if( this->active_tool_ == Tool::Pencil ||
      this->active_tool_ == Tool::Eraser )
  {
    const Color4i color = (this->active_tool_ == Tool::Eraser)
                          ? this->background_color_
                          : this->active_color();
    this->canvas_.lock();
    draw_brush(this->canvas_, canvas_pos.x, canvas_pos.y,
               this->tool_size_, color);
    this->canvas_.unlock();
    this->update_texture_from_canvas();
  }
}

void App::commit_shape()
{
  const Point2i s = screen_to_canvas(this->drag_start_);
  const Point2i e = screen_to_canvas(this->drag_end_);

  if( this->active_tool_ != Tool::Pencil &&
      this->active_tool_ != Tool::Eraser )
  {
    this->canvas_.lock();

    if( this->active_tool_ == Tool::Rectangle ) {
      draw_rect_outline_thick(this->canvas_, s.x, s.y, e.x, e.y,
                              this->tool_size_,
                              this->active_color());
    }
    else if( this->active_tool_ == Tool::FilledRectangle ) {
      draw_rect_filled(this->canvas_, s.x, s.y, e.x, e.y,
                       this->active_color());
    }
    else if( this->active_tool_ == Tool::Circle ) {
      const float rx = static_cast<float>(std::abs(e.x - s.x)) / 2.0f;
      const float ry = static_cast<float>(std::abs(e.y - s.y)) / 2.0f;
      const float r = std::max(rx, ry);
      const float cx = static_cast<float>(s.x + e.x) / 2.0f;
      const float cy = static_cast<float>(s.y + e.y) / 2.0f;
      draw_circle_outline_thick(this->canvas_,
                                static_cast<nom::int32>(cx),
                                static_cast<nom::int32>(cy),
                                static_cast<nom::int32>(r),
                                this->tool_size_,
                                this->active_color());
    }
    else if( this->active_tool_ == Tool::FilledCircle ) {
      const float rx = static_cast<float>(std::abs(e.x - s.x)) / 2.0f;
      const float ry = static_cast<float>(std::abs(e.y - s.y)) / 2.0f;
      const float r = std::max(rx, ry);
      const float cx = static_cast<float>(s.x + e.x) / 2.0f;
      const float cy = static_cast<float>(s.y + e.y) / 2.0f;
      draw_circle(this->canvas_,
                  static_cast<nom::int32>(cx),
                  static_cast<nom::int32>(cy),
                  static_cast<nom::int32>(r),
                  this->active_color(),
                  true);
    }
    else if( this->active_tool_ == Tool::FillBucket ) {
      flood_fill(this->canvas_, e.x, e.y,
                 this->active_color(),
                 this->secondary_color(),
                 this->use_gradient_fill_);
    }

    this->canvas_.unlock();
  }

  this->take_snapshot();
  this->update_texture_from_canvas();
}

bool App::stamp_text_to_canvas(const std::string& text,
                               const Point2i& canvas_pos,
                               const Color4i& color,
                               nom::int32 size)
{
  if( !this->has_font() || text.empty() ) {
    return false;
  }

  SDL_Renderer* renderer = this->window_.renderer();
  if( renderer == nullptr || SDL_RenderTargetSupported(renderer) != SDL_TRUE ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION,
                "Render targets not supported; cannot stamp text onto canvas");
    return false;
  }

  std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> target_tex(
    SDL_CreateTexture(renderer,
                      this->pixel_format_,
                      SDL_TEXTUREACCESS_TARGET,
                      this->canvas_.width(),
                      this->canvas_.height()),
    &SDL_DestroyTexture);

  if( target_tex == nullptr ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION,
                "Failed to create render target for text stamp:", SDL_GetError());
    return false;
  }

  // Render the text into its internal cached texture BEFORE binding our target
  // so Text::update() (invoked by the setters) does not clobber our target.
  const nom::uint text_size = static_cast<nom::uint>(size);
  if( this->text_overlay_.text_size() != text_size ) {
    this->text_overlay_.set_text_size(text_size);
  }
  this->text_overlay_.set_text(text);
  this->text_overlay_.set_color(color);
  this->text_overlay_.set_position(canvas_pos);

  SDL_SetRenderTarget(renderer, target_tex.get());
  SDL_RenderCopy(renderer, this->canvas_texture_.texture(), nullptr, nullptr);
  this->text_overlay_.draw(this->window_);

  this->canvas_.lock();
  const int rc = SDL_RenderReadPixels(renderer,
                                      nullptr,
                                      this->canvas_.pixel_format()->format,
                                      this->canvas_.pixels(),
                                      this->canvas_.pitch());
  this->canvas_.unlock();

  SDL_SetRenderTarget(renderer, nullptr);

  if( rc != 0 ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION,
                "Failed to read stamped text pixels:", SDL_GetError());
    return false;
  }

  this->take_snapshot();
  this->update_texture_from_canvas();
  return true;
}

void App::take_snapshot()
{
  // Truncate redo branch and decrement history_size_ accurately.
  if( this->history_current_ && this->history_current_->next ) {
    std::size_t dropped = 0;
    for( HistoryNode* cur = this->history_current_->next.get(); cur != nullptr; cur = cur->next.get() ) {
      ++dropped;
    }
    this->history_current_->next.reset();
    this->history_size_ = (dropped <= this->history_size_) ? (this->history_size_ - dropped) : 0;
  }

  std::unique_ptr<HistoryNode> node(new HistoryNode);
  node->image = deep_copy_image(this->canvas_);

  if( this->history_current_ ) {
    node->prev = this->history_current_;
    this->history_current_->next = std::move(node);
    this->history_current_ = this->history_current_->next.get();
  } else {
    this->history_head_ = std::move(node);
    this->history_current_ = this->history_head_.get();
  }

  ++this->history_size_;

  // Enforce maximum depth by dropping oldest nodes without evicting current.
  while( this->history_size_ > MAX_HISTORY &&
         this->history_head_ &&
         this->history_head_.get() != this->history_current_ &&
         this->history_head_->next )
  {
    std::unique_ptr<HistoryNode> new_head = std::move(this->history_head_->next);
    new_head->prev = nullptr;
    this->history_head_ = std::move(new_head);
    --this->history_size_;
  }
}

void App::undo()
{
  if( this->history_current_ && this->history_current_->prev ) {
    this->history_current_ = this->history_current_->prev;
    this->canvas_ = deep_copy_image(this->history_current_->image);
    this->update_texture_from_canvas();
  }
}

void App::redo()
{
  if( this->history_current_ && this->history_current_->next ) {
    this->history_current_ = this->history_current_->next.get();
    this->canvas_ = deep_copy_image(this->history_current_->image);
    this->update_texture_from_canvas();
  }
}

void App::refresh_texture()
{
  this->canvas_texture_.create(this->canvas_,
                               this->pixel_format_,
                               Texture::Streaming);
  this->canvas_texture_.set_position(Point2i(TOOLBAR_WIDTH, 0));
  this->canvas_texture_.set_size(Size2i(this->canvas_.width(), this->canvas_.height()));
  this->update_texture_from_canvas();
}

void App::update_texture_from_canvas()
{
  this->canvas_texture_.update_pixels(
    this->canvas_.pixels(),
    static_cast<uint16>(this->canvas_.pitch()),
    IntRect::null);
}

void App::draw_toolbar(RenderWindow& target)
{
  const Color4i panel_bg(36, 36, 36, 255);
  const Color4i bg(48, 48, 48, 255);
  const Color4i active_bg(76, 76, 76, 255);
  const Color4i icon_color(220, 220, 220, 255);

  Rectangle panel(IntRect(0, 0, TOOLBAR_WIDTH, CANVAS_HEIGHT), panel_bg);
  panel.draw(target);

  for( nom::int32 i = 0; i < 8; ++i ) {
    const Tool t = static_cast<Tool>(i);
    const IntRect btn(0, i * TOOLBAR_BUTTON_HEIGHT, TOOLBAR_WIDTH, TOOLBAR_BUTTON_HEIGHT);
    Rectangle bg_rect(btn, (this->active_tool_ == t) ? active_bg : bg);
    bg_rect.draw(target);

    if( this->active_tool_ == t ) {
      draw_rect_frame(target,
                      IntRect(2, i * TOOLBAR_BUTTON_HEIGHT + 2,
                              TOOLBAR_WIDTH - 4, TOOLBAR_BUTTON_HEIGHT - 4),
                      Color4i::Yellow,
                      2);
    }

    const nom::int32 cx = TOOLBAR_WIDTH / 2;
    const nom::int32 cy = i * TOOLBAR_BUTTON_HEIGHT + TOOLBAR_BUTTON_HEIGHT / 2;

    switch( t ) {
      case Tool::Pencil:
      {
        draw_screen_line(target, cx - 8, cy + 8, cx + 8, cy - 8, icon_color);
        draw_screen_line(target, cx - 7, cy + 8, cx + 9, cy - 8, icon_color);
        Rectangle tip(IntRect(cx + 6, cy - 10, 4, 4), Color4i::Yellow);
        tip.draw(target);
        break;
      }
      case Tool::Eraser:
      {
        Rectangle rubber(IntRect(cx - 9, cy - 6, 18, 12), Color4i(230, 180, 180, 255));
        rubber.draw(target);
        draw_rect_frame(target, IntRect(cx - 9, cy - 6, 18, 12), icon_color, 1);
        break;
      }
      case Tool::Rectangle:
      {
        draw_rect_frame(target, IntRect(cx - 9, cy - 8, 18, 16), icon_color, 2);
        break;
      }
      case Tool::FilledRectangle:
      {
        Rectangle filled(IntRect(cx - 9, cy - 8, 18, 16), icon_color);
        filled.draw(target);
        break;
      }
      case Tool::Circle:
      {
        draw_circle_icon(target, cx, cy, 9, icon_color, false);
        break;
      }
      case Tool::FilledCircle:
      {
        draw_circle_icon(target, cx, cy, 9, icon_color, true);
        break;
      }
      case Tool::FillBucket:
      {
        draw_screen_line(target, cx - 6, cy - 10, cx - 2, cy, icon_color);
        draw_screen_line(target, cx - 5, cy - 10, cx - 1, cy, icon_color);
        Rectangle bucket(IntRect(cx - 8, cy, 16, 10), icon_color);
        bucket.draw(target);
        break;
      }
      case Tool::Text:
      {
        if( this->has_font() ) {
          this->toolbar_text_icon_.set_color(icon_color);
          this->toolbar_text_icon_.set_position(Point2i(cx - 7, cy - 13));
          this->toolbar_text_icon_.draw(target);
        }
        break;
      }
    }
  }
}

void App::draw_palette(RenderWindow& target)
{
  Rectangle bg(IntRect(0, CANVAS_HEIGHT,
                       PALETTE_AREA_WIDTH, PALETTE_AREA_HEIGHT),
               Color4i(24, 24, 24, 255));
  bg.draw(target);

  for( nom::size_type i = 0; i < this->palette_entries_.size(); ++i ) {
    const nom::int32 col = static_cast<nom::int32>(i) % this->palette_cols_;
    const nom::int32 row = static_cast<nom::int32>(i) / this->palette_cols_;
    if( row >= this->palette_rows_ ) {
      break;
    }

    const nom::int32 x = col * this->palette_swatch_size_;
    const nom::int32 y = CANVAS_HEIGHT + row * this->palette_swatch_size_;

    Rectangle swatch(IntRect(x, y, this->palette_swatch_size_, this->palette_swatch_size_),
                     this->palette_entries_[i].second);
    swatch.draw(target);

    if( i == this->secondary_color_index_ ) {
      draw_rect_frame(target,
                      IntRect(x, y, this->palette_swatch_size_, this->palette_swatch_size_),
                      Color4i::Cyan,
                      2);
    }
    if( i == this->active_color_index_ ) {
      draw_rect_frame(target,
                      IntRect(x, y, this->palette_swatch_size_, this->palette_swatch_size_),
                      Color4i::Yellow,
                      2);
    }
  }
}

void App::draw_status_panel(RenderWindow& target)
{
  const nom::int32 panel_x = PALETTE_AREA_WIDTH;
  const nom::int32 panel_y = CANVAS_HEIGHT;
  const nom::int32 panel_w = WINDOW_WIDTH - PALETTE_AREA_WIDTH;
  const nom::int32 panel_h = PALETTE_AREA_HEIGHT;

  // Draw backing panel FIRST so text and swatches are never overwritten.
  Rectangle panel_bg(IntRect(panel_x, panel_y, panel_w, panel_h),
                     Color4i(28, 28, 28, 255));
  panel_bg.draw(target);
  draw_rect_frame(target, IntRect(panel_x, panel_y, panel_w, panel_h),
                  Color4i(64, 64, 64, 255), 1);

  // Active Primary (left) & Secondary (right) color swatches
  const IntRect primary_box(panel_x + 16, panel_y + 16, 36, 36);
  Rectangle primary_swatch(primary_box, this->active_color());
  primary_swatch.draw(target);
  draw_rect_frame(target, primary_box, Color4i::Yellow, 2);

  const IntRect secondary_box(panel_x + 64, panel_y + 16, 36, 36);
  Rectangle secondary_swatch(secondary_box, this->secondary_color());
  secondary_swatch.draw(target);
  draw_rect_frame(target, secondary_box, Color4i::Cyan, 2);

  if( !this->has_font() ) {
    return;
  }

  this->status_tool_label_.set_text(
    std::string("Tool: ") + tool_name(this->active_tool_) +
    "   Color: " + this->palette_entries_[this->active_color_index_].first);
  this->status_tool_label_.set_position(Point2i(panel_x + 116, panel_y + 14));
  this->status_tool_label_.draw(target);

  std::string size_str = "Size: " + std::to_string(this->tool_size_);
  if( this->active_tool_ == Tool::Text ) {
    size_str += " (" + std::to_string(text_size_for_tool(this->tool_size_)) + "pt)";
  }
  size_str += "    Gradient Fill: ";
  size_str += (this->use_gradient_fill_ ? "ON" : "OFF");

  this->status_size_label_.set_text(size_str);
  this->status_size_label_.set_position(Point2i(panel_x + 116, panel_y + 38));
  this->status_size_label_.draw(target);

  this->status_row1_label_.set_position(Point2i(panel_x + 16, panel_y + 72));
  this->status_row1_label_.draw(target);

  const std::string row2_text = this->typing_text_
    ? "Enter: Commit   Shift+Enter: Newline   Ctrl+-/=: Size   Esc: Cancel"
    : "S/L: Save/Load   E: Export JSON   C: Clear   G: Gradient   Z/Y: Undo/Redo";
  this->status_row2_label_.set_text(row2_text);
  this->status_row2_label_.set_position(Point2i(panel_x + 16, panel_y + 96));
  this->status_row2_label_.draw(target);
}

void App::draw_tooltip(RenderWindow& target)
{
  if( !this->has_font() ) {
    return;
  }

  std::string text;
  if( this->hovered_tool_ >= 0 && this->hovered_tool_ <= 7 ) {
    text = tool_name(static_cast<Tool>(this->hovered_tool_));
  } else if( this->hovered_swatch_ >= 0 &&
             static_cast<nom::size_type>(this->hovered_swatch_) < this->palette_entries_.size() )
  {
    const auto& entry = this->palette_entries_[static_cast<nom::size_type>(this->hovered_swatch_)];
    text = entry.first + " (" + ColorDatabase::color_to_hex(entry.second) + ")";
  } else {
    return;
  }

  const nom::int32 tip_w = static_cast<nom::int32>(text.length() * 8 + 16);
  const nom::int32 tip_h = 22;
  nom::int32 tx = this->mouse_pos_.x + 12;
  nom::int32 ty = this->mouse_pos_.y + 12;

  if( tx + tip_w > WINDOW_WIDTH ) tx = WINDOW_WIDTH - tip_w - 4;
  if( ty + tip_h > WINDOW_HEIGHT ) ty = WINDOW_HEIGHT - tip_h - 4;

  Rectangle bg(IntRect(tx, ty, tip_w, tip_h), Color4i(0, 0, 0, 220));
  bg.draw(target);
  draw_rect_frame(target, IntRect(tx, ty, tip_w, tip_h), Color4i(120, 120, 120, 255), 1);

  this->tooltip_label_.set_text(text);
  this->tooltip_label_.set_position(Point2i(tx + 6, ty + 3));
  this->tooltip_label_.draw(target);
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
nom::sint main(nom::int32 argc, char* argv[])
{
  if( argc < 0 ) {
    return NOM_EXIT_FAILURE;
  }

  std::string palette_path;
  std::string export_palette_path;

  std::vector<CommandLineOption> options;
  options.push_back(CommandLineOption{
    '\0',
    "palette",
    "FILE",
    "Load a GIMP palette (.gpl) file.",
    [&palette_path](const char* value, std::ostream& err) {
      if( value == nullptr || *value == '\0' ) {
        err << "Option '--palette' requires a non-empty file path.\n";
        return false;
      }
      palette_path = value;
      return true;
    }
  });
  options.push_back(CommandLineOption{
    '\0',
    "export-palette",
    "FILE",
    "Export the active palette to a JSON file and exit.",
    [&export_palette_path](const char* value, std::ostream& err) {
      if( value == nullptr || *value == '\0' ) {
        err << "Option '--export-palette' requires a non-empty file path.\n";
        return false;
      }
      export_palette_path = value;
      return true;
    }
  });

  const InitResult cli_result =
    nom::parse_command_line_options(argc, argv, options, nullptr, std::cerr);

  if( cli_result == InitResult::Help ) {
    print_paint_usage(std::cout, options);
    std::ostringstream engine_out;
    nom::parse_command_line(argc, argv, engine_out, std::cerr);
    if( !engine_out.str().empty() ) {
      std::cout << '\n' << engine_out.str();
    }
    return NOM_EXIT_SUCCESS;
  }

  if( cli_result == InitResult::Version ) {
    nom::parse_command_line(argc, argv, std::cout, std::cerr);
    return NOM_EXIT_SUCCESS;
  }

  if( cli_result != InitResult::Ready ) {
    print_paint_usage(std::cerr, options);
    return NOM_EXIT_FAILURE;
  }

  // Resolve relative CLI paths before nom::init changes the working directory.
  if( !palette_path.empty() ) {
    palette_path = resolve_cli_path(palette_path).native();
  }
  if( !export_palette_path.empty() ) {
    export_palette_path = resolve_cli_path(export_palette_path).native();
  }

  // Headless export mode: convert/export palette directly without opening a window.
  if( !export_palette_path.empty() ) {
    ColorDatabase db;
    if( !palette_path.empty() ) {
      if( !db.load_gpl(palette_path) ) {
        std::cerr << "Failed to load GIMP palette: " << palette_path << '\n';
        return NOM_EXIT_FAILURE;
      }
    } else {
      populate_default_palette(db);
    }

    if( !db.export_json(export_palette_path) ) {
      std::cerr << "Failed to export palette JSON: " << export_palette_path << '\n';
      return NOM_EXIT_FAILURE;
    }

    std::cout << "Exported " << db.size() << " colors to "
              << export_palette_path << '\n';
    return NOM_EXIT_SUCCESS;
  }

  const auto init_result = nom::init(argc, argv, std::cout, std::cerr);
  if( init_result != nom::InitResult::Ready ) {
    return init_result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }
  atexit(nom::quit);

  App app(palette_path);

  if( app.on_init() == false ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_APPLICATION, "Application failed to initialize");
    return NOM_EXIT_FAILURE;
  }

  Timer delta;
  delta.start();
  while( app.is_running() ) {
    app.on_update(static_cast<float>(delta.ticks()) / 1000.0f);
    delta.restart();
    app.on_draw(app.window());
    SDL_Delay(FRAME_DELAY_MS);
  }

  return NOM_EXIT_SUCCESS;
}
