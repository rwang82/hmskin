/***********************************************
// hm_ps_drawtool_i.h
// hm_ps_drawtool_i likes a visitor in visitor pattern. the menber function likes visit interface function of visitor.
***********************************************/
#ifndef __HM_PS_DRAWTOOL_I_H__
#define __HM_PS_DRAWTOOL_I_H__
#include "win\hm_export_defs.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "tchar.h"
#include <vector>

struct hm_uires_text_data;

// the corner radii of a box to paint ( css border-radius ), in css order:
// top-left, top-right, bottom-right, bottom-left. a radius is a LOGICAL px
// length or a percentage of the box's width ( the horizontal radius ) /
// height ( the vertical radius ); whoever draws resolves it against the
// rectangle ( hm_ps_roundrect.h for the GDI+ backends )
struct hm_box_radius {
	double m_dRadius[ 4 ];
	bool m_bPercent[ 4 ];
	hm_box_radius() {
		for ( int i = 0; i < 4; ++i ) {
			m_dRadius[ i ] = 0.0;
			m_bPercent[ i ] = false;
		}
	}
	bool IsRound() const {
		for ( int i = 0; i < 4; ++i ) {
			if ( m_dRadius[ i ] > 0.0 )
				return true;
		}
		return false;
	}
};

// how a css background picture fills its box ( background-size / position /
// repeat ). the lengths are LOGICAL px, or a percentage of the box's width /
// height ( size ) or of the room the tile leaves ( position ); whoever draws
// resolves them. STRETCH = no placement asked for: the picture fills the box
enum HM_BG_SIZE { HM_BG_SIZE_STRETCH = 0, HM_BG_SIZE_AUTO, HM_BG_SIZE_CONTAIN, HM_BG_SIZE_COVER, HM_BG_SIZE_LENGTHS };
enum HM_BG_REPEAT { HM_BG_TILE = 0, HM_BG_TILE_NO, HM_BG_TILE_X, HM_BG_TILE_Y };
// a css border edge's style as the painter needs it ( double / groove ... draw solid )
enum HM_PS_BORDER_STYLE { HM_PS_BORDER_SOLID = 0, HM_PS_BORDER_DASHED, HM_PS_BORDER_DOTTED };
struct hm_bg_fit {
	HM_BG_SIZE m_eSize;
	bool m_bSizePct[ 2 ];      // x / y; else logical px. m_dSize < 0 = auto ( by the picture's proportion )
	double m_dSize[ 2 ];
	bool m_bPosPct[ 2 ];
	double m_dPos[ 2 ];
	HM_BG_REPEAT m_eRepeat;
	hm_bg_fit() : m_eSize( HM_BG_SIZE_STRETCH ), m_eRepeat( HM_BG_TILE ) {
		for ( int i = 0; i < 2; ++i ) {
			m_bSizePct[ i ] = false;
			m_dSize[ i ] = -1.0;
			m_bPosPct[ i ] = true;
			m_dPos[ i ] = 0.0;
		}
	}
	bool IsStretch() const { return m_eSize == HM_BG_SIZE_STRETCH; }
	bool IsSizeAuto( int i ) const { return m_dSize[ i ] < 0.0; }
};

// a css linear gradient for the back ends: the angle in degrees ( 0 = to top,
// clockwise ), the stops' colours as ARGB with their positions in 0..1
struct hm_ps_gradient_stop {
	unsigned int m_uArgb;
	double m_dPos;
	hm_ps_gradient_stop() : m_uArgb( 0 ), m_dPos( 0.0 ) {}
};
struct hm_ps_gradient {
	double m_dAngle;
	std::vector< hm_ps_gradient_stop > m_stops;
	hm_ps_gradient() : m_dAngle( 180.0 ) {}
};

class HMLIB_API hm_ps_drawtool_i {
public:
	hm_ps_drawtool_i(){};
	virtual ~hm_ps_drawtool_i(){};
	
public:
	// hm_rs_rawres_pic
	virtual bool loadRes( hm_rs_rawres_pic* pRawResPic ) = 0;
	virtual bool unloadRes( hm_rs_rawres_pic* pRawResPic ) = 0;
	virtual void draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_pic* pRawResPic, const RECT& rcRawResPart ) = 0;
	// hm_rs_rawres_font
	virtual bool loadRes( hm_rs_rawres_font* pRawResFont ) = 0;
	virtual bool unloadRes( hm_rs_rawres_font* pRawResFont ) = 0;
	// hm_rs_rawres_color
	virtual bool loadRes( hm_rs_rawres_color* pRawResColor ) = 0;
	virtual bool unloadRes( hm_rs_rawres_color* pRawResColor ) = 0;
	virtual bool draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_color* pRawResColor ) = 0;
	//
	virtual bool draw( HDC hDC, const RECT& rcCanvas, hm_uires_text_data* pText, hm_rs_rawres_font* pRawResFont, hm_rs_rawres_color* pRawResColor, bool bMultiLine ) = 0;
	virtual bool calcRect( HDC hDC, RECT& rcCanvas, const TCHAR* szText, hm_rs_rawres_font* pRawResFont, hm_rs_rawres_color* pRawResColor, bool bMultiLine ) = 0;

	// the color and the picture with the box's corner radii: a backend that
	// cannot round draws the plain rectangle
	virtual bool draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_color* pRawResColor, const hm_box_radius& radius ) {
		return draw( hDC, rcCanvas, pRawResColor );
	}
	// a css border: the four edges' widths in device px ( top, right, bottom, left; 0 = none ) in
	// one colour, the corners following the radius; and a css linear gradient filling the box
	virtual bool draw( HDC hDC, const RECT& rcCanvas, const int nWidths[ 4 ], hm_rs_rawres_color* pRawResColor, const hm_box_radius& radius ) { return false; }
	// ... and the edges' styles ( HM_PS_BORDER_STYLE, one per width ): a backend that knows no dashes draws the border as it is
	virtual bool draw( HDC hDC, const RECT& rcCanvas, const int nWidths[ 4 ], const int nStyles[ 4 ], hm_rs_rawres_color* pRawResColor, const hm_box_radius& radius ) {
		return draw( hDC, rcCanvas, nWidths, pRawResColor, radius );
	}
	virtual bool draw( HDC hDC, const RECT& rcCanvas, const hm_ps_gradient& gradient, const hm_box_radius& radius ) { return false; }
	virtual void draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_pic* pRawResPic, const RECT& rcRawResPart, const hm_box_radius& radius ) {
		draw( hDC, rcCanvas, pRawResPic, rcRawResPart );
	}
	

};


#endif //__HM_PS_DRAWTOOL_I_H__