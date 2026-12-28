#ifndef __HM_WMP_PAGE_H__
#define __HM_WMP_PAGE_H__
#include <tchar.h>
#include <string>
#include <vector>
#include <map>
#include "win\wmp\hm_wndmsgprocessor_i.h"
#include "win\hm_export_defs.h"
#include "hmskin_event_defs.h"
//
class hm_css_node;
class hm_uiroot;

// the page skin's controller, attached to the page root ( doc/WCMP.md step
// 3 ). it owns the re-render: hm_page_set_data only merges the data and
// asks for a render here - the work runs from the posted HMWM_PAGE_RENDER,
// never inside a mouse message. and it owns the input: the page root sees
// every window message first, so one central hit test finds the element
// under the pointer; a tap goes WeChat's way ( capture phase, bubbling,
// catch, mut-bind ), the wheel goes to the scroll-view under the pointer, a
// tap on an <input> gives it the keyboard focus. every listener that would
// be called is reported to the host as HMSKIN_EVENT_PAGE_EVENT, the focus
// as HMSKIN_EVENT_PAGE_INPUT - posted too ( WeChat delivers its events
// asynchronously as well ), never inside the mouse message. and it follows the
// window: when the page window gets another size the viewport changes ( every
// rpx / vw / vh of the page ), which asks for a render the same way. one
// controller per page of the program ( doc/WCMP.md section 10 ): it answers
// for its own page's document, and only while that page is in front ( a
// page behind is invisible, so its keelobj chain sees no message )
class HMLIB_API hm_wmp_page : public hm_wndmsgprocessor_i
{
public:
	hm_wmp_page( hm_uiroot* pUIRoot, hmskin_event_listener_base* pEventListener, unsigned int uPageIndex = 0 );
	virtual ~hm_wmp_page();
	DECLARE_MSGBIND()
public:
	unsigned int pageIndex() const { return m_uPageIndex; }
	// posts ONE HMWM_PAGE_RENDER to the page window ( further requests
	// merge into it ); without a window the render runs at once
	void requestRender();
	// the page goes behind another one ( hm_page_show ): its fling, press,
	// drag and focus end here; what it posted and nobody fetched yet ( the
	// blur included ) is delivered with the window's next dispatch by the
	// page in front ( _OnPageEvent )
	void deactivate();
	// a render of this page ran without the posted message ( hm_page_show ):
	// a request still pending is answered
	void clearRenderPending() { m_bRenderPending = false; }
	// what the user typed into the focused <input> ( the host brings it in,
	// hm_page_input_text / hm_page_input_confirm ): shown at once, reported
	// to the input's bindinput / bindconfirm. false = no input is focused
	bool inputText( const TCHAR* szValue, bool bConfirm );
private:
	void _OnPageRender( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnSize( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnWindowPosChanged( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnLButtonDown( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnLButtonUp( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnMouseMove( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnMouseWheel( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnTimer( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnCaptureChanged( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	void _OnPageEvent( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc );
	// the page controller whose post holds a dispatched event: this one, or a page behind's
	hm_wmp_page* _OwnerOf( void* pEvent );
	void _FireTap( hm_css_node* pTarget, const POINT& pt );
	void _FireSelf( hm_css_node* pNode, const TCHAR* szEvent, const TCHAR* szDetail );
	bool _Dispatch( hm_css_node* pNode, const TCHAR* szEvent, const TCHAR* szDetail, bool bCapture, bool& bMutFired );
	void _ScrollTo( hm_css_node* pView, double dblTop );
	void _StopFling();
	void _SetFocus( hm_css_node* pInput );
	void _PostEvent( const TCHAR* szType, const TCHAR* szHandler, hm_css_node* pNode, const TCHAR* szDetail );
	void _PostInput( hm_css_node* pInput, bool bFocus );
	void _Deliver( void* pEventData );
	HWND _PageWnd();
	hm_css_node* _Node( unsigned int uId );
private:
#pragma warning(push)
#pragma warning(disable:4251)
	std::vector< void* > m_containerPending;   // hm_page_event_data*: posted, not handled yet ( mine until then )
	std::map< unsigned int, DWORD > m_mapLowerTick;   // scrolltolower: when it last fired on a scroll-view
	std::map< unsigned int, DWORD > m_mapUpperTick;   // scrolltoupper
	// a press inside a scroll-view may drag it ( the content follows the pointer, as a
	// finger's would ) and let go with a fling: a timer carries the content on while
	// the speed of the drag's last stretch decays
	struct _DragSample { DWORD dwTick; double dblTop; _DragSample( DWORD t, double d ) : dwTick( t ), dblTop( d ) {} };
	std::vector< _DragSample > m_aryDragSamples;
#pragma warning(pop)
	unsigned int m_uDragView;                // the scroll-view a press sits in ( its number ), 0 = none
	POINT m_ptDown, m_ptPrev;               // client px
	bool m_bDragging;                       // the pointer went past the slop: the content follows, no tap is left
	unsigned int m_uFlingView;              // the scroll-view coasting after a drag ( its number ), 0 = none
	double m_dFlingSpeed;                   // logical px per ms, + = toward the bottom
	DWORD m_dwFlingTick;                    // the fling timer's last tick
	unsigned int m_uPressed;                 // where the button went down ( its number ): a tap ends on the same element
	unsigned int m_uFocusedInput;            // the <input> holding the keyboard focus ( its number, 0 = none )
	unsigned int m_uHoverButton;              // the <button> under the pointer ( its number, 0 = none ): the one left behind cannot hear the move that left it
	hm_uiroot* m_pUIRoot;
	unsigned int m_uPageIndex;               // the page's slot of the number space
	bool m_bRenderPending;
	HWND m_hWndRenderPending;    // the window the pending render was posted to
};

#endif //__HM_WMP_PAGE_H__
