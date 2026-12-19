nanosvg + nanosvgrast
---------------------
Source:  https://github.com/memononen/nanosvg
Commit:  239e102 (2026-07-09) "Prevent zero size malloc when parsing file (#291)"
License: zlib (see LICENSE.txt)
Status:  unmodified copies of src/nanosvg.h and src/nanosvgrast.h

Used by hmskin/src/win/wcmp/hm_svg_raster.cpp (the only translation unit that
defines NANOSVG_IMPLEMENTATION / NANOSVGRAST_IMPLEMENTATION) to rasterize the
inline SVG icons of a mini-program skin (background-image: url("data:image/svg+xml,...")).
The engine talks to it through hm_svg_raster.h only: svg text + target width / height -> RGBA.
