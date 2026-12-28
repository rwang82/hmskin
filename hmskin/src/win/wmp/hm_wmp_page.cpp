#include "stdafx.h"
#include "win\wmp\hm_wmp_page.h"
#include "win\wmp\hm_wmp_display.h"
#include "win\wmp\hm_wmp_button.h"
#include "win\resource_system\hm_rs_uires_text.h"
#include "win\hm_wndmsg_defs.h"
#include "hmskin.h"   // hm_layout_scale
#include "win\loader\hm_wcmp_ids.h"
#include "win\loader\hm_wcmp_runtime.h"
#include "win\loader\hm_wcmp_program.h"
#include <algorithm>
#include "win\wcmp\hm_wcmp_doc.h"
#include "win\wcmp\hm_wxss_expr.h"
#include "win\frame\hm_coordinate_system_hwnd.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\frame\hm_uiroot.h"
#include <math.h>
#include "win\frame\hm_keel_obj.h"
#include "win\frame\hm_layout_obj.h"
//
// one wheel notch, logical px: Chromium's step, so the one of WeChat's
// desktop WebView ( not measurable through the devtools - adjust by feel )
static const double s_dblWheelStep = 100.0;
// WeChat fires scrolltolower / scrolltoupper at most this often per scroll-view
static const DWORD s_dwThresholdTick = 200;
// a press inside a scroll-view drags it once the pointer moved this far ( logical
// px; WeChat's tap cancels past 10px - measured in step 3-3 ), and lets go with a
// fling: the speed of the drag's last 100ms decays exponentially, 16ms a step. a
// feel, not measured - the automation cannot drag a list
static const double s_dblDragSlop = 10.0;
static const DWORD s_dwSampleSpan = 100;
static const UINT_PTR s_uTimerFling = 0x4C46;   // not the preview host's 1 ( its auto-close )
static const UINT s_uFlingIntervalMs = 16;
static const double s_dblFlingTauMs = 400.0;     // v( t ) = v0 * e^( -t / tau ): the way = v0 * tau
static const double s_dblFlingMaxSpeed = 3.0;    // logical px per ms
static const double s_dblFlingMinSpeed = 0.02;

// what the host gets, owned here until the posted message was handled: a
// page event ( hm_page_event pointing into these texts ) or the input
// notification ( hm_page_input, HMSKIN_EVENT_PAGE_INPUT )
struct hm_page_event_data : public hm_page_event {
	std::basic_string< TCHAR > m_strType, m_strHandler, m_strDataset, m_strDetail;
	std::basic_string< TCHAR > m_strValue, m_strPlaceholder, m_strInputType, m_strConfirmType;
	hm_page_input m_input;
	bool m_bInput;   // this one is the input notification
	hm_page_event_data()
	: m_bInput( false ) {
		memset( &m_input, 0, sizeof( m_input ) );
		m_input.m_nMaxLength = -1;
		m_szType = m_szHandler = m_szDataset = m_szDetail = NULL;
	}
	void _SyncPage() {
		m_szType = m_strType.c_str();
		m_szHandler = m_strHandler.c_str();
		m_szDataset = m_strDataset.c_str();
		m_szDetail = m_strDetail.empty() ? NULL : m_strDetail.c_str();
	}
	void _SyncInput() {
		m_input.m_szType = m_strType.c_str();
		m_input.m_szValue = m_strValue.c_str();
		m_input.m_szPlaceholder = m_strPlaceholder.c_str();
		m_input.m_szDataset = m_strDataset.c_str();
		m_input.m_szInputType = m_strInputType.c_str();
		m_input.m_szConfirmType = m_strConfirmType.c_str();
	}
};

// a handler's name that can name a method: WeChat looks the name up as it is
// written, so one with a space in it names nothing
static bool _IsMethodName( const hm_wxss_string& strName ) {
	for ( size_t i = 0; i < strName.size(); ++i ) {
		const TCHAR ch = strName[ i ];
		if ( ch == _T( ' ' ) || ch == _T( '\t' ) || ch == _T( '\r' ) || ch == _T( '\n' ) )
			return false;
	}
	return !strName.empty();
}

// an <input>'s value as its event carries it: what the user typed, else the bound value
static const hm_wxss_string& _InputValue( const hm_css_node* pInput ) {
	return pInput->m_bTyped ? pInput->m_strTypedValue : pInput->m_strBoundValue;
}

// the detail of an input's event: { "value": .. } and what else it carries
// ( measured in WeChat's devtools: the keyboard's height is 0 on a desktop )
static hm_wxss_string _InputDetail( const hm_css_node* pInput, bool bCursor, bool bHeight ) {
	hm_js_value v;
	v.SetObject();
	hm_js_value* pValue = v.ObjectSet( _T( "value" ) );
	pValue->SetString( _InputValue( pInput ) );
	if ( bCursor )
		v.ObjectSet( _T( "cursor" ) )->SetNumber( (double)pValue->ToString().size() );
	if ( bHeight )
		v.ObjectSet( _T( "height" ) )->SetNumber( 0.0 );
	return hm_js_to_json( v );
}

