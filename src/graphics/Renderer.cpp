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
#include "nomlib/graphics/Renderer.hpp"

// Forward declarations
#include "nomlib/graphics/Image.hpp"
#include "nomlib/graphics/Texture.hpp"

// Private headers
#include <cstdlib>

namespace nom {

Renderer::Renderer ( void ) :
  renderer_{ std::unique_ptr<SDL_Renderer, void(*)(SDL_Renderer*)> ( nullptr, priv::FreeRenderTarget ) }
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_GRAPHICS, NOM_LOG_PRIORITY_DEBUG);
}

Renderer::~Renderer ( void )
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_GRAPHICS, NOM_LOG_PRIORITY_DEBUG);

  // Thanks for all the fish!
}

bool
Renderer::create( SDL_WINDOW::RawPtr window, int rendering_driver,
                  uint32 renderer_flags )
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_GRAPHICS, NOM_LOG_PRIORITY_DEBUG);

  auto render_driver =
    SDL_CreateRenderer(window, rendering_driver, renderer_flags);
  this->renderer_.reset(render_driver);

  return this->renderer_valid();
}

SDL_Renderer* Renderer::renderer ( void ) const
{
  return this->renderer_.get();
}

bool Renderer::renderer_valid ( void ) const
{
  if ( this->renderer() != nullptr )
  {
    return true;
  }
  else
  {
    return false;
  }
}

const Point2f Renderer::scale() const
{
  Point2f scale_factor;

  SDL_RenderGetScale( this->renderer(), &scale_factor.x, &scale_factor.y );

  return scale_factor;
}

Size2i Renderer::logical_size() const
{
  Size2i size;

  SDL_RenderGetLogicalSize( this->renderer(), &size.w, &size.h );

  return size;
}

const IntRect Renderer::viewport ( void ) const
{
  SDL_Rect v;
  IntRect viewport; // returned

  SDL_RenderGetViewport ( this->renderer(), &v );

  return IntRect ( v.x, v.y, v.w, v.h );
}

SDL_BlendMode Renderer::blend_mode ( void ) const
{
  SDL_BlendMode blend;

  if ( SDL_GetRenderDrawBlendMode ( this->renderer(), &blend ) != 0 )
  {
NOM_LOG_ERR (NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return blend;
  }

  return blend;
}

Size2i Renderer::output_size( void ) const
{
  Size2i size; // width & height in pixels

  if( SDL_GetRendererOutputSize ( this->renderer(), &size.w, &size.h ) != 0 )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return Size2i::null;
  }

  return size;
}

IntRect Renderer::clip_bounds() const
{
  SDL_Rect clip;

  SDL_RenderGetClipRect(this->renderer(), &clip);

  return IntRect(clip.x, clip.y, clip.w, clip.h);
}

const RendererInfo Renderer::caps ( void ) const
{
  return this->caps ( this->renderer() );
}

const RendererInfo Renderer::caps ( SDL_Renderer* target )
{
  RendererInfo renderer_info;
  SDL_RendererInfo info;

  if ( SDL_GetRendererInfo ( target, &info ) != 0 )
  {
    NOM_LOG_ERR (NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return renderer_info;
  }

  renderer_info.name_ = info.name;
  renderer_info.flags_ = info.flags;

  NOM_ASSERT (info.num_texture_formats >= 1);

  for ( uint32 idx = 0; idx < info.num_texture_formats; ++idx )
  {
    renderer_info.texture_formats.push_back ( info.texture_formats[idx] );
  }

  renderer_info.texture_width_ = info.max_texture_width;
  renderer_info.texture_height_ = info.max_texture_height;

  return renderer_info;
}

bool Renderer::set_render_target(const Texture* texture) const
{
  SDL_Renderer* renderer = this->renderer();
  NOM_ASSERT(renderer != nullptr);

  SDL_Texture* target = nullptr;
  if( texture != nullptr ) {
    target = texture->texture();
  }

  RendererInfo caps = this->caps();

  // Check to see if the rendering hardware supports FBO
  if( caps.target_texture() == false ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Failed to set rendering target:",
                  "the hardware does not support the operation." );
    return false;
  }

  // Try to honor the request; render to the source texture
  if( SDL_SetRenderTarget(renderer, target) != 0 ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Failed to set rendering target:", SDL_GetError() );
    return false;
  }

  return true;
}

bool Renderer::reset_render_target() const
{
  return this->set_render_target(nullptr);
}

void Renderer::update ( void ) const
{
  SDL_RenderPresent ( this->renderer() );
}

bool Renderer::clear ( void ) const
{
  if ( SDL_RenderClear ( this->renderer() ) != 0 )
  {
NOM_LOG_ERR (NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return false;
  }

  return true;
}

bool Renderer::fill ( const Color4i& color )
{
  if ( this->set_color ( color ) == false )
  {
    return false;
  }

  if ( this->clear() == false )
  {
    return false;
  }

  return true;
}

bool Renderer::set_logical_size( int width, int height )
{
  if( SDL_RenderSetLogicalSize ( this->renderer(), width, height ) != 0 )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return false;
  }

  return true;
}

