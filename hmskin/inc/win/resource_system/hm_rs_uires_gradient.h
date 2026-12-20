#ifndef __HM_RS_UIRES_GRADIENT_H__
#define __HM_RS_UIRES_GRADIENT_H__
#include <vector>
#include "win\hm_export_defs.h"
#include "hm_rs_uires_i.h"
#include "hm_rs_rawres_base.h"
#include "win\paint_system\hm_ps_drawtool_i.h"

// a css linear gradient filling a box ( background-image: linear-gradient(..) ):
// the layer of a page skin's surface drawn over the background colour, under
// the background picture. its stops' colours are raw colours ( booked by the
// loader, referenced here by id )
class HMLIB_API hm_rs_uires_gradient : public hm_rs_uires_i {
public:
	hm_rs_uires_gradient( const hm_ps_gradient& gradient, const std::vector< hm_rs_rawres_color_factory::obj_id_type >& idsColor );
	virtual ~hm_rs_uires_gradient();
	void setRadius( const hm_box_radius& radius ) { m_radius = radius; }
	const hm_ps_gradient& getGradient() const { return m_gradient; }
	// interface of hm_rs_uires_i
public:
	virtual void show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool );
	virtual bool loadRawRes( hm_ps_drawtool_i* pDrawTool );
	virtual bool unloadRawRes( hm_ps_drawtool_i* pDrawTool );
private:
	hm_box_radius m_radius;
	hm_ps_gradient m_gradient;
#pragma warning(push)
#pragma warning(disable:4251)
	std::vector< hm_rs_rawres_color_factory::obj_id_type > m_idsColor;
#pragma warning(pop)
};
#endif //__HM_RS_UIRES_GRADIENT_H__
