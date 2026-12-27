#ifndef __HM_RS_UIRES_BORDER_H__
#define __HM_RS_UIRES_BORDER_H__
#include "win\hm_export_defs.h"
#include "hm_rs_uires_i.h"
#include "hm_rs_rawres_base.h"
#include "win\paint_system\hm_ps_drawtool_i.h"

// a css border drawn around a box: the four edges' widths in device px ( top,
// right, bottom, left; 0 = none ) in one colour, the corners following the
// radius. it is its own layer of a page skin's surface - drawn over the
// background and the pictures, under the text
class HMLIB_API hm_rs_uires_border : public hm_rs_uires_i {
public:
	hm_rs_uires_border( hm_rs_rawres_color_factory::obj_id_type idRawResColor, const int nWidths[ 4 ], const int nStyles[ 4 ] = NULL );
	virtual ~hm_rs_uires_border();
	void setRadius( const hm_box_radius& radius ) { m_radius = radius; }
	const int* getWidths() const { return m_nWidths; }
	// interface of hm_rs_uires_i
public:
	virtual void show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool );
	virtual bool loadRawRes( hm_ps_drawtool_i* pDrawTool );
	virtual bool unloadRawRes( hm_ps_drawtool_i* pDrawTool );
private:
	hm_rs_rawres_color* getRawResColor();
private:
	hm_box_radius m_radius;
	int m_nWidths[ 4 ];
	int m_nStyles[ 4 ];    // HM_PS_BORDER_STYLE per edge ( all solid: NULL )
	hm_rs_rawres_color_factory::obj_id_type m_idRawResColor;
};
#endif //__HM_RS_UIRES_BORDER_H__
