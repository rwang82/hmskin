#include "stdafx.h"
#include "win\wmp\hm_wmp_button.h"
#include "win\frame\hm_debug_utils.h"
#include "win\frame\hm_layout_obj.h"
#include "win\frame\hm_coordinate_system_hwnd.h"
#include "win\hm_layoutobj_defs.h"
#include "win\hm_event_defs.h"
#include "hmskin_event_defs.h"
#include <assert.h>
//
hm_wmp_button::hm_wmp_button( hmskin_event_listener_base* pEventListener )
: hm_wmp_display( pEventListener )
, m_uBtnStateFlags( 0 )
, m_nBufDrawState( -1 ){
	_createDistrictObjs();
}
//
hm_wmp_button::~hm_wmp_button(){}
//
MSGBIND_BEGIN( hm_wmp_button )
	MSGBIND( WM_LBUTTONDOWN, _OnLButtonDown )
	MSGBIND( WM_LBUTTONDBLCLK, _OnLButtonDblClk )
	MSGBIND( WM_LBUTTONUP, _OnLButtonUp )
	MSGBIND( WM_MOUSELEAVE, _OnMouseLeave )
	MSGBIND( WM_SETTEXT, _OnSetText )
	MSGBIND( WM_RBUTTONDOWN, _OnRButtonDown )
	MSGBIND( WM_RBUTTONUP, _OnRButtonUp )
	MSGBIND( WM_MOUSEMOVE, _OnMouseMove )
	MSGBIND( WM_GETTEXT, _OnGetText )
MSGBIND_END()
//
ORDERWNDMSG_BEGIN( hm_wmp_button )
	ORDERWNDMSG( WM_LBUTTONDOWN )
	ORDERWNDMSG( WM_LBUTTONDBLCLK )
	ORDERWNDMSG( WM_LBUTTONUP )
	ORDERWNDMSG( WM_RBUTTONDOWN )
	ORDERWNDMSG( WM_RBUTTONUP )
	ORDERWNDMSG( WM_MOUSEMOVE )
	ORDERWNDMSG( WM_MOUSELEAVE )
	ORDERWNDMSG( WM_SETTEXT )
	ORDERWNDMSG( WM_GETTEXT )
