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
#include <vector>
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
#include "win\frame\hm_uiroot.h"
#include "win\wcmp\hm_wxss.h"
#include "win\wcmp\hm_wxml.h"
#include "win\wcmp\hm_css_layout.h"
#include "win\wcmp\hm_wxss_expr.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include "win\loader\hm_wcmp_runtime.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "win\resource_system\hm_rs_uires_text.h"
#include "win\paint_system\hm_ps_drawtool_gdiplus.h"
#include "win\loader\hm_wcmp_ids.h"

static int s_nFail = 0;
static int s_nPass = 0;

#define CHECK( cond, name ) \
	do { \
		if ( cond ) { ++s_nPass; printf( "PASS %s\n", name ); } \
		else { ++s_nFail; printf( "FAIL %s\n", name ); } \
	} while ( 0 )

class regression_listener : public hmskin_event_listener_base {
public:
	regression_listener() : m_nBtnClick( 0 ), m_nPageEvent( 0 ), m_bVerbose( false ), m_pRoot( NULL ), m_szDataOnEvent( NULL ) {}
	virtual ~regression_listener() {}
	// what the host does about a focus change ( the preview host brings an editor up )
	virtual void _onPageInput( const hm_page_input* ) {}
	virtual void onHKSkinEvent( unsigned int uEvent, void* pParam1, void* ) {
		if ( uEvent == HMSKIN_EVENT_BTN_CLICK ) {
			++m_nBtnClick;
			if ( m_bVerbose )
				printf( "hmskin: button clicked ( HMSKIN_EVENT_BTN_CLICK )\n" );
		} else if ( uEvent == HMSKIN_EVENT_PAGE_EVENT ) {
			// kept: the pointers only live during this call
			const hm_page_event* pEvent = ( const hm_page_event* )pParam1;
			++m_nPageEvent;
			m_aryHandlers.push_back( pEvent->m_szHandler ? pEvent->m_szHandler : L"(null)" );
			m_aryDatasets.push_back( pEvent->m_szDataset ? pEvent->m_szDataset : L"(null)" );
			m_strLastType = pEvent->m_szType ? pEvent->m_szType : L"(null)";
			m_strLastDetail = pEvent->m_szDetail ? pEvent->m_szDetail : L"(null)";
			m_aryTypes.push_back( m_strLastType );
			m_aryDetails.push_back( m_strLastDetail );
			if ( m_bVerbose )
				printf( "hmskin: page event %ls -> %ls dataset %ls detail %ls\n", m_strLastType.c_str(),
				        m_aryHandlers.back().c_str(), m_aryDatasets.back().c_str(), m_strLastDetail.c_str() );
			// a handler feeding data back at once ( step 3: this must be safe )
			if ( m_pRoot && m_szDataOnEvent )
				hm_page_set_data( m_pRoot, m_szDataOnEvent );
		} else if ( uEvent == HMSKIN_EVENT_PAGE_INPUT ) {
			const hm_page_input* pInput = ( const hm_page_input* )pParam1;
			m_aryInputFocus.push_back( pInput->m_szType ? pInput->m_szType : L"(null)" );
			m_aryInputRects.push_back( pInput->m_rc );
			m_aryInputValue.push_back( pInput->m_szValue ? pInput->m_szValue : L"(null)" );
			m_aryInputPlaceholder.push_back( pInput->m_szPlaceholder ? pInput->m_szPlaceholder : L"(null)" );
			m_aryInputType.push_back( pInput->m_szInputType ? pInput->m_szInputType : L"(null)" );
			m_aryInputConfirm.push_back( pInput->m_szConfirmType ? pInput->m_szConfirmType : L"(null)" );
			m_aryInputMaxLen.push_back( pInput->m_nMaxLength );
			if ( m_bVerbose )
				printf( "hmskin: input %ls ( rect %ld,%ld %ldx%ld, value '%ls', maxlength %d )\n", m_aryInputFocus.back().c_str(),
				        pInput->m_rc.left, pInput->m_rc.top, pInput->m_rc.right - pInput->m_rc.left, pInput->m_rc.bottom - pInput->m_rc.top,
				        m_aryInputValue.back().c_str(), pInput->m_nMaxLength );
			_onPageInput( pInput );
		}
	}
	int m_nBtnClick;
	int m_nPageEvent;
	std::vector< std::wstring > m_aryHandlers;   // in arrival order
	std::vector< std::wstring > m_aryDatasets;
	std::vector< std::wstring > m_aryTypes, m_aryDetails;   // per page event, in arrival order
	std::vector< std::wstring > m_aryInputFocus;            // HMSKIN_EVENT_PAGE_INPUT: focus / blur
	std::vector< RECT > m_aryInputRects;
	std::vector< std::wstring > m_aryInputValue, m_aryInputPlaceholder, m_aryInputType, m_aryInputConfirm;
	std::vector< int > m_aryInputMaxLen;
	std::wstring m_strLastType, m_strLastDetail;
	bool m_bVerbose;   // the preview host echoes the events on its console
	hm_uiroot* m_pRoot;
	const TCHAR* m_szDataOnEvent;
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

static hm_css_node* _find_cls( hm_css_node* pNode, const wchar_t* szCls ) {
	if ( pNode->HasClass( hm_wxss_string( szCls ) ) )
		return pNode;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
		hm_css_node* pHit = _find_cls( pNode->m_containerChildren[ i ], szCls );
		if ( pHit )
			return pHit;
	}
	return NULL;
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

// the i-th bound listener of an element == ( event, handler, catch, mut, capture )
static bool _listener_is( const hm_css_node* pNode, size_t i, const wchar_t* szEvent, const wchar_t* szHandler,
                          bool bCatch, bool bMut, bool bCapture ) {
	if ( !pNode || i >= pNode->m_containerHandlers.size() )
		return false;
	const hm_css_handler& h = pNode->m_containerHandlers[ i ];
	return h.m_strEvent == szEvent && h.m_strHandler == szHandler && h.m_bCatch == bCatch && h.m_bMut == bMut
	       && h.m_bCapture == bCapture;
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

// the subtree rendered into a 32-bit DIB: what the page paints right now,
// no screen needed
struct _Dib {
	HWND m_hWnd;
	int m_cx, m_cy;
	BYTE* m_pBits;
	HDC m_hDCWnd, m_hDCMem;
	HBITMAP m_hBmp;
	HGDIOBJ m_hBmpOld;
	bool m_bOk;
	_Dib( HWND hWnd, hm_keel_obj* pKeelObj ) : m_hWnd( hWnd ), m_cx( 0 ), m_cy( 0 ), m_pBits( NULL ), m_hDCWnd( NULL ),
	                                        m_hDCMem( NULL ), m_hBmp( NULL ), m_hBmpOld( NULL ), m_bOk( false ) {
		RECT rc;
		::GetClientRect( hWnd, &rc );
		m_cx = rc.right - rc.left;
		m_cy = rc.bottom - rc.top;
		if ( m_cx <= 0 || m_cy <= 0 )
			return;
		BITMAPINFO bi;
		memset( &bi, 0, sizeof( bi ) );
		bi.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
		bi.bmiHeader.biWidth = m_cx;
		bi.bmiHeader.biHeight = -m_cy;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		m_hDCWnd = ::GetDC( hWnd );
		m_hDCMem = ::CreateCompatibleDC( m_hDCWnd );
		m_hBmp = ::CreateDIBSection( m_hDCMem, &bi, DIB_RGB_COLORS, (void**)&m_pBits, NULL, 0 );
		if ( !m_hBmp || !m_pBits ) {
			_Release();
			return;
		}
		m_hBmpOld = ::SelectObject( m_hDCMem, m_hBmp );
		RECT rcAll = { 0, 0, m_cx, m_cy };
		HBRUSH hBrush = ::CreateSolidBrush( RGB( 255, 0, 255 ) );   // a magenta backdrop shows every pixel left unpainted
		::FillRect( m_hDCMem, &rcAll, hBrush );
		::DeleteObject( hBrush );
		pKeelObj->doDrawAll( m_hDCMem, hWnd );
		m_bOk = true;
	}
	~_Dib() {
		_Release();
	}
	void _Release() {
		if ( m_hDCMem && m_hBmpOld )
			::SelectObject( m_hDCMem, m_hBmpOld );
		if ( m_hBmp )
			::DeleteObject( m_hBmp );
		if ( m_hDCMem )
			::DeleteDC( m_hDCMem );
		if ( m_hDCWnd )
			::ReleaseDC( m_hWnd, m_hDCWnd );
	}
	bool Inside( int x, int y ) const { return x >= 0 && y >= 0 && x < m_cx && y < m_cy; }
	COLORREF At( int x, int y ) const {
		const BYTE* p = m_pBits + (size_t)y * m_cx * 4 + (size_t)x * 4;
		return RGB( p[ 2 ], p[ 1 ], p[ 0 ] );
	}
};

static bool _pixel_at( HWND hWnd, hm_keel_obj* pKeelObj, int x, int y, COLORREF& clr ) {
	_Dib dib( hWnd, pKeelObj );
	if ( !dib.m_bOk || !dib.Inside( x, y ) )
		return false;
	clr = dib.At( x, y );
	return true;
}

// a blank white DIB to draw into directly ( a draw tool under test )
struct _Canvas {
	int m_cx, m_cy;
	BYTE* m_pBits;
	HDC m_hDC;
	HBITMAP m_hBmp;
	HGDIOBJ m_hBmpOld;
	bool m_bOk;
	_Canvas( int cx, int cy ) : m_cx( cx ), m_cy( cy ), m_pBits( NULL ), m_hDC( NULL ), m_hBmp( NULL ), m_hBmpOld( NULL ), m_bOk( false ) {
		BITMAPINFO bi;
		memset( &bi, 0, sizeof( bi ) );
		bi.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
		bi.bmiHeader.biWidth = m_cx;
		bi.bmiHeader.biHeight = -m_cy;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		m_hDC = ::CreateCompatibleDC( NULL );
		m_hBmp = ::CreateDIBSection( m_hDC, &bi, DIB_RGB_COLORS, (void**)&m_pBits, NULL, 0 );
		if ( !m_hBmp || !m_pBits ) {
			_Release();
			return;
		}
		m_hBmpOld = ::SelectObject( m_hDC, m_hBmp );
		Clear();
		m_bOk = true;
	}
	~_Canvas() {
		_Release();
	}
	void _Release() {
		if ( m_hDC && m_hBmpOld )
			::SelectObject( m_hDC, m_hBmpOld );
		if ( m_hBmp )
			::DeleteObject( m_hBmp );
		if ( m_hDC )
			::DeleteDC( m_hDC );
		m_hBmp = NULL;
		m_hDC = NULL;
		m_pBits = NULL;
	}
	void Clear() {
		memset( m_pBits, 0xff, (size_t)m_cx * m_cy * 4 );
	}
	// the extent of everything drawn ( anything darker than near-white )
	bool Ink( RECT& rc ) const {
		rc.left = rc.top = m_cx + m_cy;
		rc.right = rc.bottom = 0;
		const DWORD* p = (const DWORD*)m_pBits;
		for ( int y = 0; y < m_cy; ++y ) {
			for ( int x = 0; x < m_cx; ++x, ++p ) {
				if ( ( p[ 0 ] & 0x00e0e0e0 ) != 0x00e0e0e0 ) {
					if ( x < rc.left ) rc.left = x;
					if ( x + 1 > rc.right ) rc.right = x + 1;
					if ( y < rc.top ) rc.top = y;
					if ( y + 1 > rc.bottom ) rc.bottom = y + 1;
				}
			}
		}
		return rc.right > rc.left;
	}
};

static void __cdecl _OnCountKeelObj( hm_keel_obj*, void* pParam ) {
	++*( (int*)pParam );
}
static void __cdecl _OnCountWMP( hm_wndmsgprocessor_i*, void* pParam ) {
	++*( (int*)pParam );
}

// how many engine objects the page owns right now
static int _count_keelobjs( hm_uiroot* pRoot ) {
	int n = 0;
	pRoot->m_pKeelObjFactory->enumObjs( _OnCountKeelObj, &n );
	return n;
}
static int _count_wmps( hm_uiroot* pRoot ) {
	int n = 0;
	pRoot->m_pWMPFactory->enumObjs( _OnCountWMP, &n );
	return n;
}

// the posted HMWM_PAGE_RENDER ( and what it triggers ) dispatched the way a
// message loop would
static void _pump( HWND hWnd ) {
	MSG msg;
	while ( ::PeekMessage( &msg, hWnd, 0, 0, PM_REMOVE ) ) {
		::TranslateMessage( &msg );
		::DispatchMessage( &msg );
	}
}

// one wheel notch at a point of the page window ( client px ): a positive
// delta scrolls toward the top, as the wheel turned forward
static void _wheel( HWND hWnd, POINT pt, int nDelta ) {
	::ClientToScreen( hWnd, &pt );
	::SendMessage( hWnd, WM_MOUSEWHEEL, MAKEWPARAM( 0, nDelta ), MAKELPARAM( pt.x, pt.y ) );
}

// how many of the page events from index nFrom on are of one type
static int _count_events( const regression_listener& listener, int nFrom, const wchar_t* szType ) {
	int n = 0;
	for ( size_t i = (size_t)nFrom; i < listener.m_aryTypes.size(); ++i ) {
		if ( listener.m_aryTypes[ i ] == szType )
			++n;
	}
	return n;
}

// a click at a point ( client px ), then the posted messages pumped
static void _click_pt( HWND hWnd, POINT pt ) {
	::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( pt.x, pt.y ) );
	::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( pt.x, pt.y ) );
	_pump( hWnd );
}

static POINT _center( const RECT& rc ) {
	POINT pt = { ( rc.left + rc.right ) / 2, ( rc.top + rc.bottom ) / 2 };
	return pt;
}

// one pixel inside the nIndex-th element of a class ( dx / dy from its corner )
static bool _pixel_of( HWND hWnd, hm_keel_obj* pKeelObj, hm_uiroot* pRoot, const TCHAR* szClass, int nIndex, int dx, int dy, COLORREF& clr ) {
	RECT rc;
	if ( !hm_wcmp_query_rect( pRoot, szClass, nIndex, &rc ) )
		return false;
	return _pixel_at( hWnd, pKeelObj, rc.left + dx, rc.top + dy, clr );
}

