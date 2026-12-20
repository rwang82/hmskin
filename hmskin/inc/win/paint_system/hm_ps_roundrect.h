#ifndef __HM_PS_ROUNDRECT_H__
#define __HM_PS_ROUNDRECT_H__
#include <windows.h>
#include "win\hm_export_defs.h"
#include "win\paint_system\hm_ps_drawtool_i.h"

// the rounded rectangle of a box as css defines it, for whoever paints or
// clips by it ( hm_ps_drawtool_gdiplus, the keelobj's clip of its children )

// the css radii resolved against rc ( device px ): logical px are scaled,
// percentages taken of the width / the height, and when two adjacent radii
// sum to more than their side every radius shrinks by the one factor
HMLIB_API void hm_ps_round_rect_resolve( const RECT& rc, const hm_box_radius& radius, double dRH[ 4 ], double dRV[ 4 ] );

// the rounded rectangle as a GDI+ path in device px; dInset shrinks the box by
// that much on every edge ( a border's stroke runs on the path inset by half its width )
HMLIB_API void hm_ps_round_rect_path( const RECT& rc, const hm_box_radius& radius, Gdiplus::GraphicsPath& path, double dInset = 0.0 );

// the same as a GDI region, to clip whatever is drawn through the HDC ( a
// region is 1-bit: its edge is not antialiased ). the caller DeleteObject()s
// it; NULL when it could not be built
HMLIB_API HRGN hm_ps_round_rect_rgn( HDC hDC, const RECT& rc, const hm_box_radius& radius );

#endif //__HM_PS_ROUNDRECT_H__
