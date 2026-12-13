/***********************************************
// hm_ps_drawtool_i.h
// hm_ps_drawtool_i likes a visitor in visitor pattern. the menber function likes visit interface function of visitor.
***********************************************/
#ifndef __HM_PS_DRAWTOOL_I_H__
#define __HM_PS_DRAWTOOL_I_H__
#include "win\hm_export_defs.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "tchar.h"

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
	virtual void draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_pic* pRawResPic, const RECT& rcRawResPart, const hm_box_radius& radius ) {
		draw( hDC, rcCanvas, pRawResPic, rcRawResPart );
	}
	

};


#endif //__HM_PS_DRAWTOOL_I_H__