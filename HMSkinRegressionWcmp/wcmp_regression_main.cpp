// HMSkinRegressionWcmp: headless gate for hm_manifest_wcmp ( doc/WCMP.md
// step 2 ) - a mini-program PAGE loaded through the ordinary startup path
// and laid out / painted by the engine, plus the WXML parser contract and a
// smoke over every wxml of the north-star project. a page skin is its own
// session ( one skin session per process ), hence a second exe. exit code =
// failed cases. the page is also rendered to wcmp_parking.png ( next to the
// exe ) for visual review.

#include <windows.h>
#include <stdio.h>
#include <tchar.h>
#include <string>
#include <stdlib.h>
#include <wchar.h>
#include <math.h>
//for gdiplus begin
#include <unknwn.h>
#include <Rpc.h>
#include <gdiplus.h>
//for gdiplus end
#include "hmskin.h"
#include "hmskin_event_listener_base.h"
#include "hmskin_event_defs.h"
#include "win\frame\hm_keel_obj.h"
#include "win\wcmp\hm_wxss.h"
#include "win\wcmp\hm_wxml.h"
#include "win\wcmp\hm_css_layout.h"

static int s_nFail = 0;
static int s_nPass = 0;

#define CHECK( cond, name ) \
	do { \
		if ( cond ) { ++s_nPass; printf( "PASS %s\n", name ); } \
		else { ++s_nFail; printf( "FAIL %s\n", name ); } \
	} while ( 0 )

class regression_listener : public hmskin_event_listener_base {
public:
	regression_listener() : m_nBtnClick( 0 ), m_bVerbose( false ) {}
	virtual void onHKSkinEvent( unsigned int uEvent, void*, void* ) {
		if ( uEvent == HMSKIN_EVENT_BTN_CLICK ) {
			++m_nBtnClick;
			if ( m_bVerbose )
				printf( "hmskin: button clicked ( HMSKIN_EVENT_BTN_CLICK )\n" );
		}
	}
	int m_nBtnClick;
	bool m_bVerbose;   // the preview host echoes the events on its console
};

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
	if ( bytes.compare( 0, 3, "\xef\xbb\xbf" ) == 0 )
		bytes.erase( 0, 3 );
	int nWide = ::MultiByteToWideChar( CP_UTF8, 0, bytes.data(), (int)bytes.size(), NULL, 0 );
	strOut.resize( nWide );
	if ( nWide > 0 )
		::MultiByteToWideChar( CP_UTF8, 0, bytes.data(), (int)bytes.size(), &strOut[ 0 ], nWide );
	return true;
}

static hm_css_node* _at( hm_css_node* pNode, int idx ) {
	return ( idx >= 0 && idx < (int)pNode->m_containerChildren.size() ) ? pNode->m_containerChildren[ idx ] : NULL;
}

static int _count( hm_css_node* pNode ) {
	int n = 1;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		n += _count( pNode->m_containerChildren[ i ] );
	return n;
}

static bool _has_class( hm_css_node* pNode, const TCHAR* szCls ) {
	if ( pNode->HasClass( hm_wxss_string( szCls ) ) )
		return true;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
		if ( _has_class( pNode->m_containerChildren[ i ], szCls ) )
			return true;
	}
	return false;
}

static LONG _px( double dLogical ) {
	return (LONG)( dLogical * hm_layout_scale() + 0.5 );
}

// the element's rect == ( x, y, w, h ) in logical px, per-edge scaled
// nTolPx: text-dependent boxes ( real fonts ) get a few px of slack
static bool _qr( hm_uiroot* pRoot, const TCHAR* szClass, int nIndex, double x, double y, double w, double h, int nTolPx = 1 ) {
	RECT rc;
	if ( !hm_wcmp_query_rect( pRoot, szClass, nIndex, &rc ) ) {
		printf( "      %ls[%d]: not found\n", szClass, nIndex );
		return false;
	}
	bool bOk = abs( (int)( rc.left - _px( x ) ) ) <= nTolPx && abs( (int)( rc.top - _px( y ) ) ) <= nTolPx
	        && abs( (int)( rc.right - _px( x + w ) ) ) <= nTolPx && abs( (int)( rc.bottom - _px( y + h ) ) ) <= nTolPx;
	if ( !bOk )
		printf( "      %ls[%d]: got (%ld, %ld, %ld, %ld) want (%ld, %ld, %ld, %ld)\n", szClass, nIndex,
		        rc.left, rc.top, rc.right, rc.bottom, _px( x ), _px( y ), _px( x + w ), _px( y + h ) );
	return bOk;
}

