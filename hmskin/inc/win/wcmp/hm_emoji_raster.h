#ifndef __HM_EMOJI_RASTER_H__
#define __HM_EMOJI_RASTER_H__
#include <windows.h>
#include <tchar.h>
#include <vector>
#include "win\hm_export_defs.h"

// colour emoji ( a COLR font, Segoe UI Emoji on Windows ) rasterized through
// Direct2D's DC render target with the colour-font flag: the one place that
// knows D2D is behind it. the rest of the engine asks a face whether it has
// colour glyphs and a text for its picture, and draws that picture with GDI+

// does the installed face carry colour glyphs ( Segoe UI Emoji yes, Segoe UI
// Symbol and the text faces no )? cached per face; false without DirectWrite
HMLIB_API bool hm_emoji_face_is_color( const TCHAR* szFace );

// where the top of an emoji line's picture ( szEmoji at uDevicePx ) goes so its
// glyphs sit on the baseline of szPrimary's text beside it, both drawn from the
// same top: GDI+ and DirectWrite put one face's baseline at the same height (
// measured ), the faces differ in their ascent - ( ascent of the primary face -
// ascent of the emoji face ) in device px, negative = the picture goes up.
// false = DirectWrite cannot tell ( use 0 )
HMLIB_API bool hm_emoji_baseline_dy( const TCHAR* szPrimary, const TCHAR* szEmoji, unsigned int uDevicePx, double& dDy );

// the text in that face at a device font size: its monochrome glyphs in clr with
// cAlpha ( the css colour and its transparency ), its colour glyphs in the font's own colours. straight-
// alpha BGRA ( GDI+ PixelFormat32bppARGB's byte order ), nW x nH, the layout's
// origin at ( 0, 0 ). false = no Direct2D here, or nothing was drawn
HMLIB_API bool hm_emoji_rasterize( const TCHAR* szText, const TCHAR* szFace, unsigned int uDevicePx, COLORREF clr, unsigned char cAlpha,
                                   std::vector< unsigned char >& aryBgra, int nW, int nH );

#endif //__HM_EMOJI_RASTER_H__
