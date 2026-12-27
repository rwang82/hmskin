#include "stdafx.h"
#include "win\resource_system\hm_rs_uires_border.h"
#include "win\paint_system\hm_ps_drawtool_i.h"

hm_rs_uires_border::hm_rs_uires_border( hm_rs_rawres_color_factory::obj_id_type idRawResColor, const int nWidths[ 4 ], const int nStyles[ 4 ] )
: m_idRawResColor( idRawResColor ) {
	for ( int i = 0; i < 4; ++i ) {
		m_nWidths[ i ] = ( nWidths[ i ] > 0 ) ? nWidths[ i ] : 0;
		m_nStyles[ i ] = ( nStyles && m_nWidths[ i ] > 0 ) ? nStyles[ i ] : 0;
	}
}

hm_rs_uires_border::~hm_rs_uires_border() {
}

void hm_rs_uires_border::show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool ) {
	hm_rs_rawres_color* pRawResColor = getRawResColor();
	if ( !pRawResColor )
		return;
	pDrawTool->draw( hDC, rcCanvas, m_nWidths, m_nStyles, pRawResColor, m_radius );
}

bool hm_rs_uires_border::loadRawRes( hm_ps_drawtool_i* pDrawTool ) {
	if ( !pDrawTool ) return false;
	return pDrawTool->loadRes( getRawResColor() );
}

bool hm_rs_uires_border::unloadRawRes( hm_ps_drawtool_i* pDrawTool ) {
	if ( !pDrawTool ) return false;
	return pDrawTool->unloadRes( getRawResColor() );
}

hm_rs_rawres_color* hm_rs_uires_border::getRawResColor() {
	return RAWCOLORFACTORY_INSTANCE->getObj( m_idRawResColor );
}