ORDERWNDMSG_END()
//
void hm_wmp_button::_createDistrictObjs() {
	hm_districtobj* pDistrictObj = NULL;
	
	pDistrictObj = new hm_districtobj();
	_setDistrictObj( EDISTRICTID_BK_NOR, pDistrictObj );
	pDistrictObj = new hm_districtobj();
	_setDistrictObj( EDISTRICTID_BK_HOV, pDistrictObj );
	pDistrictObj = new hm_districtobj();
	_setDistrictObj( EDISTRICTID_BK_PRE, pDistrictObj );
	pDistrictObj = new hm_districtobj();
	_setDistrictObj( EDISTRICTID_BK_DIS, pDistrictObj );
}
//
void hm_wmp_button::update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue )
{
	switch ( idEvent ) {
		case HM_EVENT_DRAWSELF:
			{
				HEDSPARAM* pHEDSParam = NULL;
				RECT rcCanvas;
			
				pHEDSParam = (HEDSPARAM*)pEventParam;	
				if ( !pHEDSParam->m_pLayoutObjCanvas->mapPosition( pHEDSParam->m_hWndCanvas, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcCanvas ) )
					return;
				
				_doDrawSkin( pHEDSParam->m_hDCCanvas, rcCanvas, _getCurState() );
			}
			break;
		default:
			break;
	}
}
//
void hm_wmp_button::_OnLButtonDown( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	POINT ptClient;
	RECT rcKeelObj;
	hm_layout_obj* pLayoutObj = NULL;
	
	// get rcKeelObj.
	pLayoutObj = pKeelObj->getLayoutObj();
	if ( !pLayoutObj ) return;
	pLayoutObj->mapPosition( pWP->hwnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcKeelObj );
	// get ptClient.
	ptClient.x = LOWORD( pWP->lParam );
	ptClient.y = HIWORD( pWP->lParam );
	//
	if ( !::PtInRect( &rcKeelObj, ptClient ) )
		return;
	//
	pParamWndProc->m_flagEatMsg = EATMSGFLAG_DISABLE_OLD_WNDPROC | EATMSGFLAG_DISABLE_OTHER_MSGSINK | EATMSGFLAG_DISABLE_OTHER_MSGOBSRV;
	pParamWndProc->m_bValidRes = true;
	pParamWndProc->m_lResult = 0;
	//
	if ( m_uBtnStateFlags & BTN_FLAG_DISABLE )
		return;   // nothing to press: no state, no direct redraw ( it would flicker )
	//
	m_uBtnStateFlags |= BTN_FLAG_LBTNDOWN;
	//
	if ( ::GetCapture() != pWP->hwnd )
		::SetCapture( pWP->hwnd );
	//
	_drawSkin( pWP->hwnd, rcKeelObj, _getCurState() );
}
//
void hm_wmp_button::_OnLButtonDblClk( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	POINT ptClient;
	RECT rcKeelObj;
	hm_layout_obj* pLayoutObj = NULL;
	
	// get rcKeelObj.
	pLayoutObj = pKeelObj->getLayoutObj();
	if ( !pLayoutObj ) return;
	pLayoutObj->mapPosition( pWP->hwnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcKeelObj );
	// get ptClient.
	ptClient.x = LOWORD( pWP->lParam );
	ptClient.y = HIWORD( pWP->lParam );
	//
	if ( !::PtInRect( &rcKeelObj, ptClient ) )
		return;
	//
	pParamWndProc->m_flagEatMsg = EATMSGFLAG_DISABLE_OLD_WNDPROC | EATMSGFLAG_DISABLE_OTHER_MSGSINK | EATMSGFLAG_DISABLE_OTHER_MSGOBSRV;
	pParamWndProc->m_bValidRes = true;
	pParamWndProc->m_lResult = 0;
	//
	if ( m_uBtnStateFlags & BTN_FLAG_DISABLE )
		return;   // nothing to press: no state, no direct redraw ( it would flicker )
	//
	m_uBtnStateFlags |= BTN_FLAG_LBTNDOWN;
	//
	if ( ::GetCapture() != pWP->hwnd )
		::SetCapture( pWP->hwnd );
	//
	_drawSkin( pWP->hwnd, rcKeelObj, _getCurState() );
}
//
void hm_wmp_button::_OnLButtonUp( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	POINT ptClient;
	RECT rcKeelObj;
	hm_layout_obj* pLayoutObj = NULL;
	BOOL bLBtnDownOld;
	
	// get rcKeelObj.
	pLayoutObj = pKeelObj->getLayoutObj();
	if ( !pLayoutObj ) return;
	pLayoutObj->mapPosition( pWP->hwnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcKeelObj );
	// get ptClient.
	ptClient.x = LOWORD( pWP->lParam );
	ptClient.y = HIWORD( pWP->lParam );
	//
	if ( m_uBtnStateFlags & BTN_FLAG_DISABLE )
		return;   // never pressed: nothing to restore, no direct redraw ( it would flicker )
	//
	bLBtnDownOld = m_uBtnStateFlags & BTN_FLAG_LBTNDOWN;
	if ( bLBtnDownOld ) {
		::ReleaseCapture();
	}
	m_uBtnStateFlags &= ~BTN_FLAG_LBTNDOWN;
	//
	if ( ::PtInRect( &rcKeelObj, ptClient ) ) {
		// a skin's button is hovered once released; a page's has no hover look ( WeChat's
		// hover-class shows while pressed only ): back to its own state
		_drawSkin( pWP->hwnd, rcKeelObj, ( m_uBtnStateFlags & BTN_FLAG_DISABLE ) ? BTN_STATE_DISABLE : BTN_STATE_HOVER );
		// eat message
		pParamWndProc->m_flagEatMsg = EATMSGFLAG_DISABLE_OLD_WNDPROC; // | EATMSGFLAG_DISABLE_OTHER_MSGSINK | EATMSGFLAG_DISABLE_OTHER_MSGOBSRV;
		pParamWndProc->m_bValidRes = true;
		pParamWndProc->m_lResult = 0;
	} else if ( bLBtnDownOld ) {
		// released off the button: the pointer is not over it either, whatever the
		// hover tracking still says ( the window's WM_MOUSELEAVE only comes when it
		// leaves the whole window ) - the normal look, and the state says so
		m_uBtnStateFlags &= ~BTN_FLAG_TRACEMOUSELEAVE;
		_drawSkin( pWP->hwnd, rcKeelObj, BTN_STATE_NORMAL );
	}

	// a skinned window's control reports the click ( the legacy event and
	// BN_CLICKED to the parent ); a page's button stays silent - the page
	// controller reports the tap ( bindtap ). never out of a disabled button
	if ( m_eManifest == HM_WMP_MANIFEST_JSON && bLBtnDownOld && ::PtInRect( &rcKeelObj, ptClient )
	     && !( m_uBtnStateFlags & BTN_FLAG_DISABLE ) ) {
		//
		if ( m_pEventListener ) {
			m_pEventListener->onHKSkinEvent( HMSKIN_EVENT_BTN_CLICK, (void*)pKeelObj, ( void* )0 );
		}
		////notify parent
		WPARAM wParam = MAKEWPARAM( GetDlgCtrlID( pWP->hwnd ), BN_CLICKED );
		LPARAM lParam = (LPARAM)pWP->hwnd;
		::SendMessage( ::GetParent( pWP->hwnd ), WM_COMMAND, wParam, lParam );
	}

}
//
void hm_wmp_button::_OnMouseMove( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	POINT ptClient;
	RECT rcKeelObj;
	hm_layout_obj* pLayoutObj = NULL;
	BOOL bMouse1stIn;
	
	// get rcKeelObj.
	pLayoutObj = pKeelObj->getLayoutObj();
	if ( !pLayoutObj ) return;
	pLayoutObj->mapPosition( pWP->hwnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcKeelObj );
	// get ptClient.
	ptClient.x = LOWORD( pWP->lParam );
	ptClient.y = HIWORD( pWP->lParam );

	if ( m_uBtnStateFlags & BTN_FLAG_DISABLE )
		return;   // the look cannot change: no tracking, no direct redraw ( it would flicker )

	if ( !::PtInRect( &rcKeelObj, ptClient ) ) {
		if ( m_uBtnStateFlags & BTN_FLAG_TRACEMOUSELEAVE ) {
			// leave event.
			m_uBtnStateFlags &= ~BTN_FLAG_TRACEMOUSELEAVE;
			//
			_drawSkin( pWP->hwnd, rcKeelObj, BTN_STATE_NORMAL );
		}

		return;
	}
	//
	bMouse1stIn = !( m_uBtnStateFlags & BTN_FLAG_TRACEMOUSELEAVE );
	if ( bMouse1stIn ) {
		TRACKMOUSEEVENT tme;

		tme.cbSize = sizeof( TRACKMOUSEEVENT );
		tme.dwFlags = TME_LEAVE;
		tme.dwHoverTime = HOVER_DEFAULT;
		tme.hwndTrack = pWP->hwnd;

		::TrackMouseEvent( &tme );

		m_uBtnStateFlags |= BTN_FLAG_TRACEMOUSELEAVE;
	}

	if ( pWP->wParam == MK_LBUTTON ) {
		int a = 0;
	} else {
		if ( bMouse1stIn ) {
			_drawSkin( pWP->hwnd, rcKeelObj, _getCurState() );   // the current state: disabled stays disabled
		}
	}
}
//
void hm_wmp_button::_OnMouseLeave( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	hm_layout_obj* pLayoutObj = NULL;
	RECT rcKeelObj;

	// get rcKeelObj.
	pLayoutObj = pKeelObj->getLayoutObj();
	if ( !pLayoutObj ) return;
	pLayoutObj->mapPosition( pWP->hwnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcKeelObj );
	//cancel track mouse leave message
	if ( !(m_uBtnStateFlags & BTN_FLAG_TRACEMOUSELEAVE) )
		return;
	m_uBtnStateFlags &= ~BTN_FLAG_TRACEMOUSELEAVE;
	//
	if ( m_uBtnStateFlags & BTN_FLAG_LBTNDOWN ) {
		::ReleaseCapture();
		m_uBtnStateFlags &= ~BTN_FLAG_LBTNDOWN;
	}
	//
	_drawSkin( pWP->hwnd, rcKeelObj, BTN_STATE_NORMAL );
}
//
void hm_wmp_button::_OnSetText( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{}
//
void hm_wmp_button::_OnGetText( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{}
//
#include "win\paint_system\hm_ps_drawtool_gdiplus.h"
#include "win\paint_system\hm_ps_drawtool_gdi.h"
void hm_wmp_button::_doDrawSkin( HDC hDC, const RECT& rcCanvas, ENUMBTNSTATE eBtnState )
{
	// state switch = cache miss by definition: the pixel cache holds ONE
	// composed state frame, so rearm it and remember which state it will
	// hold. with BUF_NONE ( default ) this is just bookkeeping - the
	// render below draws direct as before.
	if ( (int)eBtnState != m_nBufDrawState ) {
		invalidateBuffer();
		m_nBufDrawState = (int)eBtnState;
	}
	_drawWithStrategy( hDC, rcCanvas );
}

void hm_wmp_button::_drawSkin( HWND hWnd, const RECT& rcKeelObj, ENUMBTNSTATE eBtnState )
{
	if ( m_eManifest == HM_WMP_MANIFEST_WCMP ) {
		// a page paints in document order and something may lie over the button
		// ( the fixed tab bar over the logout button, seen in the preview ): its rect
		// is repainted through the tree, never straight onto the window
		if ( (int)eBtnState != m_nBufDrawState ) {
			invalidateBuffer();
			m_nBufDrawState = (int)eBtnState;
		}
		::InvalidateRect( hWnd, &rcKeelObj, FALSE );
		return;
	}
	HDC hDC = ::GetDC( hWnd );
	_doDrawSkin( hDC, rcKeelObj, eBtnState );
	::ReleaseDC( hWnd, hDC );
}


void hm_wmp_button::_render( HDC hDC, const RECT& rcCanvas )
{
	// draws the state district chosen by the last _doDrawSkin call
	switch ( (ENUMBTNSTATE)m_nBufDrawState ) {
	case BTN_STATE_NORMAL:
		{
			hm_districtobj* pDistrictObj = NULL;

			if ( !_getDistrictObj( EDISTRICTID_BK_NOR, &pDistrictObj ) )
				return;
			pDistrictObj->show( hDC, rcCanvas, m_pDrawTool );
		}
		break;
	case BTN_STATE_HOVER:
		{
			hm_districtobj* pDistrictObj = NULL;

			if ( !_getDistrictObj( EDISTRICTID_BK_HOV, &pDistrictObj ) )
				return;
			pDistrictObj->show( hDC, rcCanvas, m_pDrawTool );
		}
		break;
	case BTN_STATE_PRESS:
		{
			hm_districtobj* pDistrictObj = NULL;

			if ( !_getDistrictObj( EDISTRICTID_BK_PRE, &pDistrictObj ) )
				return;
			pDistrictObj->show( hDC, rcCanvas, m_pDrawTool );
		}
		break;
	case BTN_STATE_DISABLE:
		{
			hm_districtobj* pDistrictObj = NULL;

			if ( !_getDistrictObj( EDISTRICTID_BK_DIS, &pDistrictObj ) )
				return;
			pDistrictObj->show( hDC, rcCanvas, m_pDrawTool );
		}
		break;
	default:
		break;
	}
}
//
void hm_wmp_button::leaveHover( HWND hWnd, const RECT& rcKeelObj ) {
	if ( !( m_uBtnStateFlags & BTN_FLAG_TRACEMOUSELEAVE ) || ( m_uBtnStateFlags & BTN_FLAG_LBTNDOWN ) )
		return;
	m_uBtnStateFlags &= ~BTN_FLAG_TRACEMOUSELEAVE;
	_drawSkin( hWnd, rcKeelObj, BTN_STATE_NORMAL );
}
//
void hm_wmp_button::setDisabled( BOOL bDisabled ) {
	if ( bDisabled ) {
		// a press or a hover in flight ends here: no leave will clear it
		if ( m_uBtnStateFlags & BTN_FLAG_LBTNDOWN )
			::ReleaseCapture();
		m_uBtnStateFlags &= ~( BTN_FLAG_LBTNDOWN | BTN_FLAG_TRACEMOUSELEAVE );
		m_uBtnStateFlags |= BTN_FLAG_DISABLE;
	} else {
		m_uBtnStateFlags &= ~BTN_FLAG_DISABLE;
	}
}
//
hm_wmp_button::ENUMBTNSTATE hm_wmp_button::_getCurState() {
	if ( m_uBtnStateFlags & BTN_FLAG_DISABLE ) {
		return BTN_STATE_DISABLE;
	} else if ( m_uBtnStateFlags & BTN_FLAG_LBTNDOWN ) {
		return BTN_STATE_PRESS;
	} else if ( m_uBtnStateFlags & BTN_FLAG_TRACEMOUSELEAVE ) {
		return BTN_STATE_HOVER;
	} else {
		return BTN_STATE_NORMAL;
	}
}
//
void hm_wmp_button::_OnRButtonDown( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc ) {
	POINT ptClient;
	RECT rcKeelObj;
	hm_layout_obj* pLayoutObj = NULL;
	
	// get rcKeelObj.
	pLayoutObj = pKeelObj->getLayoutObj();
	if ( !pLayoutObj ) return;
	pLayoutObj->mapPosition( pWP->hwnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcKeelObj );
	// get ptClient.
	ptClient.x = LOWORD( pWP->lParam );
	ptClient.y = HIWORD( pWP->lParam );
	//
	if ( !::PtInRect( &rcKeelObj, ptClient ) )
		return;
	// eat message
	pParamWndProc->m_flagEatMsg = EATMSGFLAG_DISABLE_OLD_WNDPROC | EATMSGFLAG_DISABLE_OTHER_MSGSINK | EATMSGFLAG_DISABLE_OTHER_MSGOBSRV;
	pParamWndProc->m_bValidRes = true;
	pParamWndProc->m_lResult = 0;

}
//
void hm_wmp_button::_OnRButtonUp( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc ) {
	POINT ptClient;
	RECT rcKeelObj;
	hm_layout_obj* pLayoutObj = NULL;
	
	// get rcKeelObj.
	pLayoutObj = pKeelObj->getLayoutObj();
	if ( !pLayoutObj ) return;
	pLayoutObj->mapPosition( pWP->hwnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rcKeelObj );
	// get ptClient.
	ptClient.x = LOWORD( pWP->lParam );
	ptClient.y = HIWORD( pWP->lParam );
	//
	if ( !::PtInRect( &rcKeelObj, ptClient ) )
		return;
	// eat message
	pParamWndProc->m_flagEatMsg = EATMSGFLAG_DISABLE_OLD_WNDPROC | EATMSGFLAG_DISABLE_OTHER_MSGSINK | EATMSGFLAG_DISABLE_OTHER_MSGOBSRV;
	pParamWndProc->m_bValidRes = true;
	pParamWndProc->m_lResult = 0;
}

void hm_wmp_button::_getAllDistrictId( district_id_container_type& containerIds ) {
	containerIds.push_back( EDISTRICTID_BK_NOR );
	containerIds.push_back( EDISTRICTID_BK_HOV );
	containerIds.push_back( EDISTRICTID_BK_PRE );
	containerIds.push_back( EDISTRICTID_BK_DIS );
}