// the keelobj subtree drawn into a 32-bit DIB, saved as PNG; a magenta
// backdrop shows every pixel the page left unpainted
static bool _save_png( HWND hWnd, hm_keel_obj* pKeelObj, const TCHAR* szPath ) {
	RECT rc;
	::GetClientRect( hWnd, &rc );
	int cx = rc.right - rc.left, cy = rc.bottom - rc.top;
	if ( cx <= 0 || cy <= 0 )
		return false;
	BITMAPINFO bi;
	memset( &bi, 0, sizeof( bi ) );
	bi.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
	bi.bmiHeader.biWidth = cx;
	bi.bmiHeader.biHeight = -cy;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	void* pBits = NULL;
	HDC hDCWnd = ::GetDC( hWnd );
	HDC hDCMem = ::CreateCompatibleDC( hDCWnd );
	HBITMAP hBmp = ::CreateDIBSection( hDCMem, &bi, DIB_RGB_COLORS, &pBits, NULL, 0 );
	HGDIOBJ hBmpOld = ::SelectObject( hDCMem, hBmp );
	RECT rcAll = { 0, 0, cx, cy };
	HBRUSH hBrush = ::CreateSolidBrush( RGB( 255, 0, 255 ) );
	::FillRect( hDCMem, &rcAll, hBrush );
	::DeleteObject( hBrush );
	pKeelObj->doDrawAll( hDCMem, hWnd );
	Gdiplus::Bitmap bmp( hBmp, NULL );
	CLSID clsidPng;
	::CLSIDFromString( _T( "{557CF406-1A04-11D3-9A73-0000F81EF32E}"), &clsidPng );
	Gdiplus::Status st = bmp.Save( szPath, &clsidPng, NULL );
	::SelectObject( hDCMem, hBmpOld );
	::DeleteObject( hBmp );
	::DeleteDC( hDCMem );
	::ReleaseDC( hWnd, hDCWnd );
	return st == Gdiplus::Ok;
}

// the subtree rendered into a 32-bit DIB, one pixel read back: the state a
// WMP paints right now, no screen needed
static bool _pixel_at( HWND hWnd, hm_keel_obj* pKeelObj, int x, int y, COLORREF& clr ) {
	RECT rc;
	::GetClientRect( hWnd, &rc );
	int cx = rc.right - rc.left, cy = rc.bottom - rc.top;
	if ( cx <= 0 || cy <= 0 || x < 0 || y < 0 || x >= cx || y >= cy )
		return false;
	BITMAPINFO bi;
	memset( &bi, 0, sizeof( bi ) );
	bi.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
	bi.bmiHeader.biWidth = cx;
	bi.bmiHeader.biHeight = -cy;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	void* pBits = NULL;
	HDC hDCWnd = ::GetDC( hWnd );
	HDC hDCMem = ::CreateCompatibleDC( hDCWnd );
	HBITMAP hBmp = ::CreateDIBSection( hDCMem, &bi, DIB_RGB_COLORS, &pBits, NULL, 0 );
	HGDIOBJ hBmpOld = ::SelectObject( hDCMem, hBmp );
	RECT rcAll = { 0, 0, cx, cy };
	HBRUSH hBrush = ::CreateSolidBrush( RGB( 255, 0, 255 ) );
	::FillRect( hDCMem, &rcAll, hBrush );
	::DeleteObject( hBrush );
	pKeelObj->doDrawAll( hDCMem, hWnd );
	const BYTE* p = (const BYTE*)pBits + (size_t)y * cx * 4 + (size_t)x * 4;
	clr = RGB( p[ 2 ], p[ 1 ], p[ 0 ] );
	::SelectObject( hDCMem, hBmpOld );
	::DeleteObject( hBmp );
	::DeleteDC( hDCMem );
	::ReleaseDC( hWnd, hDCWnd );
	return true;
}

// ---- preview host: --show [seconds] -------------------------------------
// a real window with the page on the desktop ( double-click
// tools\show_wcmp.cmd on the VM desktop ). a page skin is its own session,
// so this exe doubles as the host; seconds > 0 closes the window again (
// lets the gate run the same path headless ).
static LRESULT CALLBACK _host_wnd_proc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {
	if ( uMsg == WM_TIMER ) {
		::DestroyWindow( hWnd );
		return 0;
	}
	if ( uMsg == WM_DESTROY ) {
		::PostQuitMessage( 0 );
		return 0;
	}
	return ::DefWindowProc( hWnd, uMsg, wParam, lParam );
}

