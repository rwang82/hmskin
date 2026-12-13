// HMSkinRegression: headless engine-logic regression gate ( see
// run_regression.cmd ). exit code = number of FAILED cases ( 0 = green ).
// everything here runs WITHOUT windows - the GUI layers ( smoke golden,
// e2e interaction ) stay in tools/ and need an interactive session.

#include <windows.h>
#include <stdio.h>
#include <tchar.h>
#include "hmskin.h"
#include "hmskin_event_listener_base.h"
#include "win\frame\hm_keel_obj.h"
#include "win\wmp\hm_wndmsgprocessor_i.h"
#include "win\hm_wndmsg_defs.h"
#include "win\wcmp\hm_wxss.h"
#include "win\wcmp\hm_css_layout.h"
#include <string>
#include <math.h>

static int s_nFail = 0;
static int s_nPass = 0;

#define CHECK( cond, name ) \
	do { \
		if ( cond ) { ++s_nPass; printf( "PASS %s\n", name ); } \
		else { ++s_nFail; printf( "FAIL %s\n", name ); } \
	} while ( 0 )

// minimal listener: startup asserts a non-null one, the gate never fires
// a real event ( no windows -> no interaction ).
class regression_listener : public hmskin_event_listener_base {
public:
	virtual void onHKSkinEvent( unsigned int, void*, void* ) {}
};

// demo manifest ids ( see demo/demo.cpp defines / demo.hm.manifest )
#define RG_KEELOBJ_MAINBKGND 1
#define RG_KEELOBJ_EVENTLOG  18
#define RG_KEELOBJ_MISSING   99999
#define RG_WMPID_EVENTLOG    35

static bool _file_contains( const TCHAR* szPath, const char* szNeedle ) {
	FILE* fp = _tfopen( szPath, _T( "rb" ) );
	if ( !fp )
		return false;
	char szBuf[ 8192 ];
	size_t n;
	bool bFound = false;
	while ( ( n = fread( szBuf, 1, sizeof( szBuf ) - 1, fp ) ) > 0 ) {
		szBuf[ n ] = '\0';
		if ( strstr( szBuf, szNeedle ) ) {
			bFound = true;
			break;
		}
	}
	fclose( fp );
	return bFound;
}

// one dump node line -> its mapped rect ( formatter is the dump's own,
// stable: `{ "id": N, ..., "rect": { "l": L, "t": T, "r": R, "b": B } }` )
static bool _find_node_rect( const TCHAR* szPath, int nId, RECT* prc ) {
	FILE* fp = _tfopen( szPath, _T( "rb" ) );
	if ( !fp )
		return false;
	char szLine[ 512 ];
	char szWant[ 32 ];
	sprintf_s( szWant, "\"id\": %d,", nId );
	bool bFound = false;
	while ( fgets( szLine, 512, fp ) ) {
		if ( strstr( szLine, szWant ) ) {
			const char* szRect = strstr( szLine, "\"l\":" );
			int l, t, r, b;
			if ( szRect && sscanf_s( szRect, "\"l\": %d, \"t\": %d, \"r\": %d, \"b\": %d",
			                          &l, &t, &r, &b ) == 4 ) {
				prc->left = l; prc->top = t; prc->right = r; prc->bottom = b;
				bFound = true;
			}
			break;
		}
	}
	fclose( fp );
	return bFound;
}

// ---- wcmp step 1 helpers: WXSS + CSS layout ( lllclient pages/parking/parking ) ----
static bool _read_utf8_file( const TCHAR* szPath, std::wstring& strOut ) {
	FILE* fp = _tfopen( szPath, _T( "rb" ) );
	if ( !fp )
		return false;
	std::string bytes;
	char szBuf[ 4096 ];
	size_t n;
	while ( ( n = fread( szBuf, 1, sizeof( szBuf ), fp ) ) > 0 )
		bytes.append( szBuf, n );
	fclose( fp );
	int nWide = ::MultiByteToWideChar( CP_UTF8, 0, bytes.data(), (int)bytes.size(), NULL, 0 );
	strOut.resize( nWide );
	if ( nWide > 0 )
		::MultiByteToWideChar( CP_UTF8, 0, bytes.data(), (int)bytes.size(), &strOut[ 0 ], nWide );
	return true;
}

// element with a space separated class list, optional raw text ( the node
// becomes a text leaf ) and children created by the caller
static hm_css_node* _el( hm_css_node* pParent, const TCHAR* szTag, const TCHAR* szCls, const TCHAR* szText = NULL ) {
	hm_css_node* pNode = pParent ? pParent->AddChild() : new hm_css_node();
	pNode->m_strTag = szTag;
	if ( szCls && *szCls ) {
		const TCHAR* p = szCls;
		while ( *p ) {
			while ( *p == _T(' ') ) ++p;
			const TCHAR* s = p;
			while ( *p && *p != _T(' ') ) ++p;
			if ( p > s )
				pNode->m_containerCls.push_back( hm_wxss_string( s, p - s ) );
		}
	}
	if ( szText )
		pNode->m_strText = szText;
	return pNode;
}

