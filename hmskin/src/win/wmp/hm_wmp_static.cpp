#include "stdafx.h"
#include "win\wmp\hm_wmp_static.h"
#include "win\frame\hm_layout_obj.h"
#include "win\hm_event_defs.h"

hm_wmp_static::hm_wmp_static( hmskin_event_listener_base* pEventListener )
: hm_wmp_display( pEventListener ){
	_createDistrictObjs();
}
//
hm_wmp_static::~hm_wmp_static(){}
//
MSGBIND_BEGIN( hm_wmp_static )
MSGBIND_END()
//
ORDERWNDMSG_BEGIN( hm_wmp_static )
ORDERWNDMSG_END()
//
void hm_wmp_static::_createDistrictObjs() {
	hm_districtobj* pDistrictObj = NULL;

	pDistrictObj = new hm_districtobj();
	_setDistrictObj( EDISTRICTID_STATIC, pDistrictObj );
}
//
void hm_wmp_static::update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue )
{
	switch ( idEvent ) {
		case HM_EVENT_DRAWSELF:
			{
				HEDSPARAM* pHEDSParam = NULL;
				RECT rcCanvas;

				pHEDSParam = (HEDSPARAM*)pEventParam;
				if ( !pHEDSParam->m_pLayoutObjCanvas->mapPosition( pHEDSParam->m_hWndCanvas, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcCanvas ) )
					return;

				_doDrawSkin( pHEDSParam->m_hDCCanvas, rcCanvas );
			}
			break;
		default:
			break;
	}
}
//
void hm_wmp_static::_doDrawSkin( HDC hDC, const RECT& rcCanvas )
{
	// paint ( memory DC of the root composite ) and interaction draws both
	// funnel through the strategy dispatcher ( see hm_wmp_bkgnd ).
	_drawWithStrategy( hDC, rcCanvas );
}

void hm_wmp_static::_render( HDC hDC, const RECT& rcCanvas )
{
	hm_districtobj* pDistrictObj = NULL;

	if ( !_getDistrictObj( EDISTRICTID_STATIC, &pDistrictObj ) )
		return;
	pDistrictObj->show( hDC, rcCanvas, m_pDrawTool );
}

void hm_wmp_static::_getAllDistrictId( district_id_container_type& containerIds ) {
	containerIds.push_back( EDISTRICTID_STATIC );
}