static int _show( HINSTANCE hInst, const TCHAR* szPage, int nSeconds ) {
	::SetProcessDPIAware();
	regression_listener listener;
	listener.m_bVerbose = true;
	hm_startup_param param( hInst, &listener, 144 );
	hm_uiroot* pRoot = NULL;
	if ( !hm_lib_startup( &param, szPage, &pRoot ) || !pRoot ) {
		printf( "hmskin: cannot load the page %ls ( assets next to the exe? )\n", szPage );
		return 1;
	}
	WNDCLASS wc;
	memset( &wc, 0, sizeof( wc ) );
	wc.lpfnWndProc = _host_wnd_proc;
	wc.hInstance = hInst;
	wc.hCursor = ::LoadCursor( NULL, IDC_ARROW );
	wc.hbrBackground = NULL;   // the skin paints every pixel
	wc.lpszClassName = _T( "hm_wcmp_page" );
	::RegisterClass( &wc );
	// 375 x 667 logical page at the 1.5x scale
	RECT rc = { 0, 0, 562, 1000 };
	::AdjustWindowRectEx( &rc, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, FALSE, 0 );
	HWND hWnd = ::CreateWindowEx( 0, _T( "hm_wcmp_page" ), szPage,
	                              WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
	                              rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, hInst, NULL );
	if ( !hWnd ) {
		printf( "hmskin: host window not created\n" );
		return 1;
	}
	hm_wndpropid_connect( pRoot, hWnd, 258 );
	hm_lib_warm_render( pRoot, hWnd );   // created hidden: burn the first-run costs offscreen
	::ShowWindow( hWnd, SW_SHOW );
	::UpdateWindow( hWnd );
	bool bVisible = ::IsWindowVisible( hWnd ) != FALSE;   // the gate cannot look: ask the OS
	if ( nSeconds > 0 )
		::SetTimer( hWnd, 1, nSeconds * 1000, NULL );
	MSG msg;
	while ( ::GetMessage( &msg, NULL, 0, 0 ) > 0 ) {
		::TranslateMessage( &msg );
		::DispatchMessage( &msg );
	}
	hm_wndpropid_disconnect( pRoot, hWnd, 258 );
	hm_lib_shutdown( pRoot );
	printf( "hmskin: page host closed ( window visible: %s )\n", bVisible ? "yes" : "NO" );
	// a session without a desktop never reports a visible window: only an
	// interactive run ( no auto-close ) fails on it
	return ( bVisible || nSeconds > 0 ) ? 0 : 2;
}