// the element under the pointer decides who else may react to the message: one
// hidden by a scroll-view, or one outside every <button> ( the page control
// whose look follows the mouse ), lets no control react - a button under the
// fixed tab bar would otherwise light up through the bar ( seen in the
// preview: the pointer over the bar reached the logout button ). the release
// keeps the old rule: a press in flight must hear it wherever it ends
static void _CutIfScrolledOut( hm_css_node* pTarget, hm_css_node* pUnclipped, msg_sink_i::WNDPROCPARAM* pParamWndProc ) {
	if ( pUnclipped && pUnclipped != pTarget && pParamWndProc )
		pParamWndProc->m_flagEatMsg |= EATMSGFLAG_DISABLE_OTHER_MSGOBSRV;
}

static void _CutIfNoControl( hm_css_node* pTarget, hm_css_node* pUnclipped, msg_sink_i::WNDPROCPARAM* pParamWndProc ) {
	bool bButton = false;
	for ( hm_css_node* p = pTarget; p && !bButton; p = p->m_pParent )
		bButton = ( p->m_strTag == _T( "button" ) );
	if ( pParamWndProc && !bButton )
		pParamWndProc->m_flagEatMsg |= EATMSGFLAG_DISABLE_OTHER_MSGOBSRV;
	_CutIfScrolledOut( pTarget, pUnclipped, pParamWndProc );
}

static POINT _ClientPoint( CWPSTRUCT* pWP ) {
	POINT pt = { (int)(short)LOWORD( pWP->lParam ), (int)(short)HIWORD( pWP->lParam ) };   // signed: a captured drag moves outside the window
	return pt;
}

hm_wmp_page::hm_wmp_page( hm_uiroot* pUIRoot, hmskin_event_listener_base* pEventListener, unsigned int uPageIndex )
: hm_wndmsgprocessor_i( pEventListener )
, m_uDragView( 0 )
, m_bDragging( false )
, m_uFlingView( 0 )
, m_dFlingSpeed( 0.0 )
, m_dwFlingTick( 0 )
, m_uPressed( 0 )
, m_uFocusedInput( 0 )
, m_uHoverButton( 0 )
, m_pUIRoot( pUIRoot )
, m_uPageIndex( uPageIndex )
, m_bRenderPending( false )
, m_hWndRenderPending( NULL )
 {}
//
hm_wmp_page::~hm_wmp_page() {
	_StopFling();
	for ( size_t i = 0; i < m_containerPending.size(); ++i )
		delete ( hm_page_event_data* )m_containerPending[ i ];
	m_containerPending.clear();
}
//
MSGBIND_BEGIN( hm_wmp_page )
	MSGBIND( HMWM_PAGE_RENDER, _OnPageRender )
	MSGBIND( HMWM_PAGE_EVENT, _OnPageEvent )
	MSGBIND( WM_LBUTTONDOWN, _OnLButtonDown )
	MSGBIND( WM_LBUTTONUP, _OnLButtonUp )
	MSGBIND( WM_MOUSEMOVE, _OnMouseMove )
	MSGBIND( WM_MOUSEWHEEL, _OnMouseWheel )
	MSGBIND( WM_TIMER, _OnTimer )
	MSGBIND( WM_CAPTURECHANGED, _OnCaptureChanged )
	MSGBIND( WM_SIZE, _OnSize )
	MSGBIND( WM_WINDOWPOSCHANGED, _OnWindowPosChanged )
MSGBIND_END()
//
ORDERWNDMSG_BEGIN( hm_wmp_page )
	ORDERWNDMSG( HMWM_PAGE_RENDER )
	ORDERWNDMSG( HMWM_PAGE_EVENT )
	ORDERWNDMSG( WM_LBUTTONDOWN )
	ORDERWNDMSG( WM_LBUTTONUP )
	ORDERWNDMSG( WM_MOUSEMOVE )
	ORDERWNDMSG( WM_MOUSEWHEEL )
	ORDERWNDMSG( WM_TIMER )
	ORDERWNDMSG( WM_CAPTURECHANGED )
	ORDERWNDMSG( WM_SIZE )
	ORDERWNDMSG( WM_WINDOWPOSCHANGED )