// the static shape of parking.wxml with two cards ( wx:if/for expanded )
static hm_css_node* _build_parking_page() {
	hm_css_node* page = _el( NULL, _T( "page" ), NULL );
	hm_css_node* nav = _el( page, _T( "view" ), _T( "weui-navigation-bar" ) );
	hm_css_node* inner = _el( nav, _T( "view" ), _T( "weui-navigation-bar__inner ios" ) );
	_el( inner, _T( "view" ), _T( "weui-navigation-bar__left" ) );
	hm_css_node* center = _el( inner, _T( "view" ), _T( "weui-navigation-bar__center" ) );
	_el( center, _T( "text" ), NULL, _T( "\u8f66\u4f4d" ) );                 // "che wei" = parking
	_el( inner, _T( "view" ), _T( "weui-navigation-bar__right" ) );
	hm_css_node* container = _el( page, _T( "view" ), _T( "page-container" ) );
	hm_css_node* bar = _el( container, _T( "view" ), _T( "filter-bar" ) );
	_el( _el( bar, _T( "view" ), _T( "filter-item active" ) ), _T( "text" ), NULL, _T( "\u5168\u90e8" ) );  //  ( activeType === 0 )
	_el( _el( bar, _T( "view" ), _T( "filter-item" ) ), _T( "text" ), NULL, _T( "\u51fa\u79df" ) );
	_el( _el( bar, _T( "view" ), _T( "filter-item" ) ), _T( "text" ), NULL, _T( "\u51fa\u552e" ) );
	hm_css_node* box = _el( bar, _T( "view" ), _T( "search-box" ) );
	_el( box, _T( "input" ), _T( "search-input" ) );
	_el( _el( bar, _T( "view" ), _T( "search-btn" ) ), _T( "text" ), NULL, _T( "\u641c\u7d22" ) );
	hm_css_node* area = _el( container, _T( "scroll-view" ), _T( "scrollarea" ) );
	area->m_bScrollY = true;
	hm_css_node* list = _el( area, _T( "view" ), _T( "parking-list" ) );
	static const TCHAR* s_aryType[] = { _T( "type-1" ), _T( "type-2" ) };
	static const TCHAR* s_aryTypeText[] = { _T( "\u51fa\u79df" ), _T( "\u51fa\u552e" ) };  //  / 
	static const TCHAR* s_aryPrice[] = { _T( "2500" ), _T( "120" ) };
	static const TCHAR* s_aryUnit[] = { _T( "\u5143/\u6708" ), _T( "\u4e07" ) };                // yuan/month, wan
	for ( int i = 0; i < 2; ++i ) {
		hm_css_node* card = _el( list, _T( "view" ), _T( "parking-card" ) );
		_el( card, _T( "image" ), _T( "parking-image" ) );
		hm_css_node* info = _el( card, _T( "view" ), _T( "parking-info" ) );
		_el( info, _T( "view" ), _T( "parking-title" ), _T( "A\u533a 123" ) );  // A 123
		hm_css_node* loc = _el( info, _T( "view" ), _T( "parking-location" ) );
		_el( loc, _T( "text" ), _T( "location-icon" ), _T( "\xd83d\xdccc" ) );
		_el( loc, _T( "text" ), NULL, _T( "\u9633\u5149\u5c0f\u533a" ) );
		hm_css_node* meta = _el( info, _T( "view" ), _T( "parking-meta" ) );
		hm_css_node* type = _el( meta, _T( "view" ), NULL );
		type->m_containerCls.push_back( _T( "parking-type" ) );
		type->m_containerCls.push_back( s_aryType[ i ] );
		type->m_strText = s_aryTypeText[ i ];
		hm_css_node* price = _el( meta, _T( "view" ), _T( "parking-price" ) );
		_el( price, _T( "text" ), _T( "price-value" ), s_aryPrice[ i ] );
		_el( price, _T( "text" ), _T( "price-unit" ), s_aryUnit[ i ] );
	}
	_el( _el( area, _T( "view" ), _T( "load-more" ) ), _T( "text" ), NULL, _T( "\u6ca1\u6709\u66f4\u591a\u4e86" ) );
	_el( area, _T( "view" ), _T( "safe-bottom" ) );
	return page;
}

// child index path lookup
static hm_css_node* _at( hm_css_node* pNode, int idx ) {
	return ( idx >= 0 && idx < (int)pNode->m_containerChildren.size() ) ? pNode->m_containerChildren[ idx ] : NULL;
}

// absolute position of a node's border box ( the tree stores parent-content-relative rects )
static void _abs_pos( hm_css_node* pNode, double& x, double& y ) {
	if ( !pNode->m_pParent ) {
		x = pNode->m_dX;
		y = pNode->m_dY;
		return;
	}
	double px, py;
	_abs_pos( pNode->m_pParent, px, py );
	px += pNode->m_pParent->m_style.m_padding.m_left.m_dValue;
	py += pNode->m_pParent->m_style.m_padding.m_top.m_dValue;
	x = px + pNode->m_dX;
	y = py + pNode->m_dY;
}

static bool _near( double a, double b ) {
	return fabs( a - b ) < 0.02;
}

// WeChat's rpx at a viewport width ( step 4-2c ): whole px, rounded down
static double _rpx( double n, double dblW ) {
	return floor( n * dblW / 750.0 + 1e-4 );
}

static bool _check_rect( const char* szWhat, hm_css_node* pNode, double x, double y, double w, double h ) {
	double ax, ay;
	_abs_pos( pNode, ax, ay );
	bool bOk = _near( ax, x ) && _near( ay, y ) && _near( pNode->m_dW, w ) && _near( pNode->m_dH, h );
	if ( !bOk )
		printf( "      %s: got (%.2f, %.2f, %.2f x %.2f) want (%.2f, %.2f, %.2f x %.2f)\n", szWhat, ax, ay, pNode->m_dW, pNode->m_dH, x, y, w, h );
	return bOk;
}