// wmain on purpose: MSVC only recognizes the NAME wmain as the wide entry
// ( main( int, wchar_t** ) silently receives narrow strings )
int wmain( int argc, wchar_t** argv ) {
	// crash-resilient output: unbuffered stdout keeps every PASS line that
	// preceded a crash inside the harness log
	setvbuf( stdout, NULL, _IONBF, 0 );
	printf( "HMSkinRegressionWcmp: begin ( page skin gate )\n" );
	// --show [seconds] [page]: a number closes the window after that many
	// seconds, anything else names the page - a path, or a bare page name
	// under wcmp\pages ( "btntest" -> wcmp\pages\btntest\btntest.wxml )
	if ( argc >= 2 && wcscmp( argv[ 1 ], L"--show" ) == 0 ) {
		const TCHAR* szPage = _T( "wcmp\\pages\\parking\\parking.wxml" );
		int nSeconds = 0;
		static wchar_t s_szPage[ 320 ];
		for ( int a = 2; a < argc; ++a ) {
			if ( iswdigit( argv[ a ][ 0 ] ) ) {
				nSeconds = _wtoi( argv[ a ] );
			} else if ( wcschr( argv[ a ], L'\\' ) || wcschr( argv[ a ], L'/' ) ) {
				szPage = argv[ a ];
			} else {
				swprintf_s( s_szPage, 320, L"wcmp\\pages\\%s\\%s.wxml", argv[ a ], argv[ a ] );
				szPage = s_szPage;
			}
		}
		return _show( (HINSTANCE)::GetModuleHandle( NULL ), szPage, nSeconds );
	}

	// ---- wxml parser contract ( inline markup ) ----
	{
		printf( "wxmlparse: begin\n" );
		hm_wxml_ctx ctxEmpty;
		hm_css_node root;
		bool bParsed = hm_wxml_parse(
			_T( "<!-- c --><view class=\"a {{x}} b\" hover-class=\"h\" data-n=7 scroll-y>" )
			_T( "<text>{{item.name}} static</text><image src=\"/i/x.png\"/>" )
			_T( "<block wx:if=\"{{false}}\"><view class=\"gone\"/></block></view>" ),
			&root, ctxEmpty );
		hm_css_node* view = _at( &root, 0 );
		CHECK( bParsed && view && view->m_strTag == _T( "view" ) && view->m_containerCls.size() == 2
		       && view->m_containerCls[ 0 ] == _T( "a" ) && view->m_containerCls[ 1 ] == _T( "b" )
		       && view->m_bScrollY,
		       "wxmlparse valueless attributes + bindings stripped from the class list" );
		hm_css_node* text = view ? _at( view, 0 ) : NULL;
		hm_css_node* image = view ? _at( view, 1 ) : NULL;
		CHECK( text && text->m_strTag == _T( "text" ) && text->m_strText == _T( "static" )
		       && image && image->m_strTag == _T( "image" ) && image->m_strSrc == _T( "/i/x.png" )
		       && image->m_containerChildren.empty() && view->m_containerChildren.size() == 2,
		       "wxmlparse text binding stripped, self-closing image, wx:if=false block dropped" );
		// wx:elif / wx:else chains ( an undecidable condition is taken ), hidden
		hm_css_node chain;
		hm_wxml_parse( _T( "<view><text wx:if=\"{{false}}\">a</text><text wx:elif=\"{{false}}\">b</text><text wx:else>c</text>" )
		               _T( "<text wx:if=\"{{n > 1}}\">d</text><text wx:else>e</text><text hidden>f</text><text hidden=\"{{false}}\">g</text></view>" ),
		               &chain, ctxEmpty );
		hm_css_node* chainView = _at( &chain, 0 );
		CHECK( chainView && chainView->m_containerChildren.size() == 3
		       && chainView->m_containerChildren[ 0 ]->m_strText == _T( "c" )
		       && chainView->m_containerChildren[ 1 ]->m_strText == _T( "d" )
		       && chainView->m_containerChildren[ 2 ]->m_strText == _T( "g" ),
		       "wxmlparse wx:elif / wx:else chains and hidden" );
		//
		hm_css_node bad;
		CHECK( hm_wxml_parse( _T( "<view><text>x</view>" ), &bad, ctxEmpty ) == false,
		       "wxmlparse mismatched closing tag -> false" );
		CHECK( hm_wxml_parse( _T( "<view><text>x" ), &bad, ctxEmpty ) == false,
		       "wxmlparse truncated element -> false" );
		//
		// a component usage: the component root takes its place ( page-meta is
		// transparent ), slots take the usage children, literal props decide
		// wx:if inside the component
		hm_wxml_ctx ctxComp;
		ctxComp.m_mapComponents[ _T( "nav-bar" ) ] =
			_T( "<view class=\"bar\"><view class=\"left\"><slot name=\"left\"/></view>" )
			_T( "<view class=\"center\"><block wx:if=\"{{back}}\"><view class=\"back\"/></block><slot/></view></view>" );
		hm_css_node page;
		bParsed = hm_wxml_parse(
			_T( "<page-meta><nav-bar class=\"ext\" title=\"{{t}}\" back=\"{{false}}\"><view slot=\"left\" class=\"home\"/>" )
			_T( "<text class=\"ttl\">Hi</text></nav-bar></page-meta><view class=\"body\"/>" ),
			&page, ctxComp );
		hm_css_node* host = _at( &page, 0 );
		hm_css_node* body = _at( &page, 1 );
		hm_css_node* bar = host ? _at( host, 0 ) : NULL;
		CHECK( bParsed && host && host->m_bHost && host->m_strTag == _T( "nav-bar" ) && host->m_pParent == &page
		       && host->HasClass( hm_wxss_string( _T( "ext" ) ) )          // the usage's class stays on the host
		       && bar && bar->HasClass( hm_wxss_string( _T( "bar" ) ) ) && !bar->HasClass( hm_wxss_string( _T( "ext" ) ) )
		       && bar->m_pParent == host
		       && body && body->HasClass( hm_wxss_string( _T( "body" ) ) ),
		       "wxmlparse the usage is the component's host node, the markup hangs below it" );
		hm_css_node* left = bar ? _at( bar, 0 ) : NULL;
		hm_css_node* center = bar ? _at( bar, 1 ) : NULL;
		CHECK( left && _at( left, 0 ) && _at( left, 0 )->HasClass( hm_wxss_string( _T( "home" ) ) )
		       && center && center->m_containerChildren.size() == 1 && _at( center, 0 )
		       && _at( center, 0 )->m_strText == _T( "Hi" ) && !_has_class( &page, _T( "back" ) )
		       && _count( &page ) == 8,
		       "wxmlparse named + default slots filled, wx:if on a literal-false prop dropped" );
	}

	// ---- smoke: every wxml of the north-star project parses and balances ----
	{
		printf( "wxmlsmoke: begin\n" );
		static const TCHAR* s_aryWxml[] = {
			_T( "components/navigation-bar/navigation-bar.wxml" ),
			_T( "components/parking-card/parking-card.wxml" ),
			_T( "custom-tab-bar/index.wxml" ),
			_T( "pages/about/about.wxml" ),
			_T( "pages/agreement/agreement.wxml" ),
			_T( "pages/community/community.wxml" ),
			_T( "pages/complete-profile/complete-profile.wxml" ),
			_T( "pages/edit-profile/edit-profile.wxml" ),
			_T( "pages/feedback/feedback.wxml" ),
			_T( "pages/index/index.wxml" ),
			_T( "pages/logs/logs.wxml" ),
			_T( "pages/market-detail/market-detail.wxml" ),
			_T( "pages/market-publish/market-publish.wxml" ),
			_T( "pages/market/market.wxml" ),
			_T( "pages/mine/mine.wxml" ),
			_T( "pages/my-favorite/my-favorite.wxml" ),
			_T( "pages/my-market/my-market.wxml" ),
			_T( "pages/my-parking/my-parking.wxml" ),
			_T( "pages/parking-detail/parking-detail.wxml" ),
			_T( "pages/parking-publish/parking-publish.wxml" ),
			_T( "pages/parking/parking.wxml" ),
			_T( "pages/privacy/privacy.wxml" ),
			_T( "pages/settings/settings.wxml" ),
			_T( "pages/verify/verify.wxml" ),
			_T( "skills/market-skill/components/market-detail-card/index.wxml" ),
			_T( "skills/market-skill/components/market-list-card/index.wxml" ),
			_T( "skills/parking-skill/components/parking-detail-card/index.wxml" ),
			_T( "skills/parking-skill/components/parking-list-card/index.wxml" ),
		};
		const int nFiles = (int)( sizeof( s_aryWxml ) / sizeof( s_aryWxml[ 0 ] ) );
		int nOk = 0, nNodes = 0;
		for ( int i = 0; i < nFiles; ++i ) {
			std::wstring strText;
			hm_css_node root;
			hm_wxml_ctx ctx;
			bool bParsed = _read_utf8_file( ( std::wstring( _T( "wxml\\" ) ) + s_aryWxml[ i ] ).c_str(), strText )
			               && hm_wxml_parse( strText.c_str(), &root, ctx );
			int n = _count( &root ) - 1;   // without the scratch root
			if ( bParsed && root.m_containerChildren.size() > 0 ) {
				++nOk;
				nNodes += n;
			} else {
				printf( "      %ls: parsed=%d top-level=%u nodes=%d\n", s_aryWxml[ i ], (int)bParsed,
				        (unsigned int)root.m_containerChildren.size(), n );
			}
		}
		CHECK( nOk == nFiles, "wxmlsmoke all 28 real wxml files parse and balance" );
		printf( "      %d files, %d elements\n", nOk, nNodes );
	}

	// ---- a page as the skin: the ordinary startup path ( parking by default;
	// "--page <path>" loads another page - the gate runs the button page too ) ----
	const TCHAR* szPage = _T( "wcmp\\pages\\parking\\parking.wxml" );
	if ( argc >= 3 && wcscmp( argv[ 1 ], L"--page" ) == 0 )
		szPage = argv[ 2 ];
	const bool bBtnPage = ( _tcsstr( szPage, _T( "btntest" ) ) != NULL );
	regression_listener listener;
	hm_startup_param param( (HINSTANCE)::GetModuleHandle( NULL ), &listener, 144 );
	hm_uiroot* pRoot = NULL;
	if ( !hm_lib_startup( &param, szPage, &pRoot ) || !pRoot ) {
		printf( "FAIL startup on the page %ls ( assets copied next to the exe? )\n", szPage );
		return 1;
	}
	++s_nPass; printf( "PASS startup on a mini-program page ( CreateManifestData -> hm_manifest_wcmp )\n" );
	CHECK( hm_layout_scale() == 1.5, "wcmpcase layout scale 1.5 ( uDpi 144 )" );
	CHECK( hm_wcmp_query_rect( NULL, _T( "page-container" ), 0, NULL ) == false,
	       "wcmpquery null root -> false" );

	// 564 x 1002 px client = 376 x 668 logical
	HWND hWnd = ::CreateWindowEx( 0, _T("STATIC"), _T("rgwcmp"), WS_POPUP, 100, 100, 564, 1002, NULL, NULL,
	                              (HINSTANCE)::GetModuleHandle( NULL ), NULL );
	CHECK( hWnd != NULL, "wcmpcase window created" );
	CHECK( hm_wndpropid_connect( pRoot, hWnd, 258 ) == true,
	       "wcmpcase connect PropId 258 ( the page's window )" );
	RECT rcClient = { 0, 0, 0, 0 };
	::GetClientRect( hWnd, &rcClient );
	::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
	const double W = rcClient.right / hm_layout_scale(), H = rcClient.bottom / hm_layout_scale();
	const double r = W / 750.0;   // 1rpx in logical px

	// probe: does GDI+ measure text on the screen ( NULL-DC ) graphics in
	// this session, and on a memory DC? the engine's metrics use the latter
	{
		Gdiplus::Font font( L"Microsoft YaHei UI", 14.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel );
		Gdiplus::RectF rcLayout( 0.0f, 0.0f, 1.0e6f, 1.0e6f ), rcBounds;
		Gdiplus::StringFormat sf;
		int nStNull = Gdiplus::GenericError, nStMem = Gdiplus::GenericError;
		double dWNull = 0.0, dWMem = 0.0;
		{
			Gdiplus::Graphics g0( (HDC)NULL );
			nStNull = (int)g0.MeasureString( L"ABC", -1, &font, rcLayout, &sf, &rcBounds );
			if ( nStNull == Gdiplus::Ok ) dWNull = rcBounds.GetRight();
		}
		HDC hDCProbe = ::CreateCompatibleDC( NULL );
		{
			Gdiplus::Graphics g1( hDCProbe );
			nStMem = (int)g1.MeasureString( L"ABC", -1, &font, rcLayout, &sf, &rcBounds );
			if ( nStMem == Gdiplus::Ok ) dWMem = rcBounds.GetRight();
		}
		::DeleteDC( hDCProbe );
		printf( "      probe: null-dc MeasureString status=%d width=%.1f | memory-dc status=%d width=%.1f\n",
		        nStNull, dWNull, nStMem, dWMem );
	}
	// how wide do the two GDI+ ways measure? ( 14px YaHei UI: 1 em per CJK
	// glyph -> "ABC" ~ 1.9em, the 2-char label 2em, the 6-char one 6em )
	{
		Gdiplus::Font font( L"Microsoft YaHei UI", 14.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel );
		HDC hDCProbe = ::CreateCompatibleDC( NULL );
		Gdiplus::Graphics g( hDCProbe );
		static const wchar_t* s_aryProbe[] = { L"ABC", L"\x5168\x90e8", L"\x6682\x65e0\x8f66\x4f4d\x4fe1\x606f" };
		Gdiplus::StringFormat sfDefault;
		Gdiplus::StringFormat sfRanges( (Gdiplus::StringFormatFlags)( Gdiplus::StringFormatFlagsNoClip
			| Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsMeasureTrailingSpaces ), LANG_NEUTRAL );
		sfRanges.SetAlignment( Gdiplus::StringAlignmentNear );
		sfRanges.SetLineAlignment( Gdiplus::StringAlignmentNear );
		for ( int i = 0; i < 3; ++i ) {
			const wchar_t* sz = s_aryProbe[ i ];
			int nLen = (int)wcslen( sz );
			Gdiplus::RectF rcLayout( 0.0f, 0.0f, 1.0e6f, 1.0e6f ), rcBounds;
			g.MeasureString( sz, nLen, &font, rcLayout, &sfDefault, &rcBounds );
			double dWDefault = rcBounds.GetRight();
			Gdiplus::CharacterRange range( 0, nLen );
			sfRanges.SetMeasurableCharacterRanges( 1, &range );
			Gdiplus::Region region;
			Gdiplus::Status st = g.MeasureCharacterRanges( sz, nLen, &font, rcLayout, &sfRanges, 1, &region );
			double dWRanges = -1.0;
			if ( st == Gdiplus::Ok && region.GetBounds( &rcBounds, &g ) == Gdiplus::Ok )
				dWRanges = rcBounds.GetRight();
			printf( "      probe: MeasureString=%.1f  CharacterRanges=%.1f ( status %d )\n", dWDefault, dWRanges, (int)st );
		}
		::DeleteDC( hDCProbe );
	}
	hm_css_metrics_gdiplus gdiMetrics;
	CHECK( gdiMetrics.Measure( _T( "ABC ABC" ), 14.0, 400, -1.0, hm_css_default_font_family() ).m_dW > 10.0,
	       "wcmpcase engine text metrics return a width ( screen or memory DC or GDI )" );

	RECT rc;
	hm_keel_obj* pKeelObjRoot = NULL;
	if ( bBtnPage ) {
		// ---- <button> through hm_wmp_button: the look, the pressed look ( the
		// default darkening - nobody styled hover-class ), the disabled look ----
		CHECK( hm_wcmp_query_rect( pRoot, _T( "btn" ), 0, &rc )
		       && abs( (int)( rc.left - _px( 20 ) ) ) <= 1 && abs( (int)( rc.top - _px( 20 ) ) ) <= 1
		       && abs( (int)( rc.right - _px( 220 ) ) ) <= 1 && abs( (int)( rc.bottom - _px( 70 ) ) ) <= 1,
		       "wcmpbtncase button rect == its css box" );
		COLORREF clr = 0;
		POINT ptBg = { rc.left + 6, rc.top + 6 };   // inside the padding: background only
		POINT ptMid = { ( rc.left + rc.right ) / 2, ( rc.top + rc.bottom ) / 2 };
		CHECK( hm_get_keelobj( pRoot, 1000, &pKeelObjRoot ) && pKeelObjRoot
		       && _pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr ) && clr == RGB( 0, 0, 255 ),
		       "wcmpbtncase normal look ( the author's background )" );
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptMid.x, ptMid.y ) );
		_pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr );
		printf( "      pressed pixel ( COLORREF 0x00bbggrr ): %06x ( want e60000 )\n", (unsigned int)clr );
		CHECK( clr == RGB( 0, 0, 230 ),
		       "wcmpbtncase pressed look ( WeChat default: 10 percent black over the background )" );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptMid.x, ptMid.y ) );
		CHECK( _pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr ) && clr == RGB( 0, 0, 255 )
		       && listener.m_nBtnClick == 1,
		       "wcmpbtncase release restores the look and fires one click" );
		RECT rcDis;
		::SetRect( &rcDis, 0, 0, 0, 0 );
		hm_wcmp_query_rect( pRoot, _T( "btn2" ), 0, &rcDis );
		_pixel_at( hWnd, pKeelObjRoot, rcDis.left + 6, rcDis.top + 6, clr );
		printf( "      disabled pixel: %06x ( want f7f7f7 )\n", (unsigned int)clr );
		CHECK( hm_wcmp_query_rect( pRoot, _T( "btn2" ), 0, &rcDis )
		       && abs( (int)( rcDis.left - _px( 20 ) ) ) <= 1 && abs( (int)( rcDis.top - _px( 70 ) ) ) <= 1
		       && _pixel_at( hWnd, pKeelObjRoot, rcDis.left + 6, rcDis.top + 6, clr ) && clr == RGB( 0xf7, 0xf7, 0xf7 ),
		       "wcmpbtncase disabled button shows the disabled look" );
		POINT ptDis = { ( rcDis.left + rcDis.right ) / 2, ( rcDis.top + rcDis.bottom ) / 2 };
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptDis.x, ptDis.y ) );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptDis.x, ptDis.y ) );
		CHECK( listener.m_nBtnClick == 1, "wcmpbtncase a disabled button fires no click" );

		// the mouse over / out: the enabled button shows its pressed look on
		// hover ( desktop feedback ), the disabled one never changes
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptMid.x, ptMid.y ) );
		CHECK( _pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr ) && clr == RGB( 0, 0, 230 ),
		       "wcmpbtncase mouse over the enabled button shows the pressed look" );
		::SendMessage( hWnd, WM_MOUSELEAVE, 0, 0 );
		CHECK( _pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr ) && clr == RGB( 0, 0, 255 ),
		       "wcmpbtncase mouse out of the enabled button restores the look" );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptDis.x, ptDis.y ) );
		::SendMessage( hWnd, WM_MOUSELEAVE, 0, 0 );
		CHECK( _pixel_at( hWnd, pKeelObjRoot, rcDis.left + 6, rcDis.top + 6, clr ) && clr == RGB( 0xf7, 0xf7, 0xf7 ),
		       "wcmpbtncase mouse over and out of the disabled button leaves it disabled" );
	} else {
	// real fonts: only the boxes that do not depend on text metrics
	CHECK( hm_keelobj_get_layout_rect( pRoot, 1000, &rc )   // 1000 = the page root ( first id )
	       && rc.left == 0 && rc.top == 0 && rc.right == rcClient.right && rc.bottom == rcClient.bottom,
	       "wcmpcase page root == client area" );
	const double dNavH = 44.0, dBarY = dNavH, dBarH = 88 * r, dAreaY = dBarY + dBarH;
	CHECK( _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, dNavH ),
	       "wcmpcase navigation bar 44px tall, full width ( custom component )" );
	CHECK( _qr( pRoot, _T( "filter-bar" ), 0, 0, dBarY, W, dBarH )
	       && _qr( pRoot, _T( "filter-item" ), 0, 24 * r, dBarY + 12 * r + 2.4 * r, 104 * r, 59.2 * r, 8 )   // real-font text box: a few px of advance slack
	       && hm_wcmp_query_rect( pRoot, _T( "filter-item" ), 2, &rc )
	       && hm_wcmp_query_rect( pRoot, _T( "search-box" ), 0, &rcClient )   // flex: 1 after the ( inflated ) labels
	       && rcClient.left > rc.right && rcClient.right < _px( W )
	       && abs( (int)( rcClient.top - _px( dBarY + 12 * r ) ) ) <= 1
	       && abs( (int)( ( rcClient.bottom - rcClient.top ) - _px( 64 * r ) ) ) <= 1,
	       "wcmpcase filter bar, first item, search box" );
	CHECK( _qr( pRoot, _T( "scrollarea" ), 0, 0, dAreaY, W, H - 94 - dBarH ),
	       "wcmpcase scroll area fills the rest of the page" );
	CHECK( _qr( pRoot, _T( "parking-card" ), 0, 24 * r, dAreaY + 20 * r, W - 48 * r, 202 * r, 4 )
	       && _qr( pRoot, _T( "parking-image" ), 0, 48 * r, dAreaY + 20 * r + 24 * r, 200 * r, 150 * r )
	       && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 1, &rc ) == false,
	       "wcmpcase first card + image box, one card only ( no list data )" );
	CHECK( hm_wcmp_query_rect( pRoot, _T( "no-such-class" ), 0, &rc ) == false,
	       "wcmpquery unknown class -> false" );

	// resize: the page root follows the client area through the cascade
	::MoveWindow( hWnd, 100, 100, 450, 900, FALSE );
	::GetClientRect( hWnd, &rcClient );
	::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
	CHECK( hm_keelobj_get_layout_rect( pRoot, 1000, &rc )
	       && rc.right == rcClient.right && rc.bottom == rcClient.bottom
	       && _qr( pRoot, _T( "filter-bar" ), 0, 0, dBarY, rcClient.right / hm_layout_scale(), dBarH ),
	       "wcmpcase resize re-lays the page out through WM_SIZE" );
	::MoveWindow( hWnd, 100, 100, 564, 1002, FALSE );
	::GetClientRect( hWnd, &rcClient );
	::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );

	// visual review artifact: the painted page ( K -> children -> text WMPs )
	CHECK( hm_get_keelobj( pRoot, 1000, &pKeelObjRoot ) && pKeelObjRoot
	       && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_parking.png" ) ),
	       "wcmpcase page painted to wcmp_parking.png" );
	}   // not the button page

	CHECK( hm_wndpropid_disconnect( pRoot, hWnd, 258 ) == true, "wcmpcase disconnect" );
	::DestroyWindow( hWnd );

	hm_lib_shutdown( pRoot );
	++s_nPass; printf( "PASS shutdown\n" );

	printf( "HMSkinRegressionWcmp: %d passed, %d failed\n", s_nPass, s_nFail );
	printf( "HMSkinRegressionWcmp: %s\n", s_nFail ? "FAILED" : "ALL GREEN" );
	return s_nFail;
}
