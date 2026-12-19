#ifndef __hm_rs_uires_pic_H__
#define __hm_rs_uires_pic_H__
#include "win\resource_system\hm_rs_uires_i.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "win\paint_system\hm_ps_drawtool_i.h"
#include "win\hm_export_defs.h"

class HMLIB_API hm_rs_uires_pic : public hm_rs_uires_i
{
public:
	hm_rs_uires_pic( hm_rawres_pic_factory::obj_id_type idRawRes );
	hm_rs_uires_pic( hm_rawres_pic_factory::obj_id_type idRawRes, const RECT& rcSelect );
	virtual ~hm_rs_uires_pic();

	// interface of hm_rs_uires_i
public:
	virtual void show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool );
	//
	virtual bool loadRawRes( hm_ps_drawtool_i* pDrawTool );
	//
	virtual bool unloadRawRes( hm_ps_drawtool_i* pDrawTool );
	
	// the box's corner radii ( css border-radius ): a picture drawn as one
	// piece is rounded to them
	void setRadius( const hm_box_radius& radius ) { m_radius = radius; }
	const hm_box_radius& getRadius() const { return m_radius; }

	// how the picture fills the box as a css background ( background-size /
	// position / repeat ); unset = stretched to the box ( json skins, an <image> )
	void setBgFit( const hm_bg_fit& fit ) { m_bgfit = fit; }

	// 
public:
	hm_rs_rawres_pic* getRawResPic();

protected:
	bool calcRectLT( const RECT& rcRef, RECT& rcOut );
	bool calcRectLB( const RECT& rcRef, RECT& rcOut );
	bool calcRectRT( const RECT& rcRef, RECT& rcOut );
	bool calcRectRB( const RECT& rcRef, RECT& rcOut );
	bool calcRectT( const RECT& rcRef, RECT& rcOut );
	bool calcRectL( const RECT& rcRef, RECT& rcOut );
	bool calcRectB( const RECT& rcRef, RECT& rcOut );
	bool calcRectR( const RECT& rcRef, RECT& rcOut );
	bool calcRectC( const RECT& rcRef, RECT& rcOut );

private:
	// the picture placed and tiled as hm_bg_fit says over rcCanvas ( device px )
	void _showBackground( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool, hm_rs_rawres_pic* pRawResPic );

public:
	// specify which part of the picture
	RECT m_rcSelect;
	hm_box_radius m_radius;
	// specify which part of ui resource is fixed thickness.
	unsigned int m_ufixL;
	unsigned int m_ufixT;
	unsigned int m_ufixR;
	unsigned int m_ufixB;
	hm_bg_fit m_bgfit;

private:
	hm_rs_rawres_pic* m_pRawResPic;
	hm_rawres_pic_factory::obj_id_type m_idRawRes;
};


#endif //__hm_rs_uires_pic_H__