int main() {
	// crash-resilient output: unbuffered stdout keeps every PASS line that
	// preceded a crash inside the harness log ( the failing step is then the
	// first missing one ).
	setvbuf( stdout, NULL, _IONBF, 0 );
	printf( "HMSkinRegression: begin ( headless engine gate )\n" );

	// ---- startup contract: a listener is required ( fail fast, no assert ) ----
	hm_startup_param paramNull( (HINSTANCE)::GetModuleHandle( NULL ), NULL, 96 );
	hm_uiroot* pRootNull = NULL;
	CHECK( hm_lib_startup( &paramNull, _T( "demo.hm.manifest" ), &pRootNull ) == false,
	       "startup without listener refused" );

	regression_listener listener;
	hm_startup_param param( (HINSTANCE)::GetModuleHandle( NULL ), &listener, 144 );
	hm_uiroot* pRoot = NULL;
	if ( !hm_lib_startup( &param, _T( "demo.hm.manifest" ), &pRoot ) || !pRoot ) {
		printf( "FAIL startup ( manifest missing from the output dir? )\n" );
		return 1;
	}
	++s_nPass; printf( "PASS startup + manifest load\n" );

	// ---- DPI math ( uDpi = 144 -> 1.5x ) ----
	CHECK( hm_layout_scale() == 1.5, "dpi scale factor 1.5" );
	CHECK( hm_layout_scale_px( 96 ) == 144, "dpi px(96) == 144" );
	CHECK( hm_layout_scale_px( 0 ) == 0, "dpi px(0) == 0" );

	// ---- single-uiroot contract ( second startup refused ) ----
	hm_uiroot* pRoot2 = (hm_uiroot*)1;
	CHECK( hm_lib_startup( &param, _T( "demo.hm.manifest" ), &pRoot2 ) == false,
	       "second uiroot refused" );

	// ---- keelobj tree dump ----
	const HWND hWndFake = (HWND)0x1234;   // mapping fails -> rectRaw nodes, still valid
	unsigned int nNodes = hm_keelobj_dump_tree( pRoot, hWndFake, _T( "hmskin_tree.regression.json" ) );
	CHECK( nNodes > 50, "dump_tree node count > 50" );
	CHECK( _file_contains( _T( "hmskin_tree.regression.json" ), "\"hmskin_tree\"" ),
	       "dump_tree json has tree key" );
	CHECK( _file_contains( _T( "hmskin_tree.regression.json" ), "\"parentId\"" ),
	       "dump_tree json has parentId" );

	// ---- id-based keelobj API contracts ----
	RECT rc = { 0, 0, 0, 0 };
	BOOL bOk = hm_keelobj_get_layout_rect( pRoot, RG_KEELOBJ_MAINBKGND, &rc );
	CHECK( bOk, "get_layout_rect existing id" );
	CHECK( hm_keelobj_get_layout_rect( pRoot, RG_KEELOBJ_MISSING, &rc ) == false,
	       "get_layout_rect missing id -> false" );
	CHECK( hm_keelobj_set_visible( pRoot, RG_KEELOBJ_MAINBKGND, TRUE ) == true,
	       "set_visible existing id" );
	CHECK( hm_keelobj_set_visible( pRoot, RG_KEELOBJ_MISSING, TRUE ) == false,
	       "set_visible missing id -> false" );
	CHECK( hm_keelobj_set_clip_children( pRoot, RG_KEELOBJ_MISSING, TRUE ) == false,
	       "set_clip_children missing id -> false" );

	// ---- text set/get roundtrip ( first text uires of the EVT log WMP ) ----
	CHECK( hm_wmp_set_text( pRoot, RG_KEELOBJ_EVENTLOG, RG_WMPID_EVENTLOG,
	                        _T( "REGRESSION_ROUNDTRIP" ) ) == true,
	       "set_text existing wmp" );
	unsigned int uNeed = hm_wmp_get_text( pRoot, RG_KEELOBJ_EVENTLOG, RG_WMPID_EVENTLOG,
	                                      NULL, 0 );
	CHECK( uNeed == 20 + 1, "get_text length query == len+1" );
	TCHAR szBuf[ 64 ] = { 0 };
	unsigned int uGot = hm_wmp_get_text( pRoot, RG_KEELOBJ_EVENTLOG, RG_WMPID_EVENTLOG,
	                                     szBuf, 64 );
	CHECK( uGot == 20 && _tcscmp( szBuf, _T( "REGRESSION_ROUNDTRIP" ) ) == 0,
	       "get_text roundtrip text" );
	CHECK( hm_wmp_set_text( pRoot, RG_KEELOBJ_MISSING, RG_WMPID_EVENTLOG, _T("x") ) == false,
	       "set_text missing keelobj -> false" );
	CHECK( hm_wmp_get_text( pRoot, RG_KEELOBJ_MISSING, RG_WMPID_EVENTLOG, szBuf, 64 ) == 0,
	       "get_text missing keelobj -> 0" );

	// ---- renderer override contract ----
	CHECK( hm_set_drawtool_all( pRoot, HM_DRAWTOL_GDI ) == true,
	       "set_drawtool_all valid enum" );
	CHECK( hm_set_drawtool_all( pRoot, 99 ) == false,
	       "set_drawtool_all invalid enum -> false" );

	// ---- disconnect safety on unknown handles ( no crash + idempotent ) ----
	CHECK( hm_wndpropid_disconnect( pRoot, hWndFake, 21 ) == true,
	       "disconnect unknown hwnd -> true ( idempotent no-op )" );

	// ---- NC-aware coordinate mapping ( 2026-11-01 menu-click regression ) ----
	// the dump maps every rect via mapPosition CLIENT. K6 ( wndarea root,
	// window origin ) must land at exactly -( clientOrigin - windowOrigin ),
	// measured independently here via Win32; K8 ( rootmenu, CS window type,
	// docked top: inset 20, offset 54, thickness 26 at 96dpi ) must land at
	// K6 + decoder geometry. the input-dependent conversion bug put every
	// rect at a constant offset - K8 off by inset*scale - menu and caption
	// clicks went dead while rendering stayed fine.
	{
		HWND hWndMap = ::CreateWindowEx( 0, _T("STATIC"), _T("rgmap"),
			WS_OVERLAPPEDWINDOW, 0, 0, 400, 300, NULL, NULL,
			(HINSTANCE)::GetModuleHandle( NULL ), NULL );
		CHECK( hWndMap != NULL, "mapcase window created" );
		CHECK( hm_wndpropid_connect( pRoot, hWndMap, 258 ) == true,
		       "mapcase connect PropId 258" );
		RECT rcK6 = { 0, 0, 0, 0 }, rcK8 = { 0, 0, 0, 0 };
		hm_keelobj_dump_tree( pRoot, hWndMap, _T( "hmskin_tree.mapcase.json" ) );
		BOOL bGot6 = _find_node_rect( _T( "hmskin_tree.mapcase.json" ), 6, &rcK6 );
		BOOL bGot8 = _find_node_rect( _T( "hmskin_tree.mapcase.json" ), 8, &rcK8 );
		POINT ptClient00 = { 0, 0 };
		RECT rcWndMap;
		::ClientToScreen( hWndMap, &ptClient00 );
		::GetWindowRect( hWndMap, &rcWndMap );
		int nDx = ptClient00.x - rcWndMap.left;   // window -> client shift
		int nDy = ptClient00.y - rcWndMap.top;
		CHECK( bGot6 && rcK6.left == -nDx && rcK6.top == -nDy,
		       "map K6 window-origin == -clientDelta ( win32 oracle )" );
		RECT rcWant8 = {
			hm_layout_scale_px( 20 ) + rcK6.left,  hm_layout_scale_px( 54 ) + rcK6.top,
			rcK6.right - hm_layout_scale_px( 20 ),  hm_layout_scale_px( 54 + 26 ) + rcK6.top };
		CHECK( bGot8 && abs( rcK8.left - rcWant8.left ) <= 1 && abs( rcK8.top - rcWant8.top ) <= 1
		       && abs( rcK8.right - rcWant8.right ) <= 1 && abs( rcK8.bottom - rcWant8.bottom ) <= 1,
		       "map K8 rootmenu == K6 + dock geometry ( off-origin invariant )" );
		// warm_render: offscreen first-render pass ( startup-flash fix ) -
		// contract checks only, the visual effect is demo/e2e territory.
		CHECK( hm_lib_warm_render( pRoot, hWndMap ) == true,
		       "warm_render valid args" );
		CHECK( hm_lib_warm_render( NULL, hWndMap ) == false,
		       "warm_render null root -> false" );
		CHECK( hm_lib_warm_render( pRoot, NULL ) == false,
		       "warm_render null hwnd -> false" );
		CHECK( hm_wndpropid_disconnect( pRoot, hWndMap, 258 ) == true,
		       "mapcase disconnect" );
		::DestroyWindow( hWndMap );
	}

	// ---- MsgOutEditor v1b ( WMP88 hm_wmp_msgout SELF-OWNS scrolling on K2:
	// viewport wheel -> core, extent growth -> stick/DND, bar binding, evt10
	// inertia stream ). all assertions font-independent: scroll top comes
	// from the front-door getter, input from REAL messages ( SendMessage ).
	{
		printf( "msgoutcase: begin\n" );
		// off-origin on purpose: a client/screen coordinate mix-up in a hit
		// test is invisible while the client origin IS the screen origin.
		HWND hWndScroll = ::CreateWindowEx( 0, _T("STATIC"), _T("rgmsgout"),
			WS_POPUP, 100, 100, 1700, 1200, NULL, NULL,
			(HINSTANCE)::GetModuleHandle( NULL ), NULL );
		CHECK( hWndScroll != NULL, "msgoutcase window created" );
		CHECK( hm_wndpropid_connect( pRoot, hWndScroll, 258 ) == true,
		       "msgoutcase connect PropId 258" );
		hm_keelobj_set_visible( pRoot, 2, TRUE );
		hm_keelobj_set_visible( pRoot, 47, TRUE );
		RECT rcClient = { 0, 0, 0, 0 };
		::GetClientRect( hWndScroll, &rcClient );
		::SendMessage( hWndScroll, WM_SIZE, SIZE_RESTORED,
			MAKELPARAM( rcClient.right - rcClient.left, rcClient.bottom - rcClient.top ) );

		const TCHAR* szDumpMsg = _T( "hmskin_tree.msgoutcase.json" );
		hm_keelobj_dump_tree( pRoot, hWndScroll, szDumpMsg );
		RECT rcK2 = { 0, 0, 0, 0 };
		CHECK( _find_node_rect( szDumpMsg, 2, &rcK2 ), "msgoutcase K2 rect dumped" );

		// (a) 40 appends pin to the bottom.
		const TCHAR* szLong = _T("regression message row with enough length to wrap at 80 percent width");
		const TCHAR* szShort = _T("silent history append");
		int nAppended = 0;
		for ( int i = 0; i < 40; ++i )
			nAppended += hm_msgout_append_text( pRoot, 2, 88, ( i % 2 ) ? 1 : 0, szLong ) ? 1 : 0;
		CHECK( nAppended == 40, "msgoutcase 40 appends accepted" );
		int nTopPinned = 0;
		CHECK( hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopPinned ) && nTopPinned > 0,
		       "msgoutcase 40 rows pin to the bottom" );
		// image item ( png through GDI+ ): accepted, the pinned view follows;
		// a file that does not exist is refused.
		int nTopBeforeImg = nTopPinned;
		CHECK( hm_msgout_append_image( pRoot, 2, 88, 0, _T("image\\msg_screenshot.png"), NULL ) == true,
		       "msgoutcase image item accepted ( png )" );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopPinned );
		CHECK( nTopPinned > nTopBeforeImg, "msgoutcase image grows the extent ( pinned follows )" );
		CHECK( hm_msgout_append_image( pRoot, 2, 88, 0, _T("image\\no_such_file.png"), NULL ) == false,
		       "msgoutcase image missing file -> false" );
		// the paint path ( DRAWSELF -> _render on a memory DC ) must run once
		// under the gate: a WMP missing DRAWSELF in its RegEvts paints nothing.
		CHECK( hm_lib_warm_render( pRoot, hWndScroll ) == true,
		       "msgoutcase warm render ( _render path ) after appends" );

		// (b) REAL wheel up one notch == exactly one step; wheel over the bar
		// strip is the bar's own fine input ( no content jump ).
		POINT ptContent = { rcK2.left + hm_layout_scale_px( 50 ), rcK2.top + hm_layout_scale_px( 50 ) };
		::ClientToScreen( hWndScroll, &ptContent );
		LPARAM lpContent = MAKELPARAM( ptContent.x, ptContent.y );
		const int nStep = hm_layout_scale_px( 60 );
		::SendMessage( hWndScroll, WM_MOUSEWHEEL,
			MAKEWPARAM( 0, (SHORT)( 1 * WHEEL_DELTA ) ), lpContent );
		int nTopNow = 0;
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		CHECK( nTopNow == nTopPinned - nStep,
		       "msgoutcase wheel up 1 notch -> one step" );

		// (c) scrolled up: appends keep the position ( DND ).
		for ( int i = 0; i < 5; ++i )
			hm_msgout_append_text( pRoot, 2, 88, 0, szShort );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		CHECK( nTopNow == nTopPinned - nStep,
		       "msgoutcase scrolled-up appends keep the position ( DND )" );

		// (d) huge wheel down: re-pins lower and clamps there.
		::SendMessage( hWndScroll, WM_MOUSEWHEEL,
			MAKEWPARAM( 0, (SHORT)( -10 * WHEEL_DELTA ) ), lpContent );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		int nTopRePinned = nTopNow;
		CHECK( nTopRePinned > nTopPinned, "msgoutcase overshoot down re-pins lower ( grown )" );
		::SendMessage( hWndScroll, WM_MOUSEWHEEL,
			MAKEWPARAM( 0, (SHORT)( -10 * WHEEL_DELTA ) ), lpContent );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		CHECK( nTopNow == nTopRePinned,
		       "msgoutcase clamp: past-bottom wheel changes nothing" );

		// (d2) REAL thumb drag: press on the track thumb ( parked at the track
		// end while pinned ), move up, release - the view follows. the warm
		// render first runs the bar's paint path, which syncs the track
		// decoder to the current value ( headless windows never get WM_PAINT ).
		hm_lib_warm_render( pRoot, hWndScroll );
		RECT rcK47 = { 0, 0, 0, 0 };
		bool bGotBar = _find_node_rect( szDumpMsg, 47, &rcK47 ) != false;
		POINT ptThumb = { ( rcK47.left + rcK47.right ) / 2,
		                  rcK47.bottom - hm_layout_scale_px( 20 ) - hm_layout_scale_px( 48 ) / 2 };
		POINT ptDrag = { ptThumb.x, ptThumb.y - hm_layout_scale_px( 120 ) };
		::SendMessage( hWndScroll, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptThumb.x, ptThumb.y ) );
		::SendMessage( hWndScroll, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptDrag.x, ptDrag.y ) );
		::SendMessage( hWndScroll, WM_LBUTTONUP, 0, MAKELPARAM( ptDrag.x, ptDrag.y ) );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		CHECK( bGotBar && nTopNow < nTopRePinned && nTopNow >= 0,
		       "msgoutcase thumb drag moves the view" );

		// (d3) arrow buttons: END steps down, START steps up - every click on
		// the bar must reach the scrollbar ( the list stays out of the strip ).
		int nTopBefore = nTopNow;
		POINT ptEnd = { ptThumb.x, rcK47.bottom - hm_layout_scale_px( 10 ) };
		::SendMessage( hWndScroll, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptEnd.x, ptEnd.y ) );
		::SendMessage( hWndScroll, WM_LBUTTONUP, 0, MAKELPARAM( ptEnd.x, ptEnd.y ) );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		CHECK( bGotBar && nTopNow > nTopBefore, "msgoutcase END arrow steps down" );
		int nTopMid = nTopNow;
		POINT ptStart = { ptThumb.x, rcK47.top + hm_layout_scale_px( 10 ) };
		::SendMessage( hWndScroll, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptStart.x, ptStart.y ) );
		::SendMessage( hWndScroll, WM_LBUTTONUP, 0, MAKELPARAM( ptStart.x, ptStart.y ) );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		CHECK( bGotBar && nTopNow < nTopMid, "msgoutcase START arrow steps up" );

		// (e) Ctrl+A + Ctrl+C: every message lands on the clipboard, joined
		// by CRLF. Ctrl is held via SetKeyboardState: the headless session
		// has no focused desktop, so keybd_event never reaches GetKeyState
		// ( measured on the VM: GetKeyState stays 0 after keybd_event ).
		BYTE abKeys[256];
		::GetKeyboardState( abKeys );
		abKeys[VK_CONTROL] = (BYTE)( abKeys[VK_CONTROL] | 0x80 );
		::SetKeyboardState( abKeys );
		::SendMessage( hWndScroll, WM_KEYDOWN, 'A', 0 );
		::SendMessage( hWndScroll, WM_KEYDOWN, 'C', 0 );
		abKeys[VK_CONTROL] = (BYTE)( abKeys[VK_CONTROL] & 0x7F );
		::SetKeyboardState( abKeys );
		CHECK( ::IsClipboardFormatAvailable( CF_TEXT ) || ::IsClipboardFormatAvailable( CF_UNICODETEXT ),
		       "msgoutcase Ctrl+A Ctrl+C -> clipboard text" );
		int nClipLen = -1;
		if ( ::OpenClipboard( hWndScroll ) ) {
			HGLOBAL hMem = (HGLOBAL)::GetClipboardData( CF_UNICODETEXT );
			LPCTSTR pszClip = hMem ? (LPCTSTR)::GlobalLock( hMem ) : NULL;
			if ( pszClip )
				nClipLen = (int)_tcslen( pszClip );
			if ( pszClip )
				::GlobalUnlock( hMem );
			::CloseClipboard();
		}
		int nWantLen = 40 * (int)_tcslen( szLong ) + 5 * (int)_tcslen( szShort ) + 44 * 2;
		CHECK( nClipLen == nWantLen, "msgoutcase clipboard text == all 45 messages joined" );

		// (f) clear: back to the top; API negatives.
		CHECK( hm_msgout_clear( pRoot, 2, 88 ) == true, "msgoutcase clear ok" );
		hm_msgout_get_scroll_top( pRoot, 2, 88, &nTopNow );
		CHECK( nTopNow == 0, "msgoutcase clear returns to the top" );
		CHECK( hm_msgout_append_text( NULL, 2, 88, 0, _T("x") ) == false,
		       "msgoutcase null root -> false" );
		CHECK( hm_msgout_append_text( pRoot, 99999, 88, 0, _T("x") ) == false,
		       "msgoutcase unknown keelobj -> false" );
		CHECK( hm_msgout_append_text( pRoot, 2, 99999, 0, _T("x") ) == false,
		       "msgoutcase unknown wmp -> false" );
		CHECK( hm_msgout_append_text( pRoot, 2, 88, 0, _T("") ) == false,
		       "msgoutcase empty text -> false" );
		CHECK( hm_msgout_get_scroll_top( NULL, 2, 88, &nTopNow ) == false,
		       "msgoutcase getter null root -> false" );

		CHECK( hm_wndpropid_disconnect( pRoot, hWndScroll, 258 ) == true,
		       "msgoutcase disconnect" );
		::DestroyWindow( hWndScroll );
	}

	// ---- popup menu work-area flip ( native TrackPopupMenu parity ) ----
	// BINDMENU sizes the window from the HMENU; a corner anchor must flip
	// the menu back into the work area ( anchor becomes right/bottom edge ).
	// the anchor-edge assertions are menu-size independent, so DPI rounding
	// of the MenuCfg cannot wobble them.
	{
		printf( "popupcase: begin\n" );
		RECT rcWork;
		::SystemParametersInfo( SPI_GETWORKAREA, 0, &rcWork, 0 );
		HWND hWndPop = ::CreateWindowEx( 0, _T("STATIC"), _T("rgpopup"),
			WS_POPUP, rcWork.right - 10, rcWork.bottom - 10, 40, 40, NULL, NULL,
			(HINSTANCE)::GetModuleHandle( NULL ), NULL );
		CHECK( hWndPop != NULL, "popupcase window created" );
		CHECK( hm_wndpropid_connect( pRoot, hWndPop, 21 ) == true,
		       "popupcase connect PopupSkin PropId 21" );
		HMENU hMenu = ::CreatePopupMenu();
		MENUITEMINFO mii;
		memset( &mii, 0, sizeof( mii ) );
		mii.cbSize = sizeof( mii );
		mii.fMask = MIIM_STRING | MIIM_ID;
		mii.fType = MFT_STRING;
		mii.dwTypeData = _T("rg item");
		mii.wID = 301;
		::InsertMenuItem( hMenu, 0, TRUE, &mii );
		// item 1 disabled, item 2 distinct id: keyboard DOWN must SKIP the
		// disabled middle item and land on 2.
		mii.fMask |= MIIM_STATE;
		mii.fState = MF_DISABLED | MF_GRAYED;
		::InsertMenuItem( hMenu, 1, TRUE, &mii );
		mii.fMask = MIIM_STRING | MIIM_ID;
		mii.fState = 0;
		mii.wID = 302;
		::InsertMenuItem( hMenu, 2, TRUE, &mii );
		// trailing separator: a 1px slot, not a full item row.
		mii.fMask = MIIM_FTYPE;
		mii.fType = MFT_SEPARATOR;
		mii.dwTypeData = NULL;
		::InsertMenuItem( hMenu, 3, TRUE, &mii );

		::SendMessage( hWndPop, HMWM_BINDMENU, (WPARAM)hMenu, 0 );
		RECT rcPop;
		::GetWindowRect( hWndPop, &rcPop );
		CHECK( rcPop.right == rcWork.right - 10 && rcPop.bottom == rcWork.bottom - 10,
		       "popupcase corner anchor flips to right/bottom aligned" );
		CHECK( rcPop.left >= rcWork.left && rcPop.top >= rcWork.top
		       && rcPop.right <= rcWork.right && rcPop.bottom <= rcWork.bottom,
		       "popupcase flipped rect inside work area" );

		// mid-work-area anchor: nothing overflows, left/top must stay put.
		::MoveWindow( hWndPop, rcWork.left + 40, rcWork.top + 40, 40, 40, FALSE );
		::SendMessage( hWndPop, HMWM_BINDMENU, (WPARAM)hMenu, 0 );
		::GetWindowRect( hWndPop, &rcPop );
		CHECK( rcPop.left == rcWork.left + 40 && rcPop.top == rcWork.top + 40,
		       "popupcase mid-screen anchor keeps left/top" );
		// separator geometry: 3 full items + a 1px slot, 5 gaps total.
		{
			const int s6 = hm_layout_scale_px( 6 ), h25 = hm_layout_scale_px( 25 );
			CHECK( rcPop.bottom - rcPop.top == 5 * s6 + 3 * h25 + 1,
			       "popupcase separator thins to a 1px slot" );
		}

		// keyboard path ( native parity ): ESC dismisses; on a fresh window
		// DOWN selects item 0 and RETURN activates - WM_COMMAND must land in
		// the queue of the still-alive owner window.
		::SendMessage( hWndPop, WM_KEYDOWN, VK_ESCAPE, 0 );
		CHECK( !::IsWindow( hWndPop ), "popupcase ESC dismisses the popup" );
		// release the slot like popupmenu_show does after its modal pump,
		// or the next connect on PropId 21 hits the exclusive-slot guard.
		CHECK( hm_wndpropid_disconnect( pRoot, hWndPop, 21 ) == true,
		       "popupcase ESC slot released" );

		HWND hWndOwner = ::CreateWindowEx( 0, _T("STATIC"), _T("rgpopowner"),
			WS_POPUP, 0, 0, 10, 10, NULL, NULL,
			(HINSTANCE)::GetModuleHandle( NULL ), NULL );
		hWndPop = ::CreateWindowEx( 0, _T("STATIC"), _T("rgpopup2"),
			WS_POPUP, rcWork.left + 40, rcWork.top + 40, 40, 40, NULL, NULL,
			(HINSTANCE)::GetModuleHandle( NULL ), NULL );
		CHECK( hWndPop != NULL && hWndOwner != NULL, "popupcase key window created" );
		CHECK( hm_wndpropid_connect( pRoot, hWndPop, 21 ) == true,
		       "popupcase key window connect" );
		::SendMessage( hWndPop, HMWM_BINDMENU, (WPARAM)hMenu, (LPARAM)hWndOwner );
		// separator band clicks: absorbed, menu stays ( VM-verified native );
		// a blank-margin click dismisses ( also VM-verified ).
		{
			const int s6 = hm_layout_scale_px( 6 ), h25 = hm_layout_scale_px( 25 );
			::SendMessage( hWndPop, WM_LBUTTONDOWN, MK_LBUTTON,
			               MAKELPARAM( s6 + 10, 4 * s6 + 3 * h25 ) );
			::SendMessage( hWndPop, WM_LBUTTONDOWN, MK_LBUTTON,
			               MAKELPARAM( s6 + 10, 4 * s6 + 3 * h25 - s6 + 1 ) );
			CHECK( ::IsWindow( hWndPop ), "popupcase separator band clicks keep the popup" );
			::SendMessage( hWndPop, WM_LBUTTONDOWN, MK_LBUTTON,
			               MAKELPARAM( 2, h25 / 2 ) );
		}
		CHECK( !::IsWindow( hWndPop ), "popupcase blank-margin click dismisses" );
		CHECK( hm_wndpropid_disconnect( pRoot, hWndPop, 21 ) == true,
		       "popupcase separator-click slot released" );

		hWndPop = ::CreateWindowEx( 0, _T("STATIC"), _T("rgpopup3"),
			WS_POPUP, rcWork.left + 40, rcWork.top + 40, 40, 40, NULL, NULL,
			(HINSTANCE)::GetModuleHandle( NULL ), NULL );
		CHECK( hWndPop != NULL, "popupcase key window recreated" );
		CHECK( hm_wndpropid_connect( pRoot, hWndPop, 21 ) == true,
		       "popupcase key window reconnect" );
		::SendMessage( hWndPop, HMWM_BINDMENU, (WPARAM)hMenu, (LPARAM)hWndOwner );
		::SendMessage( hWndPop, WM_KEYDOWN, VK_DOWN, 0 );
		::SendMessage( hWndPop, WM_KEYDOWN, VK_DOWN, 0 );   // skips the disabled middle item
		::SendMessage( hWndPop, WM_KEYDOWN, VK_RETURN, 0 );
		MSG msgK;
		BOOL bGotCmd = FALSE;
		while ( ::PeekMessage( &msgK, NULL, 0, 0, PM_REMOVE ) ) {
			if ( msgK.message == WM_COMMAND && LOWORD( msgK.wParam ) == 302 )
				bGotCmd = TRUE;
		}
		CHECK( bGotCmd, "popupcase key down skips disabled, return -> WM_COMMAND 302" );
		CHECK( !::IsWindow( hWndPop ), "popupcase return closes the popup" );

		::DestroyMenu( hMenu );
		CHECK( hm_wndpropid_disconnect( pRoot, hWndPop, 21 ) == true,
		       "popupcase disconnect" );
		::DestroyWindow( hWndOwner );
	}

	// ---- wcmp step 1: WXSS + CSS layout on the real parking page styles ----
	{
		printf( "csslayoutcase: begin\n" );
		hm_wxss_sheet sheet;
		bool bParsed = true;
		const TCHAR* s_aryCss[] = { _T( "wxss\\app.wxss" ), _T( "wxss\\navigation-bar.wxss" ), _T( "wxss\\parking.wxss" ) };
		for ( int i = 0; i < 3; ++i ) {
			std::wstring strCss;
			if ( !_read_utf8_file( s_aryCss[ i ], strCss ) || !hm_wxss_parse( strCss.c_str(), sheet ) )
				bParsed = false;
		}
		CHECK( bParsed && sheet.m_containerRules.size() >= 40, "csslayoutcase parsed the three real wxss files" );
		bool bNoSkippedSelector = true;
		for ( size_t i = 0; i < sheet.m_containerDiagnostics.size(); ++i ) {
			if ( sheet.m_containerDiagnostics[ i ].compare( 0, 16, "skipped selector" ) == 0 ) {
				bNoSkippedSelector = false;
				printf( "      %s\n", sheet.m_containerDiagnostics[ i ].c_str() );
			}
		}
		CHECK( bNoSkippedSelector, "csslayoutcase every selector in the real files is supported" );

		// viewports: iPhone 6/7/8, iPhone 12-14, a Xiaomi/Huawei-class Android, a Pixel
		static const double s_aryView[ 4 ][ 2 ] = { { 375, 667 }, { 390, 844 }, { 360, 780 }, { 412, 915 } };
		for ( int v = 0; v < 4; ++v ) {
			const double W = s_aryView[ v ][ 0 ], H = s_aryView[ v ][ 1 ];
			char szName[ 160 ];
			hm_css_node* page = _build_parking_page();
			hm_wxss_compute( sheet, page, W, H );
			hm_css_metrics_fake fake;
			hm_css_layout_ctx ctx;
			ctx.m_pMetrics = &fake;
			CHECK( hm_css_layout( page, W, H, ctx ), "csslayoutcase layout runs" );

			// navigation bar: 44px ( --height via var(), calc(), env() ), title centered
			hm_css_node* nav = _at( page, 0 );
			hm_css_node* inner = _at( nav, 0 );
			hm_css_node* left = _at( inner, 0 );
			hm_css_node* center = _at( inner, 1 );
			hm_css_node* title = _at( center, 0 );
			sprintf_s( szName, "csslayoutcase %dx%d page + navigation bar", (int)W, (int)H );
			CHECK( _check_rect( "page", page, 0, 0, W, H )
			       && _check_rect( "nav", nav, 0, 0, W, 44 )
			       && _check_rect( "inner", inner, 0, 0, W, 44 )
			       && _check_rect( "left", left, 0, 0, 16, 44 )
			       && _check_rect( "center", center, 16, 0, W - 16, 44 )
			       && _check_rect( "title", title, 16 + ( W - 16 - 34 ) / 2, ( 44 - 23.8 ) / 2, 34, 23.8 ), szName );

			// page container ( flex: 1 of the page minus the nav bar, above the 50px tab area )
			hm_css_node* container = _at( page, 1 );
			hm_css_node* bar = _at( container, 0 );
			hm_css_node* item0 = _at( bar, 0 );
			hm_css_node* item1 = _at( bar, 1 );
			hm_css_node* item2 = _at( bar, 2 );
			hm_css_node* box = _at( bar, 3 );
			hm_css_node* input = _at( box, 0 );
			hm_css_node* btn = _at( bar, 4 );
			// rpx rounds down value by value ( step 4-2c ): every box below is the sum
			// of its rounded parts, composed the way the stylesheet composes it
			const double dChipW = 2 * _rpx( 24, W ) + 2 * _rpx( 28, W );     // the padding + two 28rpx glyphs
			const double dChipH = 2 * _rpx( 10, W ) + 1.4 * _rpx( 28, W );   // the padding + the 28rpx line
			const double dBoxH = _rpx( 64, W ), dBarH = 2 * _rpx( 12, W ) + dBoxH;   // the search box is the bar's tallest child
			const double dItemY = 44 + _rpx( 12, W ) + ( dBoxH - dChipH ) / 2;      // the items sit centered in the bar
			const double dSearchX = _rpx( 24, W ) + 3 * ( dChipW + _rpx( 16, W ) ) + _rpx( 8, W );
			const double dBtnX = W - _rpx( 24, W ) - dChipW, dBoxW = dBtnX - _rpx( 12, W ) - dSearchX;
			sprintf_s( szName, "csslayoutcase %dx%d filter bar ( flex row, grow, center )", (int)W, (int)H );
			CHECK( _check_rect( "container", container, 0, 44, W, H - 94 )
			       && _check_rect( "bar", bar, 0, 44, W, dBarH )
			       && _check_rect( "item0", item0, _rpx( 24, W ), dItemY, dChipW, dChipH )
			       && _check_rect( "item1", item1, _rpx( 24, W ) + dChipW + _rpx( 16, W ), dItemY, dChipW, dChipH )
			       && _check_rect( "item2", item2, _rpx( 24, W ) + 2 * ( dChipW + _rpx( 16, W ) ), dItemY, dChipW, dChipH )
			       && _check_rect( "search-box", box, dSearchX, 44 + _rpx( 12, W ), dBoxW, dBoxH )
			       && _check_rect( "search-input", input, dSearchX + _rpx( 16, W ), 44 + _rpx( 12, W ), dBoxW - 2 * _rpx( 16, W ), dBoxH )
			       && _check_rect( "search-btn", btn, dBtnX, dItemY, dChipW, dChipH ), szName );

			// scroll area: flex: 1 under the bar, content taller than the box is reported as the extent
			hm_css_node* area = _at( container, 1 );
			hm_css_node* list = _at( area, 0 );
			const double dAreaY = 44 + dBarH;
			// one card: 24rpx padding around an info column of title + location + meta
			const double dTitleH = 1.4 * _rpx( 30, W ), dLocH = 1.4 * _rpx( 24, W );
			const double dTypeH = 2 * _rpx( 6, W ) + 1.4 * _rpx( 22, W ), dValueH = 1.4 * _rpx( 36, W ), dUnitH = 1.4 * _rpx( 22, W );
			const double dMetaH = ( dTypeH > dValueH ) ? dTypeH : dValueH;
			const double dInfoH = dTitleH + _rpx( 12, W ) + dLocH + _rpx( 16, W ) + dMetaH;
			const double dImgH = _rpx( 150, W );
			// the image may be the taller one ( the rounding decides ): the info column is
			// stretched to it and space-between spreads what is left over the two gaps
			const double dInfoBoxH = ( dInfoH > dImgH ) ? dInfoH : dImgH, dGap = ( dInfoBoxH - dInfoH ) / 2;
			const double dCardH = dInfoBoxH + 2 * _rpx( 24, W );
			const double dListH = 4 * _rpx( 20, W ) + 2 * dCardH;   // the padding, two cards, their bottom margins
			const double dMoreH = 2 * _rpx( 32, W ) + 1.4 * _rpx( 26, W );
			sprintf_s( szName, "csslayoutcase %dx%d scroll area ( flex: 1 + content extent )", (int)W, (int)H );
			CHECK( _check_rect( "scrollarea", area, 0, dAreaY, W, H - 94 - dBarH )
			       && _near( area->m_dContentH, dListH + dMoreH + _rpx( 20, W ) )
			       && _near( list->m_dH, dListH ), szName );   // the last card margin counts ( list has padding )

			// card: image fixed, info flex: 1, space-between column, baseline-aligned price
			hm_css_node* card0 = _at( list, 0 );
			hm_css_node* image = _at( card0, 0 );
			hm_css_node* info = _at( card0, 1 );
			hm_css_node* ttl = _at( info, 0 );
			hm_css_node* loc = _at( info, 1 );
			hm_css_node* meta = _at( info, 2 );
			hm_css_node* type = _at( meta, 0 );
			hm_css_node* price = _at( meta, 1 );
			hm_css_node* value = _at( price, 0 );
			hm_css_node* unit = _at( price, 1 );
			const double dCardY = dAreaY + _rpx( 20, W ), dInfoY = dCardY + _rpx( 24, W );
			const double dInfoX = 2 * _rpx( 24, W ) + _rpx( 200, W ) + _rpx( 24, W ), dInfoW = W - dInfoX - 2 * _rpx( 24, W );
			const double dLocY = dInfoY + dTitleH + dGap + _rpx( 12, W ), dMetaY = dLocY + dLocH + dGap + _rpx( 16, W );
			// "3000" is four ASCII glyphs of 36rpx, "yuan / month" two CJK ones and one ASCII of 22rpx
			const double dValueW = 2 * _rpx( 36, W ), dUnitW = 2.5 * _rpx( 22, W );
			const double dPriceW = dValueW + _rpx( 4, W ) + dUnitW, dPriceX = W - 2 * _rpx( 24, W ) - dPriceW;
			// the unit sits on the value's baseline ( align-items: baseline )
			const double dUnitY = dMetaY + ( dValueH - _rpx( 36, W ) ) / 2 + 0.8 * _rpx( 36, W )
			                     - ( ( dUnitH - _rpx( 22, W ) ) / 2 + 0.8 * _rpx( 22, W ) );
			sprintf_s( szName, "csslayoutcase %dx%d card ( shrink:0 image, flex:1 info, space-between )", (int)W, (int)H );
			CHECK( _check_rect( "card0", card0, _rpx( 24, W ), dCardY, W - 2 * _rpx( 24, W ), dCardH )
			       && _check_rect( "image", image, 2 * _rpx( 24, W ), dInfoY, _rpx( 200, W ), _rpx( 150, W ) )
			       && _check_rect( "info", info, dInfoX, dInfoY, dInfoW, dInfoBoxH )
			       && _check_rect( "title", ttl, dInfoX, dInfoY, dInfoW, dTitleH )
			       && _check_rect( "location", loc, dInfoX, dLocY, dInfoW, dLocH )
			       && _check_rect( "location-icon", _at( loc, 0 ), dInfoX, dLocY, 2 * _rpx( 24, W ), dLocH )
			       && _check_rect( "location-text", _at( loc, 1 ), dInfoX + 2 * _rpx( 24, W ) + _rpx( 8, W ), dLocY, 4 * _rpx( 24, W ), dLocH )
			       && _check_rect( "meta", meta, dInfoX, dMetaY, dInfoW, dMetaH )
			       && _check_rect( "type", type, dInfoX, dMetaY + ( dMetaH - dTypeH ) / 2, 2 * _rpx( 16, W ) + 2 * _rpx( 22, W ), dTypeH )
			       && _check_rect( "price", price, dPriceX, dMetaY, dPriceW, dValueH )
			       && _check_rect( "price-value", value, dPriceX, dMetaY, dValueW, dValueH )
			       && _check_rect( "price-unit", unit, dPriceX + dValueW + _rpx( 4, W ), dUnitY, dUnitW, dUnitH ), szName );

			// second card + footer inside the scroll content
			hm_css_node* card1 = _at( list, 1 );
			hm_css_node* price1 = _at( _at( _at( card1, 1 ), 2 ), 1 );
			hm_css_node* more = _at( area, 1 );
			hm_css_node* safe = _at( area, 2 );
			const double dCard1Y = dCardY + dCardH + _rpx( 20, W );
			const double dValueW1 = 1.5 * _rpx( 36, W ), dPriceW1 = dValueW1 + _rpx( 4, W ) + _rpx( 22, W );   // "120" + one CJK glyph
			sprintf_s( szName, "csslayoutcase %dx%d second card + footer", (int)W, (int)H );
			CHECK( _check_rect( "card1", card1, _rpx( 24, W ), dCard1Y, W - 2 * _rpx( 24, W ), dCardH )
			       && _check_rect( "card1 price ( 120 wan )", price1, W - 2 * _rpx( 24, W ) - dPriceW1,
			                         dCard1Y + _rpx( 24, W ) + dTitleH + dGap + _rpx( 12, W ) + dLocH + dGap + _rpx( 16, W ), dPriceW1, dValueH )
			       && _check_rect( "load-more", more, 0, dAreaY + dListH, W, dMoreH )
			       && _check_rect( "safe-bottom", safe, 0, dAreaY + dListH + dMoreH, W, _rpx( 20, W ) ), szName );
			if ( v == 0 ) {
				// cascade: compound selector, inherited text, custom property, rpx
				CHECK( page->m_style.m_eDisplay == HM_CSS_DISPLAY_FLEX
				       && page->m_style.m_eFlexDirection == HM_CSS_FLEX_COLUMN
				       && page->m_style.m_eBoxSizing == HM_CSS_BORDER_BOX
				       && page->m_style.m_bBackground && page->m_style.m_clrBackground == RGB( 245, 245, 245 )
				       && _near( page->m_style.m_padding.m_bottom.m_dValue, 50.0 ),
				       "csslayoutcase page rule ( flex column, #f5f5f5, calc padding )" );
				CHECK( inner->m_style.m_mapVars.count( _T( "--height" ) ) && inner->m_style.m_mapVars[ _T( "--height" ) ] == _T( "44px" ),
				       "csslayoutcase custom property --height inherited through the nav tree" );
				CHECK( item0->m_style.m_bBackground && item0->m_style.m_clrBackground == RGB( 0x07, 0xc1, 0x60 )
				       && item0->m_style.m_clrText == RGB( 255, 255, 255 )
				       && _near( item0->m_style.m_radius[ 0 ].m_dValue, 16.0 )
				       && _near( item0->m_style.m_radius[ 3 ].m_dValue, 16.0 )
				       && item0->m_style.m_eTextAlign == HM_CSS_TEXT_ALIGN_CENTER
				       && !item1->m_style.m_bBackground,
				       "csslayoutcase .filter-item.active ( compound selector ) beats .filter-item" );
				CHECK( _near( title->m_style.m_dFontSize, 17.0 ) && title->m_style.m_nFontWeight == 700
				       && _near( _at( item0, 0 )->m_style.m_dFontSize, 14.0 )
				       && _at( item0, 0 )->m_style.m_clrText == RGB( 255, 255, 255 ),
				       "csslayoutcase text properties inherit ( 17px bold title, rpx font, white text )" );
				CHECK( input->m_style.m_dFlexGrow == 1.0 && _near( input->m_style.m_flexBasis.m_dValue, 0.0 )
				       && image->m_style.m_dFlexShrink == 0.0
				       && _near( meta->m_style.m_margin.m_top.m_dValue, 8.0 ),
				       "csslayoutcase flex: 1 / flex-shrink: 0 / margin-top parse" );

				// the engine's own metrics: sanity only ( font dependent )
				hm_css_metrics_gdiplus gdi;
				ctx.m_pMetrics = &gdi;
				CHECK( hm_css_layout( page, W, H, ctx ) && ttl->m_dH > 0.0 && btn->m_dW > 0.0 && price->m_dW > 0.0,
				       "csslayoutcase GDI+ metrics ( real fonts ) layout" );
			}
			delete page;
		}
	}

	// ---- shutdown ( must simply complete ) ----
	hm_lib_shutdown( pRoot );
	++s_nPass; printf( "PASS shutdown\n" );

	// session-per-process: shutdown destroyed the uiroot, but the session
	// flag still refuses a restart ( one skin session per process ).
	hm_uiroot* pRootRestart = NULL;
	CHECK( hm_lib_startup( &param, _T( "demo.hm.manifest" ), &pRootRestart ) == false,
	       "startup after shutdown refused ( session-per-process )" );

	printf( "HMSkinRegression: %d passed, %d failed\n", s_nPass, s_nFail );
	printf( "HMSkinRegression: %s\n", s_nFail ? "FAILED" : "ALL GREEN" );
	return s_nFail;
}