// dark pixels inside rc ( text found ), -1 when the render failed
static int _count_dark( HWND hWnd, hm_keel_obj* pKeelObj, const RECT& rc ) {
	_Dib dib( hWnd, pKeelObj );
	if ( !dib.m_bOk )
		return -1;
	int n = 0;
	for ( int y = max( rc.top, 0 ); y < min( rc.bottom, dib.m_cy ); ++y ) {
		for ( int x = max( rc.left, 0 ); x < min( rc.right, dib.m_cx ); ++x ) {
			COLORREF clr = dib.At( x, y );
			if ( GetRValue( clr ) < 0x80 && GetGValue( clr ) < 0x80 && GetBValue( clr ) < 0x80 )
				++n;
		}
	}
	return n;
}

// a checksum of everything the page paints
static unsigned int _checksum( HWND hWnd, hm_keel_obj* pKeelObj ) {
	_Dib dib( hWnd, pKeelObj );
	if ( !dib.m_bOk )
		return 0;
	unsigned int u = 2166136261u;
	const BYTE* p = dib.m_pBits;
	for ( size_t i = 0; i < (size_t)dib.m_cx * dib.m_cy * 4; ++i ) {
		u ^= p[ i ];
		u *= 16777619u;
	}
	return u;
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

// what a host does about the focus ( step 3-4 ): a borderless EDIT over the
// focused <input> - what is typed goes back through hm_page_input_text, Enter
// is hm_page_input_confirm. the engine draws nothing of it: typing is the host's
class preview_listener : public regression_listener {
public:
	preview_listener() : m_hWndEdit( NULL ), m_hWndPage( NULL ), m_hInst( NULL ), m_pfnEditProc( NULL ) {}
	static LRESULT CALLBACK _EditProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {
		preview_listener* pSelf = ( preview_listener* )::GetWindowLongPtr( hWnd, GWLP_USERDATA );
		if ( !pSelf )
			return ::DefWindowProc( hWnd, uMsg, wParam, lParam );
		if ( uMsg == WM_KEYDOWN && wParam == VK_RETURN ) {
			wchar_t sz[ 256 ];
			::GetWindowText( hWnd, sz, 256 );
			hm_page_input_confirm( pSelf->m_pRoot, sz );   // the page's bindconfirm follows
			return 0;
		}
		if ( uMsg == WM_CHAR && wParam == VK_RETURN )
			return 0;   // handled above: no beep
		LRESULT lRes = ::CallWindowProc( pSelf->m_pfnEditProc, hWnd, uMsg, wParam, lParam );
		if ( uMsg == WM_CHAR && wParam != VK_TAB ) {
			wchar_t sz[ 256 ];
			::GetWindowText( hWnd, sz, 256 );
			hm_page_input_text( pSelf->m_pRoot, sz );   // the page's bindinput follows
		}
		return lRes;
	}
	virtual void _onPageInput( const hm_page_input* pInput ) {
		if ( !m_hWndPage || wcscmp( pInput->m_szType, L"focus" ) != 0 ) {
			if ( m_hWndEdit )
				::ShowWindow( m_hWndEdit, SW_HIDE );   // blur: the editor goes away
			return;
		}
		if ( !m_hWndEdit ) {
			m_hWndEdit = ::CreateWindowEx( 0, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 0, 0, m_hWndPage, NULL, m_hInst, NULL );
			::SetWindowLongPtr( m_hWndEdit, GWLP_USERDATA, (LONG_PTR)this );
			m_pfnEditProc = (WNDPROC)::SetWindowLongPtr( m_hWndEdit, GWLP_WNDPROC, (LONG_PTR)_EditProc );
			::SendMessage( m_hWndEdit, WM_SETFONT, (WPARAM)::GetStockObject( DEFAULT_GUI_FONT ), TRUE );
		}
		::SendMessage( m_hWndEdit, EM_SETLIMITTEXT, (WPARAM)( pInput->m_nMaxLength < 0 ? 0 : pInput->m_nMaxLength ), 0 );
		::SetWindowText( m_hWndEdit, pInput->m_szValue );
		::SetWindowPos( m_hWndEdit, HWND_TOP, pInput->m_rc.left, pInput->m_rc.top,
		                pInput->m_rc.right - pInput->m_rc.left, pInput->m_rc.bottom - pInput->m_rc.top, SWP_SHOWWINDOW );
		::SetFocus( m_hWndEdit );
		printf( "hmskin: type in the box ( Enter = confirm, click elsewhere = blur )\n" );
	}
	HWND m_hWndEdit, m_hWndPage;
	HINSTANCE m_hInst;
	WNDPROC m_pfnEditProc;
};

static int _show( HINSTANCE hInst, const TCHAR* szPage, int nSeconds ) {
	::SetProcessDPIAware();
	preview_listener listener;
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
	listener.m_pRoot = pRoot;
	listener.m_hWndPage = hWnd;
	listener.m_hInst = hInst;
	// what a host does with data ( step 3 ): "<page>.sample.json" next to the
	// page when there is one, else a title. the page re-renders by itself
	{
		std::wstring strData = L"{ \"navTitle\": \"\u8f66\u4f4d\u5217\u8868\", \"activeType\": 0 }";
		std::wstring strSample, strSamplePath( szPage );
		size_t nDot = strSamplePath.rfind( L".wxml" );
		if ( nDot != std::wstring::npos
		     && _read_utf8_file( strSamplePath.substr( 0, nDot ).append( L".sample.json" ).c_str(), strSample ) )
			strData = strSample;
		hm_page_set_data( pRoot, strData.c_str() );
	}
	{
		MSG msg;
		while ( ::PeekMessage( &msg, hWnd, 0, 0, PM_REMOVE ) ) {
			::TranslateMessage( &msg );
			::DispatchMessage( &msg );
		}
	}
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

	// ---- wxml parser contract ( inline markup ): structure only, every
	// element in the tree, bound as without data ----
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
		       && view->m_bScrollY && view->m_mapAttrs[ _T( "data-n" ) ] == _T( "7" )
		       && view->m_mapAttrs[ _T( "class" ) ] == _T( "a {{x}} b" ),
		       "wxmlparse attributes kept as written, the class bound ( an empty binding adds none )" );
		hm_css_node* text = view ? _at( view, 0 ) : NULL;
		hm_css_node* image = view ? _at( view, 1 ) : NULL;
		hm_css_node* block = view ? _at( view, 2 ) : NULL;
		hm_css_node* gone = block ? _at( block, 0 ) : NULL;
		CHECK( text && text->m_strTag == _T( "text" ) && text->m_strTextTpl == _T( "{{item.name}} static" )
		       && text->m_strText == _T( "static" ),
		       "wxmlparse the text template is kept, bound to its literal parts" );
		CHECK( image && image->m_strTag == _T( "image" ) && image->m_strSrc == _T( "/i/x.png" ) && image->m_containerChildren.empty()
		       && block && block->m_bTransparent && block->m_bHidden
		       && gone && gone->HasClass( hm_wxss_string( _T( "gone" ) ) ) && !gone->m_bHidden
		       && view->m_containerChildren.size() == 3,
		       "wxmlparse self-closing image, a wx:if=false <block> stays in the tree, hidden" );
		// wx:elif / wx:else chains and hidden, decided against no data: an
		// unset field is falsy, a comparison with it is false
		hm_css_node chain;
		hm_wxml_parse( _T( "<view><text wx:if=\"{{false}}\">a</text><text wx:elif=\"{{false}}\">b</text><text wx:else>c</text>" )
		               _T( "<text wx:if=\"{{n > 1}}\">d</text><text wx:else>e</text><text hidden>f</text><text hidden=\"{{false}}\">g</text></view>" ),
		               &chain, ctxEmpty );
		hm_css_node* chainView = _at( &chain, 0 );
		CHECK( chainView && chainView->m_containerChildren.size() == 7
		       && chainView->m_containerChildren[ 0 ]->m_bHidden && chainView->m_containerChildren[ 1 ]->m_bHidden
		       && !chainView->m_containerChildren[ 2 ]->m_bHidden && chainView->m_containerChildren[ 2 ]->m_strText == _T( "c" )
		       && chainView->m_containerChildren[ 3 ]->m_bHidden && !chainView->m_containerChildren[ 4 ]->m_bHidden
		       && chainView->m_containerChildren[ 4 ]->m_strText == _T( "e" )
		       && chainView->m_containerChildren[ 5 ]->m_bHidden && !chainView->m_containerChildren[ 6 ]->m_bHidden,
		       "wxmlparse wx:elif / wx:else chains and hidden, no data" );
		//
		hm_css_node bad;
		CHECK( hm_wxml_parse( _T( "<view><text>x</view>" ), &bad, ctxEmpty ) == false,
		       "wxmlparse mismatched closing tag -> false" );
		CHECK( hm_wxml_parse( _T( "<view><text>x" ), &bad, ctxEmpty ) == false,
		       "wxmlparse truncated element -> false" );
		//
		// a component usage: the usage is the component's HOST node ( under
		// the transparent page-meta ), the markup hangs below it, slots take
		// the usage children, the usage attributes are the component's props
		hm_wxml_ctx ctxComp;
		ctxComp.m_mapComponents[ _T( "nav-bar" ) ] =
			_T( "<view class=\"bar\"><view class=\"left\"><slot name=\"left\"/></view>" )
			_T( "<view class=\"center\"><block wx:if=\"{{back}}\"><view class=\"back\"/></block><slot/></view></view>" );
		hm_css_node page;
		bParsed = hm_wxml_parse(
			_T( "<page-meta><nav-bar class=\"ext\" title=\"{{t}}\" back=\"{{false}}\"><view slot=\"left\" class=\"home\"/>" )
			_T( "<text class=\"ttl\">Hi</text></nav-bar></page-meta><view class=\"body\"/>" ),
			&page, ctxComp );
		hm_css_node* meta = _at( &page, 0 );
		hm_css_node* host = meta ? _at( meta, 0 ) : NULL;
		hm_css_node* body = _at( &page, 1 );
		hm_css_node* bar = host ? _at( host, 0 ) : NULL;
		CHECK( bParsed && meta && meta->m_bTransparent && host && host->m_bHost && host->m_strTag == _T( "nav-bar" )
		       && host->HasClass( hm_wxss_string( _T( "ext" ) ) )        // the usage's class stays on the host
		       && bar && bar->HasClass( hm_wxss_string( _T( "bar" ) ) ) && !bar->HasClass( hm_wxss_string( _T( "ext" ) ) )
		       && bar->m_pParent == host && host->m_pParent == meta,
		       "wxmlparse the usage is the component's host node, the markup hangs below it" );
		hm_css_node* left = bar ? _at( bar, 0 ) : NULL;
		hm_css_node* center = bar ? _at( bar, 1 ) : NULL;
		hm_css_node* backBlock = center ? _at( center, 0 ) : NULL;
		CHECK( left && _at( left, 0 ) && _at( left, 0 )->HasClass( hm_wxss_string( _T( "home" ) ) )
		       && _at( left, 0 )->m_bFromSlot && _at( left, 0 )->m_pParent == left
		       && center && center->m_containerChildren.size() == 2
		       && backBlock && backBlock->m_bTransparent && backBlock->m_bHidden          // back = false: the usage's prop
		       && _at( backBlock, 0 ) && _at( backBlock, 0 )->HasClass( hm_wxss_string( _T( "back" ) ) )
		       && _at( center, 1 ) && _at( center, 1 )->m_strText == _T( "Hi" ) && _at( center, 1 )->m_bFromSlot
		       && body && body->HasClass( hm_wxss_string( _T( "body" ) ) ) && _count( &page ) == 11,
		       "wxmlparse named + default slots filled, wx:if on a false prop hides its block" );
		const hm_js_value* pBack = host && host->m_pFrame ? host->m_pFrame->Member( hm_wxss_string( _T( "back" ) ) ) : NULL;
		CHECK( pBack && pBack->GetType() == hm_js_value::BOOLV && !pBack->IsTruthy()
		       && host->m_pFrame->Member( hm_wxss_string( _T( "title" ) ) ) != NULL      // "{{t}}" with no data: undefined, but a prop
		       && host->m_pFrame->Member( hm_wxss_string( _T( "class" ) ) ) == NULL,
		       "wxmlparse the usage attributes are the component's props, typed" );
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

	// ---- the data-binding expressions ( pure computation, the subset the real
	// pages use ): evaluated over the data tree below
	{
		printf( "exprcase: begin\n" );
		hm_js_value data;
		hm_wxss_string strErr;
		static const TCHAR* s_szData =
			L"{ \"a\": 1, \"s\": \"x\", \"f\": false, \"z\": 0, \"e\": \"\", \"n\": null, \"pi\": 1.5,"
			L" \"item\": { \"block\": \"A\", \"parking_no\": 123, \"images\": [ \"p\", \"q\" ], \"type\": 1, \"status\": 4 },"
			L" \"list\": [ 10, 20, 30 ], \"parkingList\": [ { \"id\": \"1\" }, { \"id\": \"2\" } ], \"state\": { \"cash\": 500 } }";
		CHECK( hm_js_parse_json( s_szData, data, &strErr ) && data.GetType() == hm_js_value::OBJECT,
		       "exprcase setData payload parses into the data tree" );
		hm_wxss_scope scope;
		scope.Push( &data );
		int nOk = 0, nAll = 0;
		static const TCHAR* s_aryExpr[][ 2 ] = {
			// paths, indexes, length, a missing path
			{ L"a", L"1" }, { L"s", L"x" }, { L"pi", L"1.5" }, { L"item.block", L"A" }, { L"item.images[0]", L"p" }, { L"item.images[1]", L"q" },
			{ L"list[2]", L"30" }, { L"list.length", L"3" }, { L"item.images.length", L"2" }, { L"parkingList[1].id", L"2" },
			{ L"item.missing", L"" }, { L"missing.deep[3].x", L"" }, { L"item.images[5]", L"" }, { L"'ab'.length", L"2" },
			// comparisons
			{ L"a === 1", L"true" }, { L"a === '1'", L"false" }, { L"item.status == 4", L"true" }, { L"a !== 2", L"true" },
			{ L"state.cash < 1000", L"true" }, { L"state.cash >= 500", L"true" }, { L"a > 5", L"false" }, { L"a <= 1", L"true" },
			{ L"'x' < 'y'", L"true" }, { L"n == null", L"true" }, { L"a == null", L"false" }, { L"n === null", L"true" },
			// logic ( the operand comes back, as in js )
			{ L"f && a", L"false" }, { L"a && s", L"x" }, { L"e || 'd'", L"d" }, { L"f || a", L"1" }, { L"z || 'zero'", L"zero" },
			{ L"!f", L"true" }, { L"!a", L"false" }, { L"a > 0 && item.type === 1", L"true" }, { L"f || f", L"false" },
			// the ternary, nested
			{ L"item.type === 1 ? '\u51fa\u79df' : '\u51fa\u552e'", L"\u51fa\u79df" }, { L"a ? 'y' : 'n'", L"y" }, { L"f ? 'y' : 'n'", L"n" },
			{ L"f ? 'y' : a ? 'z' : 'w'", L"z" }, { L"item.missing ? 1 : 0", L"0" },
			// arithmetic and concatenation
			{ L"a + 1", L"2" }, { L"'v' + a", L"v1" }, { L"item.block + ' ' + item.parking_no", L"A 123" }, { L"a - 1", L"0" },
			{ L"list[1] + list[2]", L"50" }, { L"(a + 1) * 2", L"4" }, { L"a + e", L"1" }, { L"n + 1", L"1" },
			// calls and literals
			{ L"list.indexOf(30)", L"2" }, { L"list.indexOf(99)", L"-1" }, { L"[a, a]", L"1,1" }, { L"[a][0]", L"1" },
			{ L"true", L"true" }, { L"false", L"false" }, { L"'it\\'s'", L"it's" },
		};
		nAll = (int)( sizeof( s_aryExpr ) / sizeof( s_aryExpr[ 0 ] ) );
		for ( int i = 0; i < nAll; ++i ) {
			hm_js_value v;
			bool bEv = hm_wxss_expr_eval( s_aryExpr[ i ][ 0 ], wcslen( s_aryExpr[ i ][ 0 ] ), scope, v );
			if ( bEv && v.ToString() == s_aryExpr[ i ][ 1 ] )
				++nOk;
			else
				printf( "      %ls: got '%ls' want '%ls'\n", s_aryExpr[ i ][ 0 ], v.ToString().c_str(), s_aryExpr[ i ][ 1 ] );
		}
		CHECK( nOk == nAll, "exprcase the expression subset evaluates the js way" );
		hm_js_value v;
		CHECK( hm_wxss_expr_eval( L"a ===", 5, scope, v ) == false && v.IsUndefined(), "exprcase a syntax error -> false / undefined" );

		// interpolation: literals mixed with bindings ( text and attribute values )
		static const TCHAR* s_aryInterp[][ 2 ] = {
			{ L"{{item.block}} {{item.parking_no}}", L"A 123" }, { L"\u4f59{{a}}", L"\u4f591" }, { L"{{a}}/{{list.length}}", L"1/3" },
			{ L"card {{f ? 'x' : ''}}", L"card " }, { L"type-{{a}}", L"type-1" }, { L"plain", L"plain" }, { L"{{missing}}", L"" },
			{ L"color: {{'red'}};", L"color: red;" },
		};
		nOk = 0;
		nAll = (int)( sizeof( s_aryInterp ) / sizeof( s_aryInterp[ 0 ] ) );
		for ( int i = 0; i < nAll; ++i ) {
			if ( hm_wxss_interp( s_aryInterp[ i ][ 0 ], scope ) == s_aryInterp[ i ][ 1 ] )
				++nOk;
			else
				printf( "      %ls: got '%ls' want '%ls'\n", s_aryInterp[ i ][ 0 ], hm_wxss_interp( s_aryInterp[ i ][ 0 ], scope ).c_str(), s_aryInterp[ i ][ 1 ] );
		}
		CHECK( nOk == nAll, "interpcase templates render bindings between the literal parts" );

		// setData path keys: "a.b[0].c" creates the missing objects / arrays
		hm_js_value data2;
		data2.SetObject();
		hm_js_value val;
		val.SetNumber( 12 );
		bool bSet1 = hm_js_path_set( data2, L"formData.price", &val );
		val.SetNumber( 9 );
		bool bSet2 = hm_js_path_set( data2, L"list[1].id", &val );
		val.SetNumber( 1 );
		bool bBad = hm_js_path_set( data2, L"a..b", &val );
		hm_wxss_scope scope2;
		scope2.Push( &data2 );
		hm_js_value v1, v2;
		hm_wxss_expr_eval( L"formData.price", 14, scope2, v1 );
		hm_wxss_expr_eval( L"list[1].id", 10, scope2, v2 );
		printf( "      set=%d,%d,%d val=%d v1=%g v2='%ls' json='%ls'\n", (int)bSet1, (int)bSet2, (int)bBad,
		        (int)val.GetType(), v1.ToNumber(), v2.ToString().c_str(), hm_js_to_json( data2 ).c_str() );
		CHECK( bSet1 && bSet2 && !bBad && val.GetType() == hm_js_value::NUMBER
		       && v1.ToNumber() == 12.0 && v2.ToString() == L"9",
		       "pathcase a path key builds the missing objects and arrays" );
		// an object as JSON text ( what an event dataset is reported as );
		// jsoncpp hands an object's members over sorted by name
		hm_js_value ds;
		hm_js_parse_json( L"{ \"id\": \"1\", \"n\": 2, \"none\": null, \"ok\": true }", ds, NULL );
		printf( "      json='%ls' primitive='%ls'\n", hm_js_to_json( ds ).c_str(), hm_js_to_json( v1 ).c_str() );
		CHECK( hm_js_to_json( ds ) == L"{\"id\":\"1\",\"n\":2,\"none\":null,\"ok\":true}" && hm_js_to_json( v1 ).empty(),
		       "jsoncase an object renders as JSON text, a primitive as nothing" );
	}

	// ---- the document's bind pass ( pure computation ): data -> text /
	// class / style / src / hidden / disabled, then the cascade and the
	// control states ----
	{
		printf( "bindcase: begin\n" );
		hm_wxss_sheet sheet;
		hm_wxss_parse( _T( ".row { display: flex; color: #333333; } .on { color: #ff0000; } .t { font-size: 20px; }" ), sheet );
		hm_css_node root;
		bool bParsed = hm_wxml_parse(
			_T( "<view class=\"row {{active ? 'on' : ''}} off\" style=\"width: {{w}}px; margin: {{m}}\" hidden=\"{{!show}}\">" )
			_T( "<text class=\"t\" data-id=\"{{n}}\" data-element-type=\"et\" data-elementType=\"eT\" data-none=\"{{missing}}\">{{label}} - {{n}} - {{item.deep[1].x}}</text>" )
			_T( "<input placeholder=\"{{hint}}\" disabled=\"{{locked}}\" value=\"{{label}}\"/>" )
			_T( "<view wx:if=\"{{n > 1}}\">big</view><view wx:elif=\"{{n === 1}}\">one</view><view wx:else>zero</view>" )
			_T( "<block wx:if=\"{{show}}\"><view class=\"in-block\"/></block>" )
			_T( "<image src=\"{{pic}}\"/><view style=\"color: {{missing}}\"/>" )
			_T( "<button disabled=\"{{locked}}\">OK</button>" )
			_T( "<view bindtap=\"onTap\" catch:tap=\"onCatch\" mut-bind:tap=\"{{mutName}}\" capture-bind:tap=\"onCap\"/>" )
			_T( "<view bindtap=\"{{off ? '' : 'onCall'}}\"/>" )
			_T( "<view disabled=\"{{locked}}\" bindtap=\"onView\"/>" )
			_T( "<view catchtap=\"{{missing}}\"/><view catch:tap=\"onCatch3\" mut-bind:tap=\"onMut3\"/>" )
			_T( "<input type=\"number\" confirm-type=\"search\" maxlength=\"7\" placeholder=\"ph\"/></view>" ), &root, hm_wxml_ctx() );
		hm_css_node* row = _at( &root, 0 );
		hm_css_node* t = _at( row, 0 );
		hm_css_node* input = _at( row, 1 );
		hm_css_node* big = _at( row, 2 );
		hm_css_node* one = _at( row, 3 );
		hm_css_node* zero = _at( row, 4 );
		hm_css_node* block = _at( row, 5 );
		hm_css_node* img = _at( row, 6 );
		hm_css_node* novalue = _at( row, 7 );
		hm_css_node* btn = _at( row, 8 );
		hm_css_node* ev = _at( row, 9 );
		hm_css_node* ev2 = _at( row, 10 );
		hm_css_node* dv = _at( row, 11 );
		hm_css_node* ev3 = _at( row, 12 );
		hm_css_node* ev4 = _at( row, 13 );
		hm_css_node* in2 = _at( row, 14 );
		hm_wcmp_doc doc;   // the data owner; the tree here is a scratch one
		hm_wxss_string strErr;
		bool bSet = doc.setData(
			L"{ \"label\": \"Hi\", \"n\": 2, \"active\": true, \"w\": 10, \"show\": true, \"hint\": \"type here\","
			L" \"locked\": false, \"pic\": \"/a/b.png\", \"item.deep[1].x\": 5, \"mutName\": \"onMut\" }", &strErr );
		hm_wcmp_bind_tree( &root, &sheet, &doc.getData(), 375.0, 667.0 );
		CHECK( bParsed && bSet && row && row->m_containerCls.size() == 3
		       && row->m_containerCls[ 1 ] == _T( "on" ) && row->m_containerCls[ 2 ] == _T( "off" )
		       && row->m_strStyle == _T( "width: 10px" ) && !row->m_bHidden
		       && row->m_style.m_eDisplay == HM_CSS_DISPLAY_FLEX && row->m_style.m_width.IsPx() && row->m_style.m_width.m_dValue == 10.0
		       && row->m_style.m_clrText == RGB( 0xff, 0x00, 0x00 ),
		       "bindcase class / style / hidden from the data ( a path key in setData ), the cascade follows the bound class" );
		CHECK( t && t->m_strText == L"Hi - 2 - 5" && t->m_style.m_dFontSize == 20.0, "bindcase text" );
		// ( the members come in attribute-name order: the attributes are a map )
		if ( !( t && t->m_strDataset == L"{\"elementType\":\"et\",\"elementtype\":\"eT\",\"id\":2}" ) )
			printf( "      dataset: got '%ls'\n", t ? t->m_strDataset.c_str() : L"(no node)" );
		CHECK( t && t->m_strDataset == L"{\"elementType\":\"et\",\"elementtype\":\"eT\",\"id\":2}"
		       && row && row->m_strDataset.empty(),
		       "bindcase the dataset: data-* evaluated and typed, WeChat's key rules ( a hyphen camel-cases, upper-case lowers ), an undefined one is absent" );
		// one listener per event and phase, WeChat's way: the bindings apply in
		// attribute-name order, the last one names it, the first one's kind stays;
		// the name is bound data ( never trimmed ), an empty one registers nothing
		CHECK( ev && ev->m_containerHandlers.size() == 2
		       && _listener_is( ev, 0, L"tap", L"onMut", false, false, false )
		       && _listener_is( ev, 1, L"tap", L"onCap", false, false, true )
		       && ev2 && ev2->m_containerHandlers.size() == 1 && _listener_is( ev2, 0, L"tap", L"onCall", false, false, false )
		       && ev3 && ev3->m_containerHandlers.empty() && ev4 && ev4->m_containerHandlers.size() == 1
		       && _listener_is( ev4, 0, L"tap", L"onMut3", true, false, false ) && row->m_containerHandlers.empty(),
		       "bindcase the event listeners: one per event and phase ( the last binding names it, the first one's kind stays ), a name from the data, an empty one registers nothing" );
		CHECK( input && input->m_strPlaceholder == L"type here" && input->m_strText == L"Hi" && !input->m_bDisabled
		       && img && img->m_strSrc == L"/a/b.png",
		       "bindcase input placeholder / value, image src" );
		// an input's own attributes: WeChat's defaults, or what the markup says;
		// the placeholder shows while the value is empty
		CHECK( input->m_nMaxLength == 140 && input->m_strInputType == L"text" && input->m_strConfirmType == L"done" && !input->m_bPlaceholder
		       && in2 && in2->m_nMaxLength == 7 && in2->m_strInputType == L"number" && in2->m_strConfirmType == L"search"
		       && in2->m_bPlaceholder && in2->m_strText == L"ph",
		       "bindcase an input: maxlength / type / confirm-type ( WeChat's defaults ), the placeholder while the value is empty" );
		CHECK( big && !big->m_bHidden && one && one->m_bHidden && zero && zero->m_bHidden
		       && block && block->m_bTransparent && !block->m_bHidden && _at( block, 0 )
		       && _at( block, 0 )->HasClass( hm_wxss_string( _T( "in-block" ) ) ),
		       "bindcase the wx:if chain and a transparent block follow the data" );
		CHECK( novalue && novalue->m_strStyle.empty() && btn && !btn->m_bDisabled && btn->m_stateStyles.size() == 2
		       && btn->m_strText == _T( "OK" ),
		       "bindcase a style declaration left without a value is dropped, a button's two other looks" );
		// the second pass: other data, the same tree
		bool bSet2 = doc.setData( L"{ \"active\": false, \"show\": false, \"n\": 0, \"locked\": true, \"off\": true }", NULL );
		hm_wcmp_bind_tree( &root, &sheet, &doc.getData(), 375.0, 667.0 );
		CHECK( bSet2 && row->m_containerCls.size() == 2 && row->m_containerCls[ 1 ] == _T( "off" ) && row->m_bHidden
		       && row->m_style.m_clrText == RGB( 0x33, 0x33, 0x33 )
		       && big->m_bHidden && one->m_bHidden && !zero->m_bHidden && block->m_bHidden
		       && t->m_strText == L"Hi - 0 - 5" && input->m_bDisabled && btn->m_bDisabled && btn->m_stateStyles.size() == 2
		       && ev2 && ev2->m_containerHandlers.empty()
		       && _listener_is( ev, 0, L"tap", L"onMut", false, false, false ),
		       "bindcase a second pass rebinds the same tree ( states rebuilt, not appended; a listener's name follows the data )" );
		// "disabled" belongs to the components that define it ( WeChat's
		// attribute table ): the same attribute on a view is no disability
		CHECK( dv && !dv->m_bDisabled && _listener_is( dv, 0, L"tap", L"onView", false, false, false )
		       && input->m_bDisabled && btn->m_bDisabled,
		       "bindcase disabled is per component: button / input have it, a view does not ( its tap stays )" );
	}

	// ---- css layout: a flex item with a definite size keeps it when its
	// content is taller ( the automatic minimum is min( specified, content ) ),
	// so a flex: 1 scroll area really gets only the free space ----
	{
		printf( "cssmincase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		hm_wxss_parse( _T( ".col { display: flex; flex-direction: column; height: 300px; } .fixed { height: 200px; }"
		                   " .fill { flex: 1; overflow: hidden; } .tall { height: 400px; }" ), sheet );
		hm_wxml_parse( _T( "<view class=\"col\"><view class=\"fixed\"><view class=\"tall\"/></view>"
		                   "<view class=\"fill\" scroll-y=\"{{true}}\"><view class=\"tall\"/></view></view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		hm_css_node* col = _at( &root, 0 );
		hm_css_node* fixed = col ? _at( col, 0 ) : NULL;
		hm_css_node* fill = col ? _at( col, 1 ) : NULL;
		CHECK( bLayout && fixed && fill && fixed->m_dH == 200.0 && _at( fixed, 0 ) && _at( fixed, 0 )->m_dH == 400.0
		       && fill->m_bScrollY && fill->m_dH == 100.0 && fill->m_dViewportH == 100.0 && fill->m_dContentH == 400.0
		       && fill->MaxScrollTop() == 300.0,
		       "cssmincase a definite size is not pushed past by taller content; a clipping flex: 1 item gets the rest ( its scroll extent beyond )" );
	}

	// ---- style isolation, pure computation: WeChat's styleIsolation as
	// measured in its devtools ( three components, the three isolations ).
	// colours stand for where a rule comes from: app.wxss .t = 10, page .t =
	// 200,0,0, comp-iso .t = 0,0,200, comp-apply .t = 0,0,210, comp-shared
	// .t = 0,0,220 ( shared ), comp-inner .t = 0,200,200
	{
		printf( "stylecase: begin\n" );
		const wchar_t* szInner = L"<view class=\"croot\"><view class=\"t cin\"/><view class=\"both cboth\"/><view class=\"page-only pin\"/><label class=\"clbl\"/>"
			                    L"<view class=\"hm-button-disabled hmd\"/>";
		hm_wxml_ctx ctx;
		ctx.m_mapComponents[ hm_wxss_string( L"comp-iso" ) ] = hm_wxss_string( szInner ) + L"<slot/></view>";
		ctx.m_mapComponents[ hm_wxss_string( L"comp-apply" ) ] = hm_wxss_string( szInner ) + L"<slot/></view>";
		ctx.m_mapComponents[ hm_wxss_string( L"comp-shared" ) ] = hm_wxss_string( szInner ) + L"<comp-inner/><slot/></view>";
		ctx.m_mapComponents[ hm_wxss_string( L"comp-inner" ) ] = L"<view class=\"croot\"><view class=\"t nin\"/></view>";
		// ".both" is written by the page AND by every component: which one
		// wins tells own-rule vs page-rule apart from shared-component vs page
		struct _A { unsigned int m_uScope; bool m_bShared, m_bAccept; } aryInfo[ 4 ] = { { 1, false, false }, { 2, false, true }, { 3, true, true }, { 4, false, false } };
		const wchar_t* szTags[ 4 ] = { L"comp-iso", L"comp-apply", L"comp-shared", L"comp-inner" };
		for ( int i = 0; i < 4; ++i ) {
			hm_wxml_component info;
			info.m_uScope = aryInfo[ i ].m_uScope;
			info.m_bShared = aryInfo[ i ].m_bShared;
			info.m_bAcceptShared = aryInfo[ i ].m_bAccept;
			ctx.m_mapStyles[ hm_wxss_string( szTags[ i ] ) ] = info;
		}
		const wchar_t* szPage = L"<view class=\"wrap\">"
			L"<view class=\"t p1\"/>"
			L"<comp-iso><view class=\"iso-only siso\"/><view class=\"t page-only comp-only siso2\"/></comp-iso>"
			L"<comp-apply><view class=\"t page-only sap\"/></comp-apply>"
			L"<comp-shared><view class=\"t page-only ssh\"/></comp-shared>"
			L"<view class=\"t p2\"/><view class=\"shared-only pso\"/><view class=\"app-only pao\"/><view class=\"iso-only pio\"/>"
			L"<label class=\"plbl\"/></view>";
		const wchar_t* szApp = L".t { background-color: #0a0a0a; } label { background-color: #1e1e1e; } .app-only { background-color: #282828; }";
		const wchar_t* szBuiltin = L".hm-button-disabled { color: #010203; }";   // never gated
		const wchar_t* szPageCss = L".wrap { color: #5a5a5a; } .t { background-color: #c80000; }"
			L" .page-only { background-color: #960000; } .both { background-color: #aa0000; } :host { background-color: #c8c800; }";
		const wchar_t* szIso = L".t { background-color: #0000c8; } .both { background-color: #0000c9; } :host { background-color: #00c800; } label { color: #000096; }"
			L" .comp-only { background-color: #000064; } .iso-only { background-color: #000032; } .zz, label { background-color: #050607; }";
		const wchar_t* szApply = L".t { background-color: #0000d2; } .both { background-color: #0000d4; } .comp-only { background-color: #00006e; }";
		const wchar_t* szShared = L".t { background-color: #0000dc; } .shared-only { background-color: #c800c8; } .comp-only { background-color: #000078; }";
		const wchar_t* szInnerCss = L".t { background-color: #00c8c8; }";
		// the default page: takes shared styles, app.wxss on ( the loader's
		// order: app.wxss < page < components )
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxml_parse( szPage, &root, ctx );
		hm_wxss_parse( szBuiltin, sheet, hm_wxss_origin( 0, true, true ) );
		hm_wxss_parse( szApp, sheet, hm_wxss_origin( 0, true ) );
		hm_wxss_parse( szPageCss, sheet, hm_wxss_origin( 0, true ) );
		hm_wxss_parse( szIso, sheet, hm_wxss_origin( 1, false ) );
		hm_wxss_parse( szApply, sheet, hm_wxss_origin( 2, false ) );
		hm_wxss_parse( szShared, sheet, hm_wxss_origin( 3, true ) );
		hm_wxss_parse( szInnerCss, sheet, hm_wxss_origin( 4, false ) );
		hm_wxss_compute( sheet, &root, 375.0, 667.0 );
		// a component's own node: [ cin ] of the first / second / third component = the nodes in order
		hm_css_node* wrap = _find_cls( &root, L"wrap" );
		hm_css_node* isoHost = wrap ? _at( wrap, 1 ) : NULL;
		hm_css_node* applyHost = wrap ? _at( wrap, 2 ) : NULL;
		hm_css_node* sharedHost = wrap ? _at( wrap, 3 ) : NULL;
		hm_css_node* isoIn = isoHost ? _at( _at( isoHost, 0 ), 0 ) : NULL;      // comp-iso > croot > .t.cin
		hm_css_node* isoBoth = isoHost ? _at( _at( isoHost, 0 ), 1 ) : NULL;    // ... > .both.cboth
		hm_css_node* applyIn = applyHost ? _at( _at( applyHost, 0 ), 0 ) : NULL;
		hm_css_node* sharedIn = sharedHost ? _at( _at( sharedHost, 0 ), 0 ) : NULL;
		hm_css_node* isoPin = isoHost ? _at( _at( isoHost, 0 ), 2 ) : NULL;
		hm_css_node* applyPin = applyHost ? _at( _at( applyHost, 0 ), 2 ) : NULL;
		hm_css_node* isoLbl = isoHost ? _at( _at( isoHost, 0 ), 3 ) : NULL;
		hm_css_node* isoHmd = isoHost ? _at( _at( isoHost, 0 ), 4 ) : NULL;
		hm_css_node* slotIso = isoHost ? _at( _at( isoHost, 0 ), 5 ) : NULL;    // the slot content sits where <slot/> was
		hm_css_node* slotIso2 = isoHost ? _at( _at( isoHost, 0 ), 6 ) : NULL;
		hm_css_node* pLbl = _find_cls( &root, L"plbl" );
		CHECK( root.m_style.m_bBackground && root.m_style.m_clrBackground == RGB( 200, 200, 0 ),
		       "stylecase the page's :host = the page root" );
		CHECK( isoHost && applyHost && sharedHost && isoIn && applyIn && sharedIn && isoPin && applyPin && isoLbl && isoHmd && pLbl
		       && isoHost->m_bHost && isoHost->m_uHostOf == 1 && isoHost->m_uScope == 0 && isoHost->m_bAcceptShared
		       && isoIn->m_uScope == 1 && !isoIn->m_bAcceptShared && applyIn->m_uScope == 2 && applyIn->m_bAcceptShared
		       && sharedIn->m_uScope == 3 && !applyHost->m_style.m_bBackground && !sharedHost->m_style.m_bBackground,
		       "stylecase every component's nodes carry its scope; a :host rule reaches its own host only" );
		CHECK( isoHost && isoHost->m_style.m_bBackground && isoHost->m_style.m_clrBackground == RGB( 0, 200, 0 )
		       && isoIn->m_style.m_bBackground && isoIn->m_style.m_clrBackground == RGB( 0, 0, 200 ) && !isoPin->m_style.m_bBackground
		       && isoLbl->m_style.m_clrText == RGB( 0, 0, 150 ) && isoLbl->m_style.m_bBackground && isoLbl->m_style.m_clrBackground == RGB( 5, 6, 7 )
		       && isoIn->m_style.m_clrText == RGB( 90, 90, 90 ),
		       "stylecase isolated: its own rules only, no page class rule inside, inheritance crosses the boundary, a tag rule ( even one of several selectors ) applies" );
		CHECK( isoHmd->m_style.m_clrText == RGB( 1, 2, 3 ),
		       "stylecase the builtin component styles are never gated ( a disabled button keeps its look inside an isolated component )" );
		CHECK( applyIn && applyIn->m_style.m_bBackground && applyIn->m_style.m_clrBackground == RGB( 0, 0, 220 )
		       && applyPin->m_style.m_bBackground && applyPin->m_style.m_clrBackground == RGB( 150, 0, 0 ),
		       "stylecase apply-shared: page class rules reach it; against its own .t a LATER shared component's rule wins the tie ( order )" );
		{
			// ".both": own ( later ) beats the page's - and the page's never reaches an isolated one
			hm_css_node* applyBoth = applyHost ? _at( _at( applyHost, 0 ), 1 ) : NULL;
			hm_css_node* sharedBoth = sharedHost ? _at( _at( sharedHost, 0 ), 1 ) : NULL;
			CHECK( isoBoth && isoBoth->m_style.m_bBackground && isoBoth->m_style.m_clrBackground == RGB( 0, 0, 201 )
			       && applyBoth && applyBoth->m_style.m_bBackground && applyBoth->m_style.m_clrBackground == RGB( 0, 0, 212 )
			       && sharedBoth && sharedBoth->m_style.m_bBackground && sharedBoth->m_style.m_clrBackground == RGB( 170, 0, 0 ),
			       "stylecase a component's own class rule wins the tie against the page's same class ( components come later ); in an isolated one only its own applies" );
		}
		CHECK( sharedIn && sharedIn->m_style.m_bBackground && sharedIn->m_style.m_clrBackground == RGB( 0, 0, 220 ),
		       "stylecase shared: its rules reach the page and the other shared / apply-shared components; it takes page styles" );
		CHECK( wrap && _at( wrap, 0 ) && _at( wrap, 0 )->m_style.m_bBackground && _at( wrap, 0 )->m_style.m_clrBackground == RGB( 0, 0, 220 )
		       && _at( wrap, 4 ) && _at( wrap, 4 )->m_style.m_bBackground && _at( wrap, 4 )->m_style.m_clrBackground == RGB( 0, 0, 220 ),
		       "stylecase on the page's own nodes a shared component's class rule wins the tie against the page's ( components come later )" );
		CHECK( wrap && _at( wrap, 5 ) && _at( wrap, 5 )->m_style.m_bBackground && _at( wrap, 5 )->m_style.m_clrBackground == RGB( 200, 0, 200 )
		       && _at( wrap, 6 ) && _at( wrap, 6 )->m_style.m_bBackground && _at( wrap, 6 )->m_style.m_clrBackground == RGB( 40, 40, 40 )
		       && _at( wrap, 7 ) && !_at( wrap, 7 )->m_style.m_bBackground,
		       "stylecase a shared component's class reaches the page, app.wxss does, an isolated component's class does not leak out" );
		CHECK( slotIso && !slotIso->m_style.m_bBackground && slotIso->m_uScope == 0 && slotIso->m_bAcceptShared
		       && slotIso2 && slotIso2->m_style.m_bBackground && slotIso2->m_style.m_clrBackground == RGB( 0, 0, 120 ),
		       "stylecase slot content is the user's: styled by the page's and shared rules, never by the isolated component's own class" );
		CHECK( pLbl && pLbl->m_style.m_clrText == RGB( 0, 0, 150 ) && pLbl->m_style.m_bBackground && pLbl->m_style.m_clrBackground == RGB( 5, 6, 7 )
		       && applyPin && _find_cls( sharedHost, L"nin" ) && _find_cls( sharedHost, L"nin" )->m_style.m_bBackground
		       && _find_cls( sharedHost, L"nin" )->m_style.m_clrBackground == RGB( 0, 200, 200 ) && _find_cls( sharedHost, L"nin" )->m_uScope == 4,
		       "stylecase a component's tag rule reaches the page; a nested component keeps its own scope" );
		{
			hm_css_node* pCopy = isoHost->Clone();
			bool bClone = pCopy->m_bHost && pCopy->m_uHostOf == 1 && pCopy->m_uScope == 0 && pCopy->m_bAcceptShared
			              && pCopy->m_containerChildren.size() == 1 && _at( pCopy, 0 )->m_uScope == 1 && !_at( pCopy, 0 )->m_bAcceptShared;
			delete pCopy;
			CHECK( bClone, "stylecase Clone() carries the scope ( a loop instance's component is the same component )" );
		}
		// page-isolated: app.wxss is not parsed, the page's nodes take no
		// shared class styles - its own rules still reach apply-shared components
		{
			hm_wxss_sheet sheet2;
			hm_css_node root2;
			hm_wxml_parse( szPage, &root2, ctx, 0, false );
			hm_wxss_parse( szBuiltin, sheet2, hm_wxss_origin( 0, true, true ) );
			hm_wxss_parse( szPageCss, sheet2, hm_wxss_origin( 0, true ) );
			hm_wxss_parse( szIso, sheet2, hm_wxss_origin( 1, false ) );
			hm_wxss_parse( szApply, sheet2, hm_wxss_origin( 2, false ) );
			hm_wxss_parse( szShared, sheet2, hm_wxss_origin( 3, true ) );
			hm_wxss_compute( sheet2, &root2, 375.0, 667.0 );
			hm_css_node* wrap2 = _find_cls( &root2, L"wrap" );
			hm_css_node* applyHost2 = wrap2 ? _at( wrap2, 2 ) : NULL;
			hm_css_node* sharedHost2 = wrap2 ? _at( wrap2, 3 ) : NULL;
			hm_css_node* isoHost2 = wrap2 ? _at( wrap2, 1 ) : NULL;
			CHECK( wrap2 && isoHost2 && applyHost2 && sharedHost2 && !_at( wrap2, 0 )->m_style.m_bBackground && !_at( wrap2, 5 )->m_style.m_bBackground
			       && !_at( wrap2, 6 )->m_style.m_bBackground && isoHost2->m_style.m_bBackground
			       && _at( _at( applyHost2, 0 ), 2 )->m_style.m_bBackground && _at( _at( applyHost2, 0 ), 2 )->m_style.m_clrBackground == RGB( 150, 0, 0 )
			       && !_at( _at( isoHost2, 0 ), 2 )->m_style.m_bBackground,
			       "stylecase page-isolated: no app.wxss, the page's own class rules do not apply to its nodes, they still reach apply-shared / shared components" );
		}
	}

	// ---- wx:for ( pure computation ): the template stays in the tree and is
	// never rendered, one clone per item sits before it ----
	{
		printf( "loopcase: begin\n" );
		hm_css_node loop;
		hm_wxml_parse(
			_T( "<view class=\"list\"><view wx:for=\"{{list}}\" wx:for-item=\"row\" class=\"row {{row.on ? 'on' : ''}}\" wx:if=\"{{row.show}}\">" )
			_T( "<text class=\"name\">{{index}}:{{row.name}}</text>" )
			_T( "<block wx:for=\"{{row.tags}}\"><text class=\"tag\">{{item}}</text></block></view></view>" ), &loop, hm_wxml_ctx() );
		hm_css_node* listView = _at( &loop, 0 );
		hm_css_node* tpl = _at( listView, 0 );
		CHECK( listView && tpl && tpl->m_bLoopTpl && tpl->m_bHidden && listView->m_containerChildren.size() == 1,
		       "loopcase no data: the template alone, hidden" );
		hm_wcmp_doc docLoop;
		bool bSetLoop = docLoop.setData(
			L"{ \"list\": [ { \"name\": \"A\", \"show\": true, \"on\": true, \"tags\": [ \"x\", \"y\" ] },"
			L" { \"name\": \"B\", \"show\": false, \"tags\": [] }, { \"name\": \"C\", \"show\": true, \"on\": false, \"tags\": [ \"z\" ] } ] }", NULL );
		hm_wcmp_bind_tree( &loop, NULL, &docLoop.getData(), 0.0, 0.0 );
		hm_css_node* ins0 = _at( listView, 0 );
		hm_css_node* ins1 = _at( listView, 1 );
		hm_css_node* ins2 = _at( listView, 2 );
		hm_css_node* name0 = _at( ins0, 0 );
		CHECK( bSetLoop && ins0 && ins1 && ins2 && _at( listView, 3 ) == tpl && tpl->m_containerInstances.size() == 3
		       && ins0->m_bLoopIns && !ins0->m_bHidden && ins0->HasClass( hm_wxss_string( _T( "on" ) ) )
		       && name0 && name0->m_strText == L"0:A"
		       && ins0->m_containerChildren.size() == 4
		       && _at( ins0, 1 ) && _at( ins0, 1 )->m_bTransparent && _at( _at( ins0, 1 ), 0 )->m_strText == L"x"
		       && _at( ins0, 2 ) && _at( _at( ins0, 2 ), 0 )->m_strText == L"y"
		       && _at( ins0, 3 ) && _at( ins0, 3 )->m_bLoopTpl,
		       "loopcase three items: three clones before the template, texts and classes from the items, the nested loop" );
		CHECK( ins1 && ins1->m_bHidden && _at( ins1, 0 ) && _at( ins1, 0 )->m_strText == L"1:B"
		       && _at( ins1, 1 ) && _at( ins1, 1 )->m_bLoopTpl && ins1->m_containerChildren.size() == 2
		       && ins2 && !ins2->m_bHidden && !ins2->HasClass( hm_wxss_string( _T( "on" ) ) )
		       && ins2->m_containerChildren.size() == 3 && _at( _at( ins2, 1 ), 0 )->m_strText == L"z"
		       && _at( ins2, 2 ) && _at( ins2, 2 )->m_bLoopTpl,
		       "loopcase wx:if per item, the named loop variable, an empty nested list" );
		CHECK( ins0->m_uId >= 0x40000000u && ins1->m_uId > ins0->m_uId && ins2->m_uId > ins1->m_uId && name0->m_uId > ins0->m_uId
		       && tpl->m_uId == 0,
		       "loopcase the clones carry engine numbers of their own, the template none" );
		// fewer items: the tail goes, the others are the SAME nodes bound anew
		docLoop.setData( L"{ \"list\": [ { \"name\": \"A2\", \"show\": true, \"on\": false, \"tags\": [ \"q\" ] } ] }", NULL );
		hm_wcmp_bind_tree( &loop, NULL, &docLoop.getData(), 0.0, 0.0 );
		CHECK( listView->m_containerChildren.size() == 2 && _at( listView, 0 ) == ins0 && _at( ins0, 0 ) == name0
		       && name0->m_strText == L"0:A2" && !ins0->HasClass( hm_wxss_string( _T( "on" ) ) )
		       && ins0->m_containerChildren.size() == 3 && _at( _at( ins0, 1 ), 0 )->m_strText == L"q"
		       && _at( ins0, 2 ) && _at( ins0, 2 )->m_bLoopTpl,
		       "loopcase fewer items: the tail goes, the rest are kept and bound anew ( the nested list too )" );
		docLoop.setData( L"{ \"list\": [] }", NULL );
		hm_wcmp_bind_tree( &loop, NULL, &docLoop.getData(), 0.0, 0.0 );
		bool bNone = ( listView->m_containerChildren.size() == 1 );
		docLoop.setData( L"{ \"list\": \"ab\" }", NULL );
		hm_wcmp_bind_tree( &loop, NULL, &docLoop.getData(), 0.0, 0.0 );
		CHECK( bNone && listView->m_containerChildren.size() == 3 && _at( _at( listView, 0 ), 0 )->m_strText == L"0:"
		       && _at( _at( listView, 1 ), 0 )->m_strText == L"1:" && _at( listView, 0 )->m_bHidden,
		       "loopcase no item leaves the template alone; a string loops over its characters ( a character has no .name, wx:if hides it )" );
		// WeChat loops a number that many times ( the item IS the index ) and an
		// object over its key-value pairs ( measured in its devtools )
		docLoop.setData( L"{ \"list\": 3 }", NULL );
		hm_wcmp_bind_tree( &loop, NULL, &docLoop.getData(), 0.0, 0.0 );
		bool bNum = ( listView->m_containerChildren.size() == 4 && _at( _at( listView, 2 ), 0 )->m_strText == L"2:"
		              && _at( listView, 0 )->m_bHidden );
		docLoop.setData( L"{ \"list\": { \"a\": { \"name\": \"X\", \"show\": true }, \"b\": { \"name\": \"Y\" } } }", NULL );
		hm_wcmp_bind_tree( &loop, NULL, &docLoop.getData(), 0.0, 0.0 );
		CHECK( bNum && listView->m_containerChildren.size() == 3 && _at( _at( listView, 0 ), 0 )->m_strText == L"a:X"
		       && !_at( listView, 0 )->m_bHidden && _at( _at( listView, 1 ), 0 )->m_strText == L"b:Y" && _at( listView, 1 )->m_bHidden,
		       "loopcase a number loops that many times ( the item is the index ), an object over its key-value pairs" );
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

	hm_css_metrics_dwrite dwMetrics;
	CHECK( dwMetrics.Measure( _T( "ABC ABC" ), 14.0, 400, -1.0, hm_css_default_font_family() ).m_dW > 10.0,
	       "wcmpcase engine text metrics answer ( DirectWrite, else the GDI+ fallback )" );

	// ---- text by exact advance ( step 3-5 ): the page's metrics are
	// DirectWrite - the advances a browser lays text out by - and the page's
	// text is drawn from the pen position on its box's left edge. the engine's
	// own draw tool into a blank DIB: a box exactly as wide as the text was
	// measured holds every glyph on the rows an unconstrained draw uses, the
	// other alignments stay relative to the same box, a clipping element cuts
	// at its edge; without the flag a JSON skin's text keeps GDI+'s inset
	// ( its look is untouched )
	if ( !bBtnPage && _tcsstr( szPage, _T( "isotest" ) ) == NULL ) {
		printf( "textcase: begin\n" );
		hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder( pRoot );
		hm_css_text_metrics_i* pMetrics = pDecoder ? pDecoder->m_pMetrics : NULL;
		const TCHAR* szFace = hm_css_default_font_family();
		const double dblScale = hm_layout_scale();
		hm_css_text_size tCjk = { 0.0, 0.0 }, tTrail = { 0.0, 0.0 }, tPlain = { 0.0, 0.0 };
		if ( pMetrics ) {
			tCjk = pMetrics->Measure( L"\u5168\u90e8", 14.0, 400, -1.0, szFace );
			tTrail = pMetrics->Measure( L"A 88 ", 11.0, 400, -1.0, szFace );
			tPlain = pMetrics->Measure( L"A 88", 11.0, 400, -1.0, szFace );
		}
		CHECK( pMetrics != NULL && abs( tCjk.m_dW - 28.0 ) <= 0.5 && tCjk.m_dH > 14.0 && tCjk.m_dH < 24.0
		       && tTrail.m_dW == tPlain.m_dW && tPlain.m_dW > 20.0,
		       "textcase metrics: a CJK glyph is one em wide, the line is the font's, a trailing space does not widen the box" );
		const wchar_t* szTexts[ 5 ] = { L"\u5168\u90e8", L"\u51fa\u79df\u51fa\u552e", L"A 88", L"13800138000", L"\u2192\u2500\u25b2" };
		const double dblPx[ 5 ] = { 14.0, 18.0, 11.0, 13.0, 14.0 };
		const int nWeight[ 5 ] = { 400, 700, 400, 400, 400 };
		const unsigned int uBlack = hm_wcmp_color_id( RGB( 0, 0, 0 ) );
		if ( !RAWCOLORFACTORY_INSTANCE->getObj( uBlack ) )
			RAWCOLORFACTORY_INSTANCE->createObj< hm_rs_rawres_color, COLORREF >( uBlack, RGB( 0, 0, 0 ) );
		hm_rs_rawres_color* pBlack = RAWCOLORFACTORY_INSTANCE->getObj( uBlack );
		hm_ps_drawtool_i* pTool = hm_ps_drawtool_gdiplus::getInstance();
		_Canvas canvas( 400, 80 );
		bool bExact = ( pMetrics && pBlack && canvas.m_bOk ), bLegacy = bExact;
		for ( int t = 0; t < 5 && bExact; ++t ) {
			hm_css_text_size ts = pMetrics->Measure( szTexts[ t ], dblPx[ t ], nWeight[ t ], -1.0, szFace );
			const unsigned int uPx = hm_wcmp_font_px( dblPx[ t ] );
			const unsigned int uFont = 0x7f000000u | ( uPx & 0xffffu ) | ( ( nWeight[ t ] >= 600 ) ? 0x10000u : 0u );   // an id of this test's own
			if ( !RAWFONTFACTORY_INSTANCE->getObj( uFont ) ) {
				hm_rs_font_param param;
				param.m_strFaceName = szFace;
				param.m_uSize = uPx;
				param.m_uFlagSizeUnit = FONTUNIT_PIXEL;
				param.m_uFlagStyle = ( nWeight[ t ] >= 600 ) ? FONTSTYLE_BOLD : FONTSTYLE_REGULAR;
				RAWFONTFACTORY_INSTANCE->createObj< hm_rs_rawres_font, hm_rs_font_param >( uFont, param );
			}
			hm_rs_rawres_font* pFont = RAWFONTFACTORY_INSTANCE->getObj( uFont );
			if ( !pFont )
				break;
			pTool->loadRes( pFont );
			pTool->loadRes( pBlack );
			hm_uires_text_data data;
			data.m_tstrData = szTexts[ t ];
			data.m_idRawResFont = uFont;
			data.m_idRawResColor = uBlack;
			const int nW = (int)( ts.m_dW * dblScale + 0.5 ), nH = (int)( ts.m_dH * dblScale + 0.5 );
			const RECT rcBox = { 20, 20, 20 + nW, 20 + nH }, rcWideBox = { 20, 20, 320, 20 + nH };
			// by exact advance: left / right / centered in a wide box, left in a
			// box exactly the measured width ( plain, and the element clipping
			// its overflow ); then a JSON skin's text: left / right / centered
			RECT rcInk[ 8 ];
			bool bAll = true;
			for ( int k = 0; k < 8; ++k ) {
				canvas.Clear();
				data.setAlignment( ( k == 1 || k == 6 ) ? 2 : ( ( k == 2 || k == 7 ) ? 1 : 0 ) );
				data.m_eTextFlag = ( k < 5 ) ? ( ( k == 4 ) ? (hm_uires_text_data::ENUMTEXTFALG)( hm_uires_text_data::TEXTFLAG_EXACT_ADVANCE | hm_uires_text_data::TEXTFLAG_CLIP_BOX )
				                                             : hm_uires_text_data::TEXTFLAG_EXACT_ADVANCE )
				                             : hm_uires_text_data::TEXTFLAG_SINGLELINE;
				pTool->draw( canvas.m_hDC, ( k == 3 || k == 4 ) ? rcBox : rcWideBox, &data, pFont, pBlack, false );
				bAll = canvas.Ink( rcInk[ k ] ) && bAll;
			}
			pTool->unloadRes( pFont );
			pTool->unloadRes( pBlack );
			const int nIns = ( (int)uPx + 2 ) / 6;
			// the edge glyphs' side bearings, read off the JSON-skin draws ( GDI+
			// starts their pen nIns inside the box ): the pen starts nLsb in and
			// the run ends nRsb before the edge
			const int nLsb = rcInk[ 5 ].left - rcWideBox.left - nIns, nRsb = rcWideBox.right - nIns - rcInk[ 6 ].right;
			const int nInkW = rcInk[ 0 ].right - rcInk[ 0 ].left, nMid = ( rcInk[ 2 ].left + rcInk[ 2 ].right ) / 2, nMidOld = ( rcInk[ 7 ].left + rcInk[ 7 ].right ) / 2;
			printf( "      measured %dpx wide ( inset %d ): left ink x %ld..%ld y %ld..%ld, right x %ld..%ld, centered x %ld..%ld, in a box of that width x %ld..%ld ( clipped: right %ld ), a JSON skin's text: left %ld, right %ld\n",
			        nW, nIns, rcInk[ 0 ].left, rcInk[ 0 ].right, rcInk[ 0 ].top, rcInk[ 0 ].bottom, rcInk[ 1 ].left, rcInk[ 1 ].right,
			        rcInk[ 2 ].left, rcInk[ 2 ].right, rcInk[ 3 ].left, rcInk[ 3 ].right, rcInk[ 4 ].right, rcInk[ 5 ].left, rcInk[ 6 ].right );
			const int nClip = ( rcInk[ 3 ].right > rcBox.right + 1 ) ? rcBox.right + 1 : rcInk[ 3 ].right;
			bExact = bAll && nLsb >= 0 && nRsb >= 0
			         && rcInk[ 0 ].left - rcWideBox.left == nLsb && rcWideBox.right - rcInk[ 1 ].right == nRsb
			         && abs( nMid - nMidOld ) <= 1
			         && abs( rcInk[ 1 ].right - rcInk[ 1 ].left - nInkW ) <= 1 && abs( rcInk[ 2 ].right - rcInk[ 2 ].left - nInkW ) <= 1
			         && nInkW <= nW + 2
			         && ::EqualRect( &rcInk[ 3 ], &rcInk[ 0 ] )
			         && rcInk[ 4 ].left == rcInk[ 3 ].left && rcInk[ 4 ].top == rcInk[ 3 ].top && rcInk[ 4 ].bottom == rcInk[ 3 ].bottom
			         && rcInk[ 4 ].right == nClip;
			bLegacy = bExact && rcInk[ 5 ].left - rcInk[ 0 ].left == nIns && rcInk[ 1 ].right - rcInk[ 6 ].right == nIns;
		}
		CHECK( bExact, "textcase what was measured is what is drawn: the pen on the box's left edge, right-aligned and centered text relative to the same box, a box exactly the measured width holds every glyph on the same rows, a clipping element cuts at its edge" );
		CHECK( bLegacy, "textcase without the flag the text keeps GDI+'s inset ( a JSON skin looks as before )" );
	}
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
		listener.m_pRoot = pRoot;
		listener.m_szDataOnEvent = L"{ \"clicks\": 1 }";
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptMid.x, ptMid.y ) );
		CHECK( _pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr ) && clr == RGB( 0, 0, 255 )
		       && listener.m_nBtnClick == 0 && listener.m_nPageEvent == 0,
		       "wcmpbtncase release restores the look; the tap is not reported inside the mouse message" );
		// the handler called hm_page_set_data: the render waited for the
		// posted message
		{
			wchar_t szText[ 32 ] = { 0 };
			hm_wcmp_node_info info;
			info.m_szText = szText;
			info.m_nTextMax = 32;
			_pump( hWnd );
			bool bEvent = ( listener.m_nPageEvent == 1 && listener.m_aryHandlers.back() == L"onTap"
			                && listener.m_strLastType == L"tap" && listener.m_aryDatasets.back() == L"{}"
			                && wcsncmp( listener.m_strLastDetail.c_str(), L"{\"x\":", 5 ) == 0 );
			CHECK( bEvent && hm_wcmp_query_node( pRoot, _T( "cnt" ), 0, &info ) && wcscmp( szText, L"1" ) == 0,
			       "wcmpbtncase the tap arrives as a page event ( bindtap's name, the detail ), setData in the handler is rendered" );
		}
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
		_pump( hWnd );
		CHECK( listener.m_nPageEvent == 1, "wcmpbtncase a disabled button fires no tap" );
		// bubbling and catching: a tap on the inner view stops there, one on
		// the outer view's own text reaches the outer handler with ITS dataset
		{
			RECT rcInner, rcLbl;
			POINT ptInner, ptLbl;
			bool bRects = hm_wcmp_query_rect( pRoot, _T( "inner" ), 0, &rcInner ) && hm_wcmp_query_rect( pRoot, _T( "lbl" ), 0, &rcLbl );
			ptInner.x = ( rcInner.left + rcInner.right ) / 2;
			ptInner.y = ( rcInner.top + rcInner.bottom ) / 2;
			ptLbl.x = ( rcLbl.left + rcLbl.right ) / 2;
			ptLbl.y = ( rcLbl.top + rcLbl.bottom ) / 2;
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptInner.x, ptInner.y ) );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptInner.x, ptInner.y ) );
			_pump( hWnd );
			bool bInner = ( listener.m_nPageEvent == 2 && listener.m_aryHandlers[ 1 ] == L"onInner"
			                && listener.m_aryDatasets[ 1 ] == L"{\"k\":\"v\"}" );
			CHECK( bRects && bInner, "wcmpbtncase catchtap: the inner handler with its own dataset, the bubbling stops there" );
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptLbl.x, ptLbl.y ) );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptLbl.x, ptLbl.y ) );
			_pump( hWnd );
			CHECK( listener.m_nPageEvent == 3 && listener.m_aryHandlers[ 2 ] == L"onOuter" && listener.m_aryDatasets[ 2 ] == L"{\"id\":\"7\"}",
			       "wcmpbtncase a tap on a child with no handler bubbles to the parent's bindtap ( the parent's dataset )" );
		}
		listener.m_szDataOnEvent = NULL;

		// WeChat's binding rules, measured in its devtools ( base library 3.1.5
		// and 3.16.1, WebView ): an empty name voids a binding, so catchtap=""
		// does not stop the bubbling; a name may be chosen by the data (
		// lllclient's bindtap="{{off ? '' : ...}}" ); one mut-bind fires per
		// event; on ONE element only the last binding of an event names the
		// listener while the first one's kind stays; the capture phase runs from
		// the root down before the bubbling, a capture-catch ends it there
		{
			RECT rcIn2, rcDyn, rcIn3, rcMut, rcMut2, rcIn4, rcIn5, rcCap2;
			bool bRects = hm_wcmp_query_rect( pRoot, _T( "inner2" ), 0, &rcIn2 ) && hm_wcmp_query_rect( pRoot, _T( "dyn" ), 0, &rcDyn )
			              && hm_wcmp_query_rect( pRoot, _T( "inner3" ), 0, &rcIn3 ) && hm_wcmp_query_rect( pRoot, _T( "mut" ), 0, &rcMut )
			              && hm_wcmp_query_rect( pRoot, _T( "mut2" ), 0, &rcMut2 ) && hm_wcmp_query_rect( pRoot, _T( "inner4" ), 0, &rcIn4 )
			              && hm_wcmp_query_rect( pRoot, _T( "inner5" ), 0, &rcIn5 ) && hm_wcmp_query_rect( pRoot, _T( "cap2" ), 0, &rcCap2 );
			_click_pt( hWnd, _center( rcIn2 ) );
			CHECK( bRects && listener.m_nPageEvent == 4 && listener.m_aryHandlers[ 3 ] == L"onOuter2",
			       "wcmpbtncase catchtap=\"\" voids the binding: the tap bubbles on ( WeChat: an empty name registers nothing )" );
			_click_pt( hWnd, _center( rcDyn ) );
			CHECK( listener.m_nPageEvent == 5 && listener.m_aryHandlers[ 4 ] == L"onCall",
			       "wcmpbtncase a handler name chosen by the data fires" );
			hm_page_set_data( pRoot, L"{ \"off\": true }" );
			_pump( hWnd );
			_click_pt( hWnd, _center( rcDyn ) );
			CHECK( listener.m_nPageEvent == 5, "wcmpbtncase the same binding empty after setData: nothing fires" );
			_click_pt( hWnd, _center( rcIn3 ) );
			CHECK( listener.m_nPageEvent == 6 && listener.m_aryHandlers[ 5 ] == L"onMutInner",
			       "wcmpbtncase mut-bind: one of them fires per event, the outer one is skipped" );
			POINT ptMut = { rcMut.right - 8, rcMut.bottom - 8 };   // the outer's own area, off the inner
			_click_pt( hWnd, ptMut );
			CHECK( listener.m_nPageEvent == 7 && listener.m_aryHandlers[ 6 ] == L"onMutOuter",
			       "wcmpbtncase a mut-bind fires when it is the first one on the way" );
			_click_pt( hWnd, _center( rcMut2 ) );
			CHECK( listener.m_nPageEvent == 9 && listener.m_aryHandlers[ 7 ] == L"onMut2Mut" && listener.m_aryHandlers[ 8 ] == L"onMut2Outer",
			       "wcmpbtncase bind + mut-bind of one event on one element: the mut-bind's name, the bind's bubbling" );
			_click_pt( hWnd, _center( rcIn4 ) );
			CHECK( listener.m_nPageEvent == 12 && listener.m_aryHandlers[ 9 ] == L"onCapOuter" && listener.m_aryHandlers[ 10 ] == L"onCapInner"
			       && listener.m_aryHandlers[ 11 ] == L"onBubOuter",
			       "wcmpbtncase the capture phase first ( outer, inner ), then the bubbling" );
			_click_pt( hWnd, _center( rcIn5 ) );
			CHECK( listener.m_nPageEvent == 13 && listener.m_aryHandlers[ 12 ] == L"onCapCatch",
			       "wcmpbtncase capture-catch ends the capture phase and cancels the bubbling" );
			POINT ptCap2 = { rcCap2.right - 8, rcCap2.bottom - 8 };
			_click_pt( hWnd, ptCap2 );
			CHECK( listener.m_nPageEvent == 14 && listener.m_aryHandlers[ 13 ] == L"onCapCatch",
			       "wcmpbtncase capture-catch: not even the element's own bind fires" );
			// a disabled button gives no tap: the capture listeners on the way
			// still run, then nothing of it bubbles - neither its own nor its
			// ancestor's bind
			RECT rcBtn3, rcTxt, rcPic;
			bool bMore = hm_wcmp_query_rect( pRoot, _T( "btn3" ), 0, &rcBtn3 ) && hm_wcmp_query_rect( pRoot, _T( "txt" ), 0, &rcTxt )
			             && hm_wcmp_query_rect( pRoot, _T( "pic" ), 0, &rcPic );
			_click_pt( hWnd, _center( rcBtn3 ) );
			CHECK( bMore && listener.m_nPageEvent == 16 && listener.m_aryHandlers[ 14 ] == L"onWrapCap"
			       && listener.m_aryHandlers[ 15 ] == L"onBtn3Cap",
			       "wcmpbtncase a disabled button gives no tap: only the capture listeners on the way fire, then the bubbling ends on it" );
			_click_pt( hWnd, _center( rcTxt ) );
			_click_pt( hWnd, _center( rcPic ) );
			CHECK( bMore && listener.m_nPageEvent == 18 && listener.m_aryHandlers[ 16 ] == L"onText"
			       && listener.m_aryDatasets[ 16 ] == L"{\"k\":\"t\"}" && listener.m_aryHandlers[ 17 ] == L"onImage"
			       && listener.m_aryDatasets[ 17 ] == L"{\"k\":\"i\"}",
			       "wcmpbtncase a <text> and an <image> answer a tap of their own ( any element with a box can )" );
		}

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
	} else if ( _tcsstr( szPage, _T( "isotest" ) ) != NULL ) {
		// ---- WeChat's styleIsolation through the real loader chain ( measured
		// in its devtools ): the component json is read, a component is one
		// style scope however often it is used, the cascade order is app.wxss <
		// page < components. colours = where a rule comes from: page .t =
		// 200,0,0, page .page-only = 150,0,0, iso-a .t = 0,0,200 ( isolated ),
		// iso-b .t = 0,0,210 ( apply-shared ), iso-c .t = 0,0,220 ( shared ),
		// iso-in .t = 0,200,200
		CHECK( hm_get_keelobj( pRoot, 1000, &pKeelObjRoot ) && pKeelObjRoot != NULL, "isocase page root keelobj" );
		COLORREF clr = 0;
		CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "p-t" ), 0, 8, 8, clr ) && clr == RGB( 0, 0, 220 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "p-po" ), 0, 8, 8, clr ) && clr == RGB( 150, 0, 0 ),
		       "isocase the page's own nodes: its .page-only is its own; on .t a shared component's later rule wins the tie ( components come after the page )" );
		CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "p-so" ), 0, 8, 8, clr ) && clr == RGB( 200, 0, 200 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "p-ao" ), 0, 8, 8, clr ) && clr == RGB( 40, 40, 40 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "p-leak" ), 0, 8, 8, clr ) && clr == RGB( 255, 255, 255 ),
		       "isocase a shared component's class reaches the page, app.wxss does, an isolated component's class does not leak out" );
		CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "c-t" ), 0, 8, 8, clr ) && clr == RGB( 0, 0, 200 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "c-pin" ), 0, 8, 8, clr ) && clr == RGB( 0, 200, 0 ),
		       "isocase isolated ( the default ): its own rule, no page class rule reaches inside ( the host's :host shows through )" );
		CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "c-t" ), 1, 8, 8, clr ) && clr == RGB( 0, 0, 220 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "c-pin" ), 1, 8, 8, clr ) && clr == RGB( 150, 0, 0 ),
		       "isocase apply-shared: page class rules reach it; against its own .t the later shared component's rule wins the tie" );
		CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "c-t" ), 2, 8, 8, clr ) && clr == RGB( 0, 0, 220 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "c-pin" ), 2, 8, 8, clr ) && clr == RGB( 150, 0, 0 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "c-t" ), 3, 8, 8, clr ) && clr == RGB( 0, 200, 200 ),
		       "isocase shared: takes page styles; the component nested in it keeps its own scope" );
		CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "s-a" ), 0, 8, 8, clr ) && clr == RGB( 150, 0, 0 ),
		       "isocase slot content is the user's: the page's rule styles it inside an isolated component" );
		CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "host-a" ), 0, 2, 2, clr ) && clr == RGB( 0, 200, 0 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "host-b" ), 0, 2, 2, clr ) && clr == RGB( 255, 255, 255 ),
		       "isocase :host styles its own component's host only" );
		{
			// a component's own size rules reach its nodes ( every component
			// sizes .c-t itself ), whatever its isolation
			bool bSizes = true;
			for ( int i = 0; i < 4; ++i ) {
				RECT rcS;
				if ( !hm_wcmp_query_rect( pRoot, _T( "c-t" ), i, &rcS ) || rcS.right - rcS.left != _px( 160 * r ) || rcS.bottom - rcS.top != _px( 60 * r ) )
					bSizes = false;
			}
			CHECK( bSizes, "isocase a component's own size rules reach its nodes, whatever its isolation" );
		}
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_isotest.png" ) ), "isocase page painted to wcmp_isotest.png" );
	} else {
	// real fonts: only the boxes that do not depend on text metrics
	CHECK( hm_keelobj_get_layout_rect( pRoot, 1000, &rc )   // 1000 = the page root ( first id )
		       && rc.left == 0 && rc.top == 0 && rc.right == rcClient.right && rc.bottom == rcClient.bottom,
	       "wcmpcase page root == client area" );
	// the component sets "ios" from the device info in its attached()
	// lifetime - script we do not run. unset, "{{ios ? 'ios' : 'android'}}"
	// takes the android branch: 48px ( the ios branch is 44px )
	const double dNavH = 48.0, dBarY = dNavH, dBarH = 88 * r, dAreaY = dBarY + dBarH;
	CHECK( _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, dNavH ),
	       "wcmpcase navigation bar 48px tall ( android branch, no component data ), full width" );
	// 12 + 3 x ( 52 + 8 ) + 4: three two-glyph labels, each 2 x 14px of text
	// inside 2 x 12px of padding; the search box follows them
	const double dSearchX = 196.0;
	CHECK( _qr( pRoot, _T( "filter-bar" ), 0, 0, dBarY, W, dBarH )
	       && _qr( pRoot, _T( "filter-item" ), 0, 24 * r, dBarY + 12 * r + 2.4 * r, 104 * r, 59.2 * r, 1 )
	       && hm_wcmp_query_rect( pRoot, _T( "filter-item" ), 2, &rc )
	       && abs( (int)( rc.left - _px( dSearchX - 64 ) ) ) <= 1 && abs( (int)( rc.right - _px( dSearchX - 12 ) ) ) <= 1
	       && hm_wcmp_query_rect( pRoot, _T( "search-box" ), 0, &rcClient )   // flex: 1 after the labels
	       && abs( (int)( rcClient.left - _px( dSearchX ) ) ) <= 1 && rcClient.right < _px( W )
	       && abs( (int)( rcClient.top - _px( dBarY + 12 * r ) ) ) <= 1
	       && abs( (int)( ( rcClient.bottom - rcClient.top ) - _px( 64 * r ) ) ) <= 1,
	       "wcmpcase filter bar: the labels are as wide as their measured text, the search box follows them" );
	CHECK( _qr( pRoot, _T( "scrollarea" ), 0, 0, dAreaY, W, H - 50 - dAreaY ),   // the page's 50px padding-bottom ends it
	       "wcmpcase scroll area fills the rest of the page" );
	// no data yet ( setData comes with hm_page_set_data, step 3 ): wx:if
	// hides the list and the load-more line, the empty state shows
	CHECK( hm_wcmp_query_rect( pRoot, _T( "parking-list" ), 0, &rc ) == false
		       && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rc ) == false
		       && hm_wcmp_query_rect( pRoot, _T( "load-more" ), 0, &rc ) == false,
	       "wcmpcase no list data: the list and the load-more line are not rendered" );
	// 240 + 160 + 32 + 1.4 x 32 + 16 + 1.4 x 26 rpx tall
	CHECK( _qr( pRoot, _T( "empty-state" ), 0, 0, dAreaY, W, 529.2 * r, 2 )
		       && _qr( pRoot, _T( "empty-logo" ), 0, ( W - 160 * r ) / 2, dAreaY + 120 * r, 160 * r, 160 * r )
		       && hm_wcmp_query_rect( pRoot, _T( "empty-text" ), 0, &rc )
		       && hm_wcmp_query_rect( pRoot, _T( "safe-bottom" ), 0, &rc ),
	       "wcmpcase no list data: the empty state ( centered logo, texts ) fills the scroll area" );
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

	// ---- step 3: the data. hm_page_set_data merges it, the page re-renders
	// from the posted message - in place ----
	printf( "pagedata: begin\n" );
	hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
	COLORREF clr = 0;
	CHECK( pKeelObjRoot && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 0, 4, 4, clr ) && clr == RGB( 0xff, 0xff, 0xff )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 1, 4, 4, clr ) && clr == RGB( 0xff, 0xff, 0xff )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 2, 4, 4, clr ) && clr == RGB( 0xff, 0xff, 0xff ),
	       "pagedata no activeType: no filter item is active ( the bar's white )" );
	RECT rcTitle;
	int nDarkTitle = hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__center" ), 0, &rcTitle ) ? _count_dark( hWnd, pKeelObjRoot, rcTitle ) : -1;
	bool bSet = hm_page_set_data( pRoot, L"{ \"activeType\": 1, \"navTitle\": \"\u8f66\u4f4d\" }" );
	bool bDeferred = _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 1, 4, 4, clr ) && clr == RGB( 0xff, 0xff, 0xff );
	_pump( hWnd );
	CHECK( nDarkTitle == 0 && bSet && bDeferred, "pagedata setData merges the data; the render waits for the posted message" );
	CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 1, 4, 4, clr ) && clr == RGB( 0x07, 0xc1, 0x60 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 2, 4, 4, clr ) && clr == RGB( 0xff, 0xff, 0xff )
		       && hm_wcmp_query_rect( pRoot, _T( "filter-item active" ), 0, &rc )
		       && hm_wcmp_query_rect( pRoot, _T( "filter-item" ), 1, &rcClient ) && ::EqualRect( &rc, &rcClient ),
	       "pagedata activeType = 1: the second filter item turns green ( addressed by two classes )" );
	CHECK( hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__center" ), 0, &rcTitle ) && _count_dark( hWnd, pKeelObjRoot, rcTitle ) > 0,
	       "pagedata navTitle: the component's bound title shows" );
	// three items: three cards where the formula puts them, texts / classes /
	// images from the items ( wx:for )
	const int nKeelBase = _count_keelobjs( pRoot ), nWmpBase = _count_wmps( pRoot );
	const wchar_t* szThree =
		L"{ \"newSpotId\": \"2\", \"parkingList\": [ "
		L"{ \"id\": \"1\", \"block\": \"A\", \"parking_no\": 88, \"type\": 1, \"price\": 300, \"community_name\": \"Nowhere\", \"images\": [ \"/image/pic_red.png\" ] }, "
		L"{ \"id\": \"2\", \"block\": \"B\", \"parking_no\": 12, \"type\": 2, \"price\": 1200, \"community_name\": \"Elsewhere\", \"images\": [ \"/image/pic_blue.png\" ] }, "
		L"{ \"id\": \"3\", \"block\": \"C\", \"parking_no\": 7, \"type\": 1, \"price\": 450, \"community_name\": \"Somewhere\", \"images\": [ \"/image/pic_green.png\" ] } ] }";
	bool bList = hm_page_set_data( pRoot, szThree );
	_pump( hWnd );
	CHECK( bList && hm_wcmp_query_rect( pRoot, _T( "parking-list" ), 0, &rc )
		       && hm_wcmp_query_rect( pRoot, _T( "empty-state" ), 0, &rc ) == false
		       && _qr( pRoot, _T( "parking-card" ), 0, 24 * r, dAreaY + 20 * r, W - 48 * r, 202 * r, 6 )
		       && _qr( pRoot, _T( "parking-card" ), 1, 24 * r, dAreaY + 20 * r + 222 * r, W - 48 * r, 202 * r, 6 )
		       && _qr( pRoot, _T( "parking-card" ), 2, 24 * r, dAreaY + 20 * r + 444 * r, W - 48 * r, 202 * r, 6 )
		       && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 3, &rc ) == false,
	       "pagedata three items: three cards, each where the formula puts it" );
	wchar_t szText[ 64 ];
	hm_wcmp_node_info info;
	info.m_szText = szText;
	info.m_nTextMax = 64;
	szText[ 0 ] = 0;
	CHECK( hm_wcmp_query_node( pRoot, _T( "parking-title" ), 0, &info ) && wcscmp( szText, L"A 88" ) == 0
		       && hm_wcmp_query_node( pRoot, _T( "parking-title" ), 2, &info ) && wcscmp( szText, L"C 7" ) == 0
		       && hm_wcmp_query_node( pRoot, _T( "price-value" ), 1, &info ) && wcscmp( szText, L"1200" ) == 0
		       && hm_wcmp_query_node( pRoot, _T( "price-unit" ), 1, &info ) && wcscmp( szText, L"\u4e07" ) == 0
		       && hm_wcmp_query_node( pRoot, _T( "parking-type type-2" ), 0, &info )
		       && hm_wcmp_query_rect( pRoot, _T( "parking-card parking-card-new" ), 0, &rc )
		       && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 1, &rcClient ) && ::EqualRect( &rc, &rcClient ),
		       "pagedata texts and classes come from the items ( the type, the unit, the new-spot highlight )" );
	COLORREF clrPic[ 3 ] = { 0, 0, 0 };
	bool bPicRect = _qr( pRoot, _T( "parking-image" ), 0, 48 * r, dAreaY + 20 * r + 24 * r, 200 * r, 150 * r );
	bool bPicAll = true;
	for ( int k = 0; k < 3; ++k ) {
		if ( !_pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "parking-image" ), k, 8, 8, clrPic[ k ] ) )
			bPicAll = false;
	}
	printf( "      image pixels ( COLORREF 0x00bbggrr ): %06x %06x %06x ( want 0000ff ff0000 60c107 )\n",
	        (unsigned int)clrPic[ 0 ], (unsigned int)clrPic[ 1 ], (unsigned int)clrPic[ 2 ] );
	CHECK( bPicRect && bPicAll && clrPic[ 0 ] == RGB( 0xff, 0x00, 0x00 ) && clrPic[ 1 ] == RGB( 0x00, 0x00, 0xff )
		       && clrPic[ 2 ] == RGB( 0x07, 0xc1, 0x60 ),
	       "pagedata the images come from the items ( pixels )" );
	{
		// text boxes are the measured advances ( one em per CJK glyph, in the
		// font's device px ), and a padded element's text is laid out in its
		// content box: the type chip's two glyphs sit between its 16rpx
		// paddings, the pen on the content edge
		RECT rcUnit = { 0, 0, 0, 0 }, rcChip = { 0, 0, 0, 0 };
		_Dib dib( hWnd, pKeelObjRoot );
		int nFirst = -1, nLast = -1;
		const int nPad = _px( 8 ), nGlyphs = 2 * hm_wcmp_font_px( 11.0 );
		if ( dib.m_bOk && hm_wcmp_query_rect( pRoot, _T( "parking-type" ), 0, &rcChip ) ) {
			const COLORREF clrBg = dib.At( rcChip.left + 1, rcChip.top + 1 );
			for ( int x = rcChip.left; x < rcChip.right; ++x ) {
				for ( int y = rcChip.top; y < rcChip.bottom; ++y ) {
					if ( dib.At( x, y ) != clrBg ) {
						if ( nFirst < 0 )
							nFirst = x;
						nLast = x;
						break;
					}
				}
			}
		}
		const bool bUnit = hm_wcmp_query_rect( pRoot, _T( "price-unit" ), 1, &rcUnit );
		const int nChipW = rcChip.right - rcChip.left, nUnitW = rcUnit.right - rcUnit.left;
		printf( "      text boxes: the chip %d wide, its ink x %d..%d ( its content box starts at %d ), one glyph %d wide\n",
		        nChipW, nFirst, nLast, rcChip.left + nPad, nUnitW );
		CHECK( bUnit && nUnitW == hm_wcmp_font_px( 11.0 ) && nChipW == nGlyphs + 2 * nPad
		       && nFirst >= rcChip.left + nPad && nFirst <= rcChip.left + nPad + 1
		       && nLast >= rcChip.left + nPad + nGlyphs - 3 && nLast <= rcChip.left + nPad + nGlyphs + 1,
		       "pagedata text boxes are the measured advances ( one em per CJK glyph ); a padded element's text is laid out in its content box" );
	}
	// taps: the handler names written in the markup, the dataset of the element
	// ( three cards are showing ), nothing on the bare background
	{
		RECT rcCard, rcItem;
		POINT ptCard, ptItem, ptNone;
		bool bRects = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 1, &rcCard ) && hm_wcmp_query_rect( pRoot, _T( "filter-item" ), 1, &rcItem );
		ptCard.x = ( rcCard.left + rcCard.right ) / 2;
		ptCard.y = rcCard.top + 8;
		ptItem.x = ( rcItem.left + rcItem.right ) / 2;
		ptItem.y = ( rcItem.top + rcItem.bottom ) / 2;
		ptNone.x = 10;
		ptNone.y = hWnd ? ( rcClient.bottom - 30 ) : 0;
		listener.m_pRoot = pRoot;
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptCard.x, ptCard.y ) );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptCard.x, ptCard.y ) );
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptItem.x, ptItem.y ) );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptItem.x, ptItem.y ) );
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptNone.x, ptNone.y ) );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptNone.x, ptNone.y ) );
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptCard.x, ptCard.y ) );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptItem.x, ptItem.y ) );   // down here, up there: no tap
		const int nBefore = listener.m_nPageEvent;
		_pump( hWnd );
		bool bCard = ( listener.m_nPageEvent == nBefore + 2 && listener.m_aryHandlers[ nBefore ] == L"goToDetail"
		               && listener.m_aryDatasets[ nBefore ] == L"{\"id\":\"2\"}" && listener.m_aryHandlers[ nBefore + 1 ] == L"onTypeChange"
		               && listener.m_aryDatasets[ nBefore + 1 ] == L"{\"type\":1}" );
		CHECK( bRects && bCard,
		       "pagedata taps: a card reports goToDetail with its id, a filter item onTypeChange with a numeric type; the bare background and a press that moves off report nothing" );
	}
	// a path key reaches into the list
	bool bPath = hm_page_set_data( pRoot, L"{ \"parkingList[1].parking_no\": 999 }" );
	_pump( hWnd );
	CHECK( bPath && hm_wcmp_query_node( pRoot, _T( "parking-title" ), 1, &info ) && wcscmp( szText, L"B 999" ) == 0,
	       "pagedata a path key setData ( \"parkingList[1].parking_no\" ) reaches the item" );
	// one item: one card left
	bool bOne = hm_page_set_data( pRoot,
		L"{ \"parkingList\": [ { \"id\": \"9\", \"block\": \"Z\", \"parking_no\": 1, \"type\": 1, \"price\": 5, \"images\": [] } ] }" );
	_pump( hWnd );
	CHECK( bOne && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rc )
		       && hm_wcmp_query_node( pRoot, _T( "parking-title" ), 0, &info ) && wcscmp( szText, L"Z 1" ) == 0
		       && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 1, &rc ) == false,
		       "pagedata one item: one card left" );
	bool bEmpty = hm_page_set_data( pRoot, L"{ \"parkingList\": [] }" );
	_pump( hWnd );
	CHECK( bEmpty && hm_wcmp_query_rect( pRoot, _T( "empty-state" ), 0, &rc )
		       && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rc ) == false,
	       "pagedata an empty parkingList again: the empty state is back" );
	// 50 grow / shrink cycles: the engine objects of the clones follow and
	// nothing is left behind
	for ( int i = 0; i < 50; ++i ) {
		hm_page_set_data( pRoot, szThree );
		_pump( hWnd );
		hm_page_set_data( pRoot, L"{ \"parkingList\": [] }" );
		_pump( hWnd );
	}
	const int nKeelEnd = _count_keelobjs( pRoot ), nWmpEnd = _count_wmps( pRoot );
	printf( "      50 grow / shrink cycles: keelobjs %d -> %d, wmps %d -> %d\n", nKeelBase, nKeelEnd, nWmpBase, nWmpEnd );
	CHECK( nKeelEnd == nKeelBase && nWmpEnd == nWmpBase
		       && hm_wcmp_query_rect( pRoot, _T( "empty-state" ), 0, &rc )
		       && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rc ) == false,
	       "pagedata 50 grow / shrink cycles: the engine objects are back to the baseline" );
	hm_page_set_data( pRoot, szThree );   // and the page answers as before
	_pump( hWnd );
	CHECK( hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 2, &rc ), "pagedata the list again after the cycles" );
	// the same state rendered 20 times over: not one pixel moves
	unsigned int uSum0 = pKeelObjRoot ? _checksum( hWnd, pKeelObjRoot ) : 0u;
	int nSame = 0;
	for ( int i = 0; i < 20; ++i ) {
		hm_page_set_data( pRoot, L"{ \"activeType\": 1 }" );
		_pump( hWnd );
		if ( pKeelObjRoot && _checksum( hWnd, pKeelObjRoot ) == uSum0 )
			++nSame;
	}
	printf( "      20 re-renders, %d identical\n", nSame );
	CHECK( nSame == 20, "pagedata 20 re-renders of one state: the pixels do not change" );

	// ---- step 3-4: the wheel on the list, and the scroll-view's events ----
	{
		std::wstring strEight = L"{ \"parkingList\": [ ", strTen = strEight;
		for ( int i = 0; i < 10; ++i ) {
			wchar_t szItem[ 160 ];
			swprintf_s( szItem, 160, L"%s{ \"id\": \"%d\", \"block\": \"A\", \"parking_no\": %d, \"type\": 1, \"price\": 5, \"images\": [] }",
			            i ? L", " : L"", i + 1, i + 1 );
			strTen += szItem;
			if ( i < 8 )
				strEight += szItem;
		}
		strEight += L" ] }";
		strTen += L" ] }";
		hm_page_set_data( pRoot, strEight.c_str() );   // more cards than the scroll area shows
		_pump( hWnd );
		RECT rcArea, rcCard0;
		bool bRects = hm_wcmp_query_rect( pRoot, _T( "scrollarea" ), 0, &rcArea ) && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0 );
		const LONG nTop0 = rcCard0.top;
		POINT ptList = { ( rcArea.left + rcArea.right ) / 2, ( rcArea.top + rcArea.bottom ) / 2 };
		POINT ptBar = { _px( 300 ), _px( dBarY + 20 ) };   // the search box: no scroll-view under it
		const int nBefore = listener.m_nPageEvent;
		_wheel( hWnd, ptList, -WHEEL_DELTA );
		bool bDown = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0 ) && rcCard0.top == nTop0 - _px( 100 );
		_pump( hWnd );
		CHECK( bRects && bDown && listener.m_nPageEvent == nBefore,
		       "pagedata the wheel over the list scrolls it: one notch down = 100 logical px; far from the bottom no event" );
		if ( pKeelObjRoot )
			_save_png( hWnd, pKeelObjRoot, _T( "wcmp_parking_scrolled.png" ) );   // visual review artifact: card 0 cut by the scroll area's top
		_wheel( hWnd, ptList, WHEEL_DELTA );
		bool bUp = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0 ) && rcCard0.top == nTop0;
		_wheel( hWnd, ptBar, -WHEEL_DELTA );
		bool bStill = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0 ) && rcCard0.top == nTop0;
		CHECK( bUp && bStill, "pagedata a notch up is back at the top; over the filter bar the wheel does nothing" );
		// down to the bottom: the notch that comes within 50px of it reports scrolltolower once
		int nNotches = 0;
		for ( ; nNotches < 40; ++nNotches ) {
			_wheel( hWnd, ptList, -WHEEL_DELTA );
			RECT rcLast;
			if ( !hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 7, &rcLast ) || rcLast.bottom <= rcArea.bottom + 1 )
				break;
		}
		_pump( hWnd );
		const int nLower1 = _count_events( listener, nBefore, L"scrolltolower" );
		printf( "      %d notches to the bottom, %d scrolltolower\n", nNotches, nLower1 );
		bool bLower = ( nNotches > 2 && nNotches < 40 && nLower1 == 1 && listener.m_aryTypes[ nBefore ] == L"scrolltolower"
		                && listener.m_aryHandlers[ nBefore ] == L"onLoadMore" && listener.m_aryDetails[ nBefore ] == L"{\"direction\":\"bottom\"}" );
		for ( int i = 0; i < 3; ++i )
			_wheel( hWnd, ptList, -WHEEL_DELTA );   // at the bottom: nothing moves, nothing fires
		_pump( hWnd );
		CHECK( bLower && _count_events( listener, nBefore, L"scrolltolower" ) == 1,
		       "pagedata reaching the bottom fires scrolltolower once ( onLoadMore, direction bottom ); more wheel at the bottom fires nothing" );
		// two more cards: the way to the new bottom reports it once more, a
		// second notch within 200ms stays silent
		::Sleep( 250 );
		hm_page_set_data( pRoot, strTen.c_str() );
		_pump( hWnd );
		// three notches back to back - the handler runs inside SendMessage and
		// only writes rects, so the last one lands inside the 200ms window
		const DWORD dwTick0 = ::GetTickCount();
		_wheel( hWnd, ptList, -WHEEL_DELTA );   // 122px above the new bottom: outside the threshold
		_wheel( hWnd, ptList, -WHEEL_DELTA );   // 22px: inside it
		_wheel( hWnd, ptList, -WHEEL_DELTA );   // the bottom: silent, the one before just fired
		const DWORD dwTick3 = ::GetTickCount();
		_pump( hWnd );
		printf( "      three notches in %lu ms\n", (unsigned long)( dwTick3 - dwTick0 ) );
		CHECK( _count_events( listener, nBefore, L"scrolltolower" ) == 2,
		       "pagedata a longer list: the new bottom fires scrolltolower once more, a second notch within 200ms stays silent" );
		// a card scrolled out under the filter bar is not what a tap there reaches
		hm_page_set_data( pRoot, strEight.c_str() );
		_pump( hWnd );
		for ( int i = 0; i < 12; ++i )
			_wheel( hWnd, ptList, WHEEL_DELTA );   // back to the top
		_wheel( hWnd, ptList, -WHEEL_DELTA );      // card 0 sticks out above the scroll area now
		RECT rcCard0b;
		bool bUnder = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0b ) && rcCard0b.top < rcArea.top && rcCard0b.bottom > rcArea.top;
		POINT ptUnder = { ( rcCard0b.left + rcCard0b.right ) / 2, rcArea.top - _px( 30 ) };
		const int nBeforeTap = listener.m_nPageEvent;
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptUnder.x, ptUnder.y ) );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptUnder.x, ptUnder.y ) );
		_pump( hWnd );
		bool bNoCard = true;
		for ( size_t i = (size_t)nBeforeTap; i < listener.m_aryHandlers.size(); ++i ) {
			if ( listener.m_aryHandlers[ i ] == L"goToDetail" )
				bNoCard = false;
		}
		CHECK( bUnder && bNoCard, "pagedata a card scrolled out under the filter bar is not what a tap there hits" );
		// a list that no longer overflows: the scroll position is back at the top
		hm_page_set_data( pRoot, szThree );
		_pump( hWnd );
		CHECK( hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0 ) && rcCard0.top == nTop0,
		       "pagedata a list that no longer overflows: the scroll position clamps back to the top" );
	}
	// ---- step 3-4: the search box - the host brings the text ----
	{
		RECT rcInput;
		const bool bRect = hm_wcmp_query_rect( pRoot, _T( "search-input" ), 0, &rcInput );
		const size_t nFocus = listener.m_aryInputFocus.size();
		const int nBefore = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcInput ) );
		CHECK( bRect && listener.m_aryInputFocus.size() == nFocus + 1 && listener.m_aryInputFocus.back() == L"focus"
		       && ::EqualRect( &listener.m_aryInputRects.back(), &rcInput ) && listener.m_aryInputMaxLen.back() == 7
		       && listener.m_aryInputType.back() == L"text" && listener.m_aryInputConfirm.back() == L"search"
		       && listener.m_aryInputPlaceholder.back() == L"\u641c\u7d22" && listener.m_aryInputValue.back().empty()
		       && listener.m_nPageEvent == nBefore,
		       "pagedata a tap on the search box tells the host focus ( the rect, the placeholder, maxlength, the types ); the input has no tap handler" );
		bool bText = hm_page_input_text( pRoot, L"abc" );
		bool bShown = hm_wcmp_query_node( pRoot, _T( "search-input" ), 0, &info ) && wcscmp( szText, L"abc" ) == 0;
		_pump( hWnd );
		CHECK( bText && bShown && listener.m_nPageEvent == nBefore + 1 && listener.m_aryTypes[ nBefore ] == L"input"
		       && listener.m_aryHandlers[ nBefore ] == L"onKeywordInput" && listener.m_aryDetails[ nBefore ] == L"{\"value\":\"abc\",\"cursor\":3}",
		       "pagedata typed text: shown at once ( no render waited for ), reported to bindinput with value and cursor" );
		hm_page_set_data( pRoot, L"{ \"activeType\": 1 }" );
		_pump( hWnd );
		CHECK( hm_wcmp_query_node( pRoot, _T( "search-input" ), 0, &info ) && wcscmp( szText, L"abc" ) == 0,
		       "pagedata the typed text outlives a re-render while the bound value stays the same" );
		hm_page_input_text( pRoot, L"1234567890" );
		_pump( hWnd );
		CHECK( hm_wcmp_query_node( pRoot, _T( "search-input" ), 0, &info ) && wcscmp( szText, L"1234567" ) == 0
		       && listener.m_aryDetails.back() == L"{\"value\":\"1234567\",\"cursor\":7}",
		       "pagedata maxlength = 7: ten characters stop at seven" );
		hm_page_set_data( pRoot, L"{ \"keyword\": \"x\" }" );
		_pump( hWnd );
		CHECK( hm_wcmp_query_node( pRoot, _T( "search-input" ), 0, &info ) && wcscmp( szText, L"x" ) == 0,
		       "pagedata a new bound value replaces what was typed" );
		hm_page_input_text( pRoot, L"" );
		_pump( hWnd );
		CHECK( hm_wcmp_query_node( pRoot, _T( "search-input" ), 0, &info ) && wcscmp( szText, L"\u641c\u7d22" ) == 0
		       && listener.m_aryDetails.back() == L"{\"value\":\"\",\"cursor\":0}",
		       "pagedata cleared: the placeholder is back, bindinput gets an empty value" );
		hm_page_input_confirm( pRoot, L"xy" );
		_pump( hWnd );
		CHECK( hm_wcmp_query_node( pRoot, _T( "search-input" ), 0, &info ) && wcscmp( szText, L"xy" ) == 0
		       && listener.m_aryTypes.back() == L"confirm" && listener.m_aryHandlers.back() == L"onSearch"
		       && listener.m_aryDetails.back() == L"{\"value\":\"xy\"}",
		       "pagedata confirm: bindconfirm gets the value" );
		hm_page_set_data( pRoot, L"{ \"keyword\": \"\" }" );   // what the page's onSearch does with its data
		_pump( hWnd );
		RECT rcCard;
		hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 1, &rcCard );
		_click_pt( hWnd, _center( rcCard ) );   // a tap elsewhere: the card's handler as usual, and blur
		CHECK( listener.m_aryInputFocus.back() == L"blur" && listener.m_aryHandlers.back() == L"goToDetail",
		       "pagedata a tap elsewhere: blur reaches the host, the tap itself goes on as usual" );
		CHECK( hm_page_input_text( pRoot, L"z" ) == false, "pagedata with no input focused there is nothing to type into" );
	}
	// visual review artifact: the painted page ( K -> children -> text WMPs )
	CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_parking.png" ) ),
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