bool Renderer::set_logical_size( const Size2i& size )
{
  return this->set_logical_size( size.w, size.h );
}

bool Renderer::set_scale( const Point2f& scale_factor )
{
  if( SDL_RenderSetScale( this->renderer(), scale_factor.x, scale_factor.y ) != 0 )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return false;
  }

  return true;
}

bool Renderer::set_viewport ( const IntRect& bounds )
{
  // Bounds argument is null -- try setting entire viewport bounds
  if ( bounds == IntRect::null )
  {
    if ( SDL_RenderSetViewport ( this->renderer(), nullptr ) != 0 )
    {
      NOM_LOG_ERR (NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
      return false;
    }

    return true;
  }

  // Try honoring requested clipping bounds
  SDL_Rect clip = SDL_RECT(bounds);
  if ( SDL_RenderSetViewport ( this->renderer(), &clip ) != 0 )
  {
    NOM_LOG_ERR (NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return false;
  }

  return true;
}

bool Renderer::set_color ( const Color4i& color )
{
  if ( SDL_SetRenderDrawColor ( this->renderer(), color.r, color.g, color.b, color.a ) != 0 )
  {
NOM_LOG_ERR (NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return false;
  }
  return true;
}

bool Renderer::set_blend_mode ( const SDL_BlendMode mode )
{
  if ( SDL_SetRenderDrawBlendMode ( this->renderer(), mode ) != 0 )
  {
NOM_LOG_ERR (NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    return false;
  }
  return true;
}

bool Renderer::set_clip_bounds(const IntRect& bounds)
{
  SDL_Rect clip_rect;
  const SDL_Rect* clip = nullptr;

  if( bounds != IntRect::null ) {
    clip_rect = SDL_RECT(bounds);
    clip = &clip_rect;
  }

  if( SDL_RenderSetClipRect(this->renderer(), clip) != 0 ) {
    NOM_LOG_ERR(  NOM_LOG_CATEGORY_APPLICATION,
                  "Failed to set clipping bounds:", SDL_GetError() );
    return false;
  }

  return true;
}

void* Renderer::pixels() const
{
  return this->pixels(nullptr);
}

void* Renderer::pixels(Size2i* out_size) const
{
  SDL_Rect clip;
  void* pixels = nullptr;

  // Query output_size() once so allocation, SDL_RenderReadPixels, and the
  // caller's surface dimensions stay consistent even if the window is resized
  // asynchronously by a window manager.
  Size2i size = this->output_size();
  if( size.w <= 0 || size.h <= 0 ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS, "Could not obtain valid output size for screen dump.");
    return nullptr;
  }

  clip.x = 0;
  clip.y = 0;
  clip.w = size.w;
  clip.h = size.h;

  pixels = static_cast<uint32*> ( malloc( static_cast<std::size_t>(clip.w) * static_cast<std::size_t>(clip.h) * 4 ) );

  if( pixels == nullptr ) {
    // Out of memory???
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS, "Could not allocate pixel buffer for screen dump." );
    return nullptr;
  }

  if ( SDL_RenderReadPixels(  this->renderer(),
                              // Use calculated bounding dimensions;
                              // Pass null to dump the pixels of the entire
                              // render target
                              &clip,
                              // Use the most optimal pixel format;
                              // Pass zero here to obtain the pixel format of
                              // the render target
                              this->caps().optimal_texture_format(),
                              // Allocated pointer to be filled in with pixels
                              // from render target
                              pixels,
                              // Pitch of our pixels pointer
                              clip.w * 4 ) != 0 )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError() );
    std::free(pixels);
    return nullptr;
  }

  if( out_size != nullptr ) {
    *out_size = size;
  }

  return pixels;
}

bool Renderer::read_pixels(Image& destination, const IntRect& bounds) const
{
  if( !this->renderer_valid() || !destination.valid() ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS,
                "Could not read pixels: invalid renderer or destination image.");
    return false;
  }

  SDL_Rect clip_rect;
  const SDL_Rect* clip = nullptr;
  if( bounds != IntRect::null ) {
    clip_rect = SDL_RECT(bounds);
    clip = &clip_rect;
  }

  if( !destination.lock() ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS,
                "Could not lock destination image for pixel readback.");
    return false;
  }

  const int rc = SDL_RenderReadPixels(this->renderer(),
                                      clip,
                                      destination.pixel_format()->format,
                                      destination.pixels(),
                                      destination.pitch());
  destination.unlock();

  if( rc != 0 ) {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_GRAPHICS, SDL_GetError());
    return false;
  }

  return true;
}

} // namespace nom