ORDERWNDMSG_END()
//
HWND hm_wmp_page::_PageWnd() {
	coordinate_system_hwnd* pCoordSys = ( m_pUIRoot && m_pUIRoot->m_pCoordSysFactory )
	                                     ? m_pUIRoot->m_pCoordSysFactory->getObj( HM_WCMP_CSID ) : NULL;
	return pCoordSys ? pCoordSys->getHWnd() : NULL;
}
//
hm_css_node* hm_wmp_page::_Node( unsigned int uId ) {
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder_at( m_pUIRoot, m_uPageIndex );
	return ( uId && pDecoder && pDecoder->m_pDoc ) ? pDecoder->m_pDoc->findNode( uId ) : NULL;
}

// the page goes behind another one: nothing of it is in flight any more
void hm_wmp_page::deactivate() {
	_StopFling();
	if ( ::GetCapture() == _PageWnd() )
		::ReleaseCapture();
	m_bDragging = false;
	m_uDragView = 0;
	m_uPressed = 0;
	m_uHoverButton = 0;
	m_aryDragSamples.clear();
	// only the page in front may hold the focus: the blur posts like any event of the page
	// and is delivered with the window's next dispatch ( _OnPageEvent: a page behind's
	// chain sees no window message, the page in front delivers its post for it )
	_SetFocus( NULL );
	m_bRenderPending = false;
}

