#ifndef __HM_SVG_RASTER_H__
#define __HM_SVG_RASTER_H__
#include "win\hm_export_defs.h"

// svg text -> rgba: the one place that knows the rasterizer ( nanosvg, in
// dependence/nanosvg ). the rest of the engine only holds the parse handle
// and asks for a picture of a given size

// NULL = not an svg the rasterizer understands
HMLIB_API void* hm_svg_parse( const char* szSvgUtf8 );
HMLIB_API void hm_svg_free( void* pSvg );

// the <svg> element's own size in px: its width / height, else its viewBox.
// bExplicitSize: width or height was written as an absolute length - without
// that css gives the picture no intrinsic size, only its proportion (
// background-size: auto then means contain; measured in the devtools )
HMLIB_API bool hm_svg_intrinsic_size( void* pSvg, double& dW, double& dH, bool& bExplicitSize );

// the picture fitted into uW x uH px ( in proportion, centred ): straight-
// alpha rgba, uW * uH * 4 bytes, the whole buffer rewritten
HMLIB_API bool hm_svg_rasterize( void* pSvg, unsigned int uW, unsigned int uH, unsigned char* rgba );

#endif //__HM_SVG_RASTER_H__
