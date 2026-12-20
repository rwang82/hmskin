#include "stdafx.h"
#include "win\resource_system\hm_rs_uires_gradient.h"
#include "win\paint_system\hm_ps_drawtool_i.h"

hm_rs_uires_gradient::hm_rs_uires_gradient( const hm_ps_gradient& gradient, const std::vector< hm_rs_rawres_color_factory::obj_id_type >& idsColor )
: m_gradient( gradient )
, m_idsColor( idsColor ) {
}

hm_rs_uires_gradient::~hm_rs_uires_gradient() {
}

void hm_rs_uires_gradient::show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool ) {
	if ( m_idsColor.size() != m_gradient.m_stops.size() )
		return;
	// the stops' ARGB from the raw colours ( a translucent stop keeps its alpha )
	hm_ps_gradient gradient = m_gradient;
	for ( size_t i = 0; i < m_idsColor.size(); ++i ) {
		hm_rs_rawres_color* pRawResColor = RAWCOLORFACTORY_INSTANCE->getObj( m_idsColor[ i ] );
		if ( !pRawResColor )
			return;
		gradient.m_stops[ i ].m_uArgb = pRawResColor->getGPColor().GetValue();
	}
	pDrawTool->draw( hDC, rcCanvas, gradient, m_radius );
}

bool hm_rs_uires_gradient::loadRawRes( hm_ps_drawtool_i* pDrawTool ) {
	if ( !pDrawTool ) return false;
	for ( size_t i = 0; i < m_idsColor.size(); ++i ) {
		hm_rs_rawres_color* pRawResColor = RAWCOLORFACTORY_INSTANCE->getObj( m_idsColor[ i ] );
		if ( !pRawResColor || !pDrawTool->loadRes( pRawResColor ) )
			return false;
	}
	return true;
}

bool hm_rs_uires_gradient::unloadRawRes( hm_ps_drawtool_i* pDrawTool ) {
	if ( !pDrawTool ) return false;
	for ( size_t i = 0; i < m_idsColor.size(); ++i ) {
		hm_rs_rawres_color* pRawResColor = RAWCOLORFACTORY_INSTANCE->getObj( m_idsColor[ i ] );
		if ( pRawResColor )
			pDrawTool->unloadRes( pRawResColor );
	}
	return true;
}