//
void hm_wmp_page::_OnPageRender( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	if ( (unsigned int)pWP->wParam != m_uPageIndex )
		return;   // another page's request: every controller sees the message, its page answers
	m_bRenderPending = false;
	hm_wcmp_render_at( m_pUIRoot, m_uPageIndex );
	// the focused input may have left the tree, be hidden or disabled meanwhile
	hm_css_node* pInput = _Node( m_uFocusedInput );
	if ( pInput && ( !hm_wcmp_node_shown( pInput ) || pInput->m_bDisabled ) )
		pInput = NULL;
	if ( !pInput && m_uFocusedInput )
		_SetFocus( NULL );
	// the scroll-view numbers that left the tree take their throttle times with them
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder_at( m_pUIRoot, m_uPageIndex );
	hm_wcmp_doc* pDoc = pDecoder ? pDecoder->m_pDoc : NULL;
	if ( pDoc ) {
		std::map< unsigned int, DWORD >::iterator it = m_mapLowerTick.begin();
		while ( it != m_mapLowerTick.end() ) {
			if ( pDoc->isNodeId( it->first ) )
				++it;
			else
				it = m_mapLowerTick.erase( it );
		}
		it = m_mapUpperTick.begin();
		while ( it != m_mapUpperTick.end() ) {
			if ( pDoc->isNodeId( it->first ) )
				++it;
			else
				it = m_mapUpperTick.erase( it );
		}
	}
	if ( m_uFlingView && !_Node( m_uFlingView ) )
		_StopFling();
	if ( m_uDragView && !_Node( m_uDragView ) ) {
		m_uDragView = 0;
		m_bDragging = false;
	}
}
//
void hm_wmp_page::_Deliver( void* pEventData ) {
	hm_page_event_data* pEvent = ( hm_page_event_data* )pEventData;
	HWND hWnd = _PageWnd();
	if ( hWnd ) {
		m_containerPending.push_back( pEvent );
		if ( !::PostMessage( hWnd, HMWM_PAGE_EVENT, 0, (LPARAM)pEvent ) ) {
			m_containerPending.pop_back();
			delete pEvent;
		}
		return;
	}
	// no page window: nothing is being dispatched, the host is told right away
	if ( m_pEventListener )
		m_pEventListener->onHKSkinEvent( pEvent->m_bInput ? HMSKIN_EVENT_PAGE_INPUT : HMSKIN_EVENT_PAGE_EVENT,
		                                 pEvent->m_bInput ? (void*)&pEvent->m_input : (void*)pEvent, NULL );
	delete pEvent;
}
//
void hm_wmp_page::_OnPageEvent( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	// the message is the window's: the event may be this page's post, or a page behind's ( the tab
	// bar's tap posts switchTab, then the blur; the host switches the page inside the first, and
	// a hidden keel object's chain takes no window message ) - delivered by whoever gets the
	// message, out of the container that holds it
	hm_page_event_data* pEvent = ( hm_page_event_data* )pWP->lParam;
	hm_wmp_page* pOwner = _OwnerOf( pEvent );
	if ( !pOwner )
		return;   // nobody's post: told already ( a stale message ), or never posted by a page
	std::vector< void* >& pending = pOwner->m_containerPending;
	pending.erase( std::find( pending.begin(), pending.end(), ( void* )pEvent ) );
	if ( pOwner->m_pEventListener )
		pOwner->m_pEventListener->onHKSkinEvent( pEvent->m_bInput ? HMSKIN_EVENT_PAGE_INPUT : HMSKIN_EVENT_PAGE_EVENT,
		                                 pEvent->m_bInput ? (void*)&pEvent->m_input : (void*)pEvent, NULL );
	delete pEvent;
}
//
// the page controller whose post holds the event: this one, else the program's other pages'
hm_wmp_page* hm_wmp_page::_OwnerOf( void* pEvent ) {
	if ( std::find( m_containerPending.begin(), m_containerPending.end(), pEvent ) != m_containerPending.end() )
		return this;
	hm_wcmp_program* pProgram = hm_wcmp_program::find( m_pUIRoot );
	for ( size_t i = 0; pProgram && i < pProgram->pageCount(); ++i ) {
		hm_wcmp_program::Page* pPage = pProgram->at( ( unsigned int )i );
		if ( !pPage || pPage->m_uIndex == m_uPageIndex )
			continue;
		hm_wmp_page* pCtl = dynamic_cast< hm_wmp_page* >( m_pUIRoot->m_pWMPFactory->getObj( hm_wcmp_page_wmp_id( pPage->m_uIndex, HM_WCMP_PAGE_WMP_CONTROLLER ) ) );
		if ( pCtl && std::find( pCtl->m_containerPending.begin(), pCtl->m_containerPending.end(), pEvent ) != pCtl->m_containerPending.end() )
			return pCtl;
	}
	return NULL;
}
//
// a tap: the button goes down and comes up on the same element
void hm_wmp_page::_OnLButtonDown( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	hm_css_node* pUnclipped = NULL;
	POINT pt = _ClientPoint( pWP );
	hm_css_node* pTarget = hm_wcmp_hit_test_at( m_pUIRoot, m_uPageIndex, pt, &pUnclipped );
	_CutIfNoControl( pTarget, pUnclipped, pParamWndProc );
	m_uPressed = pTarget ? pTarget->m_uId : 0;
	// the press may drag the scroll-view it sits in; a fling in flight ends here
	_StopFling();
	m_ptDown = pt;
	m_uDragView = 0;
	for ( hm_css_node* p = pTarget; p; p = p->m_pParent ) {
		if ( p->m_bScrollY && p->MaxScrollTop() > 0.0 ) {
			m_uDragView = p->m_uId;
			break;
		}
	}
	m_bDragging = false;
	m_aryDragSamples.clear();
}
//
void hm_wmp_page::_OnLButtonUp( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	POINT pt = _ClientPoint( pWP );
	if ( m_bDragging ) {
		// the drag ends: no tap. what moved in its last stretch may coast on
		hm_css_node* pView = _Node( m_uDragView );
		m_bDragging = false;
		m_uPressed = 0;
		HWND hWnd = _PageWnd();
		if ( hWnd )
			::ReleaseCapture();
		const DWORD dwNow = ::GetTickCount();
		size_t nFirst = m_aryDragSamples.size();
		while ( nFirst > 0 && dwNow - m_aryDragSamples[ nFirst - 1 ].dwTick <= s_dwSampleSpan )
			--nFirst;
		if ( hWnd && pView && m_aryDragSamples.size() - nFirst >= 2 ) {
			const _DragSample& first = m_aryDragSamples[ nFirst ];
			const _DragSample& last = m_aryDragSamples.back();
			const DWORD dwDt = last.dwTick - first.dwTick;
			double dblSpeed = ( dwDt > 0 ) ? ( last.dblTop - first.dblTop ) / (double)dwDt : 0.0;
			if ( dblSpeed > s_dblFlingMaxSpeed )
				dblSpeed = s_dblFlingMaxSpeed;
			else if ( dblSpeed < -s_dblFlingMaxSpeed )
				dblSpeed = -s_dblFlingMaxSpeed;
			const bool bAtEnd = ( dblSpeed > 0.0 ) ? ( pView->m_dScrollTop >= pView->MaxScrollTop() ) : ( pView->m_dScrollTop <= 0.0 );
			if ( fabs( dblSpeed ) >= 5.0 * s_dblFlingMinSpeed && !bAtEnd ) {
				m_uFlingView = m_uDragView;
				m_dFlingSpeed = dblSpeed;
				m_dwFlingTick = dwNow;
				::SetTimer( hWnd, s_uTimerFling, s_uFlingIntervalMs, NULL );
			}
		}
		m_uDragView = 0;
		return;
	}
	hm_css_node* pUnclipped = NULL;
	hm_css_node* pTarget = hm_wcmp_hit_test_at( m_pUIRoot, m_uPageIndex, pt, &pUnclipped );
	_CutIfScrolledOut( pTarget, pUnclipped, pParamWndProc );
	hm_css_node* pPressed = _Node( m_uPressed );
	m_uPressed = 0;
	m_uDragView = 0;
	if ( !pPressed || pTarget != pPressed )
		return;
	// a tap forgives a little movement, not the slop ( WeChat: 10px, measured in step 3-3 )
	const int nSlop = (int)( s_dblDragSlop * hm_layout_scale() );
	if ( abs( pt.x - m_ptDown.x ) > nSlop || abs( pt.y - m_ptDown.y ) > nSlop )
		return;
	_FireTap( pTarget, pt );
	// tapping an <input> gives it the keyboard focus, anything else takes it away ( a disabled one never gets it )
	hm_css_node* pInput = NULL;
	for ( hm_css_node* p = pTarget; p && !pInput; p = p->m_pParent ) {
		if ( p->m_strTag == _T( "input" ) )
			pInput = p;
	}
	_SetFocus( ( pInput && !pInput->m_bDisabled ) ? pInput : NULL );
}
//
void hm_wmp_page::_OnMouseMove( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	POINT pt = _ClientPoint( pWP );
	const int nSlop = (int)( s_dblDragSlop * hm_layout_scale() );
	if ( m_uPressed && !m_bDragging && m_uDragView && abs( pt.y - m_ptDown.y ) > nSlop ) {
		m_bDragging = true;   // past the slop: the content follows the pointer, as a finger's would ( from where the press was )
		m_ptPrev = m_ptDown;
		m_aryDragSamples.clear();
		if ( _PageWnd() )
			::SetCapture( _PageWnd() );
	}
	if ( m_bDragging ) {
		if ( !( pWP->wParam & MK_LBUTTON ) ) {   // released outside: the drag ends here, no fling, no tap
			m_bDragging = false;
			m_uPressed = 0;
			m_uDragView = 0;
			if ( _PageWnd() )
				::ReleaseCapture();
			return;
		}
		hm_css_node* pView = _Node( m_uDragView );
		if ( !pView ) {
			m_bDragging = false;
			m_uDragView = 0;
			return;
		}
		// the content follows the pointer ( client px -> logical ), the wheel's path does the rest
		_ScrollTo( pView, pView->m_dScrollTop + ( m_ptPrev.y - pt.y ) / hm_layout_scale() );
		const DWORD dwTick = ::GetTickCount();
		m_aryDragSamples.push_back( _DragSample( dwTick, pView->m_dScrollTop ) );
		while ( m_aryDragSamples.size() > 2 && dwTick - m_aryDragSamples.front().dwTick > s_dwSampleSpan )
			m_aryDragSamples.erase( m_aryDragSamples.begin() );
		m_ptPrev = pt;
		return;
	}
	hm_css_node* pUnclipped = NULL;
	hm_css_node* pTarget = hm_wcmp_hit_test_at( m_pUIRoot, m_uPageIndex, pt, &pUnclipped );
	// the hovered button changed: the one the pointer left cannot hear this move
	// once it is cut below ( the pointer is over no button ), so its hover ends here
	unsigned int uHover = 0;
	for ( hm_css_node* p = pTarget; p && !uHover; p = p->m_pParent )
		uHover = ( p->m_strTag == _T( "button" ) ) ? p->m_uId : 0;
	if ( uHover != m_uHoverButton ) {
		if ( m_uHoverButton ) {
			hm_wmp_button* pBtn = dynamic_cast< hm_wmp_button* >( m_pUIRoot->m_pWMPFactory->getObj( hm_wcmp_surface_id( m_uHoverButton ) ) );
			hm_css_node* pOld = _Node( m_uHoverButton );
			hm_layout_obj* pLayoutObj = pOld ? ( hm_layout_obj* )pOld->m_pUser : NULL;
			HWND hWnd = _PageWnd();
			if ( pBtn && pLayoutObj && hWnd )
				pBtn->leaveHover( hWnd, pLayoutObj->m_rect );
		}
		m_uHoverButton = uHover;
	}
	_CutIfNoControl( pTarget, pUnclipped, pParamWndProc );
	if ( m_uPressed && !( pWP->wParam & MK_LBUTTON ) ) {
		m_uPressed = 0;   // released outside the window: no tap left pending
		m_uDragView = 0;
		return;
	}
}
//
void hm_wmp_page::_OnCaptureChanged( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	if ( !m_bDragging )
		return;   // our own release, or no drag: nothing to end
	m_bDragging = false;   // another control took the mouse: the drag ends, no fling, no tap
	m_uPressed = 0;
	m_uDragView = 0;
}
//
void hm_wmp_page::_OnTimer( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	if ( pWP->wParam != s_uTimerFling )
		return;
	hm_css_node* pView = _Node( m_uFlingView );
	HWND hWnd = _PageWnd();
	if ( !pView || !hWnd ) {
		_StopFling();
		return;
	}
	const DWORD dwNow = ::GetTickCount();
	DWORD dwDt = dwNow - m_dwFlingTick;
	if ( dwDt > 64 )
		dwDt = 64;   // a stalled message loop must not jump
	m_dwFlingTick = dwNow;
	const double dblPrev = pView->m_dScrollTop;
	_ScrollTo( pView, dblPrev + m_dFlingSpeed * (double)dwDt );
	m_dFlingSpeed *= exp( -(double)dwDt / s_dblFlingTauMs );
	if ( pView->m_dScrollTop == dblPrev || fabs( m_dFlingSpeed ) < s_dblFlingMinSpeed )
		_StopFling();   // reached an end, or too slow to be seen
}
//
void hm_wmp_page::_StopFling() {
	if ( !m_uFlingView )
		return;
	m_uFlingView = 0;
	m_dFlingSpeed = 0.0;
	HWND hWnd = _PageWnd();
	if ( hWnd )
		::KillTimer( hWnd, s_uTimerFling );
}
//
// the wheel goes to the scroll-view under the pointer - the nearest one that
// can still move that way ( one at its end hands over to the next, as in a
// browser ). a positive delta scrolls toward the top
void hm_wmp_page::_OnMouseWheel( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc )
{
	const int nDelta = (int)(short)HIWORD( pWP->wParam );
	HWND hWnd = _PageWnd();
	if ( nDelta == 0 || !hWnd )
		return;
	_StopFling();   // the wheel takes over from a coasting list
	POINT pt = { (int)(short)LOWORD( pWP->lParam ), (int)(short)HIWORD( pWP->lParam ) };   // screen px
	::ScreenToClient( hWnd, &pt );
	hm_css_node* pTarget = hm_wcmp_hit_test( m_pUIRoot, pt );
	if ( !pTarget )
		return;
	const double dblStep = (double)nDelta / (double)WHEEL_DELTA * s_dblWheelStep;
	for ( hm_css_node* p = pTarget; p; p = p->m_pParent ) {
		if ( !p->m_bScrollY )
			continue;
		const double dblMax = p->MaxScrollTop();
		if ( dblStep < 0.0 ? p->m_dScrollTop >= dblMax : p->m_dScrollTop <= 0.0 )
			continue;
		_ScrollTo( p, p->m_dScrollTop - dblStep );
		return;
	}
}
//
void hm_wmp_page::_ScrollTo( hm_css_node* pView, double dblTop ) {
	const double dblMax = pView->MaxScrollTop();
	if ( dblTop < 0.0 )
		dblTop = 0.0;
	else if ( dblTop > dblMax )
		dblTop = dblMax;
	const double dblPrev = pView->m_dScrollTop;
	if ( dblTop == dblPrev )
		return;
	pView->m_dScrollTop = dblTop;
	// the root's decoder writes the rects again ( only what moved notifies )
	// - the layout itself did not change, so it does not run again: measuring
	// every text costs far too much for a wheel notch; then the box is painted
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder_at( m_pUIRoot, m_uPageIndex );
	if ( pDecoder )
		pDecoder->applyScroll();
	if ( pView->m_pUser ) {
		RECT rc = ( ( hm_layout_obj* )pView->m_pUser )->m_rect;
		::InvalidateRect( _PageWnd(), &rc, FALSE );
	}
	// WeChat's scroll events: "scroll" on every move, "scrolltolower" while
	// moving down inside the lower threshold, "scrolltoupper" while moving up
	// inside the upper one - either at most once per 200ms
	TCHAR szDetail[ 256 ];
	_stprintf_s( szDetail, 256, _T( "{\"scrollLeft\":%g,\"scrollTop\":%g,\"scrollHeight\":%g,\"scrollWidth\":%g,\"deltaX\":%g,\"deltaY\":%g}" ),
	             0.0, dblTop, pView->m_dContentH, pView->m_dContentW, 0.0, dblPrev - dblTop );
	_FireSelf( pView, _T( "scroll" ), szDetail );
	const DWORD dwTick = ::GetTickCount();
	if ( dblTop > dblPrev && dblTop + pView->m_dViewportH + pView->m_dLowerThreshold >= pView->m_dContentH ) {
		if ( dwTick - m_mapLowerTick[ pView->m_uId ] >= s_dwThresholdTick ) {
			m_mapLowerTick[ pView->m_uId ] = dwTick;
			_FireSelf( pView, _T( "scrolltolower" ), _T( "{\"direction\":\"bottom\"}" ) );
		}
	}
	if ( dblTop < dblPrev && dblTop <= pView->m_dUpperThreshold ) {
		if ( dwTick - m_mapUpperTick[ pView->m_uId ] >= s_dwThresholdTick ) {
			m_mapUpperTick[ pView->m_uId ] = dwTick;
			_FireSelf( pView, _T( "scrolltoupper" ), _T( "{\"direction\":\"top\"}" ) );
		}
	}
}
//
void hm_wmp_page::_SetFocus( hm_css_node* pInput ) {
	const unsigned int uId = pInput ? pInput->m_uId : 0;
	if ( uId == m_uFocusedInput )
		return;
	hm_css_node* pOld = _Node( m_uFocusedInput );
	m_uFocusedInput = uId;
	if ( pOld ) {
		_PostInput( pOld, false );
		_FireSelf( pOld, _T( "blur" ), _InputDetail( pOld, true, false ).c_str() );
	}
	if ( pInput ) {
		_PostInput( pInput, true );
		_FireSelf( pInput, _T( "focus" ), _InputDetail( pInput, false, true ).c_str() );
	}
}
//
void hm_wmp_page::_PostInput( hm_css_node* pInput, bool bFocus ) {
	hm_page_event_data* pEvent = new hm_page_event_data();
	pEvent->m_bInput = true;
	pEvent->m_strType = bFocus ? _T( "focus" ) : _T( "blur" );
	pEvent->m_strValue = _InputValue( pInput );
	pEvent->m_strPlaceholder = pInput->m_strPlaceholder;
	pEvent->m_strDataset = pInput->m_strDataset.empty() ? _T( "{}" ) : pInput->m_strDataset;
	pEvent->m_strInputType = pInput->m_strInputType;
	pEvent->m_strConfirmType = pInput->m_strConfirmType;
	pEvent->m_input.m_nMaxLength = pInput->m_nMaxLength;
	pEvent->m_input.m_dFontSize = pInput->m_style.m_dFontSize;
	for ( const hm_css_node* p = pInput; p; p = p->m_pParent ) {   // what shows under the input: the nearest opaque
		if ( p->m_style.m_bBackground && p->m_style.m_clrBackground.IsOpaque() ) {   // ( a translucent one is no colour for the host's edit )
			pEvent->m_input.m_clrBack = p->m_style.m_clrBackground;
			break;
		}
	}
	if ( pInput->m_pUser )
		pEvent->m_input.m_rc = ( ( hm_layout_obj* )pInput->m_pUser )->m_rect;
	pEvent->_SyncInput();
	_Deliver( pEvent );
}
//
// an event a component fires on itself ( input / confirm / scroll ... ):
// not bubbling in WeChat - the element's own listener only
void hm_wmp_page::_FireSelf( hm_css_node* pNode, const TCHAR* szEvent, const TCHAR* szDetail ) {
	bool bMutFired = false;
	_Dispatch( pNode, szEvent, szDetail, false, bMutFired );
}
//
// the listeners of one element for one event in one phase: the listener that
// exists is reported with its name. a catch ends the event on this element,
// one mut-bind fires per event. true = the event goes no further
bool hm_wmp_page::_Dispatch( hm_css_node* pNode, const TCHAR* szEvent, const TCHAR* szDetail, bool bCapture, bool& bMutFired ) {
	if ( pNode->m_bNoTap && !bCapture && _tcscmp( szEvent, _T( "tap" ) ) == 0 )
		return true;   // a disabled button-like control gives no tap: the bubbling ends here, before its listener and anything above
	bool bCatch = false, bMut = false;
	for ( size_t i = 0; i < pNode->m_containerHandlers.size(); ++i ) {
		const hm_css_handler& h = pNode->m_containerHandlers[ i ];
		if ( h.m_bCapture != bCapture || h.m_strEvent != szEvent )
			continue;
		bCatch = bCatch || h.m_bCatch;
		bMut = bMut || h.m_bMut;
		if ( !_IsMethodName( h.m_strHandler ) || ( h.m_bMut && bMutFired ) )
			continue;   // nothing to call; one mut-bind per event
		_PostEvent( szEvent, h.m_strHandler.c_str(), pNode, szDetail );
	}
	bMutFired = bMutFired || bMut;
	return bCatch;
}
//
// a tap, dispatched WeChat's way: the capture phase from the root down to the
// target, then the bubbling from the target up. every listener of the path is
// reported as it would be called there
void hm_wmp_page::_FireTap( hm_css_node* pTarget, const POINT& pt ) {
	TCHAR szDetail[ 64 ];
	_stprintf_s( szDetail, 64, _T( "{\"x\":%g,\"y\":%g}" ), pt.x / hm_layout_scale(), pt.y / hm_layout_scale() );
	std::vector< hm_css_node* > containerPath;
	for ( hm_css_node* p = pTarget; p; p = p->m_pParent )
		containerPath.push_back( p );
	bool bMutFired = false, bStopped = false;
	size_t i = containerPath.size();
	while ( i-- > 0 && !bStopped )   // the capture phase: the outermost first
		bStopped = _Dispatch( containerPath[ i ], _T( "tap" ), szDetail, true, bMutFired );
	for ( i = 0; i < containerPath.size() && !bStopped; ++i )   // the bubbling: the target first
		bStopped = _Dispatch( containerPath[ i ], _T( "tap" ), szDetail, false, bMutFired );
}
//
void hm_wmp_page::_PostEvent( const TCHAR* szType, const TCHAR* szHandler, hm_css_node* pNode, const TCHAR* szDetail ) {
	hm_page_event_data* pEvent = new hm_page_event_data();
	pEvent->m_strType = szType;
	pEvent->m_strHandler = szHandler;
	pEvent->m_strDataset = pNode->m_strDataset.empty() ? _T( "{}" ) : pNode->m_strDataset;
	pEvent->m_strDetail = szDetail ? szDetail : _T( "" );
	pEvent->_SyncPage();
	_Deliver( pEvent );
}
//
bool hm_wmp_page::inputText( const TCHAR* szValue, bool bConfirm ) {
	hm_css_node* pInput = _Node( m_uFocusedInput );
	if ( !pInput )
		return false;
	hm_wxss_string strValue = szValue ? szValue : hm_wxss_string();
	if ( pInput->m_nMaxLength >= 0 && strValue.size() > (size_t)pInput->m_nMaxLength )
		strValue.resize( (size_t)pInput->m_nMaxLength );   // the native input stops at maxlength
	pInput->m_strTypedValue = strValue;
	pInput->m_bTyped = true;
	pInput->m_bPlaceholder = strValue.empty() && !pInput->m_strPlaceholder.empty();
	pInput->m_strText = pInput->m_bPlaceholder ? pInput->m_strPlaceholder : strValue;
	// its text layer in place - the placeholder is gray, typed text has the
	// element's color - with no layout behind it ( the box is the style's )
	hm_wmp_display* pDisplay = dynamic_cast< hm_wmp_display* >( m_pUIRoot->m_pWMPFactory->getObj( hm_wcmp_surface_id( pInput->m_uId ) ) );
	hm_districtobj* pDistrict = NULL;
	hm_rs_uires_text* pText = NULL;
	if ( pDisplay && pDisplay->getDistrictObj( 0, &pDistrict ) && pDistrict ) {
		for ( unsigned int i = 0; i < pDistrict->getShowObjCount() && !pText; ++i )
			pText = dynamic_cast< hm_rs_uires_text* >( pDistrict->getShowObj( i )->m_pUIRes );
	}
	if ( pText ) {
		const hm_css_color clrText = pInput->m_bPlaceholder ? hm_css_color( HM_WCMP_PLACEHOLDER_CLR ) : pInput->m_style.m_clrText;
		pText->setColorId( hm_wcmp_color_id( clrText ) );
		pText->setText( pInput->m_strText );   // broadcast invalidates the pixel cache
	} else {
		requestRender();   // no layer ( should not be: an input always has one )
	}
	_FireSelf( pInput, bConfirm ? _T( "confirm" ) : _T( "input" ), _InputDetail( pInput, !bConfirm, false ).c_str() );
	return true;
}
//
void hm_wmp_page::requestRender() {
	HWND hWnd = _PageWnd();
	// a render posted to another window may have died with it: never stay pending
	if ( m_bRenderPending && m_hWndRenderPending == hWnd )
		return;
	if ( !hWnd ) {
		hm_wcmp_render_at( m_pUIRoot, m_uPageIndex );   // no page window: nothing can be dispatching a mouse message
		return;
	}
	m_bRenderPending = true;
	m_hWndRenderPending = hWnd;
	if ( !::PostMessage( hWnd, HMWM_PAGE_RENDER, (WPARAM)m_uPageIndex, 0 ) ) {   // which page asks: every controller sees the message
		m_bRenderPending = false;
		hm_wcmp_render_at( m_pUIRoot, m_uPageIndex );
	}
}
//
// the window got another size: the page's units follow it. only the viewport
// is noted here - the re-render runs from the posted message ( a size message
// is never top-level: it comes nested in SetWindowPos / ShowWindow )
void hm_wmp_page::_OnSize( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc ) {
	if ( pWP->wParam == SIZE_MINIMIZED )
		return;
	if ( hm_wcmp_sync_viewport( m_pUIRoot ) )
		requestRender();
}
//
void hm_wmp_page::_OnWindowPosChanged( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc ) {
	const WINDOWPOS* pWndPos = ( const WINDOWPOS* )pWP->lParam;
	if ( ( pWndPos->flags & SWP_NOSIZE ) && !( pWndPos->flags & SWP_FRAMECHANGED ) )
		return;
	if ( hm_wcmp_sync_viewport( m_pUIRoot ) )
		requestRender();
}
