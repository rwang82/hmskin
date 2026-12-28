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
#include "win\wcmp\hm_emoji_raster.h"
#include "win\wcmp\hm_wxss_expr.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include "win\wcmp\hm_svg_raster.h"
#include "win\loader\hm_wcmp_runtime.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "win\resource_system\hm_rs_uires_text.h"
#include "win\paint_system\hm_ps_drawtool_gdiplus.h"
#include "win\loader\hm_wcmp_ids.h"

static int s_nFail = 0;
static int s_nPass = 0;
static int s_nPageDpi = 144;   // the --page paths' startup dpi ( 144 = 1.5, the gate's scale )

#define CHECK( cond, name ) \
	do { \
		if ( cond ) { ++s_nPass; printf( "PASS %s\n", name ); } \
		else { ++s_nFail; printf( "FAIL %s\n", name ); } \
	} while ( 0 )

class regression_listener : public hmskin_event_listener_base {
public:
	regression_listener() : m_nBtnClick( 0 ), m_nPageEvent( 0 ), m_bVerbose( false ), m_pRoot( NULL ), m_szDataOnEvent( NULL ), m_bSwitchOnTab( false ), m_bSwitchOnMenu( false ) {}
	virtual ~regression_listener() {}
	// what the host does about a focus change ( the preview host brings an
	// editor up ), and about a page event ( the page's own script would )
	virtual void _onPageInput( const hm_page_input* ) {}
	virtual void _onPageEvent( const hm_page_event* ) {}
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
			// the tab bar's switchTab answered right in the handler, the way the demo host
			// does: the page the dataset names is shown from inside this dispatch
			if ( m_pRoot && m_bSwitchOnTab && pEvent->m_szHandler && wcscmp( pEvent->m_szHandler, L"switchTab" ) == 0
			     && pEvent->m_szDataset && wcsstr( pEvent->m_szDataset, L"\"path\":\"" ) ) {
				std::wstring strPath( wcsstr( pEvent->m_szDataset, L"\"path\":\"" ) + 8 );
				strPath.erase( strPath.find( L'"' ) );
				hm_page_show( m_pRoot, strPath.c_str() );
			}
			// mine's menu ( the dataset's item.path ) and the weui bar's back button: the
			// demo host's way ( roadmap step 5 ) - shown from inside the dispatch
			if ( m_pRoot && m_bSwitchOnMenu && pEvent->m_szHandler && pEvent->m_szDataset ) {
				if ( wcscmp( pEvent->m_szHandler, L"onMenuTap" ) == 0 && wcsstr( pEvent->m_szDataset, L"\"path\":\"" ) ) {
					std::wstring strPath( wcsstr( pEvent->m_szDataset, L"\"path\":\"" ) + 8 );
					strPath.erase( strPath.find( L'"' ) );
					hm_page_show( m_pRoot, strPath.c_str() );
				} else if ( wcscmp( pEvent->m_szHandler, L"back" ) == 0 ) {
					hm_page_show( m_pRoot, L"/pages/mine/mine" );
				} else if ( wcscmp( pEvent->m_szHandler, L"onEditProfile" ) == 0 ) {
					hm_page_show( m_pRoot, L"/pages/edit-profile/edit-profile" );   // the user card ( wx.navigateTo in the page's script )
				}
			}
			_onPageEvent( pEvent );
		} else if ( uEvent == HMSKIN_EVENT_PAGE_INPUT ) {
			const hm_page_input* pInput = ( const hm_page_input* )pParam1;
			m_aryInputFocus.push_back( pInput->m_szType ? pInput->m_szType : L"(null)" );
			m_aryInputRects.push_back( pInput->m_rc );
			m_aryInputValue.push_back( pInput->m_szValue ? pInput->m_szValue : L"(null)" );
			m_aryInputPlaceholder.push_back( pInput->m_szPlaceholder ? pInput->m_szPlaceholder : L"(null)" );
			m_aryInputType.push_back( pInput->m_szInputType ? pInput->m_szInputType : L"(null)" );
			m_aryInputConfirm.push_back( pInput->m_szConfirmType ? pInput->m_szConfirmType : L"(null)" );
			m_aryInputMaxLen.push_back( pInput->m_nMaxLength );
			m_aryInputFont.push_back( pInput->m_dFontSize );
			m_aryInputBack.push_back( pInput->m_clrBack );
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
	std::vector< double > m_aryInputFont;           // the input's font, logical px
	std::vector< COLORREF > m_aryInputBack;         // the colour the page paints under it
	std::wstring m_strLastType, m_strLastDetail;
	bool m_bVerbose;   // the preview host echoes the events on its console
	bool m_bSwitchOnTab;   // the program gate: switchTab shows the page at once ( the demo host's way )
	bool m_bSwitchOnMenu;  // ... and mine's onMenuTap ( dataset item.path ) / onEditProfile show that page, the bar's back shows mine - roadmap steps 5 / 6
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

static hm_css_node* _find_tag( hm_css_node* pNode, const wchar_t* szTag ) {
	if ( pNode->m_strTag == szTag )
		return pNode;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
		hm_css_node* pHit = _find_tag( pNode->m_containerChildren[ i ], szTag );
		if ( pHit )
			return pHit;
	}
	return NULL;
}

// a stacked list as the first class of each box, for a case's print and check
static std::wstring _cls_seq( const std::vector< hm_css_node* >& kids ) {
	std::wstring str;
	for ( size_t i = 0; i < kids.size(); ++i ) {
		if ( i )
			str += L' ';
		str += ( kids[ i ]->m_containerCls.empty() ? hm_wxss_string( L"?" ) : kids[ i ]->m_containerCls[ 0 ] );
	}
	return str;
}

// a laid-out node's box in logical px
static bool _box_is( const hm_css_node* pNode, double x, double y, double w, double h ) {
	return pNode != NULL && fabs( pNode->m_dX - x ) < 1e-6 && fabs( pNode->m_dY - y ) < 1e-6
	       && fabs( pNode->m_dW - w ) < 1e-6 && fabs( pNode->m_dH - h ) < 1e-6;
}

// a laid-out node's box and its children's, for a failing case's print
static void _print_box( const char* szLabel, const hm_css_node* pNode ) {
	if ( !pNode ) {
		printf( "      %s: (no node)\n", szLabel );
		return;
	}
	printf( "      %s box (%g, %g, %g, %g):", szLabel, pNode->m_dX, pNode->m_dY, pNode->m_dW, pNode->m_dH );
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
		const hm_css_node* k = pNode->m_containerChildren[ i ];
		printf( " (%g, %g, %g, %g)", k->m_dX, k->m_dY, k->m_dW, k->m_dH );
	}
	printf( "\n" );
}

// a computed length of the first node carrying a class ( logical px; a value
// no style can have = the node was not found )
static double _len_of( hm_css_node* pRoot, const wchar_t* szCls, hm_css_len hm_css_style::* pLen ) {
	hm_css_node* p = _find_cls( pRoot, szCls );
	return p ? ( p->m_style.*pLen ).m_dValue : -99999.0;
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

// a queried rect is w x h logical px ( per edge, so a pixel of slack each way )
static bool _rc_sz( const RECT& rc, double w, double h ) {
	return abs( (int)( rc.right - rc.left ) - _px( w ) ) <= 2 && abs( (int)( rc.bottom - rc.top ) - _px( h ) ) <= 2;
}

// a queried rect is at ( x, y ) and w x h logical px; a negative x / y is not checked
static bool _qr2( const RECT& rc, double x, double y, double w, double h ) {
	return ( x < 0.0 || abs( (int)rc.left - _px( x ) ) <= 2 ) && ( y < 0.0 || abs( (int)rc.top - _px( y ) ) <= 2 ) && _rc_sz( rc, w, h );
}
static bool _near( COLORREF clr, COLORREF want, int nTol ) {
	return abs( (int)GetRValue( clr ) - (int)GetRValue( want ) ) <= nTol && abs( (int)GetGValue( clr ) - (int)GetGValue( want ) ) <= nTol
	       && abs( (int)GetBValue( clr ) - (int)GetBValue( want ) ) <= nTol;
}

// WeChat's rpx at a viewport width ( step 4-2c ): whole px, rounded down
static double _rpx( double n, double dblW ) {
	return floor( n * dblW / 750.0 + 1e-4 );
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

// _qr handing the rect out ( for probes inside it )
static bool _qro( hm_uiroot* pRoot, const TCHAR* szClass, int nIndex, double x, double y, double w, double h, RECT& rc, int nTolPx = 1 ) {
	if ( !hm_wcmp_query_rect( pRoot, szClass, nIndex, &rc ) ) {
		printf( "      %ls[%d]: not found\n", szClass, nIndex );
		return false;
	}
	return _qr( pRoot, szClass, nIndex, x, y, w, h, nTolPx );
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
// the raw fonts the page booked ( hm_wcmp_font_id ids: the range's top byte )
static void __cdecl _OnCountPageFont( hm_rs_rawres_font* pFont, void* pParam ) {
	unsigned int uId = 0;
	if ( RAWFONTFACTORY_INSTANCE->getObjId( pFont, uId ) && ( uId & 0xFF000000u ) == HM_WCMP_RAWID_FONT_BASE )
		++*( (int*)pParam );
}
static int _count_page_fonts() {
	int n = 0;
	RAWFONTFACTORY_INSTANCE->enumObjs( _OnCountPageFont, &n );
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

// how many of the page events from index nFrom on name one handler
static int _count_handlers( const regression_listener& listener, int nFrom, const wchar_t* szHandler ) {
	int n = 0;
	for ( size_t i = (size_t)nFrom; i < listener.m_aryHandlers.size(); ++i ) {
		if ( listener.m_aryHandlers[ i ] == szHandler )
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

// the <wxs> helpers the pages' markup calls ( pages/market/market.wxs ): the
// engine runs no wxs, the host provides the functions - registered by name
// ( step 3 of the main ), the bindings reach them as "utils.fn( .. )"
static bool _join_location( void*, const hm_js_value* const* args, size_t nArgs, hm_js_value& out ) {
	hm_wxss_string s;
	static const TCHAR* s_suffix[ 3 ] = { _T( "" ), L"\u680b", L"\u5ba4" };   // dong, shi
	for ( size_t i = 0; i < nArgs && i < 3; ++i ) {
		if ( !args[ i ] || !args[ i ]->IsTruthy() )
			continue;
		if ( !s.empty() )
			s += _T( ' ' );
		s += args[ i ]->ToString();
		s += s_suffix[ i ];
	}
	out.SetString( s );
	return true;
}

static bool _format_date( void*, const hm_js_value* const* args, size_t nArgs, hm_js_value& out ) {
	if ( nArgs > 0 && args[ 0 ] && args[ 0 ]->IsTruthy() ) {
		hm_wxss_string v = args[ 0 ]->ToString();
		const size_t sp = v.find( _T( ' ' ) );
		out.SetString( sp == hm_wxss_string::npos ? v : v.substr( 0, sp ) );
	} else {
		out.SetString( _T( "" ) );
	}
	return true;
}

static bool _formatter_boom( void*, const hm_js_value* const*, size_t, hm_js_value& ) {
	return false;
}

static void _register_formatters( hm_uiroot* pRoot ) {
	hm_page_set_formatter( pRoot, L"joinLocation", _join_location, NULL );
	hm_page_set_formatter( pRoot, L"formatDate", _format_date, NULL );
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

// pixels inside rc near a colour ( every channel within nTol ), -1 when the render failed
static int _count_near( HWND hWnd, hm_keel_obj* pKeelObj, const RECT& rc, COLORREF clr, int nTol ) {
	_Dib dib( hWnd, pKeelObj );
	if ( !dib.m_bOk )
		return -1;
	int n = 0;
	for ( int y = max( rc.top, 0 ); y < min( rc.bottom, dib.m_cy ); ++y ) {
		for ( int x = max( rc.left, 0 ); x < min( rc.right, dib.m_cx ); ++x ) {
			COLORREF c = dib.At( x, y );
			if ( abs( (int)GetRValue( c ) - (int)GetRValue( clr ) ) <= nTol
			     && abs( (int)GetGValue( c ) - (int)GetGValue( clr ) ) <= nTol
			     && abs( (int)GetBValue( c ) - (int)GetBValue( clr ) ) <= nTol )
				++n;
		}
	}
	return n;
}

// the box of the pixels inside rc that differ from clrBg ( text found )
static bool _ink_box( HWND hWnd, hm_keel_obj* pKeelObj, const RECT& rc, COLORREF clrBg, RECT& rcOut, int nTol = 24 ) {
	_Dib dib( hWnd, pKeelObj );
	if ( !dib.m_bOk )
		return false;
	bool bAny = false;
	for ( int y = max( rc.top, 0 ); y < min( rc.bottom, dib.m_cy ); ++y ) {
		for ( int x = max( rc.left, 0 ); x < min( rc.right, dib.m_cx ); ++x ) {
			COLORREF clr = dib.At( x, y );
			if ( abs( (int)GetRValue( clr ) - (int)GetRValue( clrBg ) ) <= nTol && abs( (int)GetGValue( clr ) - (int)GetGValue( clrBg ) ) <= nTol
			     && abs( (int)GetBValue( clr ) - (int)GetBValue( clrBg ) ) <= nTol )
				continue;
			if ( !bAny ) {
				rcOut.left = rcOut.right = x;
				rcOut.top = rcOut.bottom = y + 1;
				bAny = true;
				continue;
			}
			if ( x < rcOut.left ) rcOut.left = x;
			if ( x + 1 > rcOut.right ) rcOut.right = x + 1;
			if ( y < rcOut.top ) rcOut.top = y;
			if ( y + 1 > rcOut.bottom ) rcOut.bottom = y + 1;
		}
	}
	return bAny;
}

// the pixels of a box that are clearly of one hue: red ( a pin, a heart - the
// colour font's own colours ), green ( a check mark in the css colour ), and
// saturated of any hue ( a line of emoji )
static void _count_hues( HWND hWnd, hm_keel_obj* pKeelObj, const RECT& rc, int& nRed, int& nGreen, int& nSat ) {
	nRed = nGreen = nSat = 0;
	_Dib dib( hWnd, pKeelObj );
	if ( !dib.m_bOk )
		return;
	for ( int y = max( rc.top, 0 ); y < min( rc.bottom, dib.m_cy ); ++y ) {
		for ( int x = max( rc.left, 0 ); x < min( rc.right, dib.m_cx ); ++x ) {
			const COLORREF clr = dib.At( x, y );
			const int r = GetRValue( clr ), g = GetGValue( clr ), b = GetBValue( clr );
			const int mx = max( r, max( g, b ) ), mn = min( r, min( g, b ) );
			if ( mx - mn > 60 )
				++nSat;
			if ( r > g + 40 && r > b + 40 )
				++nRed;
			if ( g > r + 40 && g > b + 20 )
				++nGreen;
		}
	}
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

// what a host answers to parking's onTypeChange - the page script's part ( in
// parking.ts: activeType, an emptied list, then the backend's list of the type ).
// here the list is what the host has: the items of that type. 0 = every item.
// the preview host's stand-in and the filtercase gate share it
static bool _filter_answer( const hm_js_value& sample, int nType, hm_wxss_string& strOut ) {
	hm_js_value data;
	data.SetObject();
	data.ObjectSet( _T( "activeType" ) )->SetNumber( (double)nType );
	data.ObjectSet( _T( "hasMore" ) )->SetBool( true );
	hm_js_value* pList = data.ObjectSet( _T( "parkingList" ) );
	pList->SetArray();
	for ( size_t i = 0; i < sample.Size(); ++i ) {
		const hm_js_value* pItem = sample.Index( i );
		const hm_js_value* pItemType = ( pItem && nType != 0 ) ? pItem->Member( _T( "type" ) ) : NULL;
		if ( nType == 0 || ( pItemType && pItemType->ToNumber() == (double)nType ) )
			*pList->ArrayAppend() = *pItem;   // a deep copy
	}
	strOut = hm_js_to_json( data );
	return true;
}
// what a host does about the focus ( step 3-4 ): a borderless EDIT over the
// focused <input> - what is typed goes back through hm_page_input_text, Enter
// is hm_page_input_confirm. the engine draws nothing of it: typing is the host's
class preview_listener : public regression_listener {
public:
	preview_listener() : m_hWndEdit( NULL ), m_hWndPage( NULL ), m_hInst( NULL ), m_pfnEditProc( NULL ), m_nActiveType( 0 ), m_bAgreed( false ),
	                      m_hFont( NULL ), m_nFontPx( 0 ), m_brBack( NULL ), m_clrBack( CLR_INVALID ) {}
	// the page's sample data ( "<page>.sample.json" ): what the host answers
	// for a filter's list is taken from it
	void setSample( const TCHAR* szJson ) {
		hm_js_value data;
		hm_wxss_string strError;
		m_sample.SetUndefined();
		m_nActiveType = 0;
		m_bAgreed = false;
		if ( !hm_js_parse_json( szJson, data, &strError ) )
			return;
		const hm_js_value* pList = data.Member( _T( "parkingList" ) );
		const hm_js_value* pActive = data.Member( _T( "activeType" ) );
		const hm_js_value* pAgreed = data.Member( _T( "agreedToTerms" ) );
		if ( pAgreed )
			m_bAgreed = pAgreed->IsTruthy();
		if ( pList )
			m_sample = *pList;
		if ( pActive )
			m_nActiveType = (int)pActive->ToNumber();
	}
	// the page's script is not run: its handlers are the HOST's. the preview
	// host plays parking's onTypeChange the way parking.ts writes it: the type
	// is the tapped filter's dataset, the active one reloads nothing, else
	// activeType changes and the list becomes what the backend answers for
	// that type ( here: the sample's items of it, 0 = all )
	virtual void _onPageEvent( const hm_page_event* pEvent ) {
		if ( !m_pRoot || !pEvent->m_szHandler || !pEvent->m_szDataset )
			return;
		// a tab page's custom tab bar ( step 4-3 ): the component's script turns
		// the tapped item green before wx.switchTab; the page switch is the host's,
		// here only the highlight follows - through the host API
		if ( wcscmp( pEvent->m_szHandler, L"switchTab" ) == 0 ) {
			const wchar_t* szIndex = wcsstr( pEvent->m_szDataset, L"\"index\":" );
			if ( szIndex ) {
				wchar_t szData[ 48 ];
				swprintf_s( szData, 48, L"{ \"selected\": %d }", _wtoi( szIndex + 8 ) );
				hm_page_set_tab_bar_data( m_pRoot, szData );
			}
			return;
		}
		// roadmap step 6's pages: the handlers their scripts answer with a setData are played
		// the way the scripts write them - a flag flips ( the agreement box ), a popup opens or
		// closes ( the mask / cancel / skip, the phone row, the danger button, the qrcode row );
		// what the page does after that ( the login call, the navigation ) is the host's own
		if ( wcscmp( pEvent->m_szHandler, L"toggleAgreement" ) == 0 ) {
			m_bAgreed = !m_bAgreed;
			hm_page_set_data( m_pRoot, m_bAgreed ? L"{ \"agreedToTerms\": true }" : L"{ \"agreedToTerms\": false }" );
			return;
		}
		static const struct { const wchar_t* m_szHandler; const wchar_t* m_szData; } s_set[] = {
			{ L"showQrcode", L"{ \"showQrcodeModal\": true }" }, { L"hideQrcode", L"{ \"showQrcodeModal\": false }" },
			{ L"onDeleteAccount", L"{ \"showDeleteModal\": true }" }, { L"onCancelDelete", L"{ \"showDeleteModal\": false }" },
			{ L"onPhoneTap", L"{ \"showPhoneModal\": true }" }, { L"onClosePhoneModal", L"{ \"showPhoneModal\": false }" },
			{ L"onSkipPhoneVerify", L"{ \"showPhoneVerify\": false }" }, { L"onConfirmPhoneVerify", L"{ \"showPhoneVerify\": false }" },
			{ L"onWechatLogin", L"{ \"showPhoneVerify\": true }" },   // the script: wx.login, then the phone popup when there is none
		};
		for ( size_t k = 0; k < sizeof( s_set ) / sizeof( s_set[ 0 ] ); ++k ) {
			if ( wcscmp( pEvent->m_szHandler, s_set[ k ].m_szHandler ) == 0 ) {
				hm_page_set_data( m_pRoot, s_set[ k ].m_szData );
				return;
			}
		}
		if ( wcscmp( pEvent->m_szHandler, L"onTypeChange" ) != 0 )
			return;
		const wchar_t* szType = wcsstr( pEvent->m_szDataset, L"\"type\":" );
		if ( !szType )
			return;
		const int nType = _wtoi( szType + 7 );
		if ( nType == m_nActiveType )
			return;
		hm_wxss_string strData;
		_filter_answer( m_sample, nType, strData );
		hm_page_set_data( m_pRoot, strData.c_str() );
		m_nActiveType = nType;
	}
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
			// multiline only for EM_SETRECT: the line sits in the middle of the box, where the page's own text sits
			m_hWndEdit = ::CreateWindowEx( 0, L"EDIT", L"", WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL, 0, 0, 0, 0, m_hWndPage, NULL, m_hInst, NULL );
			::SetWindowLongPtr( m_hWndEdit, GWLP_USERDATA, (LONG_PTR)this );
			m_pfnEditProc = (WNDPROC)::SetWindowLongPtr( m_hWndEdit, GWLP_WNDPROC, (LONG_PTR)_EditProc );
		}
		// the page's font: the input's size at the engine's scale
		const int nPx = (int)( pInput->m_dFontSize * hm_layout_scale() + 0.5 );
		if ( nPx != m_nFontPx ) {
			if ( m_hFont )
				::DeleteObject( m_hFont );
			m_hFont = ::CreateFontW( -nPx, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI" );
			m_nFontPx = nPx;
			::SendMessage( m_hWndEdit, WM_SETFONT, (WPARAM)m_hFont, FALSE );
		}
		if ( m_clrBack != pInput->m_clrBack ) {   // what the page paints under the input
			m_clrBack = pInput->m_clrBack;
			if ( m_brBack )
				::DeleteObject( m_brBack );
			m_brBack = ::CreateSolidBrush( m_clrBack );
		}
		::SendMessage( m_hWndEdit, EM_SETLIMITTEXT, (WPARAM)( pInput->m_nMaxLength < 0 ? 0 : pInput->m_nMaxLength ), 0 );
		::SetWindowText( m_hWndEdit, pInput->m_szValue );
		const int nW = pInput->m_rc.right - pInput->m_rc.left, nH = pInput->m_rc.bottom - pInput->m_rc.top;
		::SetWindowPos( m_hWndEdit, HWND_TOP, pInput->m_rc.left, pInput->m_rc.top, nW, nH, SWP_SHOWWINDOW );
		{
			HDC hDC = ::GetDC( m_hWndEdit );
			HGDIOBJ hOld = ::SelectObject( hDC, m_hFont ? m_hFont : ::GetStockObject( DEFAULT_GUI_FONT ) );
			TEXTMETRIC tm;
			::GetTextMetrics( hDC, &tm );
			::SelectObject( hDC, hOld );
			::ReleaseDC( m_hWndEdit, hDC );
			RECT rcFmt = { 0, ( nH - tm.tmHeight ) / 2, nW, ( nH - tm.tmHeight ) / 2 + tm.tmHeight };
			::SendMessage( m_hWndEdit, EM_SETRECT, 0, (LPARAM)&rcFmt );
		}
		::InvalidateRect( m_hWndEdit, NULL, TRUE );
		::SetFocus( m_hWndEdit );
		printf( "hmskin: type in the box ( Enter = confirm, click elsewhere = blur )\n" );
	}
	HWND m_hWndEdit, m_hWndPage;
	HINSTANCE m_hInst;
	WNDPROC m_pfnEditProc;
	HFONT m_hFont;
	int m_nFontPx;                 // the font's size in device px
	HBRUSH m_brBack;
	COLORREF m_clrBack;           // WM_CTLCOLOREDIT: the editor paints the page's colour under the input
	hm_js_value m_sample;         // the sample's parkingList
	int m_nActiveType;            // the filter the page shows now
	bool m_bAgreed;               // index's agreement box ( the host's answer to toggleAgreement )
};

static LRESULT CALLBACK _host_wnd_proc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {
	if ( uMsg == WM_CTLCOLOREDIT ) {   // the editor over the page's input paints the page's colour
		preview_listener* pSelf = (preview_listener*)::GetWindowLongPtr( hWnd, GWLP_USERDATA );
		if ( pSelf && (HWND)lParam == pSelf->m_hWndEdit && pSelf->m_brBack ) {
			::SetBkColor( (HDC)wParam, pSelf->m_clrBack );
			::SetTextColor( (HDC)wParam, RGB( 0x33, 0x33, 0x33 ) );
			return (LRESULT)pSelf->m_brBack;
		}
	}
	if ( uMsg == WM_TIMER && wParam == 1 ) {   // the auto-close timer ( the page's own fling timer is another id )
		::DestroyWindow( hWnd );
		return 0;
	}
	if ( uMsg == WM_DESTROY ) {
		::PostQuitMessage( 0 );
		return 0;
	}
	return ::DefWindowProc( hWnd, uMsg, wParam, lParam );
}

// the devices the gate and the preview host can put a page on ( step 4 ).
// "ios" and "devtools" are what the devtools reported for its iPhone 12 / 13
// ( there env( top ) is 0 while safeArea says 47 ); "android" is a typical
// phone, not measured ( the automation cannot switch the simulated device );
// anything else = the engine's desktop default
static const wchar_t* _device_profile( const wchar_t* szName ) {
	static const wchar_t* s_szWindow = L"{ \"platform\": \"ios\", \"pixelRatio\": 3, \"screenWidth\": 390, \"screenHeight\": 844, \"statusBarHeight\": 47,"
		L" \"safeArea\": { \"left\": 0, \"top\": 47, \"right\": 390, \"bottom\": 810 },"
		L" \"menuButton\": { \"width\": 87, \"height\": 32, \"left\": 296, \"top\": 51, \"right\": 383, \"bottom\": 83 } }";
	static const wchar_t* s_szDevtools = L"{ \"platform\": \"devtools\", \"pixelRatio\": 3, \"screenWidth\": 390, \"screenHeight\": 844, \"statusBarHeight\": 47,"
		L" \"safeArea\": { \"left\": 0, \"top\": 47, \"right\": 390, \"bottom\": 810 },"
		L" \"menuButton\": { \"width\": 87, \"height\": 32, \"left\": 296, \"top\": 51, \"right\": 383, \"bottom\": 83 },"
		L" \"safeAreaInsets\": { \"top\": 0, \"bottom\": 34 } }";
	static const wchar_t* s_szAndroid = L"{ \"platform\": \"android\", \"pixelRatio\": 3, \"screenWidth\": 412, \"screenHeight\": 915, \"statusBarHeight\": 24,"
		L" \"safeArea\": { \"left\": 0, \"top\": 24, \"right\": 412, \"bottom\": 883 } }";
	if ( szName && wcscmp( szName, L"ios" ) == 0 )
		return s_szWindow;
	if ( szName && wcscmp( szName, L"devtools" ) == 0 )
		return s_szDevtools;
	if ( szName && wcscmp( szName, L"android" ) == 0 )
		return s_szAndroid;
	return NULL;
}

// nDpi: the engine's layout scale ( 144 = 1.5, a phone's pixel ratio; the
// preview host's "--scale" ), the window is the device's logical size by it
static int _show( HINSTANCE hInst, const TCHAR* szPage, int nSeconds, const wchar_t* szDevice, const TCHAR* szSample, int nDpi ) {
	::SetProcessDPIAware();
	preview_listener listener;
	listener.m_bVerbose = true;
	hm_startup_param param( hInst, &listener, nDpi );
	hm_uiroot* pRoot = NULL;
	if ( !hm_lib_startup( &param, szPage, &pRoot ) || !pRoot ) {
		printf( "hmskin: cannot load the page %ls ( assets next to the exe? )\n", szPage );
		return 1;
	}
	printf( "hmskin: layout scale %g\n", hm_layout_scale() );
	_register_formatters( pRoot );   // the <wxs> helpers the pages' markup calls
	if ( _device_profile( szDevice ) ) {
		hm_page_set_device( pRoot, _device_profile( szDevice ) );   // no window yet: rendered at once
		printf( "hmskin: device %ls\n", szDevice );
	}
	// a tab page's bar shows its own item selected: what a host does in each tab
	// page's onShow ( step 4-3 ) - lllclient's visual positions: parking 0, market 1,
	// community 3, mine 4; a page without a bar keeps the data unused
	int nSelected = 0;
	if ( szPage ) {
		if ( _tcsstr( szPage, _T( "market" ) ) && !_tcsstr( szPage, _T( "my-market" ) ) ) nSelected = 1;
		else if ( _tcsstr( szPage, _T( "community" ) ) ) nSelected = 3;
		else if ( _tcsstr( szPage, _T( "mine" ) ) ) nSelected = 4;
	}
	{
		TCHAR szTab[ 48 ];
		swprintf_s( szTab, 48, L"{ \"selected\": %d }", nSelected );
		hm_page_set_tab_bar_data( pRoot, szTab );
	}
	WNDCLASS wc;
	memset( &wc, 0, sizeof( wc ) );
	wc.lpfnWndProc = _host_wnd_proc;
	wc.hInstance = hInst;
	wc.hCursor = ::LoadCursor( NULL, IDC_ARROW );
	wc.hbrBackground = NULL;   // the skin paints every pixel
	wc.lpszClassName = _T( "hm_wcmp_page" );
	::RegisterClass( &wc );
	// the page's window is the device's ( logical px x the engine's scale; the
	// desktop default is the 375 x 667 page ), clamped to the work area: a
	// phone is taller than many screens
	double dWinW = 375.0, dWinH = 667.0;
	if ( szDevice && ( wcscmp( szDevice, L"ios" ) == 0 || wcscmp( szDevice, L"devtools" ) == 0 ) ) {
		dWinW = 390.0;
		dWinH = 844.0;
	} else if ( szDevice && wcscmp( szDevice, L"android" ) == 0 ) {
		dWinW = 412.0;
		dWinH = 915.0;
	}
	RECT rc = { 0, 0, (LONG)( dWinW * hm_layout_scale() ), (LONG)( dWinH * hm_layout_scale() ) };
	::AdjustWindowRectEx( &rc, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, FALSE, 0 );
	RECT rcWork;
	::SystemParametersInfo( SPI_GETWORKAREA, 0, &rcWork, 0 );
	if ( rc.right - rc.left > rcWork.right - rcWork.left )
		rc.right = rc.left + rcWork.right - rcWork.left;
	if ( rc.bottom - rc.top > rcWork.bottom - rcWork.top )
		rc.bottom = rc.top + rcWork.bottom - rcWork.top;
	HWND hWnd = ::CreateWindowEx( 0, _T( "hm_wcmp_page" ), szPage,
	                              WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
	                              rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, hInst, NULL );
	if ( !hWnd ) {
		printf( "hmskin: host window not created\n" );
		return 1;
	}
	hm_wndpropid_connect( pRoot, hWnd, 258 );
	::SetWindowLongPtr( hWnd, GWLP_USERDATA, (LONG_PTR)&listener );   // for WM_CTLCOLOREDIT
	listener.m_pRoot = pRoot;
	listener.m_hWndPage = hWnd;
	listener.m_hInst = hInst;
	// what a host does with data ( step 3 ): "<page>.sample.json" next to the
	// page when there is one ( "--sample <file>" names another data set of
	// the page ), else a title. the page re-renders by itself
	{
		std::wstring strData = L"{ \"navTitle\": \"\u8f66\u4f4d\u5217\u8868\", \"activeType\": 0 }";
		std::wstring strSample, strSamplePath( szPage );
		bool bHaveSample = false;
		if ( szSample ) {
			bHaveSample = _read_utf8_file( szSample, strSample );
			printf( "hmskin: sample %ls (%s)\n", szSample, bHaveSample ? "loaded" : "NOT FOUND" );
		} else {
			size_t nDot = strSamplePath.rfind( L".wxml" );
			if ( nDot != std::wstring::npos )
				bHaveSample = _read_utf8_file( strSamplePath.substr( 0, nDot ).append( L".sample.json" ).c_str(), strSample );
		}
		if ( bHaveSample )
			strData = strSample;
		listener.setSample( strData.c_str() );   // the filter demo answers from it
		printf( "hmskin: page sample %s (%u chars)\n", bHaveSample ? "loaded" : "NOT FOUND", (unsigned)strData.size() );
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
	_pump( hWnd );   // the size the window just told: rendered before the forced paint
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
	// --dpi <n> ( with --page ): the startup dpi of a probe run - the gate at another layout
	// scale ( 96 = 1: what the desktop launchers show ), its pictures to look at, its checks mostly off
	for ( int a = 1; a + 1 < argc; ++a ) {
		if ( wcscmp( argv[ a ], L"--dpi" ) == 0 )
			s_nPageDpi = _wtoi( argv[ a + 1 ] );
	}
	// --show [seconds] [page] [--device x] [--sample file] [--scale n]: a number
	// closes the window after that many seconds, anything else names the page -
	// a path, or a bare page name under wcmp\pages ( "btntest" ->
	// wcmp\pages\btntest\btntest.wxml ); --sample is the page's data instead
	// of "<page>.sample.json"; --scale is the layout scale ( 1 = a 375 x 667 window )
	if ( argc >= 2 && wcscmp( argv[ 1 ], L"--show" ) == 0 ) {
		const TCHAR* szPage = _T( "wcmp\\pages\\parking\\parking.wxml" );
		int nSeconds = 0;
		const wchar_t* szDevice = NULL;
		const TCHAR* szSample = NULL;
		int nDpi = 144;   // the gate's layout scale ( the launchers pass --scale 1 )
		static wchar_t s_szPage[ 320 ];
		for ( int a = 2; a < argc; ++a ) {
			if ( wcscmp( argv[ a ], L"--device" ) == 0 && a + 1 < argc ) {
				szDevice = argv[ ++a ];
			} else if ( wcscmp( argv[ a ], L"--sample" ) == 0 && a + 1 < argc ) {
				szSample = argv[ ++a ];
			} else if ( wcscmp( argv[ a ], L"--scale" ) == 0 && a + 1 < argc ) {
				// the layout scale ( 1, 1.25, 1.5 ): a smaller window on a small screen
				const double dScale = _wtof( argv[ ++a ] );
				if ( dScale >= 0.5 && dScale <= 3.0 )
					nDpi = (int)( 96.0 * dScale + 0.5 );
			} else if ( iswdigit( argv[ a ][ 0 ] ) ) {
				nSeconds = _wtoi( argv[ a ] );
			} else if ( wcschr( argv[ a ], L'\\' ) || wcschr( argv[ a ], L'/' ) ) {
				szPage = argv[ a ];
			} else {
				swprintf_s( s_szPage, 320, L"wcmp\\pages\\%s\\%s.wxml", argv[ a ], argv[ a ] );
				szPage = s_szPage;
			}
		}
		return _show( (HINSTANCE)::GetModuleHandle( NULL ), szPage, nSeconds, szDevice, szSample, nDpi );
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
		if ( !( bLayout && fixed && fill && fixed->m_dH == 200.0 && _at( fixed, 0 ) && _at( fixed, 0 )->m_dH == 400.0
		       && fill->m_bScrollY && fill->m_dH == 100.0 && fill->m_dViewportH == 100.0 && fill->m_dContentH == 400.0
		       && fill->MaxScrollTop() == 300.0 ) )
			printf( "      cssmincase: layout %d, fixed %s h %g, tall h %g, fill h %g viewport %g content %g max %g\n", bLayout, fixed ? "ok" : "null",
			        fixed ? fixed->m_dH : -1.0, ( fixed && _at( fixed, 0 ) ) ? _at( fixed, 0 )->m_dH : -1.0, fill ? fill->m_dH : -1.0,
			        fill ? fill->m_dViewportH : -1.0, fill ? fill->m_dContentH : -1.0, fill ? fill->MaxScrollTop() : -1.0 );
		CHECK( bLayout && fixed && fill && fixed->m_dH == 200.0 && _at( fixed, 0 ) && _at( fixed, 0 )->m_dH == 400.0
		       && fill->m_bScrollY && fill->m_dH == 100.0 && fill->m_dViewportH == 100.0 && fill->m_dContentH == 400.0
		       && fill->MaxScrollTop() == 300.0,
		       "cssmincase a definite size is not pushed past by taller content; a clipping flex: 1 item gets the rest ( its scroll extent beyond )" );
	}

	// ---- multi-line flex ( roadmap step 4 ): flex-wrap, gap, align-content -
	// the devtools specimens ( doc/WCMP.md 9.4 ): 100 x 50 items that do not
	// shrink, in 250px rows and a 230 x 300 box ----
	{
		printf( "wrapcase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		hm_wxss_parse( _T( ".page { background: #ffffff; } .c { display: flex; background: #eef; margin: 8px; }"
		                   " .c1 { width: 250px; flex-wrap: wrap; gap: 10px; } .c2 { width: 250px; flex-wrap: wrap; gap: 16px 20px; }"
		                   " .c3 { width: 230px; height: 120px; flex-direction: column; flex-wrap: wrap; gap: 16px 20px; }"
		                   " .c4 { width: 230px; height: 300px; flex-wrap: wrap; gap: 10px; }"
		                   " .acs { align-content: flex-start; } .acc { align-content: center; } .acb { align-content: space-between; }"
		                   " .aca { align-content: space-around; }"
		                   " .c5 { width: 230px; height: 120px; flex-wrap: wrap-reverse; align-items: flex-start; gap: 10px; }"
		                   " .it { width: 100px; height: 50px; flex-shrink: 0; } .c6 .it, .c7 .it { height: auto; min-height: 0; }" ), sheet );
		hm_wxml_parse( _T( "<view class=\"page\">"
		                   "<view class=\"c c1\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c2\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c3\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c4 acn\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c4 acs\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c4 acc\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c4 acb\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c4 aca\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c4 acn c6\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c4 acs c7\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"c c5\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "</view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		const bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		hm_css_node* page = _at( &root, 0 );
		hm_css_node* c1 = page ? _at( page, 0 ) : NULL;
		hm_css_node* c2 = page ? _at( page, 1 ) : NULL;
		hm_css_node* c3 = page ? _at( page, 2 ) : NULL;
		hm_css_node* c4 = page ? _at( page, 3 ) : NULL;
		hm_css_node* acs = page ? _at( page, 4 ) : NULL;
		hm_css_node* acc = page ? _at( page, 5 ) : NULL;
		hm_css_node* acb = page ? _at( page, 6 ) : NULL;
		hm_css_node* aca = page ? _at( page, 7 ) : NULL;
		hm_css_node* c6 = page ? _at( page, 8 ) : NULL;
		hm_css_node* c7 = page ? _at( page, 9 ) : NULL;
		hm_css_node* c5 = page ? _at( page, 10 ) : NULL;
		// the row: two on the first line, the third 60 below ( 50 + the gap ); the
		// auto height is the lines plus the gap, and the next container follows it
		const bool bC1 = bLayout && c1 && _box_is( c1, 8.0, 8.0, 250.0, 110.0 ) && _at( c1, 0 ) && _box_is( _at( c1, 0 ), 0.0, 0.0, 100.0, 50.0 )
		                 && _at( c1, 1 ) && _box_is( _at( c1, 1 ), 110.0, 0.0, 100.0, 50.0 )
		                 && _at( c1, 2 ) && _box_is( _at( c1, 2 ), 0.0, 60.0, 100.0, 50.0 );
		const bool bC2 = c2 && _box_is( c2, 8.0, 134.0, 250.0, 116.0 ) && _at( c2, 1 ) && _box_is( _at( c2, 1 ), 120.0, 0.0, 100.0, 50.0 )
		                 && _at( c2, 2 ) && _box_is( _at( c2, 2 ), 0.0, 66.0, 100.0, 50.0 );
		// a column: the row gap ( 16 ) lies between the items down the column, the
		// column gap ( 20 ) between the lines; the two lines share the free 10
		const bool bC3 = c3 && _box_is( c3, 8.0, 266.0, 230.0, 120.0 ) && _at( c3, 1 ) && _box_is( _at( c3, 1 ), 0.0, 66.0, 100.0, 50.0 )
		                 && _at( c3, 2 ) && _box_is( _at( c3, 2 ), 125.0, 0.0, 100.0, 50.0 );
		// align-content over two lines of 50 in 300 ( free 190 ): normal stretches
		// every line by 95 ( a definite-height item keeps its 50 at the line's
		// start ); flex-start packs them; centred, between, around
		const bool bAcn = c4 && _box_is( c4, 8.0, 402.0, 230.0, 300.0 ) && _at( c4, 0 ) && _box_is( _at( c4, 0 ), 0.0, 0.0, 100.0, 50.0 )
		                  && _at( c4, 3 ) && _box_is( _at( c4, 3 ), 110.0, 155.0, 100.0, 50.0 );
		const bool bAcs = acs && _at( acs, 0 ) && _box_is( _at( acs, 0 ), 0.0, 0.0, 100.0, 50.0 )
		                  && _at( acs, 3 ) && _box_is( _at( acs, 3 ), 110.0, 60.0, 100.0, 50.0 );
		const bool bAcc = acc && _at( acc, 0 ) && _box_is( _at( acc, 0 ), 0.0, 95.0, 100.0, 50.0 )
		                  && _at( acc, 2 ) && _box_is( _at( acc, 2 ), 0.0, 155.0, 100.0, 50.0 );
		const bool bAcb = acb && _at( acb, 0 ) && _box_is( _at( acb, 0 ), 0.0, 0.0, 100.0, 50.0 )
		                  && _at( acb, 2 ) && _box_is( _at( acb, 2 ), 0.0, 250.0, 100.0, 50.0 );
		const bool bAca = aca && _at( aca, 0 ) && _box_is( _at( aca, 0 ), 0.0, 47.5, 100.0, 50.0 )
		                  && _at( aca, 2 ) && _box_is( _at( aca, 2 ), 0.0, 202.5, 100.0, 50.0 );
		// items without a height: stretched to the grown line under normal, 0 under flex-start
		const bool bC6 = c6 && _at( c6, 0 ) && _box_is( _at( c6, 0 ), 0.0, 0.0, 100.0, 145.0 )
		                 && _at( c6, 3 ) && _box_is( _at( c6, 3 ), 110.0, 155.0, 100.0, 145.0 );
		const bool bC7 = c7 && _at( c7, 0 ) && _box_is( _at( c7, 0 ), 0.0, 0.0, 100.0, 0.0 )
		                 && _at( c7, 2 ) && _box_is( _at( c7, 2 ), 0.0, 10.0, 100.0, 0.0 );
		// wrap-reverse: the lines from the cross end, and flex-start within a line
		// reads as its end
		const bool bC5 = c5 && _box_is( c5, 8.0, 2614.0, 230.0, 120.0 ) && _at( c5, 0 ) && _box_is( _at( c5, 0 ), 0.0, 70.0, 100.0, 50.0 )
		                 && _at( c5, 1 ) && _box_is( _at( c5, 1 ), 110.0, 70.0, 100.0, 50.0 )
		                 && _at( c5, 2 ) && _box_is( _at( c5, 2 ), 0.0, 5.0, 100.0, 50.0 );
		if ( !( bLayout && bC1 && bC2 && bC3 && bAcn && bAcs && bAcc && bAcb && bAca && bC6 && bC7 && bC5 ) ) {
			printf( "      wrapcase: layout %d, children %d\n", (int)bLayout, page ? _count( page ) : 0 );
			_print_box( "c1", c1 ); _print_box( "c2", c2 ); _print_box( "c3", c3 ); _print_box( "c4", c4 ); _print_box( "acs", acs );
			_print_box( "acc", acc ); _print_box( "acb", acb ); _print_box( "aca", aca ); _print_box( "c6", c6 ); _print_box( "c7", c7 ); _print_box( "c5", c5 );
		}
		CHECK( bC1, "wrapcase a 250px row, three 100px items, gap 10: two on the first line, the third 60 below; the auto height is the two lines plus the gap ( devtools )" );
		CHECK( bC2, "wrapcase gap: 16px 20px in a row: 20 between the items, 16 between the lines ( css names the physical axes ); the flow goes on from its 116 ( the page is a column flex container: the margins do not collapse )" );
		CHECK( bC3, "wrapcase gap in a column container: row-gap 16 down the main axis, column-gap 20 between the lines; normal align-content shares the free 10 out to the lines" );
		CHECK( bAcn, "wrapcase align-content normal ( the default ): each line grows by the same share of the 190 left, the next line 155 down ( devtools )" );
		CHECK( bAcs, "wrapcase align-content: flex-start: the lines packed from the start" );
		CHECK( bAcc, "wrapcase align-content: center: the block of lines in the middle ( 95 above, 95 below )" );
		CHECK( bAcb, "wrapcase align-content: space-between: the first line on the start, the last on the end" );
		CHECK( bAca, "wrapcase align-content: space-around: half a share at each end ( devtools: 47.5 / 202.5 )" );
		CHECK( bC6, "wrapcase auto-height items under normal align-content stretch to the grown lines ( devtools: 145 )" );
		CHECK( bC7, "wrapcase auto-height items under flex-start keep their 0: the second line sits a gap below the first ( devtools )" );
		CHECK( bC5, "wrapcase flex-wrap: wrap-reverse: the lines from the cross end, flex-start within a line reads as its end ( devtools: 70 / 5 )" );
	}

	// ---- the gaps and the auto margins beyond the specimens: a block container
	// ignores both, percentages, em, shrink, calc; the free space goes to the
	// auto margins before justify-content / align-items ----
	{
		printf( "gapcase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		hm_wxss_parse( _T( ".page { background: #ffffff; } .it { width: 100px; height: 50px; flex-shrink: 0; }"
		                   " .blk { width: 250px; gap: 10px; } .nfw { width: 250px; flex-wrap: wrap; }"
		                   " .btw { display: flex; justify-content: space-between; gap: 10px; width: 250px; }"
		                   " .pct { display: flex; flex-wrap: wrap; gap: 10%; width: 250px; }"
		                   " .em { display: flex; flex-wrap: wrap; gap: 1em; width: 250px; font-size: 20px; }"
		                   " .shr { display: flex; gap: 10px; width: 250px; } .shr .it { width: 150px; flex-shrink: 1; }"
		                   " .half { display: flex; flex-wrap: wrap; gap: 8px; width: 336px; } .half .it { width: calc(50% - 4px); }"
		                   " .ctr { width: 375px; } .ctr .it { width: 200px; margin-left: auto; margin-right: auto; }"
		                   " .push { display: flex; width: 250px; justify-content: center; } .push .last { margin-left: auto; }"
		                   " .mid { display: flex; width: 250px; } .mid .it { margin-left: auto; margin-right: auto; }"
		                   " .over { display: flex; width: 100px; } .over .last { margin-left: auto; }"
		                   " .padrel { position: relative; width: 300px; height: 100px; padding: 20px; }"
		                   " .abs1 { position: absolute; left: 10px; top: 10px; width: 50%; height: 10px; }"
		                   " .abs2 { position: absolute; right: 10px; bottom: 10px; width: 100px; height: 10px; }" ), sheet );
		hm_wxml_parse( _T( "<view class=\"page\">"
		                   "<view class=\"blk\"><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"nfw\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"btw\"><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"pct\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"em\"><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"shr\"><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"half\"><view class=\"it\"/><view class=\"it\"/></view>"
		                   "<view class=\"ctr\"><view class=\"it\"/></view>"
		                   "<view class=\"push\"><view class=\"it\"/><view class=\"it last\"/></view>"
		                   "<view class=\"mid\"><view class=\"it\"/></view>"
		                   "<view class=\"over\"><view class=\"it\"/><view class=\"it last\"/></view>"
		                   "<view class=\"padrel\"><view class=\"abs1\"/><view class=\"abs2\"/></view>"
		                   "</view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		const bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		hm_css_node* page = _at( &root, 0 );
		hm_css_node* blk = page ? _at( page, 0 ) : NULL;
		hm_css_node* nfw = page ? _at( page, 1 ) : NULL;
		hm_css_node* btw = page ? _at( page, 2 ) : NULL;
		hm_css_node* pct = page ? _at( page, 3 ) : NULL;
		hm_css_node* em = page ? _at( page, 4 ) : NULL;
		hm_css_node* shr = page ? _at( page, 5 ) : NULL;
		hm_css_node* half = page ? _at( page, 6 ) : NULL;
		hm_css_node* ctr = page ? _at( page, 7 ) : NULL;
		hm_css_node* push = page ? _at( page, 8 ) : NULL;
		hm_css_node* mid = page ? _at( page, 9 ) : NULL;
		hm_css_node* over = page ? _at( page, 10 ) : NULL;
		hm_css_node* padrel = page ? _at( page, 11 ) : NULL;
		const bool bBlk = bLayout && blk && _box_is( blk, 0.0, 0.0, 250.0, 100.0 ) && _at( blk, 1 ) && _box_is( _at( blk, 1 ), 0.0, 50.0, 100.0, 50.0 )
		                  && nfw && _box_is( nfw, 0.0, 100.0, 250.0, 150.0 ) && _at( nfw, 2 ) && _box_is( _at( nfw, 2 ), 0.0, 100.0, 100.0, 50.0 );
		const bool bBtw = btw && _box_is( btw, 0.0, 250.0, 250.0, 50.0 ) && _at( btw, 1 ) && _box_is( _at( btw, 1 ), 150.0, 0.0, 100.0, 50.0 );
		const bool bPct = pct && _box_is( pct, 0.0, 300.0, 250.0, 100.0 ) && _at( pct, 1 ) && _box_is( _at( pct, 1 ), 125.0, 0.0, 100.0, 50.0 )
		                 && _at( pct, 2 ) && _box_is( _at( pct, 2 ), 0.0, 50.0, 100.0, 50.0 );
		const bool bEm = em && _box_is( em, 0.0, 400.0, 250.0, 120.0 ) && _at( em, 1 ) && _box_is( _at( em, 1 ), 120.0, 0.0, 100.0, 50.0 )
		                && _at( em, 2 ) && _box_is( _at( em, 2 ), 0.0, 70.0, 100.0, 50.0 );
		const bool bShr = shr && _box_is( shr, 0.0, 520.0, 250.0, 50.0 ) && _at( shr, 0 ) && _box_is( _at( shr, 0 ), 0.0, 0.0, 120.0, 50.0 )
		                  && _at( shr, 1 ) && _box_is( _at( shr, 1 ), 130.0, 0.0, 120.0, 50.0 );
		const bool bHalf = half && _box_is( half, 0.0, 570.0, 336.0, 50.0 ) && _at( half, 1 ) && _box_is( _at( half, 1 ), 172.0, 0.0, 164.0, 50.0 );
		const bool bCtr = ctr && _box_is( ctr, 0.0, 620.0, 375.0, 50.0 ) && _at( ctr, 0 ) && _box_is( _at( ctr, 0 ), 87.5, 0.0, 200.0, 50.0 );
		const bool bPush = push && _at( push, 1 ) && _box_is( _at( push, 1 ), 150.0, 0.0, 100.0, 50.0 )
		                   && mid && _at( mid, 0 ) && _box_is( _at( mid, 0 ), 75.0, 0.0, 100.0, 50.0 );
		const bool bOver = over && _at( over, 1 ) && _box_is( _at( over, 1 ), 100.0, 0.0, 100.0, 50.0 );
		if ( !( bLayout && bBlk && bBtw && bPct && bEm && bShr && bHalf && bCtr && bPush && bOver ) ) {
			printf( "      gapcase: layout %d, children %d\n", (int)bLayout, page ? _count( page ) : 0 );
			_print_box( "blk", blk ); _print_box( "nfw", nfw ); _print_box( "btw", btw ); _print_box( "pct", pct ); _print_box( "em", em ); _print_box( "shr", shr );
			_print_box( "half", half ); _print_box( "ctr", ctr ); _print_box( "push", push ); _print_box( "mid", mid ); _print_box( "over", over );
		}
		CHECK( bBlk, "gapcase a block container ( no display: flex ) takes neither gap nor flex-wrap: the children stack as before" );
		CHECK( bBtw, "gapcase justify-content: space-between with a gap: the gap first, the 40 left between the items" );
		CHECK( bPct, "gapcase a percentage gap: of the container's definite axis ( 10% of 250 = 25 between the items ), 0 on the indefinite one ( the auto height )" );
		CHECK( bEm, "gapcase an em gap is of the element's own font size ( 1em = 20 under font-size: 20px, declared after the gap )" );
		CHECK( bShr, "gapcase the gap comes out before the items shrink ( 150 + 150 + 10 in 250: 120 each )" );
		CHECK( bHalf, "gapcase lllclient's two columns, calc(50% - 4px) with gap: 8: exactly one line ( the epsilon keeps the sum from breaking it )" );
		CHECK( bCtr, "gapcase a block container: auto left / right margins centre a definite-width child ( the base library's button, devtools )" );
		CHECK( bPush, "gapcase a row: an auto main margin takes the line's free space ( justify-content has none left ), both margins centre the item" );
		CHECK( bOver, "gapcase no free space on the line: the auto margin is 0 and the item overflows as before" );
		// an absolute box's containing block is the parent's PADDING box ( css ): left /
		// top from its edges, percentages of its size, right / bottom anchored to its
		// far edges - the rects are relative to the content origin, 20 in
		const bool bAbs = padrel && _at( padrel, 0 ) && _box_is( _at( padrel, 0 ), -10.0, -10.0, 170.0, 10.0 )
		                  && _at( padrel, 1 ) && _box_is( _at( padrel, 1 ), 210.0, 100.0, 100.0, 10.0 );
		if ( !bAbs )
			_print_box( "padrel", padrel );
		CHECK( bAbs, "gapcase an absolute box is placed against its parent's padding box: left / top 10 from the padding edge ( -10 from the content origin ), width 50% of the padding box ( 170 ), right / bottom 10 from the far edges" );
	}
	// a box is never smaller than its own padding ( css: the content width
	// cannot go below 0 ): width 0 with a 16px padding is 16px wide, on the
	// main and on the cross axis
	{
		printf( "csspadcase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		hm_wxss_parse( _T( ".row { display: flex; flex-direction: row; height: 100px; } .m { width: 0px; padding: 0 10px; box-sizing: border-box; }"
		                   " .c { width: 150px; height: 0px; padding-top: 12px; padding-bottom: 4px; box-sizing: border-box; }" ), sheet );
		hm_wxml_parse( _T( "<view class=\"row\"><view class=\"m\"/><view class=\"c\"/></view>" ), &root, hm_wxml_ctx() );
		hm_wxss_compute( sheet, &root, 375.0, 667.0 );
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		hm_css_node* m = _at( _at( &root, 0 ), 0 );
		hm_css_node* c = _at( _at( &root, 0 ), 1 );
		CHECK( bLayout && m && c && m->m_dW == 20.0 && m->m_dH == 100.0 && c->m_dW == 150.0 && c->m_dH == 16.0,
		       "csspadcase width: 0 with padding is as wide as the padding ( main axis ), so is height: 0 ( cross axis )" );
	}

	// ---- env( safe-area-inset-* ) reads the device's insets ( step 4 ) by
	// name, inside calc() too; an unknown name is 0, and without a device
	// every inset is 0 ( what it was before )
	{
		printf( "envcase: begin\n" );
		hm_wxss_sheet sheet;
		bool bParsed = hm_wxss_parse( _T( ".a { padding: env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left); }"
		                               " .b { padding-bottom: calc(16rpx + env(safe-area-inset-bottom)); height: calc(env(safe-area-inset-top) + 44px); }"
		                               " .c { margin-top: env(safe-area-inset-unknown); margin-left: env(safe-area-inset-left); }" ), sheet );
		const wchar_t* szTree = L"<view class=\"a\"/><view class=\"b\"/><view class=\"c\"/>";
		hm_css_node root, root0;
		hm_wxml_parse( szTree, &root, hm_wxml_ctx() );
		hm_wxml_parse( szTree, &root0, hm_wxml_ctx() );
		hm_wxss_ctx ctx;   // 375 x 667 like the default, with the insets of a phone
		ctx.m_dInsetTop = 47.0;
		ctx.m_dInsetBottom = 34.0;
		ctx.m_dInsetLeft = 12.0;
		hm_wxss_compute( sheet, &root, ctx );
		hm_wxss_compute( sheet, &root0, 375.0, 667.0 );   // the entry points that take no device
		hm_css_node* a = _at( &root, 0 );
		hm_css_node* b = _at( &root, 1 );
		hm_css_node* c = _at( &root, 2 );
		hm_css_node* b0 = _at( &root0, 1 );
		CHECK( bParsed && a && b && c && b0
		       && a->m_style.m_padding.m_top.m_dValue == 47.0 && a->m_style.m_padding.m_right.m_dValue == 0.0
		       && a->m_style.m_padding.m_bottom.m_dValue == 34.0 && a->m_style.m_padding.m_left.m_dValue == 12.0
		       && b->m_style.m_padding.m_bottom.m_dValue == 8.0 + 34.0 && b->m_style.m_height.m_dValue == 47.0 + 44.0
		       && c->m_style.m_margin.m_top.m_dValue == 0.0 && c->m_style.m_margin.m_left.m_dValue == 12.0
		       && b0->m_style.m_padding.m_bottom.m_dValue == 8.0,
		       "envcase env() reads the four insets by name, inside calc() too; an unknown name is 0, no device = all 0" );
	}

	// ---- the viewport decides the units ( step 4-2a ): rpx is 1 / 750 of its
	// width, vw 1 / 100 of it, vh 1 / 100 of its height ----
	{
		printf( "unitcase: begin\n" );
		const wchar_t* szCss = L".a { width: 28rpx; } .b { width: 50vw; } .c { height: 100vh; } .d { margin: 7rpx; }";
		const wchar_t* szTree = L"<view class=\"a\"/><view class=\"b\"/><view class=\"c\"/><view class=\"d\"/>";
		hm_wxss_sheet sheet;
		hm_wxss_parse( szCss, sheet );
		hm_css_node root;
		hm_wxml_parse( szTree, &root, hm_wxml_ctx() );
		hm_wxss_compute( sheet, &root, 390.0, 844.0 );
		CHECK( fabs( _at( &root, 0 )->m_style.m_width.m_dValue - 14.0 ) < 1e-9   // 28rpx of 390: 14.56, rounded down
		       && fabs( _at( &root, 1 )->m_style.m_width.m_dValue - 195.0 ) < 1e-9
		       && fabs( _at( &root, 2 )->m_style.m_height.m_dValue - 844.0 ) < 1e-9
		       && fabs( _at( &root, 3 )->m_style.m_margin.m_left.m_dValue - 3.0 ) < 1e-9,   // 7rpx: 3.64
		       "unitcase rpx, vw and vh are of the viewport they are computed with ( 390 x 844 )" );
	}

	// ---- a page document carries its viewport ( step 4-2a ). a device profile
	// set while the page has no window gives the first frame its window ( a
	// phone's screen ); a window that has told its size keeps the say ----
	{
		printf( "docviewport: begin\n" );
		hm_wcmp_doc doc;
		bool bLoaded = doc.load( _T( "wcmp\\pages\\parking\\parking.wxml" ) );
		bool bIos = doc.setDevice( _device_profile( L"ios" ), NULL );
		const double dIosMin = doc.getDevice().RpxMin();
		doc.bind();
		hm_css_node* pLogo = NULL;
		for ( size_t i = 0; i < doc.getNodeCount() && !pLogo; ++i ) {
			if ( doc.getNode( i )->HasClass( _T( "empty-logo" ) ) )
				pLogo = doc.getNode( i );
		}
		CHECK( bLoaded && bIos && doc.getViewportWidth() == 390.0 && doc.getViewportHeight() == 844.0
		       && pLogo && fabs( pLogo->m_style.m_width.m_dValue - 83.0 ) < 1e-9   // 160rpx of 390 = 83.2, rounded down
		       && fabs( doc.getRoot()->m_style.m_height.m_dValue - 844.0 ) < 1e-9,  // 100vh
		       "docviewport a phone profile set while the page has no window is the first frame's viewport ( 390 x 844 )" );
		bool bWindow = doc.setViewport( 376.0, 668.0, true );
		bool bAgain = doc.setViewport( 376.0, 668.0, true );
		bool bAndroid = doc.setDevice( _device_profile( L"android" ), NULL );
		bool bBad = doc.setViewport( 0.0, 100.0, true );
		CHECK( bWindow && !bAgain && bAndroid && !bBad
		       && doc.getViewportWidth() == 376.0 && doc.getViewportHeight() == 668.0,
		       "docviewport a window that has told its size keeps the say: the same size again, a device, a bad size change nothing" );
		// what an rpx length below 1px becomes: half a pixel on an iPhone ( the
		// platform ios and a pixel ratio ), a whole one on the devtools, android
		// and the desktop ( measured: the simulator rounds 1rpx up to 1px )
		hm_wxss_string strErr;
		doc.setDevice( _device_profile( L"devtools" ), &strErr );
		const double dDevtools = doc.getDevice().RpxMin();
		doc.setDevice( _device_profile( L"android" ), &strErr );
		const double dAndroid = doc.getDevice().RpxMin();
		doc.setDevice( L"{ \"platform\": \"ios\" }", &strErr );
		const double dIosNoRatio = doc.getDevice().RpxMin();
		doc.setDevice( NULL, &strErr );
		const double dDesktop = doc.getDevice().RpxMin();
		CHECK( dIosMin == 0.5 && dDevtools == 1.0 && dAndroid == 1.0 && dIosNoRatio == 0.5 && dDesktop == 1.0,
		       "docviewport an rpx length below 1px is half a pixel on an iPhone only; the devtools, android and the desktop round it up to a whole pixel" );
		// back to the profile the checks below were written for
		doc.setDevice( _device_profile( L"ios" ), &strErr );
		doc.bind();
	}
	// ---- what a host answers to a filter tap: the sample's list of that type
	// ( 0 = all ). the preview host plays it with the same builder ----
	{
		printf( "filtercase: begin\n" );
		std::wstring strSample;
		hm_js_value sample;
		bool bRead = _read_utf8_file( L"wcmp\\pages\\parking\\parking.sample.json", strSample )
		           && hm_js_parse_json( strSample.c_str(), sample, NULL );
		hm_js_value list;   // the sample's parkingList ( what the preview host keeps )
		const hm_js_value* pAll = bRead ? sample.Member( _T( "parkingList" ) ) : NULL;
		if ( pAll )
			list = *pAll;
		else
			bRead = false;
		int nWant[ 3 ] = { 0, 0, 0 }, nGot[ 3 ] = { -1, -1, -1 };
		bool bRight = bRead;
		if ( bRead ) {
			for ( size_t i = 0; i < list.Size(); ++i ) {
				const hm_js_value* pType = list.Index( i )->Member( _T( "type" ) );
				const int n = pType ? (int)pType->ToNumber() : 0;
				if ( n >= 0 && n <= 2 )
					++nWant[ n ];
			}
			for ( int t = 0; t < 3; ++t ) {
				hm_wxss_string strAnswer;
				hm_js_value answer;
				if ( !_filter_answer( list, t, strAnswer ) || !hm_js_parse_json( strAnswer.c_str(), answer, NULL ) ) {
					bRight = false;
					continue;
				}
				const hm_js_value* pList = answer.Member( _T( "parkingList" ) );
				nGot[ t ] = ( pList && pList->GetType() == hm_js_value::ARRAY ) ? (int)pList->Size() : -1;
				const hm_js_value* pActive = answer.Member( _T( "activeType" ) );
				if ( !pActive || pActive->ToNumber() != (double)t )
					bRight = false;
				for ( size_t i = 0; pList && i < pList->Size(); ++i ) {
					const hm_js_value* pType = pList->Index( i )->Member( _T( "type" ) );
					if ( !pType || ( t != 0 && pType->ToNumber() != (double)t ) )
						bRight = false;
				}
			}
		}
		CHECK( bRight && nWant[ 1 ] > 0 && nWant[ 2 ] > 0
		       && nGot[ 0 ] == nWant[ 0 ] + nWant[ 1 ] + nWant[ 2 ]
		       && nGot[ 1 ] == nWant[ 1 ] && nGot[ 2 ] == nWant[ 2 ],
		       "filtercase a filter's answer is the list of its type from what the host has ( 0 = all ), activeType along" );
	}
	// ---- rpx the way WeChat converts it ( step 4-2c, measured in its devtools ):
	// whole px rounded down, term by term; a non-zero length below 1px becomes the
	// context's minimum ( 1, 0.5 on an iPhone ), 0rpx stays 0; vw / vh / % are not
	// rounded ----
	{
		printf( "rpxcase: begin\n" );
		const wchar_t* szCss = L".a { height: 33rpx; } .b { height: 7rpx; } .c { height: 1rpx; } .d { height: 750rpx; }"
			L" .e { height: 0rpx; } .f { margin-top: -33rpx; height: 10px; } .g { height: calc( 7rpx + 7rpx ); }"
			L" .h { height: calc( 0rpx + 16rpx ); } .i { width: 50vw; height: 100vh; } .j { width: 50%; height: 10px; }"
			L" .k { height: 2rpx; } .l { height: 3rpx; }";
		const wchar_t* szTree = L"<view class=\"a\"/><view class=\"b\"/><view class=\"c\"/><view class=\"d\"/><view class=\"e\"/><view class=\"f\"/>"
			L"<view class=\"g\"/><view class=\"h\"/><view class=\"i\"/><view class=\"j\"/><view class=\"k\"/><view class=\"l\"/>";
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( szCss, sheet );
		hm_wxml_parse( szTree, &root, hm_wxml_ctx() );
		hm_wxss_ctx ctx;
		ctx.m_dDesignWidth = 375.0;
		ctx.m_dViewportH = 667.0;
		bool bComputed = hm_wxss_compute( sheet, &root, ctx );
		hm_css_len hm_css_style::* pH = &hm_css_style::m_height;
		hm_css_len hm_css_style::* pW = &hm_css_style::m_width;
		hm_css_node* pF = _find_cls( &root, L"f" ), *pJ = _find_cls( &root, L"j" );
		const double dA = _len_of( &root, L"a", pH ), dB = _len_of( &root, L"b", pH ), dC = _len_of( &root, L"c", pH ),
		            dD = _len_of( &root, L"d", pH ), dE = _len_of( &root, L"e", pH ),
		            dF = pF ? pF->m_style.m_margin.m_top.m_dValue : -99999.0,
		            dG = _len_of( &root, L"g", pH ), dH = _len_of( &root, L"h", pH ), dI = _len_of( &root, L"i", pW ),
		            dK = _len_of( &root, L"k", pH ), dL = _len_of( &root, L"l", pH );
		CHECK( bComputed && dA == 16.0 && dB == 3.0 && dC == 1.0 && dD == 375.0 && dE == 0.0 && dF == -16.0
		       && dG == 6.0 && dH == 8.0 && dI == 187.5 && pJ && pJ->m_style.m_width.IsPercent()
		       && pJ->m_style.m_width.m_dValue == 50.0 && dK == 1.0 && dL == 1.0,
		       "rpxcase at 375 wide: whole px rounded down ( 33rpx = 16, 7rpx = 3, 2rpx and 3rpx = 1 ), 750rpx = the width, 0rpx = 0, the sign kept, calc() term by term ( 7rpx + 7rpx = 6 ); vw / vh / % are not rounded" );
		ctx.m_dDesignWidth = 390.0;   // the devtools' iPhone 12 / 13
		ctx.m_dViewportH = 844.0;
		hm_wxss_compute( sheet, &root, ctx );
		const bool b390 = _len_of( &root, L"a", pH ) == 17.0 && _len_of( &root, L"b", pH ) == 3.0
		                  && _len_of( &root, L"c", pH ) == 1.0 && _len_of( &root, L"l", pH ) == 1.0 && _len_of( &root, L"d", pH ) == 390.0;
		ctx.m_dRpxMin = 0.5;   // an iPhone
		hm_wxss_compute( sheet, &root, ctx );
		const bool bIphone = _len_of( &root, L"c", pH ) == 0.5 && _len_of( &root, L"e", pH ) == 0.0 && _len_of( &root, L"b", pH ) == 3.0;
		CHECK( b390, "rpxcase at 390 wide: the numbers measured in the devtools ( 33rpx = 17, 7rpx = 3, 1rpx = 1 there, 3rpx = 1 )" );
		CHECK( bIphone, "rpxcase on an iPhone a length below 1px is half a pixel ( 1rpx = 0.5 ), 0rpx is still 0" );
	}
	// ---- svg backgrounds ( the step before 4-3 ): a data url decodes to svg
	// text, its id, the rasterizer's pixels, the placement properties. the
	// numbers behind the placement were measured in the devtools ----
	{
		printf( "svgcase: begin\n" );
		// the data url: %xx, a charset parameter, a trailing newline, quotes, "+" kept
		std::string strSvg;
		const bool bUri = hm_wcmp_data_uri( L"\"data:image/svg+xml;charset=utf-8,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'%3E"
		                                    L"%3Crect width='24' height='24' fill='%23ff0000'/%3E%3C/svg%3E%0A\"", &strSvg ) == HM_WCMP_DATAURI_SVG;
		const std::string strWant = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'><rect width='24' height='24' fill='#ff0000'/></svg>\n";
		std::string strPlus;
		const bool bPlus = hm_wcmp_data_uri( L"data:image/svg+xml,%3Csvg+a+b%3E", &strPlus ) == HM_WCMP_DATAURI_SVG && strPlus == "<svg+a+b>";
		CHECK( bUri && strSvg == strWant && bPlus
		       && hm_wcmp_data_uri( L"/image/pic_blue.png", NULL ) == HM_WCMP_DATAURI_NONE
		       && hm_wcmp_data_uri( L"data:image/png;base64,iVBORw0KGgo=", NULL ) == HM_WCMP_DATAURI_UNSUPPORTED
		       && hm_wcmp_data_uri( L"data:image/svg+xml;base64,PHN2Zz4=", NULL ) == HM_WCMP_DATAURI_UNSUPPORTED
		       && hm_wcmp_data_uri( L"data:image/svg+xml,", NULL ) == HM_WCMP_DATAURI_UNSUPPORTED,
		       "svgcase a data url decodes to svg text ( %xx, charset, a trailing newline, quotes, + kept ); a path names a file; base64 and an empty payload are unsupported" );
		// the id: a hash of the text, in its own range
		std::string strOther = strSvg;
		strOther[ 40 ] = ( strSvg[ 40 ] == 'a' ) ? 'b' : 'a';
		const unsigned int uId = hm_wcmp_svg_id( strSvg );
		CHECK( uId != hm_wcmp_svg_id( strOther ) && hm_wcmp_svg_id( strSvg ) == uId
		       && ( uId & 0xFF000000u ) == HM_WCMP_RAWID_SVG_BASE && ( uId & 0xFF000000u ) != HM_WCMP_RAWID_PIC_BASE,
		       "svgcase the svg id is a hash of the text: stable, another text another id, in its own range" );
		// the rasterizer
		double dW = 0.0, dH = 0.0;
		bool bExplicit = true;
		void* pSvg = hm_svg_parse( "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 10 10'><rect width='10' height='10' fill='#ff0000'/></svg>" );
		std::vector< unsigned char > rgba( 20 * 20 * 4, 0 );
		const bool bSize = pSvg != NULL && hm_svg_intrinsic_size( pSvg, dW, dH, bExplicit );
		const bool bRaster = pSvg != NULL && hm_svg_rasterize( pSvg, 20, 20, &rgba[ 0 ] );
		const unsigned char* pMid = &rgba[ ( 10 * 20 + 10 ) * 4 ];
		CHECK( bSize && dW == 10.0 && dH == 10.0 && !bExplicit && bRaster
		       && pMid[ 0 ] == 255 && pMid[ 1 ] == 0 && pMid[ 2 ] == 0 && pMid[ 3 ] == 255 && rgba[ 3 ] == 255,
		       "svgcase a 10 x 10 svg written without width / height has that intrinsic size and says so; rasterized to 20 x 20 its centre is opaque red" );
		hm_svg_free( pSvg );
		void* pCircle = hm_svg_parse( "<svg width='24' height='12' viewBox='0 0 24 12'><circle cx='12' cy='6' r='5' fill='white'/></svg>" );
		std::vector< unsigned char > rgba2( 24 * 12 * 4, 9 );
		const bool bSize2 = pCircle != NULL && hm_svg_intrinsic_size( pCircle, dW, dH, bExplicit );
		const bool bRaster2 = pCircle != NULL && hm_svg_rasterize( pCircle, 24, 12, &rgba2[ 0 ] );
		const unsigned char* pCirclePx = &rgba2[ ( 6 * 24 + 12 ) * 4 ];
		CHECK( bSize2 && dW == 24.0 && dH == 12.0 && bExplicit && bRaster2
		       && pCirclePx[ 0 ] == 255 && pCirclePx[ 1 ] == 255 && pCirclePx[ 2 ] == 255 && pCirclePx[ 3 ] == 255 && rgba2[ 3 ] == 0,
		       "svgcase an svg with width / height has that size; a white circle's centre is opaque white, its corner transparent" );
		hm_svg_free( pCircle );
		void* pLine = hm_svg_parse( "<svg viewBox='0 0 10 10'><path d='M0 5H10' stroke='#00ff00' stroke-width='2' fill='none'/></svg>" );
		std::vector< unsigned char > rgba3( 20 * 20 * 4, 0 );
		const bool bRaster3 = pLine != NULL && hm_svg_rasterize( pLine, 20, 20, &rgba3[ 0 ] );
		const unsigned char* pS = &rgba3[ ( 10 * 20 + 5 ) * 4 ];
		const unsigned char* pOff = &rgba3[ ( 2 * 20 + 5 ) * 4 ];
		CHECK( bRaster3 && pS[ 0 ] == 0 && pS[ 1 ] == 255 && pS[ 2 ] == 0 && pS[ 3 ] == 255 && pOff[ 3 ] == 0,
		       "svgcase a 2px stroke rasterized at 2x is 4 device px wide: its centre row is exact, far from it transparent" );
		hm_svg_free( pLine );
		void* pBad = hm_svg_parse( "not an svg" );
		void* pEmpty = hm_svg_parse( "<svg xmlns='http://www.w3.org/2000/svg'></svg>" );
		void* pSquare = hm_svg_parse( "<svg viewBox='0 0 4 4'><rect width='4' height='4'/></svg>" );
		unsigned char ary[ 4 ] = { 9, 9, 9, 9 };
		const bool bNone = pBad == NULL && pEmpty == NULL && !hm_svg_rasterize( NULL, 2, 2, ary )
		                   && pSquare != NULL && !hm_svg_rasterize( pSquare, 0, 4, ary ) && !hm_svg_rasterize( pSquare, 4, 0, ary ) && ary[ 0 ] == 9;
		hm_svg_free( pBad );
		hm_svg_free( pEmpty );
		hm_svg_free( pSquare );
		hm_svg_free( NULL );
		CHECK( bNone, "svgcase text that is not an svg, or an svg without a size, parses to nothing; a NULL handle or a 0 size rasterizes nothing" );
		// the placement properties
		const wchar_t* szCss = L".a { background-size: contain; } .b { background-size: 60%; }"
			L" .c { background-size: 24rpx 24rpx; background-position: center; } .d { background-size: cover; background-position: left 10px; background-repeat: repeat-x; }"
			L" .e { background: url(x.png) no-repeat; } .f { background: #ff0000; background-image: url(\"/image/pic_blue.png\"); background-position: 0 0; }"
			L" .g { background-image: url(  '/image/pic_red.png'  ); background-size: 10px; background-position: top right; }"
			L" .h { background-size: 100% auto; background-position: 50% 50%; background-repeat: repeat-y; } .i { background-image: url(/a.png); background: #00ff00; }";
		const wchar_t* szTree = L"<view class=\"a\"/><view class=\"b\"/><view class=\"c\"/><view class=\"d\"/><view class=\"e\"/><view class=\"f\"/><view class=\"g\"/><view class=\"h\"/><view class=\"i\"/>";
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( szCss, sheet );
		hm_wxml_parse( szTree, &root, hm_wxml_ctx() );
		hm_wxss_ctx ctx;
		ctx.m_dDesignWidth = 375.0;
		ctx.m_dViewportH = 667.0;
		const bool bComputed = hm_wxss_compute( sheet, &root, ctx );
		hm_css_node* pA = _find_cls( &root, L"a" ); hm_css_node* pB = _find_cls( &root, L"b" );
		hm_css_node* pNC = _find_cls( &root, L"c" ); hm_css_node* pD = _find_cls( &root, L"d" );
		hm_css_node* pE = _find_cls( &root, L"e" ); hm_css_node* pF = _find_cls( &root, L"f" );
		hm_css_node* pG = _find_cls( &root, L"g" ); hm_css_node* pH = _find_cls( &root, L"h" );
		hm_css_node* pI = _find_cls( &root, L"i" );
		const bool bStyles = pA && pB && pNC && pD && pE && pF && pG && pH && pI
			&& pA->m_style.m_eBgSize == HM_CSS_BG_SIZE_CONTAIN && pA->m_style.m_eBgRepeat == HM_CSS_BG_TILE && pA->m_style.m_bgPos[ 0 ].IsPercent() && pA->m_style.m_bgPos[ 0 ].m_dValue == 0.0
			&& pB->m_style.m_eBgSize == HM_CSS_BG_SIZE_LENGTHS && pB->m_style.m_bgSize[ 0 ].IsPercent() && pB->m_style.m_bgSize[ 0 ].m_dValue == 60.0 && pB->m_style.m_bgSize[ 1 ].IsAuto()
			&& pNC->m_style.m_eBgSize == HM_CSS_BG_SIZE_LENGTHS && pNC->m_style.m_bgSize[ 0 ].IsPx() && pNC->m_style.m_bgSize[ 0 ].m_dValue == 12.0
			&& pNC->m_style.m_bgPos[ 0 ].m_dValue == 50.0 && pNC->m_style.m_bgPos[ 1 ].m_dValue == 50.0
			&& pD->m_style.m_eBgSize == HM_CSS_BG_SIZE_COVER && pD->m_style.m_bgPos[ 0 ].IsPercent() && pD->m_style.m_bgPos[ 0 ].m_dValue == 0.0
			&& pD->m_style.m_bgPos[ 1 ].IsPx() && pD->m_style.m_bgPos[ 1 ].m_dValue == 10.0 && pD->m_style.m_eBgRepeat == HM_CSS_BG_TILE_X
			&& pE->m_style.m_strBackgroundImage.empty()   // the shorthand with more behind the url: skipped, no picture
			&& pF->m_style.m_bBackground && pF->m_style.m_strBackgroundImage == L"/image/pic_blue.png" && pF->m_style.m_bgPos[ 0 ].IsPx() && pF->m_style.m_bgPos[ 0 ].m_dValue == 0.0
			&& pG->m_style.m_strBackgroundImage == L"/image/pic_red.png" && pG->m_style.m_bgSize[ 0 ].m_dValue == 10.0
			&& pG->m_style.m_bgPos[ 0 ].m_dValue == 100.0 && pG->m_style.m_bgPos[ 1 ].m_dValue == 0.0
			&& pH->m_style.m_bgSize[ 0 ].IsPercent() && pH->m_style.m_bgSize[ 0 ].m_dValue == 100.0 && pH->m_style.m_bgSize[ 1 ].IsAuto() && pH->m_style.m_eBgRepeat == HM_CSS_BG_TILE_Y
			&& pI->m_style.m_bBackground && pI->m_style.m_strBackgroundImage.empty();   // the color shorthand resets the picture ( css )
		CHECK( bComputed && bStyles, "svgcase background-size / position / repeat parsed: contain, a percentage, rpx lengths, cover; keywords folded ( center = 50%, top right = 0 / 100 ), 0 0 = px; url() quotes stripped; the shorthand with more than the url skipped, the color shorthand resets the picture" );
		hm_css_style st;
		std::vector< std::string > diags;
		const bool bRound = hm_wxss_apply_declaration( L"background-size", L"round", ctx, st, &diags );
		const bool bFour = hm_wxss_apply_declaration( L"background-position", L"3px 4px 5px", ctx, st, &diags );
		const bool bShort = hm_wxss_apply_declaration( L"background", L"url(a.png) no-repeat", ctx, st, &diags );
		CHECK( !bRound && !bFour && !bShort && diags.size() == 3, "svgcase background-size: round, a 4-value position and a shorthand with more than the url are skipped, each named in the diagnostics" );
		hm_bg_fit fit = hm_wcmp_bgfit_of( pD->m_style );
		hm_bg_fit fitDef = hm_wcmp_bgfit_of( hm_css_style() );
		CHECK( fit.m_eSize == HM_BG_SIZE_COVER && !fit.IsStretch() && fit.m_bPosPct[ 0 ] == true && fit.m_dPos[ 0 ] == 0.0
		       && fit.m_bPosPct[ 1 ] == false && fit.m_dPos[ 1 ] == 10.0 && fit.m_eRepeat == HM_BG_TILE_X
		       && fitDef.m_eSize == HM_BG_SIZE_AUTO && fitDef.m_eRepeat == HM_BG_TILE && hm_bg_fit().IsStretch(),
		       "svgcase the style's placement as the renderer takes it: cover, at the left, 10px down, repeat-x; an unstyled background picture is auto / repeat, a picture of a json skin stretches" );
	}
	// ---- transform: translate ( step 4-4 ): the parser keeps the translate of a
	// function list it can apply and refuses one it cannot; visibility and
	// pointer-events; the paint / hit verdicts the document derives from the
	// cascade. the numbers are those measured in the devtools ----
	{
		printf( "xformcase: begin\n" );
		hm_css_style st;
		hm_wxss_ctx ctx;
		ctx.m_dDesignWidth = 375.0;
		ctx.m_dViewportH = 667.0;
		std::vector< std::string > diags, diagsNone;
		const bool bPct = hm_wxss_apply_declaration( L"transform", L"translate(-50%, -50%)", ctx, st, &diagsNone )
		                  && st.m_transform.m_x.IsPercent() && st.m_transform.m_x.m_dValue == -50.0
		                  && st.m_transform.m_y.IsPercent() && st.m_transform.m_y.m_dValue == -50.0 && !st.m_transform.m_bUnsupported;
		const bool bPx = hm_wxss_apply_declaration( L"transform", L"translate(10px)", ctx, st, &diagsNone )
		                 && st.m_transform.m_x.IsPx() && st.m_transform.m_x.m_dValue == 10.0 && st.m_transform.m_y.IsPx() && st.m_transform.m_y.m_dValue == 0.0;
		const bool bY = hm_wxss_apply_declaration( L"transform", L"translateY(5px)", ctx, st, &diagsNone )
		                && st.m_transform.m_x.IsPx() && st.m_transform.m_x.m_dValue == 0.0 && st.m_transform.m_y.m_dValue == 5.0;
		const bool bX = hm_wxss_apply_declaration( L"transform", L"translateX( 10px )", ctx, st, &diagsNone )
		                && st.m_transform.m_x.m_dValue == 10.0 && st.m_transform.m_y.m_dValue == 0.0;
		const bool bRpx = hm_wxss_apply_declaration( L"transform", L"translate(20rpx)", ctx, st, &diagsNone ) && st.m_transform.m_x.m_dValue == 10.0;
		const bool bNone = hm_wxss_apply_declaration( L"transform", L"none", ctx, st, &diagsNone ) && st.m_transform.m_x.IsAuto() && st.m_transform.m_y.IsAuto();
		CHECK( bPct && bPx && bY && bX && bRpx && bNone && diagsNone.empty(),
		       "xformcase translate( x [, y] ) / translateX / translateY: lengths ( rpx as at 375 ) or percentages of the own box, a missing second value 0, none = nothing" );
		const bool bScale = hm_wxss_apply_declaration( L"transform", L"translate(-50%, -50%) scale(1)", ctx, st, &diags )
		                    && st.m_transform.m_x.m_dValue == -50.0 && !st.m_transform.m_bUnsupported && diags.size() == 1;
		diags.clear();
		hm_css_style stBad;
		const bool bRot = !hm_wxss_apply_declaration( L"transform", L"rotate(45deg) translate(10px)", ctx, stBad, &diags ) && stBad.m_transform.m_bUnsupported;
		const bool bTwo = !hm_wxss_apply_declaration( L"transform", L"translate(10px) translate(5px)", ctx, stBad, &diags ) && stBad.m_transform.m_bUnsupported;
		const bool bFoo = !hm_wxss_apply_declaration( L"transform", L"translate(foo)", ctx, stBad, &diags ) && stBad.m_transform.m_bUnsupported && diags.size() == 3;
		CHECK( bScale, "xformcase a function after the translate ( scale ) is ignored and named once in the diagnostics; the translate stays" );
		CHECK( bRot && bTwo && bFoo, "xformcase a function before the translate, a second translate or a bad value: nothing of the declaration applies ( unsupported ), each skipped" );
		hm_css_style stVis;
		const bool bVis = hm_wxss_apply_declaration( L"visibility", L"hidden", ctx, stVis, &diagsNone ) && stVis.m_eVisibility == HM_CSS_VISIBILITY_HIDDEN
		                  && hm_wxss_apply_declaration( L"visibility", L"visible", ctx, stVis, &diagsNone ) && stVis.m_eVisibility == HM_CSS_VISIBILITY_VISIBLE
		                  && !hm_wxss_apply_declaration( L"visibility", L"collapse", ctx, stVis, NULL );
		const bool bPe = hm_wxss_apply_declaration( L"pointer-events", L"none", ctx, stVis, &diagsNone ) && stVis.m_bNoPointerEvents
		                 && hm_wxss_apply_declaration( L"pointer-events", L"auto", ctx, stVis, &diagsNone ) && !stVis.m_bNoPointerEvents
		                 && !hm_wxss_apply_declaration( L"pointer-events", L"x", ctx, stVis, NULL );
		const hm_css_style stDef;
		CHECK( bVis && bPe && stDef.m_transform.m_x.IsAuto() && !stDef.m_transform.m_bUnsupported && stDef.m_eVisibility == HM_CSS_VISIBILITY_VISIBLE
		       && !stDef.m_bNoPointerEvents && stDef.m_dOpacity == 1.0,
		       "xformcase visibility hidden / visible, pointer-events none / auto ( other values skipped ); a fresh style has no transform, is visible, takes taps" );
		// the verdicts: a tree bound with a sheet runs the cascade and the derivation
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( L".hid { visibility: hidden; } .pe { pointer-events: none; } .op { opacity: 0; }", sheet );
		hm_wxml_parse( L"<view class=\"hid\"><view class=\"c1\"/></view><view class=\"pe\"><view class=\"c2\"/></view>"
		               L"<view class=\"op\"><view class=\"c3\"/></view><view class=\"plain\"/>", &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_node *pHid = _find_cls( &root, L"hid" ), *pC1 = _find_cls( &root, L"c1" ), *pPe = _find_cls( &root, L"pe" ), *pC2 = _find_cls( &root, L"c2" ),
		          *pOp = _find_cls( &root, L"op" ), *pC3 = _find_cls( &root, L"c3" ), *pPlain = _find_cls( &root, L"plain" );
		CHECK( pHid && pC1 && pPe && pC2 && pOp && pC3 && pPlain
		       && pHid->m_bNoPaint && pHid->m_bNoHit && pC1->m_bNoPaint && pC1->m_bNoHit
		       && !pPe->m_bNoPaint && pPe->m_bNoHit && !pC2->m_bNoPaint && pC2->m_bNoHit
		       && pOp->m_bNoPaint && !pOp->m_bNoHit && pC3->m_bNoPaint && !pC3->m_bNoHit
		       && !pPlain->m_bNoPaint && !pPlain->m_bNoHit,
		       "xformcase visibility hidden: the box and its subtree are not painted and take no taps; pointer-events none: not hit, painted; opacity 0: not painted, still hit ( css ); nothing of the three on a plain box" );
	}
	// ---- font fallback ( step 7.6 ): a character the primary face lacks is measured
	// and drawn with a fallback face, as a browser does ( measured on the VM: YaHei
	// lacks every emoji, Segoe UI Emoji has them all ) ----
	{
		printf( "fontcase: begin\n" );
		// ---- colour emoji ( step 7.7 ): the colour font is asked, its glyph rasterized through Direct2D, the picture keyed
		{
			printf( "emojicase: begin\n" );
			std::vector< unsigned char > ary;
			const bool bR = hm_emoji_rasterize( L"\U0001F4CD", L"Segoe UI Emoji", 21, RGB( 0x33, 0x33, 0x33 ), 255, ary, 29, 28 );
			int nColour = 0, nInk = 0;
			for ( size_t k = 0; k + 3 < ary.size(); k += 4 ) {
				if ( ary[ k + 3 ] < 128 )
					continue;
				++nInk;
				const int mx = max( ary[ k ], max( ary[ k + 1 ], ary[ k + 2 ] ) ), mn = min( ary[ k ], min( ary[ k + 1 ], ary[ k + 2 ] ) );
				if ( mx - mn > 24 )
					++nColour;
			}
			// a monochrome glyph of the colour font takes the brush colour: the check mark in green
			std::vector< unsigned char > aryCheck;
			const bool bRCheck = hm_emoji_rasterize( L"\u2713", L"Segoe UI Emoji", 21, RGB( 0x07, 0xc1, 0x60 ), 255, aryCheck, 18, 28 );
			int nGreen = 0;
			for ( size_t k = 0; k + 3 < aryCheck.size(); k += 4 ) {
				if ( aryCheck[ k + 3 ] < 128 )
					continue;
				if ( aryCheck[ k + 1 ] > aryCheck[ k ] + 40 && aryCheck[ k + 1 ] > aryCheck[ k + 2 ] + 20 )
					++nGreen;
			}
			const unsigned int uId1 = hm_wcmp_emoji_id( L"\U0001F4CD", L"Segoe UI Emoji", 21, RGB( 0, 0, 0 ) );
			const bool bFaces = hm_emoji_face_is_color( L"Segoe UI Emoji" ) && !hm_emoji_face_is_color( L"Segoe UI Symbol" )
			                    && !hm_emoji_face_is_color( L"Microsoft YaHei UI" );
			const bool bIds = uId1 == hm_wcmp_emoji_id( L"\U0001F4CD", L"Segoe UI Emoji", 21, RGB( 0, 0, 0 ) )
			                  && uId1 != hm_wcmp_emoji_id( L"\U0001F4CD", L"Segoe UI Emoji", 22, RGB( 0, 0, 0 ) )
			                  && uId1 != hm_wcmp_emoji_id( L"\U0001F4CD", L"Segoe UI Emoji", 21, RGB( 0, 0, 1 ) )
			                  && ( uId1 & 0xFF000000 ) == HM_WCMP_RAWID_EMOJI_BASE;
			CHECK( bFaces && bIds && bR && nInk > 50 && nColour >= 40 && bRCheck && nGreen >= 10,
			       "emojicase Segoe UI Emoji is a colour font, Segoe UI Symbol and YaHei are not; the pin rasterized through Direct2D is coloured, a check mark of the same face takes the brush colour; the picture's id follows the text, the size and the colour" );
		}
		hm_css_text_metrics_i* pMetrics = hm_css_shared_metrics();
		const bool bGlyph = pMetrics && !pMetrics->HasGlyph( 12.0, 400, 0x1F4CD, L"Microsoft YaHei UI" )
		                     && pMetrics->HasGlyph( 12.0, 400, 0x1F4CD, L"Segoe UI Emoji" )
		                     && pMetrics->HasGlyph( 12.0, 400, (unsigned int)'A', L"Microsoft YaHei UI" );
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( L".a { font-size: 12px; } .b { font-size: 12px; }", sheet );
		hm_wxml_parse( L"<view class=\"a\">\U0001F4CD Somewhere</view><view class=\"b\">AB</view>", &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_node* pA = _find_cls( &root, L"a" ), *pB = _find_cls( &root, L"b" );
		const bool bRuns = pA && pB && pA->m_textruns.size() == 2 && pA->m_textruns[ 0 ].m_nFrom == 0 && pA->m_textruns[ 0 ].m_nLen == 2
		                   && pA->m_textruns[ 0 ].m_strFace == L"Segoe UI Emoji" && pA->m_textruns[ 0 ].m_dX == 0.0
		                   && pA->m_textruns[ 1 ].m_nFrom == 2 && pA->m_textruns[ 1 ].m_nLen == 10 && pA->m_textruns[ 1 ].m_strFace == L"Microsoft YaHei UI"
		                   && fabs( pA->m_textruns[ 1 ].m_dX - pA->m_textruns[ 0 ].m_dW ) < 0.01 && pB->m_textruns.empty();
		const double dW = pMetrics ? pMetrics->Measure( L"\U0001F4CD Somewhere", 12.0, 400, -1.0, L"Microsoft YaHei UI" ).m_dW : 0.0;
		CHECK( bGlyph && bRuns && pA && fabs( pA->m_dTextW - dW ) < 0.6,
		       "fontcase YaHei lacks the pin and Segoe UI Emoji has it: the text is split into a run in that face and a run in the primary face, each on the heels of the last, the runs' advance is the layout\'s measure of the whole text; a text the face covers has no runs" );
	}
	// ---- <image mode> ( roadmap step 2 ): the mode is bound ( a binding too ), the picture's
	// ratio sizes a widthFix / heightFix box ( the picture's own size is the loader's word: set by hand here ),
	// a stretching flex row leaves such an image alone, a picture that never loads keeps the default height
	{
		printf( "imgcase: begin\n" );
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( L".a { width: 100px; } .row { display: flex; align-items: stretch; height: 120px; } .d { width: 100px; }"
		               L" .e { width: 100px; } .c { height: 40px; } .f { width: 300px; height: 60px; } .g { width: 50px; height: 50px; }", sheet );
		hm_wxml_parse( L"<image class=\"a\" src=\"/image/pic_wide.png\" mode=\"widthFix\"/>"
		               L"<image class=\"b\" src=\"/image/pic_wide.png\" mode=\"widthFix\"/>"
		               L"<view class=\"row\"><image class=\"d\" src=\"/image/pic_wide.png\" mode=\"widthFix\"/></view>"
		               L"<image class=\"e\" src=\"/image/nope.png\" mode=\"widthFix\"/>"
		               L"<image class=\"c\" src=\"/image/pic_wide.png\" mode=\"heightFix\"/>"
		               L"<image class=\"f\" src=\"/image/pic_quads.png\" mode=\"{{m}}\"/>"
		               L"<image class=\"g\" src=\"/image/pic_quads.png\" mode=\"bottom right\"/>"
		               L"<image class=\"h\" src=\"/image/pic_quads.png\" mode=\"nonsense\"/>", &root, hm_wxml_ctx() );
		hm_js_value data;
		hm_wxss_string strErr;
		const bool bData = hm_js_parse_json( L"{ \"m\": \"aspectFill\" }", data, &strErr );
		hm_wcmp_bind_tree( &root, &sheet, &data, 375.0, 667.0 );
		hm_css_node *pA = _find_cls( &root, L"a" ), *pB = _find_cls( &root, L"b" ), *pD = _find_cls( &root, L"d" ), *pE = _find_cls( &root, L"e" ),
		          *pC = _find_cls( &root, L"c" ), *pF = _find_cls( &root, L"f" ), *pG = _find_cls( &root, L"g" ), *pH = _find_cls( &root, L"h" );
		// the loader would read the picture's size ( hm_wcmp_sync_pics ): a 100 x 50 picture, a 200 x 150 one, none for the missing file
		hm_css_node* aryWide[] = { pA, pB, pD, pC };
		for ( int i = 0; i < 4; ++i ) { if ( aryWide[ i ] ) { aryWide[ i ]->m_dImgW = 100.0; aryWide[ i ]->m_dImgH = 50.0; } }
		if ( pF ) { pF->m_dImgW = 200.0; pF->m_dImgH = 150.0; }
		if ( pG ) { pG->m_dImgW = 200.0; pG->m_dImgH = 150.0; }
		const bool bModes = pA && pB && pD && pE && pC && pF && pG && pH && pA->m_eImgMode == HM_CSS_IMG_WIDTH_FIX && pD->m_eImgMode == HM_CSS_IMG_WIDTH_FIX
		                    && pC->m_eImgMode == HM_CSS_IMG_HEIGHT_FIX && pF->m_eImgMode == HM_CSS_IMG_ASPECT_FILL && pG->m_eImgMode == HM_CSS_IMG_BOTTOM_RIGHT
		                    && pH->m_eImgMode == HM_CSS_IMG_SCALE_TO_FILL && _find_cls( &root, L"row" ) && _find_cls( &root, L"row" )->m_eImgMode == HM_CSS_IMG_SCALE_TO_FILL
		                    && hm_css_img_mode_of( L"top left" ) == HM_CSS_IMG_TOP_LEFT && hm_css_img_mode_of( L"center" ) == HM_CSS_IMG_CENTER
		                    && hm_css_img_mode_of( L"heightFix" ) == HM_CSS_IMG_HEIGHT_FIX && hm_css_img_mode_of( L"" ) == HM_CSS_IMG_SCALE_TO_FILL;
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		const bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		// ( images stack as blocks at x 0; a flex item's x / y are its place inside the row, which sits at page y 210 )
		const bool bBoxes = bLayout && _box_is( pA, 0, 0, 100, 50 ) && _box_is( pB, 0, 50, 320, 160 ) && _box_is( pD, 0, 0, 100, 50 )
		                    && _box_is( pE, 0, 330, 100, 240 ) && _box_is( pC, 0, 570, 80, 40 ) && _box_is( pF, 0, 610, 300, 60 )
		                    && _box_is( pG, 0, 670, 50, 50 ) && _box_is( pH, 0, 720, 320, 240 );
		{
			hm_css_node* ary[] = { pA, pB, pD, pE, pC, pF, pG, pH };
			const wchar_t* names[] = { L"a", L"b", L"d", L"e", L"c", L"f", L"g", L"h" };
			printf( "      boxes:" );
			for ( int i = 0; i < 8; ++i ) printf( " %ls %.0f,%.0f %.0fx%.0f;", names[ i ], ary[ i ] ? ary[ i ]->m_dX : -1.0, ary[ i ] ? ary[ i ]->m_dY : -1.0, ary[ i ] ? ary[ i ]->m_dW : -1.0, ary[ i ] ? ary[ i ]->m_dH : -1.0 );
			printf( "\n" );
		}
		CHECK( bData && bModes, "imgcase the mode is read from the attribute or its binding, every name of the component table maps, an unknown one is scaleToFill" );
		CHECK( bBoxes, "imgcase widthFix: the height is the width by the picture's ratio ( 100 wide, a 2:1 picture: 50 high; no width: 320 x 160 ), heightFix the other way; inside a stretching flex row the image keeps 50; a picture that never loads leaves the default 240" );
	}
	// ---- the css border ( roadmap step 3 ): the shorthand in any order, the 1-4 value spread, the per-edge
	// longhands, none / 0; the widths fold into the layout's padding ( the content box lies inside the border )
	{
		printf( "bordercase: begin\n" );
		{
			hm_css_style st;
			hm_wxss_ctx c;
			std::vector< std::string > diags;
			const bool b1 = hm_wxss_apply_declaration( L"border-bottom", L"1px solid #00ff00", c, st, &diags );
			const bool b2 = hm_wxss_apply_declaration( L"border-top-width", L"5px", c, st, &diags );
			const bool b3 = hm_wxss_apply_declaration( L"border-top-style", L"solid", c, st, &diags );
			const bool b4 = hm_wxss_apply_declaration( L"border-width", L"1px 2px 3px 4px", c, st, &diags );
			printf( "      direct: bottom %d top-width %d top-style %d width %d -> styles %d %d %d %d widths %.1f %.1f %.1f %.1f diags %d\n", (int)b1, (int)b2, (int)b3, (int)b4,
			        (int)st.m_border.m_styles[ 0 ], (int)st.m_border.m_styles[ 1 ], (int)st.m_border.m_styles[ 2 ], (int)st.m_border.m_styles[ 3 ],
			        st.m_border.m_widths[ 0 ].m_dValue, st.m_border.m_widths[ 1 ].m_dValue, st.m_border.m_widths[ 2 ].m_dValue, st.m_border.m_widths[ 3 ].m_dValue, (int)diags.size() );
		}
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( L".a { width: 100px; padding: 10px; border: 1px solid #ff0000; }"
		               L" .b { width: 100px; padding: 10px; box-sizing: border-box; border: 2rpx solid rgba(0,0,0,0.5); }"
		               L" .c { border-bottom: 1px solid #00ff00; border-top: none; }"
		               L" .d { height: 10px; border-width: 1px 2px 3px 4px; border-style: solid dashed none solid; border-color: #010203 #040506 #070809 #0a0b0c; }"
		               L" .e { border: 0; } .f { border: thin dashed blue; } .g { border-top-color: #112233; border-top-width: 5px; border-top-style: solid; }"
		               L" .h { border: none; } .i { border: 1px solid var(--c, #123456); } .j { border: 2px red; }", sheet );
		hm_wxml_parse( L"<view class=\"a\"/><view class=\"b\"/><view class=\"c\"/><view class=\"d\"/><view class=\"e\"/><view class=\"f\"/>"
		               L"<view class=\"g\"/><view class=\"h\"/><view class=\"i\"/><view class=\"j\"/>", &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 375.0, 667.0 );
		hm_css_node *pA = _find_cls( &root, L"a" ), *pB = _find_cls( &root, L"b" ), *pC = _find_cls( &root, L"c" ), *pD = _find_cls( &root, L"d" ),
		          *pE = _find_cls( &root, L"e" ), *pF = _find_cls( &root, L"f" ), *pG = _find_cls( &root, L"g" ), *pH = _find_cls( &root, L"h" ),
		          *pI = _find_cls( &root, L"i" ), *pJ = _find_cls( &root, L"j" );
		const bool bParse = pA && pB && pC && pD && pE && pF && pG && pH && pI && pJ
		                    && pA->m_style.m_border.HasAny() && pA->m_style.m_border.Width( 0, 375.0 ) == 1.0 && pA->m_style.m_border.m_styles[ 2 ] == HM_CSS_BORDER_SOLID
		                    && pA->m_style.m_border.m_colors[ 3 ] == RGB( 0xff, 0x00, 0x00 )
		                    && pB->m_style.m_border.Width( 1, 375.0 ) == 1.0 && pB->m_style.m_border.m_colors[ 0 ].m_a == 128   // 2rpx at 375 is 1px
		                    && pC->m_style.m_border.Width( 2, 375.0 ) == 1.0 && pC->m_style.m_border.m_colors[ 2 ] == RGB( 0x00, 0xff, 0x00 )
		                    && pC->m_style.m_border.m_styles[ 0 ] == HM_CSS_BORDER_NONE && pC->m_style.m_border.m_styles[ 1 ] == HM_CSS_BORDER_NONE
		                    && pD->m_style.m_border.Width( 0, 375.0 ) == 1.0 && pD->m_style.m_border.Width( 1, 375.0 ) == 2.0 && pD->m_style.m_border.Width( 2, 375.0 ) == 0.0
		                    && pD->m_style.m_border.Width( 3, 375.0 ) == 4.0 && pD->m_style.m_border.m_styles[ 1 ] == HM_CSS_BORDER_DASHED && pD->m_style.m_border.m_styles[ 2 ] == HM_CSS_BORDER_NONE
		                    && pD->m_style.m_border.m_colors[ 0 ] == RGB( 0x01, 0x02, 0x03 ) && pD->m_style.m_border.m_colors[ 3 ] == RGB( 0x0a, 0x0b, 0x0c )
		                    && !pE->m_style.m_border.HasAny() && pF->m_style.m_border.Width( 0, 375.0 ) == 1.0 && pF->m_style.m_border.m_styles[ 0 ] == HM_CSS_BORDER_DASHED
		                    && pF->m_style.m_border.m_colors[ 0 ] == RGB( 0x00, 0x00, 0xff )
		                    && pG->m_style.m_border.Width( 0, 375.0 ) == 5.0 && pG->m_style.m_border.Width( 1, 375.0 ) == 0.0 && pG->m_style.m_border.m_colors[ 0 ] == RGB( 0x11, 0x22, 0x33 )
		                    && !pH->m_style.m_border.HasAny() && pI->m_style.m_border.m_colors[ 0 ] == RGB( 0x12, 0x34, 0x56 )
		                    && pJ->m_style.m_border.m_colors[ 0 ] == RGB( 0xff, 0x00, 0x00 ) && pJ->m_style.m_border.m_styles[ 0 ] == HM_CSS_BORDER_NONE;   // a colour alone styles nothing
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		const bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		// the content box inside the border: a 100 wide + 10 padding + 1 border each side is 122; border-box stays 100; the heights follow
		// ( d's bottom style is none: its 3px count for nothing - 10 + 1 )
		const bool bBoxes = bLayout && _box_is( pA, 0, 0, 122, 22 ) && _box_is( pB, 0, 22, 100, 22 ) && _box_is( pC, 0, 44, 375, 1 )
		                    && _box_is( pD, 0, 45, 375, 11 ) && _box_is( pG, 0, 58, 375, 5 );
		printf( "      boxes: a %.0fx%.0f b %.0fx%.0f c %.0fx%.0f d %.0fx%.0f e %.0fx%.0f f %.0fx%.0f g %.0fx%.0f\n",
		        pA->m_dW, pA->m_dH, pB->m_dW, pB->m_dH, pC->m_dW, pC->m_dH, pD->m_dW, pD->m_dH, pE->m_dW, pE->m_dH, pF->m_dW, pF->m_dH, pG->m_dW, pG->m_dH );
		CHECK( bParse, "bordercase the shorthand in any order ( a colour alone styles nothing ), the 1-4 value spread, the per-edge longhands, none / 0, thin, var(): every edge's width, style and colour as css" );
		CHECK( bBoxes, "bordercase the widths fold into the layout's padding: 100 + 10 padding + 1 border is 122 wide ( content-box ), 100 border-box stays 100, a bottom border is a pixel of height" );
	}
	// ---- the css linear gradient ( roadmap step 3 ): background(-image): linear-gradient( angle, stops )
	{
		printf( "gradientcase: begin\n" );
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( L".a { background: linear-gradient(135deg, #bbb, #ddd, #bbb); } .b { background-image: linear-gradient(180deg, #f8f9fa 0%, #ffffff 100%); }"
		               L" .c { background: linear-gradient(to right, red, blue); } .d { background: #fff; } .e { background: url(/image/pic_red.png); }"
		               L" .f { background: linear-gradient(45deg, rgba(255,0,0,0.5) 20%, #00ff00); } .g { background: linear-gradient(to bottom left, red, blue); }"
		               L" .h { background: linear-gradient(135deg, #07c160, #06ad56); }", sheet );
		hm_wxml_parse( L"<view class=\"a\"/><view class=\"b\"/><view class=\"c\"/><view class=\"d\"/><view class=\"e\"/><view class=\"f\"/><view class=\"g\"/><view class=\"h\"/>", &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 375.0, 667.0 );
		hm_css_node *pA = _find_cls( &root, L"a" ), *pB = _find_cls( &root, L"b" ), *pC = _find_cls( &root, L"c" ), *pD = _find_cls( &root, L"d" ),
		          *pE = _find_cls( &root, L"e" ), *pF = _find_cls( &root, L"f" ), *pG = _find_cls( &root, L"g" ), *pH = _find_cls( &root, L"h" );
		const hm_css_gradient& ga = pA->m_style.m_gradient;
		const bool bParse = pA && pB && pC && pD && pE && pF && pG && pH
		                    && pA->m_style.m_bGradient && ga.m_dAngle == 135.0 && ga.m_stops.size() == 3 && ga.m_stops[ 0 ].m_dPos == 0.0 && ga.m_stops[ 1 ].m_dPos == 50.0 && ga.m_stops[ 2 ].m_dPos == 100.0
		                    && ga.m_stops[ 0 ].m_clr == RGB( 0xbb, 0xbb, 0xbb ) && ga.m_stops[ 1 ].m_clr == RGB( 0xdd, 0xdd, 0xdd )
		                    && pB->m_style.m_bGradient && pB->m_style.m_gradient.m_dAngle == 180.0 && pB->m_style.m_gradient.m_stops[ 0 ].m_dPos == 0.0 && pB->m_style.m_gradient.m_stops[ 1 ].m_dPos == 100.0
		                    && pC->m_style.m_bGradient && pC->m_style.m_gradient.m_dAngle == 90.0 && pC->m_style.m_gradient.m_stops[ 0 ].m_clr == RGB( 0xff, 0x00, 0x00 )
		                    && !pD->m_style.m_bGradient && !pE->m_style.m_bGradient && !pE->m_style.m_strBackgroundImage.empty()
		                    && pF->m_style.m_gradient.m_dAngle == 45.0 && pF->m_style.m_gradient.m_stops[ 0 ].m_dPos == 20.0 && pF->m_style.m_gradient.m_stops[ 0 ].m_clr.m_a == 128
		                    && pF->m_style.m_gradient.m_stops[ 1 ].m_dPos == 100.0
		                    && pG->m_style.m_gradient.m_dAngle == 225.0 && pH->m_style.m_gradient.m_stops.size() == 2 && pH->m_style.m_gradient.m_stops[ 1 ].m_clr == RGB( 0x06, 0xad, 0x56 );
		CHECK( bParse, "gradientcase linear-gradient: the angle in degrees or 'to' keywords ( to right = 90, to bottom left = 225 ), two and more stops, positions in percent or spread evenly, a translucent stop keeps its alpha; a colour or a url background is no gradient" );
	}
	// ---- the structural pseudo-classes ( roadmap step 3 ): :last-child / :first-child / :nth-child over the
	// parent's rendered children - a wx:for template and a dropped wx:if are not in the DOM, a <block> is
	// transparent, a display: none one is
	{
		printf( "nthcase: begin\n" );
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( L".item { color: #000000; } .item:last-child { color: #ff0000; } .item:first-child { background: #00ff00; }"
		               L" .it { color: #010101; } .it:nth-child(2n+1) { color: #121212; } .it:nth-child(2) { border-top: 1px solid #123456; }"
		               L" .it:nth-last-child(2) { color: #234567; }"
		               L" .row { color: #000000; } .row:nth-child(2) { color: #0000ff; } .row:nth-child(odd) { border-top: 1px solid #654321; }", sheet );
		hm_wxml_parse( L"<view class=\"list\"><view class=\"item\" wx:for=\"{{items}}\"/><view class=\"hid\" wx:if=\"{{false}}\"/><view class=\"item\"/></view>"
		               L"<view class=\"list2\"><block><view class=\"it\"/><view class=\"it\"/><view class=\"it\"/></block><view class=\"it\"/></view>"
		               L"<view class=\"list3\"><view class=\"row\" style=\"display: none\"/><view class=\"row\"/><view class=\"row\"/></view>", &root, hm_wxml_ctx() );
		hm_js_value data;
		hm_wxss_string strErr;
		const bool bData = hm_js_parse_json( L"{ \"items\": [ 1, 2, 3 ] }", data, &strErr );
		hm_wcmp_bind_tree( &root, &sheet, &data, 375.0, 667.0 );
		hm_css_node *pList = _find_cls( &root, L"list" ), *pList2 = _find_cls( &root, L"list2" ), *pList3 = _find_cls( &root, L"list3" );
		// list: three clones, the template, a dropped wx:if, one more item: the first clone is first-child
		// ( green ), the plain item is last-child ( red ); the template and the dropped node are not in the DOM
		bool bItems = pList && pList->m_containerChildren.size() == 6;
		hm_css_node* pFirst = NULL; hm_css_node* pLast = NULL;
		if ( bItems ) {
			pFirst = pList->m_containerChildren[ 0 ];
			pLast = pList->m_containerChildren[ 5 ];
			bItems = pFirst->m_bLoopIns && pLast->m_strTag == _T( "view" ) && !pLast->m_bLoopIns && !pLast->m_bHidden
			         && pList->m_containerChildren[ 3 ]->m_bLoopTpl && pList->m_containerChildren[ 4 ]->m_bHidden;
		}
		const bool bColours = bItems && pFirst->m_style.m_clrText == RGB( 0x00, 0x00, 0x00 ) && pFirst->m_style.m_bBackground && pFirst->m_style.m_clrBackground == RGB( 0x00, 0xff, 0x00 )
		                      && pLast->m_style.m_clrText == RGB( 0xff, 0x00, 0x00 ) && !pLast->m_style.m_bBackground
		                      && pList->m_containerChildren[ 1 ]->m_style.m_clrText == RGB( 0x00, 0x00, 0x00 );
		// list2: a <block> is transparent: the four .it are children 1..4 of the list - the odd ones #121212, the second has a
		// border, the second from the end ( the third ) is #234567 ( the later rule wins over its odd colour )
		bool bIt = pList2 && pList2->m_containerChildren.size() == 2;
		if ( bIt ) {
			hm_css_node* pBlock = pList2->m_containerChildren[ 0 ];
			bIt = pBlock->m_bTransparent && pBlock->m_containerChildren.size() == 3;
			if ( bIt ) {
				hm_css_node* ary[ 4 ] = { pBlock->m_containerChildren[ 0 ], pBlock->m_containerChildren[ 1 ], pBlock->m_containerChildren[ 2 ], pList2->m_containerChildren[ 1 ] };
				bIt = ary[ 0 ]->m_style.m_clrText == RGB( 0x12, 0x12, 0x12 ) && ary[ 1 ]->m_style.m_clrText == RGB( 0x01, 0x01, 0x01 ) && ary[ 1 ]->m_style.m_border.Width( 0, 375.0 ) == 1.0
				      && ary[ 2 ]->m_style.m_clrText == RGB( 0x23, 0x45, 0x67 ) && ary[ 3 ]->m_style.m_clrText == RGB( 0x01, 0x01, 0x01 );   // the third: odd, then the last-child-but-one rule wins
			}
		}
		// list3: a display: none row is in the DOM: the visible rows are children 2 and 3 ( the second blue, both odd? no: 2 is even, 3 odd )
		bool bRows = pList3 && pList3->m_containerChildren.size() == 3;
		if ( bRows ) {
			hm_css_node* r1 = pList3->m_containerChildren[ 1 ];
			hm_css_node* r2 = pList3->m_containerChildren[ 2 ];
			bRows = r1->m_style.m_clrText == RGB( 0x00, 0x00, 0xff ) && r1->m_style.m_border.Width( 0, 375.0 ) == 0.0
			        && r2->m_style.m_clrText == RGB( 0x00, 0x00, 0x00 ) && r2->m_style.m_border.Width( 0, 375.0 ) == 1.0;
		}
		CHECK( bData && bColours, "nthcase :last-child and :first-child count the parent's rendered children: a wx:for clone can be either, a dropped wx:if is not there, the template is not" );
		CHECK( bIt, "nthcase :nth-child( an+b ) over a <block>'s children as if they were the parent's ( the block has no element ); :nth-last-child counts from the end" );
		CHECK( bRows, "nthcase a display: none element counts ( it is in the DOM )" );
	}
	// ---- a colour with its alpha ( css rgba, an 8-digit hex, transparent ): parsed, kept through the cascade,
	// booked under its own id; WeChat's default pressed look gives way to what the author declared ( measured )
	{
		printf( "colorcase: begin\n" );
		COLORREF clr = 0;
		unsigned char a = 255;
		const bool bParse = hm_wxss_parse_color( L"rgba(0, 0, 0, 0.5)", clr, &a ) && clr == RGB( 0, 0, 0 ) && a == 128
		                    && hm_wxss_parse_color( L"rgba(7,193,96,.1)", clr, &a ) && clr == RGB( 7, 193, 96 ) && a == 26
		                    && hm_wxss_parse_color( L"#00000080", clr, &a ) && clr == RGB( 0, 0, 0 ) && a == 0x80
		                    && hm_wxss_parse_color( L"#0000", clr, &a ) && clr == RGB( 0, 0, 0 ) && a == 0
		                    && hm_wxss_parse_color( L"transparent", clr, &a ) && clr == RGB( 0, 0, 0 ) && a == 0
		                    && hm_wxss_parse_color( L"rgba(0, 0, 0, 50%)", clr, &a ) && a == 128
		                    && hm_wxss_parse_color( L"#ff0000", clr, &a ) && clr == RGB( 255, 0, 0 ) && a == 255
		                    && hm_wxss_parse_color( L"transparent", clr ) && clr == RGB( 0, 0, 0 );
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( L".a { background: rgba(0,0,0,0.5); color: #ff000080; } .b { background-color: rgba(255,255,255,0.2); }"
		               L" .c { color: rgba(0,0,0,0.5) } .w { color: #ffffff } .g { background-color: #07c160; color: #ffffff; }", sheet );
		hm_wxml_parse( L"<view class=\"a\"><view class=\"b\"/><view class=\"c\"/></view>"
		               L"<button class=\"d\"/><button class=\"w\"/><button class=\"g\"/>", &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_node *pA = _find_cls( &root, L"a" ), *pB = _find_cls( &root, L"b" ), *pC = _find_cls( &root, L"c" ),
		          *pD = _find_cls( &root, L"d" ), *pW = _find_cls( &root, L"w" ), *pG = _find_cls( &root, L"g" );
		const bool bStyle = pA && pB && pC && pD && pW && pG
		                    && pA->m_style.m_bBackground && pA->m_style.m_clrBackground == hm_css_color( RGB( 0, 0, 0 ), 128 )
		                    && pA->m_style.m_clrText == hm_css_color( RGB( 255, 0, 0 ), 0x80 ) && pA->m_style.m_bBgColorSet && pA->m_style.m_bTextColorSet
		                    && pB->m_style.m_clrBackground.m_a == 51 && pB->m_style.m_bBgColorSet && !pB->m_style.m_bTextColorSet && pB->m_style.m_clrText == hm_css_color( RGB( 255, 0, 0 ), 0x80 )
		                    && pC->m_style.m_clrText.m_a == 128 && pC->m_style.m_bTextColorSet && pA->m_style.m_clrText == RGB( 255, 0, 0 );   // == compares the rgb, the alpha rides along
		// ( the sheet of a pure case has no builtin styles: a button without an author background has none here - the
		//   10%-black-over-#f8f8f8 of the default look is checked in pixels on the rdtest page )
		const bool bStates = pD && pW && pG && pD->m_stateStyles.size() == 2 && pW->m_stateStyles.size() == 2 && pG->m_stateStyles.size() == 2
		                     && !pD->m_stateStyles[ 0 ].m_bBackground && pD->m_stateStyles[ 0 ].m_clrText == hm_css_color( RGB( 0, 0, 0 ), 153 )   // the default text: rgba(0,0,0,.6)
		                     && pW->m_stateStyles[ 0 ].m_clrText == hm_css_color( RGB( 255, 255, 255 ) ) && !pW->m_stateStyles[ 0 ].m_bBackground   // the author's color stays
		                     && pG->m_stateStyles[ 0 ].m_clrText == hm_css_color( RGB( 255, 255, 255 ) ) && pG->m_stateStyles[ 0 ].m_bBackground && pG->m_stateStyles[ 0 ].m_clrBackground == hm_css_color( RGB( 0x07, 0xc1, 0x60 ) )   // a styled button keeps its look
		                     && pD->m_style.m_clrText == RGB( 0, 0, 0 );
		const unsigned int uOpaque = hm_wcmp_color_id( RGB( 0, 0, 0 ) ), uHalf = hm_wcmp_color_id( RGB( 0, 0, 0 ), 128 );
		const bool bIds = uOpaque == 0x01000000 && ( uHalf & 0xFF000000 ) == HM_WCMP_RAWID_COLORA_BASE && uHalf != uOpaque
		                  && hm_wcmp_color_id( hm_css_color( RGB( 0, 0, 0 ), 128 ) ) == uHalf && hm_wcmp_color_id( hm_css_color( RGB( 0, 0, 0 ) ) ) == uOpaque
		                  && hm_wcmp_color_id( RGB( 0, 0, 0 ), 129 ) != uHalf;
		if ( pA && pB && pC )
			printf( "      .a bg %06X/%d text %06X/%d ( declared %d/%d ); .b bg alpha %d; .c text alpha %d\n", (unsigned)pA->m_style.m_clrBackground.m_clr, (int)pA->m_style.m_clrBackground.m_a,
			        (unsigned)pA->m_style.m_clrText.m_clr, (int)pA->m_style.m_clrText.m_a, (int)pA->m_style.m_bBgColorSet, (int)pA->m_style.m_bTextColorSet,
			        (int)pB->m_style.m_clrBackground.m_a, (int)pC->m_style.m_clrText.m_a );
		CHECK( bParse && bStyle, "colorcase rgba / an 8-digit hex / transparent / a percentage parse with their alpha and the cascade keeps it: background, color ( inherited with its alpha ), the author's declarations are remembered" );
		CHECK( bStates, "colorcase the default pressed look ( 10% black over #f8f8f8, the text rgba(0,0,0,.6) ) applies only where the author declared nothing: a styled button keeps its look ( WeChat, measured )" );
		CHECK( bIds, "colorcase an opaque colour keeps its id, a translucent one is hashed under its own base and follows its alpha" );
	}
	// ---- position: fixed ( step 4-2b ): the viewport is its containing block,
	// it is laid out in viewport coordinates, and it is neither in the flow nor
	// in a scroll container's content extent ----
	{
		printf( "fixedcase: begin\n" );
		const wchar_t* szCss = L".sv { height: 300px; } .card { height: 100px; }"
			L" .bar { position: fixed; left: 0; right: 0; bottom: 0; height: 50px; }"
			L" .mask1 { position: fixed; top: 0; left: 0; right: 0; bottom: 0; }"
			L" .mask2 { position: fixed; left: 0; top: 0; width: 100%; height: 100%; }"
			L" .corner { position: fixed; right: 10px; bottom: 20px; width: 40px; height: 40px; }"
			L" .half { position: fixed; left: 50%; top: 50%; width: 40px; height: 40px; }"
			L" .bare { position: fixed; } .tall { position: fixed; width: 20px; height: 100%; }"
			L" .abs { position: absolute; bottom: 0; height: 10px; }";
		const wchar_t* szTree = L"<scroll-view scroll-y class=\"sv\">"
			L"<view class=\"card\"/><view class=\"card\"/><view class=\"card\"/>"
			L"<view class=\"bar\"/><view class=\"mask1\"/><view class=\"mask2\"/><view class=\"corner\"/>"
			L"<view class=\"half\"/><view class=\"bare\">ab</view><view class=\"tall\"/>"
			L"</scroll-view><view class=\"abs\"/>";
		hm_wxss_sheet sheet;
		hm_css_node root;
		hm_wxss_parse( szCss, sheet );
		hm_wxml_parse( szTree, &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 375.0, 667.0 );
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		hm_css_node* pSv = _find_cls( &root, L"sv" );
		hm_css_node* pBar = _find_cls( &root, L"bar" ), *pMask1 = _find_cls( &root, L"mask1" ), *pMask2 = _find_cls( &root, L"mask2" );
		hm_css_node* pCorner = _find_cls( &root, L"corner" ), *pHalf = _find_cls( &root, L"half" ), *pBare = _find_cls( &root, L"bare" );
		hm_css_node* pTall = _find_cls( &root, L"tall" ), *pAbs = _find_cls( &root, L"abs" );
		bool bOk = bLayout && pSv && pBar && pMask1 && pMask2 && pCorner && pHalf && pBare && pTall && pAbs;
		if ( bOk ) {
			bOk = pBar->m_style.m_ePosition == HM_CSS_POSITION_FIXED
			      && _box_is( pBar, 0, 617, 375, 50 )
			      && _box_is( pMask1, 0, 0, 375, 667 ) && _box_is( pMask2, 0, 0, 375, 667 )
			      && _box_is( pCorner, 325, 607, 40, 40 ) && _box_is( pHalf, 187.5, 333.5, 40, 40 )
			      && pBare->m_dX == 0.0 && pBare->m_dY == 0.0 && pBare->m_dW > 0.0 && pBare->m_dH > 0.0
			      && pTall->m_dH == 667.0
			      && pSv->m_dH == 300.0 && pSv->m_dContentH == 300.0;
			// the scroll-view's position is none of the layout's business: laid
			// out again with one, every fixed box is where it was
			pSv->m_dScrollTop = 300.0;
			bOk = bOk && hm_css_layout( &root, 375.0, 667.0, ctx )
			      && _box_is( pBar, 0, 617, 375, 50 ) && _box_is( pCorner, 325, 607, 40, 40 ) && _box_is( pHalf, 187.5, 333.5, 40, 40 );
		}
		CHECK( bOk,
		       "fixedcase a fixed box is placed against the viewport ( 375 x 667 ): a bar with both edges named fills its width at the bottom, a mask fills it whole either way it is written, right / bottom and percentages are of the viewport, height: 100% is the viewport's inside a 300px scroll-view, an absolute box keeps its parent; none of it is in the scroll-view's content extent, and a scroll position changes none of it" );
	}
	// ---- border-radius ( css ): 1 - 4 values spread over the corners, px /
	// rpx resolved and % kept relative; the base library's button has 4px
	{
		printf( "radiuscase: begin\n" );
		const wchar_t* szCss = L".a { border-radius: 16rpx; } .b { border-radius: 50%; } .c { border-radius: 24rpx 24rpx 0 0; }"
			L" .d { border-radius: 0 0 12rpx 12rpx; } .e { border-radius: 0 0 0 16rpx; } .f { border-radius: 8px / 16px; } .g { border-radius: 8px 4px 2px 1px; }";
		const wchar_t* szTree = L"<view class=\"a\"/><view class=\"b\"/><view class=\"c\"/><view class=\"d\"/><view class=\"e\"/><view class=\"f\"/><view class=\"g\"/><button/>";
		hm_wxss_sheet sheet;
		hm_wxss_parse( szCss, sheet );
		hm_css_node root;
		hm_wxml_parse( szTree, &root, hm_wxml_ctx() );
		hm_wxss_compute( sheet, &root, 375.0, 667.0 );
		bool bOk = true;
		const double dWant[ 7 ][ 4 ] = { { 8, 8, 8, 8 }, { 50, 50, 50, 50 }, { 12, 12, 0, 0 }, { 0, 0, 6, 6 }, { 0, 0, 0, 8 }, { 0, 0, 0, 0 }, { 8, 4, 2, 1 } };
		const bool bPct[ 7 ] = { false, true, false, false, false, false, false };
		for ( int i = 0; i < 7 && bOk; ++i ) {
			hm_css_node* n = _at( &root, i );
			for ( int k = 0; k < 4 && bOk; ++k ) {
				const hm_css_len& l = n->m_style.m_radius[ k ];
				if ( dWant[ i ][ k ] > 0.0 )
					bOk = l.IsDefinite() && l.m_dValue == dWant[ i ][ k ] && l.IsPercent() == bPct[ i ];
				else
					bOk = !l.IsDefinite() || l.m_dValue == 0.0;
			}
		}
		CHECK( bOk,
		       "radiuscase border-radius: 1 - 4 values spread the css way ( px / rpx resolved, % kept ); the elliptical a / b form is not supported" );
	}

	// ---- the device profile ( step 4 ): WeChat's field names, the insets
	// and the capsule's room derived from them, defaults for what is left out
	// ( a phone has a capsule, the desktop has none ), a bad payload changes
	// nothing
	{
		printf( "devicecase: begin\n" );
		hm_wcmp_device d;
		bool bDefault = ( d.m_strPlatform == L"windows" && !d.m_bAndroid && !d.m_bDevtools && d.m_dStatusBarH == 0.0 && d.m_dSafeTop == 0.0
		                  && d.m_dInsetTop == 0.0 && d.m_dInsetRight == 0.0 && d.m_dInsetBottom == 0.0 && d.m_dInsetLeft == 0.0
		                  && !d.m_bMenu && d.m_dMenuW == 87.0 && d.m_dMenuGap == 7.0 );
		// what the devtools reported for its iPhone 12 / 13
		const wchar_t* szIos = L"{ \"platform\": \"ios\", \"pixelRatio\": 3, \"screenWidth\": 390, \"screenHeight\": 844, \"statusBarHeight\": 47,"
			L" \"safeArea\": { \"left\": 0, \"top\": 47, \"right\": 390, \"bottom\": 810 },"
			L" \"menuButton\": { \"width\": 87, \"height\": 32, \"left\": 296, \"top\": 51, \"right\": 383, \"bottom\": 83 } }";
		bool bIos = hm_wcmp_device_parse( d, szIos, NULL );
		bool bIosOk = bIos && d.m_strPlatform == L"ios" && !d.m_bAndroid && !d.m_bDevtools && d.m_dStatusBarH == 47.0 && d.m_dSafeTop == 47.0
		              && d.m_dInsetTop == 47.0 && d.m_dInsetBottom == 34.0 && d.m_dInsetLeft == 0.0 && d.m_dInsetRight == 0.0
		              && d.m_bMenu && d.m_dMenuW == 87.0 && d.m_dMenuGap == 7.0;
		// android: its own insets, WeChat's default capsule ( no menuButton needed on a phone )
		bool bAndroid = hm_wcmp_device_parse( d, L"{ \"platform\": \"android\", \"statusBarHeight\": 24, \"safeAreaInsets\": { \"top\": 24, \"bottom\": 16 } }", NULL );
		bool bAndroidOk = bAndroid && d.m_bAndroid && !d.m_bDevtools && d.m_dSafeTop == 24.0
		                  && d.m_dInsetTop == 24.0 && d.m_dInsetBottom == 16.0 && d.m_bMenu && d.m_dMenuW == 87.0 && d.m_dMenuGap == 7.0;
		// the devtools: safeArea says 47, but env( top ) is 0 there
		bool bDevtools = hm_wcmp_device_parse( d, L"{ \"platform\": \"devtools\", \"statusBarHeight\": 47, \"safeAreaInsets\": { \"bottom\": 34 } }", NULL );
		bool bDevtoolsOk = bDevtools && d.m_bDevtools && !d.m_bAndroid && d.m_dInsetTop == 0.0 && d.m_dInsetBottom == 34.0 && d.m_bMenu
		                   && d.m_dSafeTop == 47.0;   // the window info still says 47: that is what the script writes
		// a desktop that names a menuButton of its own: its room, as given
		bool bRoom = hm_wcmp_device_parse( d, L"{ \"platform\": \"windows\", \"screenWidth\": 390, \"menuButton\": { \"width\": 60, \"right\": 370 } }", NULL );
		bool bRoomOk = bRoom && !d.m_bAndroid && d.m_bMenu && d.m_dMenuW == 60.0 && d.m_dMenuGap == 20.0 && d.m_dStatusBarH == 0.0;
		hm_wxss_string strErr;
		bool bBad = hm_wcmp_device_parse( d, L"{ \"platform\": ", &strErr );
		bool bNotObject = hm_wcmp_device_parse( d, L"[ 1 ]", &strErr );
		CHECK( bDefault && bIosOk && bAndroidOk && bDevtoolsOk && bRoomOk && !strErr.empty() && !bBad && !bNotObject && d.m_bMenu,
		       "devicecase the device profile: WeChat's field names, the insets and the capsule's room derived from them, a phone has the capsule and the desktop has none, a bad payload changes nothing" );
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

	// ---- attribute selectors, the child combinator, :not() ( roadmap step 4 ):
	// asked of the attributes after the bind ( a false binding removes the
	// attribute, measured in the devtools ), the parent element past a <block>,
	// the specificity of the most specific :not() argument, the base library's
	// button:not([size=mini]) over the author's width
	{
		printf( "selcase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		const bool bParsed = hm_wxss_parse( _T( ".b[disabled] { color: #ff0000; } .c[type=primary] { color: #00ff00; } .d[aria-label~=two] { color: #0000ff; }"
		                                       " .e[href^=https] { color: #ffff00; } .f[data-x$=end] { color: #ff00ff; } .g[title*=mid] { color: #00ffff; }"
		                                       " .h[lang|=zh] { color: #808080; } .i[hidden] { background: #000000; }"
		                                       " view > .kid { margin: 1px; } .far .kid { padding: 2px; }"
		                                       " .n:not(.x) { border-radius: 3px; } .n:not(.x, view.y) { border-radius: 5px; }"
		                                       " button { font-size: 17px; } .btn200 { width: 200px; font-size: 15px; } button:not([size=mini]) { width: 184px; margin-left: auto; margin-right: auto; }"
		                                       " button[size=mini] { display: inline-block; padding: 0 12px; margin: 0; }"
		                                       " .skip > + .no, #id, .a ~ .b { color: #123456; }" ), sheet );
		const bool bXml = hm_wxml_parse( _T( "<view class=\"page\">"
		                                     "<view class=\"b\" disabled=\"{{flag}}\"/><view class=\"b\" disabled=\"{{!flag}}\"/>"
		                                     "<view class=\"c\" type=\"primary\"/><view class=\"d\" aria-label=\"one two three\"/>"
		                                     "<view class=\"e\" href=\"https://x.y\"/><view class=\"f\" data-x=\"the-end\"/>"
		                                     "<view class=\"g\" title=\"the middle\"/><view class=\"h\" lang=\"zh-CN\"/><view class=\"i\" hidden=\"{{false}}\"/>"
		                                     "<view class=\"far\"><block><view class=\"kid\"/></block></view>"
		                                     "<view class=\"n\"/><view class=\"n x\"/><view class=\"n y\"/>"
		                                     "<button class=\"btn200\">B</button><button size=\"mini\">M</button>"
		                                     "</view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_doc doc;
		doc.setData( L"{ \"flag\": true }", NULL );
		hm_wcmp_bind_tree( &root, &sheet, &doc.getData(), 375.0, 667.0 );
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		const bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		hm_css_node* page = _at( &root, 0 );
		hm_css_node* b1 = page ? _at( page, 0 ) : NULL;   // disabled {{true}}
		hm_css_node* b2 = page ? _at( page, 1 ) : NULL;   // disabled {{false}}
		hm_css_node* c = page ? _at( page, 2 ) : NULL;
		hm_css_node* d = page ? _at( page, 3 ) : NULL;
		hm_css_node* e = page ? _at( page, 4 ) : NULL;
		hm_css_node* f = page ? _at( page, 5 ) : NULL;
		hm_css_node* g = page ? _at( page, 6 ) : NULL;
		hm_css_node* h = page ? _at( page, 7 ) : NULL;
		hm_css_node* i = page ? _at( page, 8 ) : NULL;
		hm_css_node* kid = _find_cls( &root, L"kid" );
		hm_css_node* n1 = page ? _at( page, 10 ) : NULL;
		hm_css_node* n2 = page ? _at( page, 11 ) : NULL;
		hm_css_node* n3 = page ? _at( page, 12 ) : NULL;
		hm_css_node* big = page ? _at( page, 13 ) : NULL;
		hm_css_node* mini = page ? _at( page, 14 ) : NULL;
		if ( !( bParsed && bXml && bLayout && page && b1 && c && d && e && f && g && h && i && kid && n1 && n2 && n3 && big && mini ) )
			printf( "      selcase: parsed %d xml %d layout %d page %s children %d\n", (int)bParsed, (int)bXml, (int)bLayout, page ? "ok" : "null", page ? _count( page ) : 0 );
		// presence: written and truthy - the false binding leaves no attribute
		const bool bPresent = b1 && b2 && b1->m_style.m_clrText == RGB( 0xff, 0x00, 0x00 ) && b2->m_style.m_clrText != RGB( 0xff, 0x00, 0x00 )
		                      && b1->m_mapBoundAttrs.count( _T( "disabled" ) ) == 1 && b2->m_mapBoundAttrs.count( _T( "disabled" ) ) == 0
		                      && i && !i->m_style.m_bBackground && i->m_mapBoundAttrs.count( _T( "hidden" ) ) == 0;
		CHECK( bPresent, "selcase [a]: present when written and truthy - disabled=\"{{true}}\" matches, \"{{false}}\" does not ( the attribute is gone, measured ); a false hidden is gone too" );
		const bool bOps = c && d && e && f && g && h && c->m_style.m_clrText == RGB( 0x00, 0xff, 0x00 ) && d->m_style.m_clrText == RGB( 0, 0, 0xff )
		                  && e->m_style.m_clrText == RGB( 0xff, 0xff, 0x00 ) && f->m_style.m_clrText == RGB( 0xff, 0x00, 0xff )
		                  && g->m_style.m_clrText == RGB( 0x00, 0xff, 0xff ) && h->m_style.m_clrText == RGB( 0x80, 0x80, 0x80 );
		CHECK( bOps, "selcase [a=v], [a~=v] a whole word, [a^=v] / [a$=v] / [a*=v], [a|=v] ( zh matches zh-CN ), a data-* attribute among them" );
		const bool bComb = kid && kid->m_style.m_margin.m_left.m_dValue == 1.0 && kid->m_style.m_padding.m_left.m_dValue == 2.0;
		CHECK( bComb, "selcase the child combinator: view > .kid matches past a <block> ( the parent element is the view ), .far .kid as before" );
		const bool bNot = n1 && n2 && n3 && n1->m_style.m_radius[ 0 ].m_dValue == 5.0 && n2->m_style.m_radius[ 0 ].m_dValue == 0.0
		                  && n3->m_style.m_radius[ 0 ].m_dValue == 3.0;
		CHECK( bNot, "selcase :not( .x ) leaves .n.x alone; :not( .x, view.y ) - the more specific argument counts, so its rule outranks the simpler one on .n, and .n.y keeps the simpler rule's 3" );
		const bool bBtn = big && mini && big->m_style.m_width.m_dValue == 184.0 && big->m_style.m_margin.m_left.IsAuto() && big->m_style.m_dFontSize == 15.0
		                  && mini->m_style.m_bInlineBlock && mini->m_style.m_padding.m_left.m_dValue == 12.0 && !mini->m_style.m_margin.m_left.IsAuto()
		                  && _box_is( big, ( 375.0 - 184.0 ) / 2.0, big->m_dY, 184.0, big->m_dH ) && _box_is( mini, 0.0, mini->m_dY, 24.0 + 0.5 * 17.0, mini->m_dH );   // its text at the tag rule's 17px here ( the base library's mini rule has its own 16 )
		CHECK( bBtn, "selcase the base library's button:not([size=mini]) outranks the author's .btn200 { width: 200px } by specificity: 184, centred by its auto margins; its tag rule's 17px does not - the author's 15px stands ( as the base library writes it, measured ); button[size=mini] is inline-block, 12px padding, at the left, its line 2 x 16" );
		printf( "      selcase: %d rules, %d diagnostics; the big button: width %g font %g\n", (int)sheet.m_containerRules.size(), (int)sheet.m_containerDiagnostics.size(),
		        big ? big->m_style.m_width.m_dValue : -1.0, big ? big->m_style.m_dFontSize : -1.0 );
		CHECK( sheet.m_containerRules.size() == 16 && sheet.m_containerDiagnostics.size() == 3, "selcase what stays unsupported is skipped and reported one selector at a time ( + and ~ combinators, an id ); the other 15 rules parse" );
	}

	// ---- font-style: italic ( roadmap step 4 ): inherited, the font id carries
	// it only when set - the upright ids are the constants they were
	{
		printf( "textstylecase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		hm_wxss_parse( _T( ".i { font-style: italic; } .o { font-style: normal; } .ob { font-style: oblique; }" ), sheet );
		hm_wxml_parse( _T( "<view class=\"page\"><view class=\"i\"><text class=\"t\">a</text></view><view class=\"o\"><text class=\"t\">b</text></view>"
		                   "<view class=\"ob\"><text class=\"t\">c</text></view></view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_node* page = _at( &root, 0 );
		hm_css_node* it = page ? _at( page, 0 ) : NULL;
		hm_css_node* up = page ? _at( page, 1 ) : NULL;
		hm_css_node* ob = page ? _at( page, 2 ) : NULL;
		const bool bInherit = it && up && ob && it->m_style.m_bItalic && _at( it, 0 ) && _at( it, 0 )->m_style.m_bItalic
		                      && !up->m_style.m_bItalic && _at( up, 0 ) && !_at( up, 0 )->m_style.m_bItalic
		                      && ob->m_style.m_bItalic;
		CHECK( bInherit, "textstylecase font-style: italic / oblique set the flag, normal clears it, a text inherits it" );
		const unsigned int uUp = hm_wcmp_font_id( L"Microsoft YaHei UI", 24, false );
		const unsigned int uUpBold = hm_wcmp_font_id( L"Microsoft YaHei UI", 24, true );
		const unsigned int uIt = hm_wcmp_font_id( L"Microsoft YaHei UI", 24, false, true );
		const unsigned int uItBold = hm_wcmp_font_id( L"Microsoft YaHei UI", 24, true, true );
		CHECK( uUp == 0x319cfc7 && uUpBold == 0x317555e && uUp == hm_wcmp_font_id( L"Microsoft YaHei UI", 24, false, false ) && uUp != uIt && uUpBold != uItBold && uIt != uItBold,
		       "textstylecase an italic font is another raw font: its id differs from the upright and the bold ones, and the upright ids did not move ( the explicit false is the default )" );
	}

	// ---- text-overflow: ellipsis ( roadmap step 5 ): the cut is the longest prefix + the
	// dots that fits, at code point boundaries; -webkit-line-clamp reads as ellipsis and
	// display: -webkit-box as block; the bind keeps an ellipsizing text's whole advance
	{
		printf( "ellipsiscase: begin\n" );
		hm_css_metrics_fake fake;   // ASCII 0.5 em, everything else 1 em
		const TCHAR* szText = L"abcdef";   // 6 x 7 = 42 at 14px; the dots are 14
		CHECK( hm_css_text_ellipsis_cut( &fake, szText, 14.0, 400, false, L"", 42.0 ) == 6 && hm_css_text_ellipsis_cut( &fake, szText, 14.0, 400, false, L"", 100.0 ) == 6,
		       "ellipsiscase a text that fits is not cut ( the whole length )" );
		CHECK( hm_css_text_ellipsis_cut( &fake, szText, 14.0, 400, false, L"", 36.0 ) == 3,
		       "ellipsiscase the longest prefix whose advance with the dots fits: abc... ( 35 ) in 36, abcd... ( 42 ) does not" );
		CHECK( hm_css_text_ellipsis_cut( &fake, szText, 14.0, 400, false, L"", 13.0 ) == 0,
		       "ellipsiscase not even the dots fit: 0" );
		const TCHAR* szPin = L"\U0001F4CDabc";   // a surrogate pair ( 1 em = 14 ) then three ASCII ( 7 each ): 35
		CHECK( hm_css_text_ellipsis_cut( &fake, szPin, 14.0, 400, false, L"", 45.0 ) == 2 && hm_css_text_ellipsis_cut( &fake, szPin, 14.0, 400, false, L"", 41.0 ) == 0,
		       "ellipsiscase the cut lands on code point boundaries: the fake counts a surrogate pair as 2 em ( 28 ), the pin + the dots ( 42 ) in 45 keeps the pair whole ( 2 units, never 1 ); in 41 even that does not fit - the dots alone" );
		CHECK( hm_css_text_ellipsis_cut( &fake, NULL, 14.0, 400, false, L"", 36.0 ) == 0 && hm_css_text_ellipsis_cut( NULL, szText, 14.0, 400, false, L"", 36.0 ) == 0,
		       "ellipsiscase no text or no metrics: nothing to draw ( 0 )" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		const bool bParsed = hm_wxss_parse( _T( ".t1 { display: -webkit-box; -webkit-box-orient: vertical; -webkit-line-clamp: 2; overflow: hidden; word-break: break-all; }"
		                                       " .t2 { white-space: nowrap; text-overflow: ellipsis; overflow: hidden; } .t3 { -webkit-line-clamp: none; } .t4 { -webkit-line-clamp: 0; }" ), sheet );
		hm_wxml_parse( _T( "<view class=\"page\"><text class=\"t1\">abc</text><text class=\"t2\">def</text><text class=\"t3\">ghi</text><text class=\"t4\">jkl</text></view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_node* page = _at( &root, 0 );
		hm_css_node* et1 = page ? _at( page, 0 ) : NULL;
		hm_css_node* et2 = page ? _at( page, 1 ) : NULL;
		hm_css_node* et3 = page ? _at( page, 2 ) : NULL;
		hm_css_node* et4 = page ? _at( page, 3 ) : NULL;
		CHECK( bParsed && et1 && et2 && et3 && et4 && et1->m_style.m_eDisplay == HM_CSS_DISPLAY_BLOCK && et1->m_style.m_bTextEllipsis
		       && et2->m_style.m_bTextEllipsis && !et3->m_style.m_bTextEllipsis && !et4->m_style.m_bTextEllipsis,
		       "ellipsiscase -webkit-line-clamp: n reads as an ellipsis and display: -webkit-box as a block, none / 0 do not; text-overflow: ellipsis as before" );
		CHECK( et1 && et2 && et3 && et4 && et1->m_dTextW > 0.0 && et2->m_dTextW > 0.0 && et3->m_dTextW == 0.0 && et4->m_dTextW == 0.0,
		       "ellipsiscase the bind keeps an ellipsizing text's whole advance for the painter ( DirectWrite here ), a text that is not cut keeps 0" );
		CHECK( sheet.m_containerDiagnostics.empty(), "ellipsiscase -webkit-box-orient and word-break are accepted silently" );
	}

	// ---- css mask images ( roadmap step 5 ): the shorthand and its longhands, the placement, the id
	{
		printf( "maskcase: begin\n" );
		hm_wxss_sheet sheet;
		const TCHAR* szChevron = _T( "url(\"data:image/svg+xml;charset=utf8,%3Csvg xmlns='http://www.w3.org/2000/svg' width='12' height='24' viewBox='0 0 12 24'%3E  %3Cpath fill-opacity='.9' d='M10 19.438L8.955 20.5l-7.666-7.79a1.02 1.02 0 0 1 0-1.42L8.955 3.5 10 4.563 2.682 12 10 19.438z'/%3E%3C/svg%3E\")" );
		hm_wxss_string strCss = hm_wxss_string( _T( ".a { -webkit-mask: " ) ) + szChevron + _T( " no-repeat 50% 50%; mask-size: cover; background-color: rgba(0,0,0,.9); }" );
		strCss += hm_wxss_string( _T( " .b { mask: " ) ) + szChevron + _T( " center / contain no-repeat; }" );
		strCss += hm_wxss_string( _T( " .c { -webkit-mask: " ) ) + szChevron + _T( "; -webkit-mask-size: 12px 24px; -webkit-mask-position: left top; -webkit-mask-repeat: repeat-x; }" );
		strCss += _T( " .d { mask-image: none; } .e { -webkit-mask: url(/image/pic_blue.png); }" );
		hm_wxss_parse( strCss.c_str(), sheet );
		hm_css_node root;
		hm_wxml_parse( _T( "<view class=\"page\"><view class=\"a\"/><view class=\"b\"/><view class=\"c\"/><view class=\"d\"/><view class=\"e\"/></view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_node* page = _at( &root, 0 );
		hm_css_node* a = page ? _at( page, 0 ) : NULL;
		hm_css_node* b = page ? _at( page, 1 ) : NULL;
		hm_css_node* c = page ? _at( page, 2 ) : NULL;
		hm_css_node* d = page ? _at( page, 3 ) : NULL;
		hm_css_node* e = page ? _at( page, 4 ) : NULL;
		const hm_bg_fit fitA = a ? hm_wcmp_maskfit_of( a->m_style ) : hm_bg_fit();
		const hm_bg_fit fitB = b ? hm_wcmp_maskfit_of( b->m_style ) : hm_bg_fit();
		const hm_bg_fit fitC = c ? hm_wcmp_maskfit_of( c->m_style ) : hm_bg_fit();
		CHECK( a && a->m_style.HasMask() && a->m_style.m_eMaskSize == HM_CSS_BG_SIZE_COVER && a->m_style.m_eMaskRepeat == HM_CSS_BG_TILE_NO
		       && a->m_style.m_maskPos[ 0 ].IsPercent() && a->m_style.m_maskPos[ 0 ].m_dValue == 50.0 && a->m_style.m_maskPos[ 1 ].m_dValue == 50.0
		       && a->m_style.m_bBackground && a->m_style.m_clrBackground.m_a == 230 && fitA.m_eSize == HM_BG_SIZE_COVER && fitA.m_eRepeat == HM_BG_TILE_NO && fitA.m_dPos[ 0 ] == 50.0,
		       "maskcase -webkit-mask: url(..) no-repeat 50% 50% + mask-size: cover: the image, the repeat, the position, the size - placed like a background ( hm_wcmp_maskfit_of )" );
		CHECK( b && b->m_style.HasMask() && b->m_style.m_eMaskSize == HM_CSS_BG_SIZE_CONTAIN && b->m_style.m_eMaskRepeat == HM_CSS_BG_TILE_NO
		       && b->m_style.m_maskPos[ 0 ].m_dValue == 50.0 && fitB.m_eSize == HM_BG_SIZE_CONTAIN && !b->m_style.m_bBackground,
		       "maskcase the mask shorthand with center / contain: a position, a slash, a size, a repeat - in that order" );
		CHECK( c && c->m_style.HasMask() && c->m_style.m_eMaskSize == HM_CSS_BG_SIZE_LENGTHS && c->m_style.m_maskSize[ 0 ].m_dValue == 12.0 && c->m_style.m_maskSize[ 1 ].m_dValue == 24.0
		       && c->m_style.m_maskPos[ 0 ].m_dValue == 0.0 && c->m_style.m_maskPos[ 1 ].m_dValue == 0.0 && c->m_style.m_eMaskRepeat == HM_CSS_BG_TILE_X && fitC.m_eRepeat == HM_BG_TILE_X,
		       "maskcase the longhands: -webkit-mask-size as lengths, -webkit-mask-position left top, -webkit-mask-repeat repeat-x" );
		CHECK( d && !d->m_style.HasMask() && e && e->m_style.HasMask(), "maskcase mask-image: none clears it; a file url parses as the image ( the runtime draws the colour box for it: an svg data url is the one mask )" );
		const unsigned int uMask = hm_wcmp_mask_id( "<svg/>", RGB( 0, 0, 0 ), 230 ), uMask2 = hm_wcmp_mask_id( "<svg/>", RGB( 0, 0, 0 ), 255 );
		CHECK( ( uMask & 0xFF000000u ) == HM_WCMP_RAWID_MASK_BASE && uMask != uMask2 && ( hm_wcmp_svg_id( "<svg/>" ) & 0xFF000000u ) == HM_WCMP_RAWID_SVG_BASE
		       && uMask != hm_wcmp_svg_id( "<svg/>" ) && sheet.m_containerDiagnostics.empty(),
		       "maskcase a mask picture has its own id range, keyed by the svg and the colour's transparency; every mask form parses without a diagnostic" );
	}

	// ---- host formatters ( roadmap step 5 ): a <wxs> helper is a function the host
	// registers by name; a binding's "module.fn( .. )" on a module the data does not
	// hold calls it; a module the data holds, a method that exists, a name nobody
	// registered are what they were
	{
		printf( "formattercase: begin\n" );
		static hm_page_formatter_map s_formatters;
		s_formatters[ L"joinLocation" ] = hm_page_formatter( _join_location, NULL );
		s_formatters[ L"formatDate" ] = hm_page_formatter( _format_date, NULL );
		s_formatters[ L"boom" ] = hm_page_formatter( _formatter_boom, NULL );
		hm_js_value data;
		data.SetObject();
		data.ObjectSet( L"block" )->SetString( L"\u9633\u5149" );   // yang guang
		data.ObjectSet( L"room" )->SetNumber( 1203 );
		hm_js_value* arr = data.ObjectSet( L"list" );
		arr->SetArray();
		arr->ArrayAppend()->SetNumber( 7 );
		arr->ArrayAppend()->SetNumber( 9 );
		hm_js_value data2( data );
		hm_js_value* utils = data2.ObjectSet( L"utils" );   // a module the data holds, without that function: its word is final
		utils->SetObject();
		hm_wxss_scope scope, scope2;
		scope.Push( &data );
		scope2.Push( &data2 );
		hm_js_value v1, v2, v3, v4, v5, v6, v7, v8;
		bool b1 = hm_wxss_expr_eval( L"utils.joinLocation( block, '3', room )", wcslen( L"utils.joinLocation( block, '3', room )" ), scope, v1 );   // no formatters on the scope yet: undefined
		scope.setFormatters( &s_formatters );
		scope2.setFormatters( &s_formatters );
		bool b2 = hm_wxss_expr_eval( L"utils.joinLocation( block, '3', room )", wcslen( L"utils.joinLocation( block, '3', room )" ), scope, v2 );
		bool b3 = hm_wxss_expr_eval( L"utils.formatDate( '2025-12-20 10:30:00' )", wcslen( L"utils.formatDate( '2025-12-20 10:30:00' )" ), scope, v3 );
		bool b4 = hm_wxss_expr_eval( L"utils.formatDate( '' )", wcslen( L"utils.formatDate( '' )" ), scope, v4 );
		bool b5 = hm_wxss_expr_eval( L"utils.joinLocation( '', '', 5 )", wcslen( L"utils.joinLocation( '', '', 5 )" ), scope, v5 );
		bool b6 = hm_wxss_expr_eval( L"list.indexOf( 9 )", wcslen( L"list.indexOf( 9 )" ), scope, v6 );
		bool b7 = hm_wxss_expr_eval( L"utils.nosuch( 1 )", wcslen( L"utils.nosuch( 1 )" ), scope, v7 );
		bool b8 = hm_wxss_expr_eval( L"utils.boom( 1 )", wcslen( L"utils.boom( 1 )" ), scope, v8 );
		bool b9 = hm_wxss_expr_eval( L"utils.joinLocation( block, '3', room )", wcslen( L"utils.joinLocation( block, '3', room )" ), scope2, v1 );
		printf( "      formattercase: '%ls' | '%ls' '%ls' '%ls' | %g | '%ls' '%ls'\n", v2.ToString().c_str(), v3.ToString().c_str(), v4.ToString().c_str(), v5.ToString().c_str(),
		        v6.ToNumber(), v7.ToString().c_str(), v8.ToString().c_str() );
		CHECK( b1 && v1.IsUndefined() && b2 && v2.ToString() == L"\u9633\u5149 3\u680b 1203\u5ba4",
		       "formattercase \"utils.joinLocation( block, '3', room )\" on a module the data does not hold is the host's formatter: the falsy parts left out, the suffixes on ( the wxs function, as the host writes it )" );
		CHECK( b3 && v3.ToString() == L"2025-12-20" && b4 && v4.ToString().empty() && b5 && v5.ToString() == L"5\u5ba4",
		       "formattercase formatDate takes the date part of a timestamp and nothing of an empty one; joinLocation with falsy parts skips them" );
		CHECK( b6 && v6.ToNumber() == 1.0 && b7 && v7.IsUndefined() && b8 && v8.IsUndefined() && b9 && v1.IsUndefined(),
		       "formattercase a real method ( indexOf ), a name nobody registered, a formatter that says false and a module the data holds without the function are what they were" );
		CHECK( hm_page_set_formatter( NULL, L"x", _join_location, NULL ) == false, "formattercase hm_page_set_formatter without a program: false" );
		s_formatters.clear();
	}

	// ---- ::before / ::after boxes ( roadmap step 5 ): made where a pseudo rule applies to
	// an element, gone where none does; content decides whether they are boxes; plain
	// rules never style them, :nth-child never counts them, a loop's clone grows its own;
	// rotate( 90deg ) is whole quarter turns, on a leaf the rect turns with them
	{
		printf( "pseudocase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet;
		const bool bParsed = hm_wxss_parse( _T( ".plus { position: relative; width: 16px; height: 2px; background: #fff; }"
		                                       " .plus::after { content: ''; position: absolute; width: 16px; height: 2px; background: #fff; transform: rotate(90deg); }"
		                                       " .pb { width: 60px; height: 40px; } .pb::after { border: none; } .pb:after { content: none; }"
		                                       " .both { width: 40px; height: 40px; } .both::before { content: ''; width: 10px; height: 10px; background: #f00; } .both::after { content: url(/image/x.png); width: 10px; height: 10px; background: #0f0; }"
		                                       " .lst > view:nth-child(2) { background: #00f; } .lst > view::before { content: ''; width: 4px; height: 4px; background: #ff0; }"
		                                       " .row { display: flex; width: 100px; height: 20px; } .row > view { width: 20px; height: 20px; background: #888; }"
		                                       " .r90 { width: 16px; height: 2px; transform: rotate(-90deg); } .r180 { width: 16px; height: 2px; transform: rotate(180deg); }"
		                                       " .r45 { width: 16px; height: 2px; transform: rotate(45deg); } .rt { transform: rotate(1turn); }"
		                                       " .li::after { content: ''; width: 4px; height: 4px; background: #f00; }"
		                                       " .rottext { transform: rotate(90deg); } .rotb { transform: rotate(90deg); border: 1px solid #000; width: 10px; height: 10px; }" ), sheet );
		hm_wxml_parse( _T( "<view class=\"page\">"
		                   "<view class=\"plus\"/><view class=\"pb\"/><view class=\"both\"/>"
		                   "<view class=\"lst\"><view class=\"l1\"/><view class=\"l2\"/><view class=\"l3\"/></view>"
		                   "<view class=\"row\"><view class=\"c1\"/><view class=\"c2\"/></view>"
		                   "<view class=\"r90\"/><view class=\"r180\"/><view class=\"r45\"/><view class=\"rt\"/>"
		                   "<view class=\"loop\" wx:for=\"{{3}}\"><view class=\"li\"/></view>"
		                   "<view class=\"rotb\"/><text class=\"rottext\">A</text>"
		                   "</view>" ), &root, hm_wxml_ctx() );
		hm_wcmp_doc doc;
		doc.setData( L"{ \"3\": 3 }", NULL );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_metrics_fake fake;
		hm_css_layout_ctx ctx;
		ctx.m_pMetrics = &fake;
		const bool bLayout = hm_css_layout( &root, 375.0, 667.0, ctx );
		hm_css_node* page = _at( &root, 0 );
		hm_css_node* plus = page ? _at( page, 0 ) : NULL;
		hm_css_node* pb = page ? _at( page, 1 ) : NULL;
		hm_css_node* both = page ? _at( page, 2 ) : NULL;
		hm_css_node* lst = page ? _at( page, 3 ) : NULL;
		hm_css_node* row = page ? _at( page, 4 ) : NULL;
		hm_css_node* r90 = page ? _at( page, 5 ) : NULL;
		hm_css_node* r180 = page ? _at( page, 6 ) : NULL;
		hm_css_node* r45 = page ? _at( page, 7 ) : NULL;
		hm_css_node* rt = page ? _at( page, 8 ) : NULL;
		hm_css_node* plusAfter = plus ? _at( plus, 0 ) : NULL;
		if ( !( bParsed && bLayout && plus && pb && both && lst && row && r90 && r180 && r45 && rt ) )
			printf( "      pseudocase: parsed %d layout %d page %s children %d\n", (int)bParsed, (int)bLayout, page ? "ok" : "null", page ? _count( page ) : 0 );
		if ( plus ) _print_box( "plus", plus );
		if ( both ) _print_box( "both", both );
		if ( lst ) _print_box( "lst", lst );
		CHECK( plus && plus->m_containerChildren.size() == 1 && plusAfter && plusAfter->m_bPseudoChild && plusAfter->m_ePseudo == HM_WXSS_PSEUDO_AFTER
		       && plusAfter->m_uId != 0 && plusAfter->m_pParent == plus && plusAfter->m_style.m_bContentSet && !plusAfter->m_style.m_bContentNone
		       && !plusAfter->m_bHidden && plusAfter->m_style.m_transform.m_nRotateQuarter == 1 && hm_css_rotatable_leaf( plusAfter )
		       && _box_is( plusAfter, 0.0, 0.0, 16.0, 2.0 ),
		       "pseudocase .plus::after with content: '': a box hung off the element ( its last child ), numbered, styled by the pseudo rule alone - absolute 16 x 2 at the element's origin, rotate( 90deg ) as one quarter turn" );
		CHECK( pb && pb->m_containerChildren.empty(),
		       "pseudocase a pseudo rule without content ( border: none, content: none ) makes no box: nothing stays in the tree ( css )" );
		CHECK( both && both->m_containerChildren.size() == 2 && _at( both, 0 ) && _at( both, 0 )->m_ePseudo == HM_WXSS_PSEUDO_BEFORE
		       && _at( both, 1 ) && _at( both, 1 )->m_ePseudo == HM_WXSS_PSEUDO_AFTER && _at( both, 1 )->m_style.m_bContentSet
		       && both->m_style.m_bContentSet == false,
		       "pseudocase ::before comes first, ::after last; a url() content makes the box too; the element's own style has no content" );
		CHECK( lst && lst->m_containerChildren.size() == 3 && _at( lst, 0 ) && _at( lst, 0 )->m_containerChildren.size() == 1
		       && _at( _at( lst, 0 ), 0 )->m_bPseudoChild && _at( lst, 1 ) && !_at( lst, 1 )->m_bPseudoChild && _at( lst, 1 )->m_style.m_bBackground
		       && _at( lst, 1 )->m_style.m_clrBackground == RGB( 0, 0, 0xff ) && _at( lst, 1 )->m_containerChildren.size() == 1
		       && _at( _at( lst, 1 ), 0 )->m_bPseudoChild && _at( lst, 2 ) && !_at( lst, 2 )->m_style.m_bBackground,
		       "pseudocase :nth-child counts the elements, never the pseudo boxes among them ( the second view is blue, its ::before inside ); a plain rule styles no pseudo box" );
		CHECK( row && _at( row, 0 ) && _box_is( _at( row, 0 ), 0.0, 0.0, 20.0, 20.0 ) && _at( row, 1 ) && _box_is( _at( row, 1 ), 20.0, 0.0, 20.0, 20.0 ),
		       "pseudocase a flex row's items are its elements ( the pseudo boxes are absolute elsewhere here )" );
		CHECK( r90 && r90->m_style.m_transform.m_nRotateQuarter == -1 && !r90->m_style.m_transform.m_bUnsupported
		       && r180 && r180->m_style.m_transform.m_nRotateQuarter == 2 && rt && rt->m_style.m_transform.m_nRotateQuarter == 4
		       && r45 && r45->m_style.m_transform.m_bUnsupported && r45->m_style.m_transform.m_nRotateQuarter == 0,
		       "rotatecase rotate( -90deg / 180deg / 1turn ) are whole quarter turns ( -1, 2, 4 ); 45deg is not done ( unsupported, as before )" );
		CHECK( plusAfter && hm_css_rotatable_leaf( plusAfter ) && pb && hm_css_rotatable_leaf( pb ) && r90 && hm_css_rotatable_leaf( r90 )
		       && _find_cls( &root, L"rotb" ) && !hm_css_rotatable_leaf( _find_cls( &root, L"rotb" ) )
		       && _find_cls( &root, L"rottext" ) && !hm_css_rotatable_leaf( _find_cls( &root, L"rottext" ) )
		       && _find_cls( &root, L"both" ) && !hm_css_rotatable_leaf( _find_cls( &root, L"both" ) ) && !hm_css_rotatable_leaf( NULL ),
		       "rotatecase a leaf colour box is rotatable ( a hidden pseudo child does not count ); a border, text or a shown child makes it not" );
		// the loop's clones are made before the pseudo pass: each grows its own pseudo box, numbered apart from the template's
		hm_css_node* loopTpl = NULL;   // the template sits after its clones
		for ( size_t i = 0; page && i < page->m_containerChildren.size(); ++i )
			if ( page->m_containerChildren[ i ]->m_bLoopTpl )
				loopTpl = page->m_containerChildren[ i ];
		int nLoopPseudo = 0;
		std::vector< unsigned int > ids;
		for ( size_t i = 0; page && i < page->m_containerChildren.size(); ++i ) {
			hm_css_node* pIns = page->m_containerChildren[ i ];
			if ( !pIns->m_bLoopIns )
				continue;
			hm_css_node* pLi = _at( pIns, 0 );
			if ( pLi && pLi->m_containerChildren.size() == 1 && pLi->m_containerChildren[ 0 ]->m_bPseudoChild && pLi->m_containerChildren[ 0 ]->m_uId ) {
				++nLoopPseudo;
				ids.push_back( pLi->m_containerChildren[ 0 ]->m_uId );
			}
		}
		bool bDistinct = ( ids.size() == 3 );
		for ( size_t a2 = 0; bDistinct && a2 < ids.size(); ++a2 )
			for ( size_t b2 = a2 + 1; b2 < ids.size(); ++b2 )
				bDistinct = ( ids[ a2 ] != ids[ b2 ] );
		CHECK( loopTpl && loopTpl->m_bLoopTpl && nLoopPseudo == 3 && bDistinct,
		       "pseudocase a wx:for's clones are made before the pseudo pass: each item grows its own ::after ( three, numbered apart )" );
	}

	// ---- z-index ( roadmap step 6, doc/WCMP.md 9.6 ): the parse, and the paint order of a
	// keelobj's children - hm_wcmp_stacked_kids - each pair measured in the devtools: z decides
	// among the positioned whatever the document order, auto by document order, in-flow first,
	// a negative z under it, z on a static box nothing, a z-indexed box a context, relative in
	// the positioned layer, a fixed box in the page root's list wherever it is written
	{
		printf( "zcase: begin\n" );
		hm_css_node root;
		hm_wxss_sheet sheet, bad;
		const bool bParsed = hm_wxss_parse( _T( ".za { position: fixed; z-index: 100; } .zb { position: fixed; z-index: 101; }"
		                                       " .zc { position: fixed; z-index: 100; } .zd { position: fixed; } .ze { position: fixed; } .zf { position: absolute; }"
		                                       " .zg { position: absolute; z-index: -1; } .zh { } .zi { position: fixed; z-index: 50; } .zj { position: fixed; z-index: 50; }"
		                                       " .zk { z-index: 999; } .zl { } .zm { position: absolute; z-index: 1; } .zin { position: absolute; z-index: 1000; }"
		                                       " .zn { position: absolute; z-index: 2; } .zo { position: relative; } .zp { } .zauto { position: fixed; z-index: auto; }"
		                                       " .fixeddeep { position: fixed; } .fixedhid { position: fixed; z-index: 5; }"
		                                       " .zin2 { position: fixed; z-index: inherit; } .zfrac { position: fixed; z-index: 1.5; } .zpx { position: fixed; z-index: 10px; }" ), sheet );
		const bool bBad = hm_wxss_parse( _T( ".q { z-index: 10px; }" ), bad );
		const size_t nRules = sheet.m_containerRules.size();
		// the specimens are the parse root's own children, as a page's top-level boxes are the document root's
		hm_wxml_parse( _T( "<view class=\"zb\"/><view class=\"za\"/><view class=\"zc\"/><view class=\"zd\"/><view class=\"ze\"/><view class=\"zf\"/>"
		                   "<view class=\"zg\"/><view class=\"zh\"/>"
		                   "<view class=\"zm\"><view class=\"zin\"/></view><view class=\"zn\"/>"
		                   "<view class=\"zi\"/><view class=\"zj\"/><view class=\"zk\"/><view class=\"zl\"/><view class=\"zo\"/><view class=\"zp\"/>"
		                   "<view class=\"deep\"><view class=\"fixeddeep\"/></view>"
		                   "<view class=\"hid\" wx:if=\"{{false}}\"><view class=\"fixedhid\"/></view>"
		                   "<block><view class=\"inblock\"/></block>"
		                   "<view class=\"zauto\"/><view class=\"zin2\"/><view class=\"zfrac\"/><view class=\"zpx\"/>" ), &root, hm_wxml_ctx() );
		hm_wcmp_bind_tree( &root, &sheet, NULL, 0.0, 0.0 );
		hm_css_node* page = &root;
		hm_css_node* za = _find_cls( &root, L"za" ), * zd = _find_cls( &root, L"zd" ), * zg = _find_cls( &root, L"zg" ), * zk = _find_cls( &root, L"zk" );
		hm_css_node* zin2 = _find_cls( &root, L"zin2" ), * zm = _find_cls( &root, L"zm" ), * deep = _find_cls( &root, L"deep" );
		hm_css_node* hid = _find_cls( &root, L"hid" );
		std::vector< hm_css_node* > kids, kids2;
		const bool bRoot = page && hm_wcmp_stacked_kids( page, kids );
		const std::wstring strSeq = _cls_seq( kids );
		const bool bSub = deep && zm && hm_wcmp_stacked_kids( deep, kids2 ) && kids2.empty();
		kids2.clear();
		const bool bCtx = bSub && zm && hm_wcmp_stacked_kids( zm, kids2 ) && _cls_seq( kids2 ) == L"zin";
		const bool bNone = hm_wcmp_stacked_kids( NULL, kids2 ) == false;
		if ( !bRoot || strSeq != L"zg zh zk zl zp deep inblock zd ze zf zo fixeddeep zauto zin2 zfrac zpx zm zn zi zj za zc zb" || !hid || !hid->m_bHidden )
			printf( "      zcase: root list: %ls; hid %s hidden %d\n", bRoot ? strSeq.c_str() : L"(none)", hid ? "found" : "missing", hid ? (int)hid->m_bHidden : -1 );
		if ( nRules != 20 )
			printf( "      zcase: %d rules, parsed %d\n", (int)nRules, (int)bParsed );
		CHECK( bParsed && nRules == 20,
		       "zcase z-index is a declaration like any other: a rule of it alone is a rule ( what a bad value means is the cascade's - below )" );
		CHECK( za && za->m_style.m_nZIndex == 100 && !za->m_style.m_bZAuto && zd && zd->m_style.m_bZAuto && zd->m_style.m_ePosition == HM_CSS_POSITION_FIXED
		       && zg && zg->m_style.m_nZIndex == -1 && !zg->m_style.m_bZAuto && zk && zk->m_style.m_nZIndex == 999 && !zk->m_style.m_bZAuto && zk->m_style.m_ePosition == HM_CSS_POSITION_STATIC
		       && zin2 && zin2->m_style.m_bZAuto && zin2->m_style.m_ePosition == HM_CSS_POSITION_FIXED,
		       "zcase the cascade keeps the integer and whether it was auto; a length, a fraction and inherit are skipped at compute time - auto stays ( the rule's position stays ); z on a static box is parsed and read by nobody" );
		CHECK( bRoot && hid && hid->m_bHidden && strSeq == L"zg zh zk zl zp deep inblock zd ze zf zo fixeddeep zauto zin2 zfrac zpx zm zn zi zj za zc zb",
		       "zcase the page root's list: the negative z first ( under the in-flow content ), the in-flow in document order, then the positioned by z - auto by document order ( the absolute after the fixeds, the relative, a fixed written deep inside, the autos ), 1, 2, 50 twice, 100 twice, 101; a hidden subtree's fixed box is not there" );
		CHECK( bCtx && bNone, "zcase a fixed box is never its own parent's - it is the page root's; a box's list holds its absolute children in z order; no box: false" );
	}

	// ---- a program's pages ( doc/WCMP.md section 10 ): every page's numbers sit in its own slot of the
	// number space - page 0 keeps the plain base, another page's statics and loop instances never meet it,
	// and a document answers only for its own numbers ( one page's orphan scan leaves another's alone )
	{
		printf( "pagecase: begin\n" );
		hm_wcmp_doc a, b, c;
		const bool bLoad = a.load( L"wcmp\\pages\\mine\\mine.wxml", 0 ) && b.load( L"wcmp\\pages\\mine\\mine.wxml", 3 )
		                   && !c.load( L"wcmp\\pages\\mine\\mine.wxml", HM_WCMP_MAX_PAGES );   // no slot left: refused, never shared
		hm_wxss_string strErr;
		const bool bData = a.setData( L"{ \"menuList\": [ 1, 2 ] }", &strErr ) && b.setData( L"{ \"menuList\": [ 1, 2 ] }", &strErr );
		a.bind();
		b.bind();
		unsigned int uLoopA = 0, uLoopB = 0;
		for ( size_t i = 0; i < a.getNodeCount() && !uLoopA; ++i )
			uLoopA = ( a.getNode( i )->m_bLoopIns && a.getNode( i )->m_uId ) ? a.getNode( i )->m_uId : 0;
		for ( size_t i = 0; i < b.getNodeCount() && !uLoopB; ++i )
			uLoopB = ( b.getNode( i )->m_bLoopIns && b.getNode( i )->m_uId ) ? b.getNode( i )->m_uId : 0;
		const bool bRoots = bLoad && a.getRoot() && b.getRoot() && a.rootId() == HM_WCMP_KEELOBJID_BASE && a.getRoot()->m_uId == a.rootId()
		                    && b.rootId() == HM_WCMP_KEELOBJID_BASE + 3u * HM_WCMP_PAGE_SLOT && b.getRoot()->m_uId == b.rootId()
		                    && a.pageIndex() == 0 && b.pageIndex() == 3;
		const bool bLoop = bData && uLoopA >= HM_WCMP_ID_LOOP_BASE && uLoopA < HM_WCMP_ID_LOOP_BASE + HM_WCMP_PAGE_SLOT
		                   && uLoopB >= HM_WCMP_ID_LOOP_BASE + 3u * HM_WCMP_PAGE_SLOT && uLoopB < HM_WCMP_ID_LOOP_BASE + 4u * HM_WCMP_PAGE_SLOT;
		const bool bOwn = bLoop && a.isNodeId( a.rootId() ) && a.isNodeId( uLoopA ) && !a.isNodeId( b.rootId() ) && !a.isNodeId( uLoopB )
		                  && b.isNodeId( b.rootId() ) && b.isNodeId( uLoopB ) && !b.isNodeId( a.rootId() ) && !b.isNodeId( uLoopA );
		printf( "      roots %u / %u, loop ids %08x / %08x, data %d\n", a.rootId(), b.rootId(), uLoopA, uLoopB, (int)bData );
		CHECK( bRoots && bLoop, "pagecase two pages' numbers: page 0 at the plain base ( the root 1000 ), page 3 at base + 3 slots; loop instances count inside the page's own loop slot; a page beyond the 16th is refused" );
		CHECK( bOwn, "pagecase isNodeId answers for the page's own statics and loop instances only - another page's numbers are never its ( the orphan scan spares them )" );
	}

	// ---- a page as the skin: the ordinary startup path ( parking by default;
	// "--page <path>" loads another page - the gate runs the button page too;
	// "--program" starts the program on wcmp\app.json, whose entry page is parking ) ----
	const bool bProgram = ( argc >= 2 && wcscmp( argv[ 1 ], L"--program" ) == 0 );
	const TCHAR* szPage = bProgram ? _T( "wcmp\\app.json" ) : _T( "wcmp\\pages\\parking\\parking.wxml" );
	if ( argc >= 3 && wcscmp( argv[ 1 ], L"--page" ) == 0 )
		szPage = argv[ 2 ];
	// "--device-first <name>": the host names the device BEFORE the page has a
	// window ( the render runs at once, the first frame is already right )
	const wchar_t* szDeviceFirst = NULL;
	for ( int a = 1; a + 1 < argc; ++a ) {
		if ( wcscmp( argv[ a ], L"--device-first" ) == 0 )
			szDeviceFirst = argv[ a + 1 ];
	}
	const bool bBtnPage = ( _tcsstr( szPage, _T( "btntest" ) ) != NULL );
	const bool bTabPage = ( _tcsstr( szPage, _T( "tabtest" ) ) != NULL );
	const bool bXformPage = ( _tcsstr( szPage, _T( "xformtest" ) ) != NULL );
	const bool bSettingsPage = ( _tcsstr( szPage, _T( "pages\\settings\\" ) ) != NULL );
	const bool bAboutPage = ( _tcsstr( szPage, _T( "pages\\about\\" ) ) != NULL );
	const bool bCompleteProfilePage = ( _tcsstr( szPage, _T( "complete-profile" ) ) != NULL );
	const bool bEditProfilePage = ( _tcsstr( szPage, _T( "edit-profile" ) ) != NULL );
	const bool bIndexPage = ( _tcsstr( szPage, _T( "pages\\index\\" ) ) != NULL );
	const bool bVerifyPage = ( _tcsstr( szPage, _T( "pages\\verify\\" ) ) != NULL );
	const bool bZPage = ( _tcsstr( szPage, _T( "ztest" ) ) != NULL );
	const bool bFontPage = ( _tcsstr( szPage, _T( "fonttest" ) ) != NULL );
	const bool bWrapPage = ( _tcsstr( szPage, _T( "wraptest" ) ) != NULL );
	regression_listener listener;
	hm_startup_param param( (HINSTANCE)::GetModuleHandle( NULL ), &listener, s_nPageDpi );
	hm_uiroot* pRoot = NULL;
	if ( !hm_lib_startup( &param, szPage, &pRoot ) || !pRoot ) {
		printf( "FAIL startup on the page %ls ( assets copied next to the exe? )\n", szPage );
		return 1;
	}
	++s_nPass; printf( "PASS startup on a mini-program page ( CreateManifestData -> hm_manifest_wcmp )\n" );
	_register_formatters( pRoot );   // the <wxs> helpers the market pages' markup calls, before the first render
	// the device "--device-first" names is set while the page has no window
	// yet: the render runs at once, the first frame is already the device's
	if ( szDeviceFirst && !bBtnPage )
		CHECK( hm_page_set_device( pRoot, _device_profile( szDeviceFirst ) ),
		       "wcmpdevice the device is set before the page has a window ( rendered at once )" );
	// the custom tab bar's data while the page has no window yet ( step 4-3:
	// what a host does before its first frame )
	if ( bTabPage )
		CHECK( hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 1 }" ),
		       "wcmptabcase the tab bar's data is set before the page has a window ( rendered at once )" );
	CHECK( fabs( hm_layout_scale() - s_nPageDpi / 96.0 ) < 1e-6, "wcmpcase layout scale = the startup dpi / 96 ( 1.5 at uDpi 144 )" );
	CHECK( hm_wcmp_query_rect( NULL, _T( "page-container" ), 0, NULL ) == false,
	       "wcmpquery null root -> false" );

	// a 376 x 668 logical client at the scale ( 564 x 1002 px at 1.5 )
	HWND hWnd = ::CreateWindowEx( 0, _T("STATIC"), _T("rgwcmp"), WS_POPUP, 100, 100, (int)( 376.0 * hm_layout_scale() + 0.5 ), (int)( 668.0 * hm_layout_scale() + 0.5 ), NULL, NULL,
	                              (HINSTANCE)::GetModuleHandle( NULL ), NULL );
	CHECK( hWnd != NULL, "wcmpcase window created" );
	CHECK( hm_wndpropid_connect( pRoot, hWnd, 258 ) == true,
	       "wcmpcase connect PropId 258 ( the page's window )" );
	RECT rcClient = { 0, 0, 0, 0 };
	::GetClientRect( hWnd, &rcClient );
	::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
	_pump( hWnd );   // the window just told its size: the page is rendered for it ( posted )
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
	const bool bRadiusPage = ( _tcsstr( szPage, _T( "rdtest" ) ) != NULL );
	const bool bFixedPage = ( _tcsstr( szPage, _T( "fixedtest" ) ) != NULL );
	const bool bSvgPage = ( _tcsstr( szPage, _T( "svgtest" ) ) != NULL );
	const bool bImgPage = ( _tcsstr( szPage, _T( "imgtest" ) ) != NULL );
	const bool bMinePage = ( _tcsstr( szPage, _T( "pages\\mine\\" ) ) != NULL );
	const bool bMarketPage = ( _tcsstr( szPage, _T( "pages\\market\\" ) ) != NULL );
	const bool bMyParkingPage = ( _tcsstr( szPage, _T( "my-parking" ) ) != NULL );
	const bool bMyFavoritePage = ( _tcsstr( szPage, _T( "my-favorite" ) ) != NULL );
	const bool bMyMarketPage = ( _tcsstr( szPage, _T( "my-market" ) ) != NULL );
	if ( bRadiusPage ) {
		// ---- border-radius through the loader chain, pixels read back. every
		// specimen sits at a known place on the dark page; a corner the curve
		// cuts off shows the page, a point inside shows the fill
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		const COLORREF clrPage = RGB( 0x20, 0x20, 0x20 );
		COLORREF clr = 0, clr2 = 0, clr3 = 0, clr4 = 0, clr5 = 0, clr6 = 0;
		// the capsule ( 200 x 40, radius 32 > half the height: shrunk to 20 )
		CHECK( hm_wcmp_query_rect( pRoot, _T( "cap" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.right - 1, rc.bottom - 1, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + 2, rc.top + 2, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 20 ), rc.top + 2, clr ) && clr == RGB( 0xff, 0x00, 0x00 )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 100 ), rc.top + _px( 20 ), clr ) && clr == RGB( 0xff, 0x00, 0x00 ),
		       "rdcase a radius larger than half the side makes a capsule: the corners are the page, the arcs' tops and the middle the fill" );
		// the circle ( 80 x 80, 50% )
		CHECK( hm_wcmp_query_rect( pRoot, _T( "circ" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + 2, rc.top + _px( 40 ), clr ) && clr == RGB( 0x00, 0xff, 0x00 )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 40 ), rc.top + _px( 40 ), clr ) && clr == RGB( 0x00, 0xff, 0x00 ),
		       "rdcase 50% of a square is a circle: the corner is the page, the left edge's middle and the centre the fill" );
		// the ellipse ( 160 x 80, 50% )
		CHECK( hm_wcmp_query_rect( pRoot, _T( "ell" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + 2, rc.top + _px( 40 ), clr ) && clr == RGB( 0x00, 0x00, 0xff )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 80 ), rc.top + 2, clr ) && clr == RGB( 0x00, 0x00, 0xff )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 10 ), rc.top + _px( 10 ), clr ) && clr == clrPage,
		       "rdcase 50% of a rectangle is an ellipse: the corner is the page, the top's and the left edge's middle the fill" );
		// per corner ( 16px 16px 0 0 )
		CHECK( hm_wcmp_query_rect( pRoot, _T( "corners" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.right - 1, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.bottom - 1, clr ) && clr == RGB( 0x00, 0xff, 0xff )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.right - 1, rc.bottom - 1, clr ) && clr == RGB( 0x00, 0xff, 0xff ),
		       "rdcase four values: the top corners are rounded, the bottom ones stay square" );
		// the pill ( 120 x 36, 999px )
		CHECK( hm_wcmp_query_rect( pRoot, _T( "pill" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 20 ), rc.top + 1, clr ) && clr == RGB( 0xff, 0x00, 0xff ),
		       "rdcase a radius far beyond the box: a pill whose ends are fully round" );
		// a picture: the whole image rounded to 50%
		CHECK( hm_wcmp_query_rect( pRoot, _T( "avatar" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + 2, rc.top + _px( 40 ), clr ) && clr == RGB( 0xff, 0x00, 0x00 )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 40 ), rc.top + _px( 20 ), clr ) && clr == RGB( 0xff, 0x00, 0x00 ),
		       "rdcase an <image> is rounded by its radius: the corner is the page, the edge and the inside the picture" );
		// a background picture
		CHECK( hm_wcmp_query_rect( pRoot, _T( "bgimg" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 30 ), rc.top + _px( 30 ), clr ) && clr == RGB( 0x00, 0x00, 0xff ),
		       "rdcase a background picture is rounded by the radius too: the corner is the page ( not the yellow under it ), the centre the picture" );
		// the card: overflow hidden + radius, a full-width blue head inside
		CHECK( hm_wcmp_query_rect( pRoot, _T( "card" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.right - 1, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 20 ), rc.top + 2, clr ) && clr == RGB( 0x00, 0x00, 0xff )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 100 ), rc.top + _px( 100 ), clr ) && clr == RGB( 0xff, 0xff, 0xff ),
		       "rdcase overflow: hidden + radius: the child inside is cut at the card's corners ( the corner is the page, not the child ), the rest of the card is as it was" );
		// a <button> of its own: the base library's default radius ( 4px, style v2 )
		CHECK( hm_wcmp_query_rect( pRoot, _T( "rbtn2" ), 0, &rc ) && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 4 ) + 2, rc.top + 2, clr ) && clr == RGB( 0xf8, 0xf8, 0xf8 ),
		       "rdcase a plain <button> is rounded by the base library's default radius" );
		// the button: rounded, and rounded while pressed
		{
			RECT rcBtn = { 0, 0, 0, 0 };
			POINT ptMid;
			bool bRect = hm_wcmp_query_rect( pRoot, _T( "rbtn" ), 0, &rcBtn ) != false;
			ptMid.x = ( rcBtn.left + rcBtn.right ) / 2;
			ptMid.y = ( rcBtn.top + rcBtn.bottom ) / 2;
			bool bCorners = bRect && _pixel_at( hWnd, pKeelObjRoot, rcBtn.left, rcBtn.top, clr ) && clr == clrPage
			                && _pixel_at( hWnd, pKeelObjRoot, rcBtn.left + _px( 8 ), rcBtn.top + 1, clr ) && clr == RGB( 0x00, 0xaa, 0x00 );
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptMid.x, ptMid.y ) );
			// the author styled the button: WeChat's default pressed look gives way to it ( measured ) - the look does not change
			bool bPressed = _pixel_at( hWnd, pKeelObjRoot, rcBtn.left, rcBtn.top, clr ) && clr == clrPage
			                && _pixel_at( hWnd, pKeelObjRoot, rcBtn.left + _px( 8 ), rcBtn.top + 1, clr ) && clr == RGB( 0x00, 0xaa, 0x00 );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptMid.x, ptMid.y ) );
			_pump( hWnd );
			CHECK( bCorners && bPressed, "rdcase a <button> is rounded; a button the author styled keeps its look pressed ( WeChat, measured )" );
		}
		{
			// the default pressed look ( measured ): a button the author left alone goes 10% black over its #f8f8f8
			RECT rcBtn2;
			POINT ptMid2 = { 0, 0 };
			const bool bRect2 = hm_wcmp_query_rect( pRoot, _T( "rbtn2" ), 0, &rcBtn2 );
			if ( bRect2 ) {
				ptMid2.x = ( rcBtn2.left + rcBtn2.right ) / 2;
				ptMid2.y = ( rcBtn2.top + rcBtn2.bottom ) / 2;
			}
			const bool bIdle = bRect2 && _pixel_at( hWnd, pKeelObjRoot, rcBtn2.left + _px( 8 ), rcBtn2.top + 1, clr ) && clr == RGB( 0xf8, 0xf8, 0xf8 );
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptMid2.x, ptMid2.y ) );
			const bool bPressed2 = _pixel_at( hWnd, pKeelObjRoot, rcBtn2.left + _px( 8 ), rcBtn2.top + 1, clr ) && clr == RGB( 223, 223, 223 );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptMid2.x, ptMid2.y ) );
			_pump( hWnd );
			CHECK( bIdle && bPressed2, "rdcase a button the author left alone: #f8f8f8 idle, 10% black over it pressed ( the base library's look, measured )" );
		}
		// the rounded background picture's edge is antialiased: a picture larger than its rounded
		// box used to be cut by a GDI region ( stair-steps over the antialiased colour under it )
		{
			RECT rcBg;
			int nPartialBlue = 0;
			const bool bBgRect = hm_wcmp_query_rect( pRoot, _T( "bgimg" ), 0, &rcBg );
			_Dib dib( hWnd, pKeelObjRoot );
			if ( bBgRect && dib.m_bOk ) {
				for ( int y = max( rcBg.top - 2, 0 ); y < min( rcBg.bottom + 2, dib.m_cy ); ++y ) {
					for ( int x = max( rcBg.left - 2, 0 ); x < min( rcBg.right + 2, dib.m_cx ); ++x ) {
						const COLORREF c = dib.At( x, y );
						// the picture is pure blue, the page and the yellow have no blue: a partial blue is a blend along the edge
						if ( GetBValue( c ) > 40 && GetBValue( c ) < 250 && GetRValue( c ) < 64 && GetGValue( c ) < 64 )
							++nPartialBlue;
					}
				}
			}
			CHECK( bBgRect && nPartialBlue >= 20, "rdcase a rounded background picture has an antialiased edge ( a picture larger than its box is one tile, rounded by the drawtool )" );
		}
		// ---- a colour with its alpha ( css rgba, an 8-digit hex, transparent ): painted over what lies below, per channel
		{
			RECT rcW, rcR, rcH, rcRound, rcStrip, rcClear;
			const bool bRects = hm_wcmp_query_rect( pRoot, _T( "aw" ), 0, &rcW ) && hm_wcmp_query_rect( pRoot, _T( "ared" ), 0, &rcR )
			                    && hm_wcmp_query_rect( pRoot, _T( "ahex8" ), 0, &rcH ) && hm_wcmp_query_rect( pRoot, _T( "around" ), 0, &rcRound )
			                    && hm_wcmp_query_rect( pRoot, _T( "astrip" ), 0, &rcStrip ) && hm_wcmp_query_rect( pRoot, _T( "aclear" ), 0, &rcClear );
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, rcW.left + _px( 50 ), rcW.top + _px( 50 ), clr )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcR.left + _px( 50 ), rcR.top + _px( 50 ), clr2 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcH.left + _px( 50 ), rcH.top + _px( 50 ), clr3 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcRound.left + _px( 40 ), rcRound.top + _px( 20 ), clr4 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcW.left + _px( 50 ), rcW.bottom - _px( 3 ), clr5 )   // the white under the half-black
			                 && _pixel_at( hWnd, pKeelObjRoot, rcR.left + _px( 50 ), rcR.bottom - _px( 3 ), clr6 );  // the red under it
			const int nGrey = ( GetRValue( clr ) + GetGValue( clr ) + GetBValue( clr ) ) / 3;
			const bool bBlends = bPx && abs( nGrey - 128 ) <= 6 && abs( nGrey - (int)GetRValue( clr ) ) <= 2 && abs( nGrey - (int)GetGValue( clr ) ) <= 2
			                     && abs( (int)GetRValue( clr2 ) - 128 ) <= 6 && GetGValue( clr2 ) <= 6 && GetBValue( clr2 ) <= 6
			                     && abs( ( ( GetRValue( clr3 ) + GetGValue( clr3 ) + GetBValue( clr3 ) ) / 3 ) - 128 ) <= 6
			                     && abs( (int)GetRValue( clr4 ) - 255 ) <= 6 && abs( (int)GetGValue( clr4 ) - 128 ) <= 6
			                     && clr5 == RGB( 0xff, 0xff, 0xff ) && clr6 == RGB( 0xff, 0x00, 0x00 );
			printf( "      rgba pixels: %06lx %06lx %06lx %06lx; bases %06lx %06lx; rects %d\n", (unsigned long)clr, (unsigned long)clr2, (unsigned long)clr3, (unsigned long)clr4,
			        (unsigned long)clr5, (unsigned long)clr6, (int)bRects );
			CHECK( bBlends, "rdcase rgba(0,0,0,.5) is half of what lies below it - grey 128 over white, dark red 128 over red - #00000080 the same, a rounded rgba box the same at its centre" );
			// the text: half red over the white strip reads pink ( never full red ), transparent reads as no ink at all
			int nRed = 0, nGreen = 0, nSat = 0;
			_count_hues( hWnd, pKeelObjRoot, rcStrip, nRed, nGreen, nSat );
			RECT rcInk = { 0, 0, 0, 0 };
			const int nInkClear = _ink_box( hWnd, pKeelObjRoot, rcClear, RGB( 0xff, 0xff, 0xff ), rcInk ) ? rcInk.right - rcInk.left : 0;
			const int nPureRed = _count_near( hWnd, pKeelObjRoot, rcStrip, RGB( 0xff, 0x00, 0x00 ), 40 );   // half red over white is pink: no pixel near the pure red
			printf( "      rgba text: red %d, pure red %d, clear ink %d\n", nRed, nPureRed, nInkClear );
			CHECK( nRed >= 10 && nPureRed == 0 && nInkClear == 0,
			       "rdcase text in rgba(255,0,0,.5) is pink ( red-dominant, never the pure red ), text in transparent draws nothing" );
		}
		// ---- a css line-height taller than the font's own line: the half leading above and below the glyphs (
		// 12px text in a 60px line: its ink starts about 22px down, not at the top )
		{
			RECT rcLh, rcInk = { 0, 0, 0, 0 };
			const bool bLh = hm_wcmp_query_rect( pRoot, _T( "lh" ), 0, &rcLh ) && _rc_sz( rcLh, 70, 60 )
			                 && _ink_box( hWnd, pKeelObjRoot, rcLh, RGB( 0xff, 0xff, 0xff ), rcInk );
			const int nDown = bLh ? (int)( rcInk.top - rcLh.top ) : -1, nUp = bLh ? (int)( rcLh.bottom - rcInk.bottom ) : -1;
			printf( "      line-height: box %ldx%ld, ink top %d down, bottom %d up\n", rcLh.right - rcLh.left, rcLh.bottom - rcLh.top, nDown, nUp );
			CHECK( bLh && nDown >= 28 && nDown <= 46 && nUp >= 24 && nUp <= 46, "rdcase line-height 60px over a 12px font: the half leading sits above the glyphs ( the ink about 22px down, not at the top )" );
		}
		// ---- text-overflow: ellipsis ( roadmap step 5 ): ten 14px glyphs ( 140 ) in a 90px box are cut
		// to five and the dots ( 84 ): the ink stops short of the box's right edge, nothing is drawn
		// past it; the line-clamp pair ( -webkit-box + -webkit-line-clamp ) reads the same way
		{
			RECT rcE, rcC;
			const bool bEllRects = _qro( pRoot, _T( "eln" ), 0, 140.0, 100.0, 90.0, 20.0, rcE ) && _qro( pRoot, _T( "clamp" ), 0, 140.0, 130.0, 90.0, 20.0, rcC );
			RECT rcInkE = { rcE.left, rcE.top, rcE.left + _px( 84.0 ), rcE.bottom }, rcRestE = { rcE.left + _px( 84.0 ), rcE.top, rcE.right, rcE.bottom };
			RECT rcInkC = { rcC.left, rcC.top, rcC.left + _px( 84.0 ), rcC.bottom }, rcRestC = { rcC.left + _px( 84.0 ), rcC.top, rcC.right, rcC.bottom };
			RECT rcDotsE = { rcE.left + _px( 70.0 ), rcE.top, rcE.left + _px( 84.0 ), rcE.bottom }, rcDotsC = { rcC.left + _px( 70.0 ), rcC.top, rcC.left + _px( 84.0 ), rcC.bottom };
			const int nInkE = bEllRects ? _count_dark( hWnd, pKeelObjRoot, rcInkE ) : -1, nRestE = bEllRects ? _count_dark( hWnd, pKeelObjRoot, rcRestE ) : -1;
			const int nInkC = bEllRects ? _count_dark( hWnd, pKeelObjRoot, rcInkC ) : -1, nRestC = bEllRects ? _count_dark( hWnd, pKeelObjRoot, rcRestC ) : -1;
			const int nDotsE = bEllRects ? _count_dark( hWnd, pKeelObjRoot, rcDotsE ) : -1, nDotsC = bEllRects ? _count_dark( hWnd, pKeelObjRoot, rcDotsC ) : -1;
			printf( "      ellipsis: nowrap ink %d dots %d past the cut %d; clamp ink %d dots %d past the cut %d\n", nInkE, nDotsE, nRestE, nInkC, nDotsC, nRestC );
			CHECK( bEllRects && nInkE >= 60 && nDotsE >= 6 && nRestE == 0, "rdcase text-overflow: ellipsis: a nowrap text wider than its box is cut with the dots, nothing is drawn in the room the cut leaves" );
			CHECK( bEllRects && nInkC >= 60 && nDotsC >= 6 && nRestC == 0, "rdcase display: -webkit-box with -webkit-line-clamp is read as an ellipsis too ( one line here, where WeChat clamps to two )" );
		}
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_rdtest.png" ) ), "rdcase page painted to wcmp_rdtest.png" );
	} else if ( bImgPage ) {
		// ---- <image mode> through the loader chain, pixels read back ( measured in the devtools ): the
		// three scalings on a 300 x 60 box, three crops on 100 x 100, widthFix / heightFix boxes, a round avatar
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		const COLORREF clrWhite = RGB( 0xff, 0xff, 0xff );
		COLORREF clr = 0;
		RECT rcS1, rcS2, rcS3, rcC1, rcC2, rcC3, rcW1, rcW3, rcW2, rcH1, rcRound;
		const bool bRects = hm_wcmp_query_rect( pRoot, _T( "s1" ), 0, &rcS1 ) && hm_wcmp_query_rect( pRoot, _T( "s2" ), 0, &rcS2 ) && hm_wcmp_query_rect( pRoot, _T( "s3" ), 0, &rcS3 )
		                    && hm_wcmp_query_rect( pRoot, _T( "c1" ), 0, &rcC1 ) && hm_wcmp_query_rect( pRoot, _T( "c2" ), 0, &rcC2 ) && hm_wcmp_query_rect( pRoot, _T( "c3" ), 0, &rcC3 )
		                    && hm_wcmp_query_rect( pRoot, _T( "w1" ), 0, &rcW1 ) && hm_wcmp_query_rect( pRoot, _T( "w3" ), 0, &rcW3 ) && hm_wcmp_query_rect( pRoot, _T( "w2" ), 0, &rcW2 )
		                    && hm_wcmp_query_rect( pRoot, _T( "h1" ), 0, &rcH1 ) && hm_wcmp_query_rect( pRoot, _T( "round" ), 0, &rcRound );
		// a colour class by hue ( the picture's quadrants: red / green / yellow / blue, cyan for wide )
		enum { NONE = 0, RED, GREEN, YELLOW, BLUE, CYAN, WHITE, GREY } e;
		class _Hue {
		public:
			static int Of( COLORREF c ) {
				const int r = GetRValue( c ), g = GetGValue( c ), b = GetBValue( c );
				if ( r > 240 && g > 240 && b > 240 ) return WHITE;
				if ( abs( r - g ) < 12 && abs( g - b ) < 12 ) return GREY;
				if ( r > 200 && g < 80 && b < 80 ) return RED;
				if ( g > 200 && r < 80 && b < 80 ) return GREEN;
				if ( r > 200 && g > 200 && b < 80 ) return YELLOW;
				if ( b > 200 && r < 80 && g < 80 ) return BLUE;
				if ( g > 200 && b > 200 && r < 80 ) return CYAN;
				return NONE;
			}
		};
		int nS1[ 4 ] = { 0 }, nS2[ 5 ] = { 0 }, nS3[ 4 ] = { 0 }, nC1[ 4 ] = { 0 }, nC2[ 4 ] = { 0 }, nC3[ 4 ] = { 0 };
		const bool bPx = bRects
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS1.left + 10, rcS1.top + 10, clr ) && ( nS1[ 0 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS1.right - 10, rcS1.top + 10, clr ) && ( nS1[ 1 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS1.left + 10, rcS1.bottom - 10, clr ) && ( nS1[ 2 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS1.right - 10, rcS1.bottom - 10, clr ) && ( nS1[ 3 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS2.left + 5, rcS2.top + 30, clr ) && ( nS2[ 0 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS2.right - 5, rcS2.top + 30, clr ) && ( nS2[ 1 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS2.left + _px( 125 ), rcS2.top + _px( 20 ), clr ) && ( nS2[ 2 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS2.left + _px( 175 ), rcS2.top + _px( 20 ), clr ) && ( nS2[ 3 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS3.left + 10, rcS3.top + 10, clr ) && ( nS3[ 0 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS3.right - 10, rcS3.top + 10, clr ) && ( nS3[ 1 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS3.left + 10, rcS3.bottom - 10, clr ) && ( nS3[ 2 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcS3.right - 10, rcS3.bottom - 10, clr ) && ( nS3[ 3 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC1.left + 10, rcC1.top + 10, clr ) && ( nC1[ 0 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC1.right - 10, rcC1.top + 10, clr ) && ( nC1[ 1 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC1.left + 10, rcC1.bottom - 10, clr ) && ( nC1[ 2 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC1.right - 10, rcC1.bottom - 10, clr ) && ( nC1[ 3 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC2.left + 10, rcC2.top + 10, clr ) && ( nC2[ 0 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC2.right - 10, rcC2.top + 10, clr ) && ( nC2[ 1 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC2.left + 10, rcC2.bottom - 10, clr ) && ( nC2[ 2 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC2.right - 10, rcC2.bottom - 10, clr ) && ( nC2[ 3 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC3.left + 10, rcC3.top + 10, clr ) && ( nC3[ 0 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC3.right - 10, rcC3.top + 10, clr ) && ( nC3[ 1 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC3.left + 10, rcC3.bottom - 10, clr ) && ( nC3[ 2 ] = _Hue::Of( clr ) )
		                 && _pixel_at( hWnd, pKeelObjRoot, rcC3.right - 10, rcC3.bottom - 10, clr ) && ( nC3[ 3 ] = _Hue::Of( clr ) );
		nS2[ 4 ] = bRects && _pixel_at( hWnd, pKeelObjRoot, rcS2.left + _px( 150 ), rcS2.top + _px( 55 ), clr ) ? _Hue::Of( clr ) : -1;   // the bottom edge inside the picture
		printf( "      hues: s1 %d %d %d %d | s2 margins %d %d inside %d %d edge %d | s3 %d %d %d %d | c1 %d %d %d %d | c2 %d %d %d %d | c3 %d %d %d %d\n",
		        nS1[ 0 ], nS1[ 1 ], nS1[ 2 ], nS1[ 3 ], nS2[ 0 ], nS2[ 1 ], nS2[ 2 ], nS2[ 3 ], nS2[ 4 ], nS3[ 0 ], nS3[ 1 ], nS3[ 2 ], nS3[ 3 ],
		        nC1[ 0 ], nC1[ 1 ], nC1[ 2 ], nC1[ 3 ], nC2[ 0 ], nC2[ 1 ], nC2[ 2 ], nC2[ 3 ], nC3[ 0 ], nC3[ 1 ], nC3[ 2 ], nC3[ 3 ] );
		CHECK( bPx && nS1[ 0 ] == RED && nS1[ 1 ] == GREEN && nS1[ 2 ] == YELLOW && nS1[ 3 ] == BLUE,
		       "imgpage scaleToFill ( the default ) stretches the picture into the box: the four quadrants reach the four corners" );
		CHECK( bPx && nS2[ 0 ] == WHITE && nS2[ 1 ] == WHITE && nS2[ 2 ] == RED && nS2[ 3 ] == GREEN && nS2[ 4 ] != WHITE,
		       "imgpage aspectFit: the whole picture, 80 x 60 centred in the 300 x 60 box, white on both sides" );
		CHECK( bPx && nS3[ 0 ] == RED && nS3[ 1 ] == GREEN && nS3[ 2 ] == YELLOW && nS3[ 3 ] == BLUE,
		       "imgpage aspectFill: the picture covers the box, its middle band shows ( red green / yellow blue )" );
		CHECK( bPx && nC1[ 0 ] == RED && nC1[ 1 ] == GREEN && nC1[ 2 ] == YELLOW && nC1[ 3 ] == BLUE
		       && nC2[ 0 ] == RED && nC2[ 1 ] == RED && nC2[ 2 ] == YELLOW && nC2[ 3 ] == YELLOW
		       && nC3[ 0 ] == GREEN && nC3[ 1 ] == GREEN && nC3[ 2 ] == BLUE && nC3[ 3 ] == BLUE,
		       "imgpage the crop modes show the picture unscaled at their region: top = its top middle band, left = its left column, bottom right = its lower right quarter" );
		// widthFix / heightFix boxes, the stretch row, the picture that never loads, the round avatar
		int nW1 = 0, nW3 = 0, nBelow = 0, nH1 = 0, nRoundTL = 0, nRoundBR = 0, nRoundCorner = 0;
		const bool bPx2 = bRects && _pixel_at( hWnd, pKeelObjRoot, ( rcW1.left + rcW1.right ) / 2, ( rcW1.top + rcW1.bottom ) / 2, clr ) && ( nW1 = _Hue::Of( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, ( rcW3.left + rcW3.right ) / 2, ( rcW3.top + rcW3.bottom ) / 2, clr ) && ( nW3 = _Hue::Of( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcW3.left + 10, rcW3.bottom + _px( 20 ), clr ) && ( nBelow = _Hue::Of( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, ( rcH1.left + rcH1.right ) / 2, ( rcH1.top + rcH1.bottom ) / 2, clr ) && ( nH1 = _Hue::Of( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcRound.left + _px( 10 ), rcRound.top + _px( 10 ), clr ) && ( nRoundTL = _Hue::Of( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcRound.right - _px( 10 ), rcRound.bottom - _px( 10 ), clr ) && ( nRoundBR = _Hue::Of( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcRound.left + 1, rcRound.top + 1, clr ) && ( nRoundCorner = _Hue::Of( clr ) );
		const bool bSizes = bRects && _rc_sz( rcW1, 100, 50 ) && _rc_sz( rcW3, 100, 50 ) && _rc_sz( rcW2, 320, 160 ) && _rc_sz( rcH1, 80, 40 )
		                    && abs( (int)rcW3.top - (int)_px( 360.0 ) ) <= 1;   // at the cross start of the stretching row, not stretched
		printf( "      sizes: w1 %ldx%ld w3 %ldx%ld w2 %ldx%ld h1 %ldx%ld | w1 %d w3 %d below %d h1 %d round %d %d corner %d\n",
		        rcW1.right - rcW1.left, rcW1.bottom - rcW1.top, rcW3.right - rcW3.left, rcW3.bottom - rcW3.top, rcW2.right - rcW2.left, rcW2.bottom - rcW2.top,
		        rcH1.right - rcH1.left, rcH1.bottom - rcH1.top, nW1, nW3, nBelow, nH1, nRoundTL, nRoundBR, nRoundCorner );
		CHECK( bSizes && bPx2 && nW1 == CYAN && nW3 == CYAN && nBelow == GREY && nH1 == CYAN,
		       "imgpage widthFix: 100 wide is 50 high, inside a stretching flex row it is still 50 ( the row shows below it ), no width is 320 x 160; heightFix: 40 high is 80 wide" );
		CHECK( bPx2 && nRoundTL == RED && nRoundBR == BLUE && nRoundCorner == WHITE,
		       "imgpage a round aspectFill avatar shows the picture's middle ( red upper left, blue lower right ), the corner stays the page" );
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_imgtest.png" ) ), "imgpage page painted to wcmp_imgtest.png" );
	} else if ( bWrapPage ) {
		// ---- multi-line flex through the loader chain ( roadmap step 4, doc/WCMP.md 9.4 ): a photo grid of
		// 200rpx cells under gap: 8 ( three to a line in the 336 content width, the second line a gap below,
		// the container as tall as both ), lllclient's two calc(50% - 4px) columns, a tag cloud broken by its
		// content ( six 40px tags to a line, the seventh wraps ), a wrap-reverse row ( the first line at the
		// cross end, flex-start reading as end ), align-content: space-between over a 120px box; pixels read back
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		COLORREF clr = 0;
		const bool bGrid = _qr( pRoot, _T( "grid3" ), 0, 20.0, 20.0, 336.0, 128.0 )
		                   && _qr( pRoot, _T( "g3" ), 0, 20.0, 20.0, 100.0, 60.0 ) && _qr( pRoot, _T( "g3" ), 1, 128.0, 20.0, 100.0, 60.0 )
		                   && _qr( pRoot, _T( "g3" ), 2, 236.0, 20.0, 100.0, 60.0 ) && _qr( pRoot, _T( "g3" ), 3, 20.0, 88.0, 100.0, 60.0 )
		                   && _qr( pRoot, _T( "g3" ), 4, 128.0, 88.0, 100.0, 60.0 ) && _qr( pRoot, _T( "g3" ), 5, 236.0, 88.0, 100.0, 60.0 );
		CHECK( bGrid, "wrappage the photo grid: three 200rpx cells to a line, 8 between them, the second line a gap below; the auto height is both lines plus the gap" );
		const bool bCols = _qr( pRoot, _T( "grid2" ), 0, 20.0, 160.0, 336.0, 108.0 )
		                   && _qr( pRoot, _T( "g2" ), 0, 20.0, 160.0, 164.0, 50.0 ) && _qr( pRoot, _T( "g2" ), 1, 192.0, 160.0, 164.0, 50.0 )
		                   && _qr( pRoot, _T( "g2" ), 2, 20.0, 218.0, 164.0, 50.0 ) && _qr( pRoot, _T( "g2" ), 3, 192.0, 218.0, 164.0, 50.0 );
		CHECK( bCols, "wrappage lllclient's two columns, calc(50% - 4px) with gap: 8: two to a line, exactly filling the width" );
		const bool bTags = _qr( pRoot, _T( "tags" ), 0, 20.0, 280.0, 336.0, 54.0, 2 )
		                   && _qr( pRoot, _T( "tag" ), 0, 20.0, 280.0, 40.0, 24.0, 2 ) && _qr( pRoot, _T( "tag" ), 5, 270.0, 280.0, 40.0, 24.0, 2 )
		                   && _qr( pRoot, _T( "tag" ), 6, 20.0, 310.0, 40.0, 24.0, 2 ) && _qr( pRoot, _T( "tag" ), 7, 70.0, 310.0, 40.0, 24.0, 2 );
		CHECK( bTags, "wrappage the tag cloud: content-sized tags, six to a line ( 40 + 10 each in 336 ), the seventh on the second line a row-gap below" );
		const bool bRev = _qr( pRoot, _T( "rev" ), 0, 20.0, 346.0, 336.0, 100.0 )
		                  && _qr( pRoot, _T( "rit" ), 0, 20.0, 406.0, 150.0, 40.0 ) && _qr( pRoot, _T( "rit" ), 1, 180.0, 406.0, 150.0, 40.0 )
		                  && _qr( pRoot, _T( "rit" ), 2, 20.0, 351.0, 150.0, 40.0 );
		CHECK( bRev, "wrappage wrap-reverse in a 100px row with align-items: flex-start: the first line 60 down ( at the end of its 45 ), the second 5 down" );
		const bool bAc = _qr( pRoot, _T( "acbox" ), 0, 20.0, 458.0, 336.0, 120.0 )
		                 && _qr( pRoot, _T( "ait" ), 0, 20.0, 458.0, 150.0, 40.0 ) && _qr( pRoot, _T( "ait" ), 1, 180.0, 458.0, 150.0, 40.0 )
		                 && _qr( pRoot, _T( "ait" ), 2, 20.0, 538.0, 150.0, 40.0 );
		CHECK( bAc, "wrappage align-content: space-between over a 120px box: the first line on the top, the second on the bottom" );
		// the base library's buttons under style v2 ( measured in the devtools ): the
		// 184px one centred by its auto margins, the mini one inline-block - its
		// width the text plus its 12px padding, no stretch, no centring - 32 high (
		// line-height 2 of 16 ), and an italic text beside it
		RECT rcWb, rcMini, rcItal;
		const bool bBtns = _qro( pRoot, _T( "wb" ), 0, ( W - 184.0 ) / 2.0, 578.0, 184.0, 40.0, rcWb )
		                   && _qro( pRoot, _T( "mini" ), 0, 20.0, 626.0, 58.0, 32.0, rcMini, 12 )
		                   && hm_wcmp_query_rect( pRoot, _T( "ital" ), 0, &rcItal ) && rcItal.left >= rcMini.right + _px( 11 )
		                   && abs( (int)rcItal.top - (int)_px( 629.0 ) ) <= 4;
		printf( "      buttons: wb (%ld, %ld, %ld, %ld) mini (%ld, %ld, %ld, %ld) italic text (%ld, %ld, %ld, %ld)\n",
		        rcWb.left, rcWb.top, rcWb.right, rcWb.bottom, rcMini.left, rcMini.top, rcMini.right, rcMini.bottom, rcItal.left, rcItal.top, rcItal.right, rcItal.bottom );
		CHECK( bBtns, "wrappage the base library's buttons: 184px centred by its auto margins, the mini one inline-block with its own width ( the text + 24 ) at the left, 32 high ( devtools )" );
		const int nDarkItal = _count_dark( hWnd, pKeelObjRoot, rcItal );
		CHECK( bBtns && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "wb" ), 0, 4, _px( 20 ), clr ) && clr == RGB( 0xf8, 0xf8, 0xf8 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "mini" ), 0, 4, _px( 16 ), clr ) && clr == RGB( 0xf8, 0xf8, 0xf8 ) && nDarkItal > 10,
		       "wrappage the buttons are painted ( the base library's #f8f8f8 ), the italic text is drawn" );
		const bool bPx = bGrid && bCols && bTags && bRev && bAc
		                 && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "g3" ), 0, 6, 6, clr ) && clr != RGB( 0xff, 0xff, 0xff )
		                 && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "g2" ), 0, _px( 82 ), _px( 25 ), clr ) && clr == RGB( 0xff, 0x00, 0x00 )
		                 && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "g2" ), 3, _px( 82 ), _px( 25 ), clr ) && clr == RGB( 0xff, 0xff, 0x00 )
		                 && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "tag" ), 0, 3, _px( 12 ), clr ) && clr == RGB( 0xee, 0xee, 0xee )
		                 && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "rit" ), 0, _px( 75 ), _px( 20 ), clr ) && clr == RGB( 0xff, 0x00, 0x00 )
		                 && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "rit" ), 2, _px( 75 ), _px( 20 ), clr ) && clr == RGB( 0x00, 0x00, 0xff )
		                 && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "ait" ), 2, _px( 75 ), _px( 20 ), clr ) && clr == RGB( 0x99, 0x99, 0x99 );
		if ( !bPx )
			printf( "      wrappage pixels: last %06x\n", (unsigned int)clr );
		CHECK( bPx, "wrappage the boxes are painted where they were laid out: a picture in the grid's first cell, red / yellow in the columns, the tag's grey padding, the reversed row's red and blue, the grey line at the box's end" );
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_wraptest.png" ) ), "wrappage page painted to wcmp_wraptest.png" );
		// the button under the pointer ( the desktop hover feedback, as btntest pins it ):
		// the hover ends when the pointer moves off onto something that is NO button
		// too - that move is cut for the other observers ( a covered button must not
		// hover ), so the page controller ends the hover of the button left behind
		// ( seen in the preview: the 184 button stayed dark once the pointer left it
		// for the empty row ); a press in flight keeps its look until the release
		const POINT ptC = { ( rcWb.left + rcWb.right ) / 2, ( rcWb.top + rcWb.bottom ) / 2 };
		const POINT ptBeside = { rcWb.left - _px( 30 ), ( rcWb.top + rcWb.bottom ) / 2 };   // the empty part of the row
		const POINT ptAbove = { ( rcWb.left + rcWb.right ) / 2, rcWb.top - _px( 10 ) };    // the grey box above ( no button )
		const POINT ptMini = { ( rcMini.left + rcMini.right ) / 2, ( rcMini.top + rcMini.bottom ) / 2 };
		const int nX = rcWb.left + _px( 4 ), nY = rcWb.top + _px( 4 );                       // inside the padding: the background only
		int nHover = -1, nBeside = -1, nAgain = -1, nAbove = -1, nToMini = -1, nPress = -1, nDragOut = -1, nReleaseOut = -1, nMiniHover = -1;
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptC.x, ptC.y ) );
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nHover = (int)GetRValue( clr );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptBeside.x, ptBeside.y ) );   // a cut move: the controller ends the hover
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nBeside = (int)GetRValue( clr );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptC.x, ptC.y ) );
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nAgain = (int)GetRValue( clr );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptAbove.x, ptAbove.y ) );
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nAbove = (int)GetRValue( clr );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptC.x, ptC.y ) );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptMini.x, ptMini.y ) );      // onto the mini button: a button, the move is not cut
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nToMini = (int)GetRValue( clr );
		_pixel_at( hWnd, pKeelObjRoot, rcMini.left + 4, rcMini.top + 4, clr ); nMiniHover = (int)GetRValue( clr );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptC.x, ptC.y ) );
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptC.x, ptC.y ) );
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nPress = (int)GetRValue( clr );
		::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptBeside.x, ptBeside.y ) );   // dragged off while pressed: the press keeps its look
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nDragOut = (int)GetRValue( clr );
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptBeside.x, ptBeside.y ) );
		_pixel_at( hWnd, pKeelObjRoot, nX, nY, clr ); nReleaseOut = (int)GetRValue( clr );
		printf( "      184 button: hover %d, beside %d, again %d, above %d, onto the mini %d ( mini %d ), pressed %d, dragged off %d, released outside %d\n",
		        nHover, nBeside, nAgain, nAbove, nToMini, nMiniHover, nPress, nDragOut, nReleaseOut );
		CHECK( abs( nHover - 223 ) <= 2 && abs( nBeside - 248 ) <= 2 && abs( nAgain - 223 ) <= 2 && abs( nAbove - 248 ) <= 2 && abs( nToMini - 248 ) <= 2 && abs( nMiniHover - 223 ) <= 2,
		       "wrappage the hover ends when the pointer leaves the button for something that is no button ( the cut move ), as it does onto another button; the mini button hovers in turn" );
		CHECK( abs( nPress - 223 ) <= 2 && abs( nDragOut - 223 ) <= 2 && abs( nReleaseOut - 248 ) <= 2,
		       "wrappage a press keeps its look while the pointer is dragged off, and ends on the release outside" );
		_pump( hWnd );
	} else if ( bMarketPage || bMyParkingPage || bMyFavoritePage || bMyMarketPage ) {
		// ---- roadmap step 5 ( doc/WCMP.md 9.5 ): lllclient's market ( the second tab page )
		// and its three "my" list pages through the loader chain. the boxes are the
		// devtools' ( 390, a status bar of 47 ) scaled to this window ( 376, the desktop
		// profile: no status bar, no capsule room ): the weui bar is 44 high here, its
		// back chevron 12 x 24 at 16 / 10; the rpx terms round down one by one
		const bool bMyPage = bMyParkingPage || bMyFavoritePage || bMyMarketPage;
		const wchar_t* szPageName = bMarketPage ? L"market" : bMyParkingPage ? L"my-parking" : bMyFavoritePage ? L"my-favorite" : L"my-market";
		wchar_t szSample[ 160 ];
		swprintf_s( szSample, 160, L"wcmp\\pages\\%s\\%s.sample.json", szPageName, szPageName );
		std::wstring strSample;
		const bool bHaveSample = _read_utf8_file( szSample, strSample );
		CHECK( bHaveSample && hm_page_set_data( pRoot, strSample.c_str() ), "roadmap5 the page's sample data is the host's word ( Page( { data } ) ): taken" );
		if ( bMarketPage )
			hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 1 }" );   // the page's onShow: the second item
		_pump( hWnd );
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		COLORREF clr = 0;
		// the weui navigation bar: 44 high, the title centred in it; with back = true a
		// chevron - the svg mask in the bar's colour - 16 from the left, 10 down
		RECT rcBar, rcCentre, rcChevron;
		// with back = true the slot takes the button wrapper's 46 on both sides ( css: with
		// no capsule's room the slot would be its 16px padding and the centre cover the button )
		const double dSlot = bMyPage ? 46.0 : 16.0;
		const bool bBar = _qro( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0.0, 0.0, 376.0, 44.0, rcBar )
		                  && _qro( pRoot, _T( "weui-navigation-bar__center" ), 0, dSlot, 0.0, 376.0 - 2.0 * dSlot, 44.0, rcCentre );
		const bool bLeftSlot = bMyPage ? _qr( pRoot, _T( "weui-navigation-bar__left" ), 0, 0.0, 0.0, 46.0, 44.0 ) : true;
		const bool bChevron = bMyPage && bBar && _qro( pRoot, _T( "weui-navigation-bar__btn_goback" ), 0, 16.0, 10.0, 12.0, 24.0, rcChevron );
		int nTitleInk = bBar ? _count_dark( hWnd, pKeelObjRoot, rcCentre ) : -1;
		int nChevronInk = bChevron ? _count_dark( hWnd, pKeelObjRoot, rcChevron ) : -1;
		COLORREF cCorner = 0;
		if ( bChevron )
			_pixel_at( hWnd, pKeelObjRoot, rcChevron.left, rcChevron.top, cCorner );
		int nRedTab = 0, nGreenTab = 0, nSat = 0;   // the tab bar's selected item ( the market block )
		printf( "      bar: title ink %d; chevron ink %d corner %06x\n", nTitleInk, nChevronInk, (unsigned)cCorner );
		CHECK( bBar && bLeftSlot && nTitleInk >= 20, "roadmap5 the weui navigation bar on the desktop profile: 44 high, the title centred and drawn; with back = true the left slot is the button wrapper's 46 ( the title's box 284 between the rooms )" );
		CHECK( !bMyPage || ( bChevron && nChevronInk >= 10 && _near( cCorner, RGB( 0xff, 0xff, 0xff ), 6 ) ),
		       "roadmap5 back = true: the chevron is the svg mask in the bar's colour ( 12 x 24 at 16 / 10 - measured in the devtools ), a dark stroke, the corners the bar" );
		if ( bMarketPage ) {
			// the filter bar, the list, the cards: the picture 200 x 150rpx, one line of
			// title with the dots where WeChat clamps two, the price, the publisher row,
			// the location joined and the date cut by the host's formatters
			RECT rcFilter, rcChip, rcBox, rcBtn, rcList, rcCard, rcImage, rcInfo, rcTitle, rcPrice, rcAvatar, rcNick, rcStats, rcBottom, rcLoc, rcTime, rcTab;
			const bool bRects = _qro( pRoot, _T( "filter-bar" ), 0, 0.0, 44.0, 376.0, 44.0, rcFilter )
			                    && _qro( pRoot, _T( "filter-item" ), 0, 12.0, 51.3333, 52.0, 29.3333, rcChip )
			                    && _qro( pRoot, _T( "search-box" ), 0, 72.0, 50.0, 224.0, 32.0, rcBox )
			                    && _qro( pRoot, _T( "search-btn" ), 0, 304.0, 50.0, 60.0, 32.0, rcBtn )
			                    && _qro( pRoot, _T( "list-scroll" ), 0, 0.0, 88.0, 376.0, 530.0, rcList )
			                    && _qro( pRoot, _T( "market-card" ), 0, 12.0, 96.0, 352.0, 99.3333, rcCard )
			                    && _qro( pRoot, _T( "card-image" ), 0, 24.0, 108.0, 100.0, 75.3333, rcImage )
			                    && _qro( pRoot, _T( "card-info" ), 0, 136.0, 108.0, 216.0, 75.3333, rcInfo )
			                    && _qro( pRoot, _T( "card-title" ), 0, 136.0, 108.0, 164.0, 21.3333, rcTitle )
			                    && _qro( pRoot, _T( "card-price" ), 0, 308.0, 108.0, 44.0, 21.3333, rcPrice )
			                    && _qro( pRoot, _T( "card-avatar" ), 0, 136.0, 137.3333, 20.0, 20.0, rcAvatar )
			                    && _qro( pRoot, _T( "card-nick" ), 0, 162.0, 139.3333, 48.0, 16.6667, rcNick, 2 )
			                    && _qro( pRoot, _T( "card-stats" ), 0, 304.6667, 140.0, 47.3333, 15.3333, rcStats, 2 )
			                    && _qro( pRoot, _T( "card-bottom" ), 0, 136.0, 166.0, 216.0, 17.3333, rcBottom, 2 )
			                    && _qro( pRoot, _T( "card-location" ), 0, 136.0, 166.0, 114.0, 17.3333, rcLoc, 2 )
			                    && _qro( pRoot, _T( "card-time" ), 0, 285.3333, 166.0, 66.6667, 17.3333, rcTime, 2 )
			                    && _qro( pRoot, _T( "tab-bar" ), 0, 0.0, 617.3333, 376.0, 50.6667, rcTab, 2 );
			// the second card: a short title, the price as the words
			const bool bSecond = bRects && _qr( pRoot, _T( "card-title" ), 1, 136.0, 217.3333, 177.3333, 20.6667, 2 )
			                     && _qr( pRoot, _T( "card-price" ), 1, 321.3333, 217.3333, 30.6667, 20.6667, 2 );
			// the texts the host's formatters made ( <wxs> is the host's ): the location
			// joined with the suffixes, the date cut from the timestamp; the price + its unit
			hm_wcmp_node_info info;
			wchar_t szText[ 128 ] = { 0 };
			info.m_szText = szText; info.m_nTextMax = 128;
			const bool bLoc = hm_wcmp_query_node( pRoot, _T( "card-location" ), 0, &info ) && wcscmp( szText, L"\u9633\u5149\u82b1\u56ed 3\u680b 1203\u5ba4" ) == 0;
			const bool bTime = hm_wcmp_query_node( pRoot, _T( "card-time" ), 0, &info ) && wcscmp( szText, L"2025-12-20" ) == 0;
			const bool bPrice = hm_wcmp_query_node( pRoot, _T( "card-price" ), 0, &info ) && wcscmp( szText, L"300\u5143" ) == 0
			                   && hm_wcmp_query_node( pRoot, _T( "card-price" ), 1, &info ) && wcscmp( szText, L"\u9762\u8bae" ) == 0;
			const bool bStats = hm_wcmp_query_node( pRoot, _T( "card-stats" ), 0, &info ) && wcscmp( szText, L"42\u4eba\u770b\u8fc7" ) == 0;
			if ( !bLoc ) printf( "      market location text: '%ls'\n", szText );
			// the look: the chip and the button green, the price orange, the title cut with the dots
			RECT rcDots = { rcTitle.right - _px( 20.0 ), rcTitle.top, rcTitle.right, rcTitle.bottom }, rcDotsInk;
			const bool bDots = bRects && _ink_box( hWnd, pKeelObjRoot, rcDots, RGB( 0xff, 0xff, 0xff ), rcDotsInk, 40 );
			int nRedPrice = 0, nGreenPrice = 0, nSatPrice = 0;
			if ( bRects )
				_count_hues( hWnd, pKeelObjRoot, rcPrice, nRedPrice, nGreenPrice, nSatPrice );
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, rcChip.left + _px( 4 ), ( rcChip.top + rcChip.bottom ) / 2, clr ) && _near( clr, RGB( 0x07, 0xc1, 0x60 ), 8 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcBtn.left + _px( 4 ), ( rcBtn.top + rcBtn.bottom ) / 2, clr ) && _near( clr, RGB( 0x07, 0xc1, 0x60 ), 8 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcImage.left + _px( 50 ), rcImage.top + _px( 37 ), clr ) && GetBValue( clr ) > 150   // the photo
			                 && hm_wcmp_query_rect( pRoot, _T( "tabbar_text" ), 1, &rcChip ) && ( _count_hues( hWnd, pKeelObjRoot, rcChip, nRedTab, nGreenTab, nSat ), nGreenTab > 0 );
			printf( "      market: rects %d second %d, location %d time %d price %d stats %d, dots %d, price red %d, tab green %d, pixels %d\n", (int)bRects, (int)bSecond, (int)bLoc, (int)bTime, (int)bPrice, (int)bStats, (int)bDots, nRedPrice, nGreenTab, (int)bPx );
			CHECK( bRects && bSecond, "marketpage the filter bar ( 44, a 64rpx chip and button, the search box between ), the list under it to the tab bar, the cards: 24rpx padding round a 200 x 150rpx picture and an info column of min-height 150rpx with its rows ( title one line here, where WeChat clamps two ), the tab bar 50.67 over the bottom" );
			CHECK( bLoc && bTime && bPrice && bStats, "marketpage the <wxs> helpers are the host's formatters: joinLocation ( the falsy parts left out, the suffixes on ), formatDate ( the date part ); the price with its unit, or the words; N ren kan guo" );
			CHECK( bPx && bDots && nRedPrice >= 4, "marketpage the look: the chip and the button in the green, the picture, the price in its orange, the second tab item green; the long title ends in the dots" );
			// the empty state: the host's other sample
			std::wstring strEmpty;
			if ( _read_utf8_file( L"wcmp\\pages\\market\\market.empty.sample.json", strEmpty ) )
				hm_page_set_data( pRoot, strEmpty.c_str() );
			_pump( hWnd );
			RECT rcEmptyText;
			const bool bEmpty = hm_wcmp_query_rect( pRoot, _T( "empty-text" ), 0, &rcEmptyText ) && hm_wcmp_query_rect( pRoot, _T( "market-card" ), 0, &rcCard ) == false
			                   && hm_wcmp_query_rect( pRoot, _T( "search-box" ), 0, &rcBox );
			CHECK( bEmpty, "marketpage an empty list: the empty state's text, no card, the bar and the search box as they were" );
			CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_market.png" ) ), "marketpage page painted to wcmp_market.png" );
		} else if ( bMyParkingPage ) {
			// the list of the user's parking spots: the card of the parking page with a
			// status badge beside the title, the type chip and the price on the last
			// row, the offline one with a republish button, the floating publish button
			RECT rcScroll, rcCard, rcImage, rcTitleRow, rcTitle, rcStatus, rcCommunity, rcMeta, rcType, rcPrice, rcValue, rcUnit, rcRepublish, rcFab, rcIcon;
			const bool bRects = _qro( pRoot, _T( "scrollarea" ), 0, 0.0, 44.0, 376.0, 624.0, rcScroll )
			                    && _qro( pRoot, _T( "parking-card" ), 0, 12.0, 54.0, 352.0, 99.3333, rcCard )
			                    && _qro( pRoot, _T( "parking-image" ), 0, 24.0, 66.0, 100.0, 75.3333, rcImage )
			                    && _qro( pRoot, _T( "parking-title-row" ), 0, 136.0, 66.0, 216.0, 21.3333, rcTitleRow )
			                    && _qro( pRoot, _T( "parking-title" ), 0, 136.0, 66.0, 166.0, 21.3333, rcTitle )
			                    && _qro( pRoot, _T( "parking-status" ), 0, 310.0, 67.3333, 42.0, 18.0, rcStatus, 2 )
			                    && _qro( pRoot, _T( "parking-community" ), 0, 136.0, 91.3333, 216.0, 16.6667, rcCommunity, 2 )
			                    && _qro( pRoot, _T( "parking-meta" ), 0, 136.0, 116.0, 216.0, 25.3333, rcMeta, 2 )
			                    && _qro( pRoot, _T( "parking-type" ), 0, 136.0, 118.0, 38.6667, 21.3333, rcType, 2 )
			                    && _qro( pRoot, _T( "parking-price" ), 0, 289.3333, 116.0, 62.6667, 25.3333, rcPrice, 2 )
			                    && _qro( pRoot, _T( "price-value" ), 0, 289.3333, 116.0, 33.3333, 25.3333, rcValue, 2 )
			                    && _qro( pRoot, _T( "price-unit" ), 0, 324.6667, 122.6667, 27.3333, 15.3333, rcUnit, 2 )
			                    && _qro( pRoot, _T( "republish-btn" ), 0, 282.0, 225.3333, 68.0, 24.6667, rcRepublish, 2 )
			                    && _qro( pRoot, _T( "float-publish-btn" ), 0, 306.0, 598.0, 50.0, 50.0, rcFab )
			                    && _qro( pRoot, _T( "publish-icon" ), 0, 320.6667, 596.0, 20.6667, 50.0, rcIcon, 2 );
			// the offline card ( status 4 ): the price before the republish button, the badge grey
			const bool bOffline = bRects && _qr( pRoot, _T( "parking-price" ), 1, 174.6667, 224.6667, 52.0, 25.3333, 2 )
			                      && _qr( pRoot, _T( "price-unit" ), 1, 215.3333, 232.0, 11.3333, 15.3333, 2 );
			hm_wcmp_node_info info;
			wchar_t szText[ 128 ] = { 0 };
			info.m_szText = szText; info.m_nTextMax = 128;
			const bool bTexts = hm_wcmp_query_node( pRoot, _T( "parking-title" ), 0, &info ) && wcscmp( szText, L"2\u5c42 A-088" ) == 0
			                   && hm_wcmp_query_node( pRoot, _T( "parking-status" ), 0, &info ) && wcscmp( szText, L"\u5df2\u53d1\u5e03" ) == 0
			                   && hm_wcmp_query_node( pRoot, _T( "parking-status" ), 1, &info ) && wcscmp( szText, L"\u5df2\u4e0b\u67b6" ) == 0
			                   && hm_wcmp_query_node( pRoot, _T( "parking-status" ), 2, &info ) && wcscmp( szText, L"\u8349\u7a3f" ) == 0
			                   && hm_wcmp_query_node( pRoot, _T( "price-unit" ), 1, &info ) && wcscmp( szText, L"\u4e07" ) == 0;
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, rcStatus.left + _px( 4 ), rcStatus.top + 2, clr ) && _near( clr, RGB( 0xe6, 0xf7, 0xff ), 6 )   // the published badge
			                 && _pixel_at( hWnd, pKeelObjRoot, rcCard.left + _px( 4 ), rcCard.top + _px( 4 ), clr ) && clr == RGB( 0xff, 0xff, 0xff )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcFab.left + _px( 6 ), ( rcFab.top + rcFab.bottom ) / 2, clr ) && _near( clr, RGB( 0x07, 0xc1, 0x60 ), 8 )
			                 && _pixel_at( hWnd, pKeelObjRoot, ( rcIcon.left + rcIcon.right ) / 2, ( rcIcon.top + rcIcon.bottom ) / 2, clr ) && clr == RGB( 0xff, 0xff, 0xff )   // the plus
			                 && _pixel_at( hWnd, pKeelObjRoot, rcRepublish.left + _px( 6 ), ( rcRepublish.top + rcRepublish.bottom ) / 2, clr ) && _near( clr, RGB( 0x07, 0xc1, 0x60 ), 30 );
			printf( "      my-parking: rects %d offline %d texts %d pixels %d\n", (int)bRects, (int)bOffline, (int)bTexts, (int)bPx );
			CHECK( bRects && bOffline, "myparkingpage the list fills the window under the bar ( 624 ); the card: 24rpx padding, the 200 x 150rpx picture, the title row with a 42 x 18 badge at its end, the community line, the meta row ( the type chip, the price at the end: the 36rpx value and the small unit ); the offline card's price before its republish button; the floating button 50 x 50 at 20 / 20 with its +" );
			CHECK( bTexts, "myparkingpage the status badges are the markup's ternaries over the data ( published / offline / draft ), the title the floor + the number, a sale's unit" );
			CHECK( bPx, "myparkingpage the look: the badge on its blue, the card white, the floating button green with a white +, the republish button green" );
			// the floating button's tap and the chevron's: page events with the markup's names
			const int nMark = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcFab ) );
			const int nFabTaps = _count_handlers( listener, nMark, L"goToPublish" );
			const int nMark2 = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcChevron ) );
			const int nBackTaps = _count_handlers( listener, nMark2, L"back" );
			const bool bFabTap = nFabTaps == 1, bBackTap = nBackTaps == 1;
			printf( "      my-parking taps: fab %d, back %d ( events %d -> %d -> %d )\n", nFabTaps, nBackTaps, nMark, nMark2, listener.m_nPageEvent );
			CHECK( bFabTap && bBackTap, "myparkingpage the floating button's tap is goToPublish, the bar's chevron is back - both page events ( what they do is the host's )" );
			CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_myparking.png" ) ), "myparkingpage page painted to wcmp_myparking.png" );
		} else if ( bMyFavoritePage ) {
			// the mixed feed: a parking card and a market card, each with an unfavourite
			// button; the market card here shows the time raw ( the page's own markup )
			RECT rcParking, rcMarket, rcTitle, rcPrice, rcUnfav1, rcUnfav2, rcStats, rcTime, rcLoc;
			const bool bRects = _qro( pRoot, _T( "parking-card" ), 0, 12.0, 54.0, 352.0, 99.3333, rcParking )
			                    && _qro( pRoot, _T( "market-card" ), 0, 12.0, 163.3333, 352.0, 98.6667, rcMarket )
			                    && _qro( pRoot, _T( "card-title" ), 0, 136.0, 175.3333, 164.0, 20.6667, rcTitle, 2 )
			                    && _qro( pRoot, _T( "card-price" ), 0, 308.0, 175.3333, 44.0, 20.6667, rcPrice, 2 )
			                    && _qro( pRoot, _T( "unfavorite-btn" ), 0, 288.0, 118.0, 64.0, 20.6667, rcUnfav1, 2 )
			                    && _qro( pRoot, _T( "unfavorite-btn" ), 1, 288.0, 229.3333, 64.0, 20.6667, rcUnfav2, 2 )
			                    && _qro( pRoot, _T( "card-stats" ), 0, 136.0, 204.6667, 47.3333, 15.3333, rcStats, 2 )
			                    && _qro( pRoot, _T( "card-time" ), 0, 234.0, 204.0, 118.0, 17.3333, rcTime, 2 )
			                    && _qro( pRoot, _T( "card-location" ), 0, 136.0, 231.3333, 114.0, 16.6667, rcLoc, 2 );
			hm_wcmp_node_info info;
			wchar_t szText[ 128 ] = { 0 };
			info.m_szText = szText; info.m_nTextMax = 128;
			const bool bTexts = hm_wcmp_query_node( pRoot, _T( "card-time" ), 0, &info ) && wcscmp( szText, L"2025-12-20 10:30:00" ) == 0   // raw: this page binds publish_time itself
			                   && hm_wcmp_query_node( pRoot, _T( "card-location" ), 0, &info ) && wcscmp( szText, L"\u9633\u5149\u82b1\u56ed 3\u680b 1203\u5ba4" ) == 0;
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, rcUnfav1.left + _px( 6 ), rcUnfav1.top + _px( 3 ), clr ) && GetRValue( clr ) > 200 && GetGValue( clr ) < 120;   // red
			printf( "      my-favorite: rects %d texts %d pixels %d\n", (int)bRects, (int)bTexts, (int)bPx );
			CHECK( bRects, "myfavoritepage the feed: a parking card then a market card ( the two markups the page switches on _type ), each with its unfavourite button at the row's end; the market card's stats at the left and the raw time at the right of its middle row" );
			CHECK( bTexts && bPx, "myfavoritepage the location joined by the host's formatter, the time as this page binds it ( raw ), the unfavourite button red" );
			CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_myfavorite.png" ) ), "myfavoritepage page painted to wcmp_myfavorite.png" );
		} else {
			// the user's market items: a status badge under the title, the location and the
			// date, the offline item with a republish button; the floating button's plus is
			// a bar and its ::after turned 90 degrees
			RECT rcList, rcCard, rcTitle, rcPrice, rcStatus1, rcStatus2, rcLoc, rcTime, rcRepublish, rcFab, rcPlus;
			const bool bRects = _qro( pRoot, _T( "list-scroll" ), 0, 0.0, 44.0, 376.0, 728.0, rcList )
			                    && _qro( pRoot, _T( "market-card" ), 0, 12.0, 52.0, 352.0, 99.3333, rcCard )
			                    && _qro( pRoot, _T( "card-title" ), 0, 136.0, 64.0, 164.0, 21.3333, rcTitle, 2 )
			                    && _qro( pRoot, _T( "card-price" ), 0, 308.0, 64.0, 44.0, 21.3333, rcPrice, 2 )
			                    && _qro( pRoot, _T( "card-status" ), 0, 136.0, 93.3333, 52.0, 20.6667, rcStatus1, 2 )
			                    && _qro( pRoot, _T( "card-status" ), 1, 136.0, 199.3333, 52.0, 20.6667, rcStatus2, 2 )
			                    && _qro( pRoot, _T( "card-location" ), 0, 136.0, 122.0, 114.0, 17.3333, rcLoc, 2 )
			                    && _qro( pRoot, _T( "card-time" ), 0, 285.3333, 122.0, 66.6667, 17.3333, rcTime, 2 )
			                    && _qro( pRoot, _T( "republish-btn" ), 0, 136.0, 225.3333, 66.0, 22.6667, rcRepublish, 2 )
			                    && _qro( pRoot, _T( "float-publish-btn" ), 0, 306.0, 558.0, 50.0, 50.0, rcFab )
			                    && _qro( pRoot, _T( "float-plus" ), 0, 323.3333, 582.0, 16.0, 2.0, rcPlus, 1 );
			hm_wcmp_node_info info;
			wchar_t szText[ 128 ] = { 0 };
			info.m_szText = szText; info.m_nTextMax = 128;
			const bool bTexts = hm_wcmp_query_node( pRoot, _T( "card-time" ), 0, &info ) && wcscmp( szText, L"2025-12-20" ) == 0
			                   && hm_wcmp_query_node( pRoot, _T( "card-location" ), 0, &info ) && wcscmp( szText, L"\u9633\u5149\u82b1\u56ed 3\u680b 1203\u5ba4" ) == 0
			                   && hm_wcmp_query_node( pRoot, _T( "card-status" ), 1, &info ) && wcscmp( szText, L"\u5df2\u4e0b\u67b6" ) == 0;
			// the plus: white on the bar's row at its centre, white 6 above it ( the turned
			// ::after ), the button's green 10 above ( past the stroke )
			const int nCx = ( rcPlus.left + rcPlus.right ) / 2;
			COLORREF cBar = 0, cAbove = 0, cFar = 0, cFab = 0, cBadge = 0;
			const bool bProbes = bRects && _pixel_at( hWnd, pKeelObjRoot, nCx, ( rcPlus.top + rcPlus.bottom ) / 2, cBar )
			                     && _pixel_at( hWnd, pKeelObjRoot, nCx, rcPlus.top - _px( 6 ), cAbove ) && _pixel_at( hWnd, pKeelObjRoot, nCx, rcPlus.top - _px( 10 ), cFar )
			                     && _pixel_at( hWnd, pKeelObjRoot, rcFab.left + _px( 6 ), ( rcFab.top + rcFab.bottom ) / 2, cFab )
			                     && _pixel_at( hWnd, pKeelObjRoot, rcStatus1.left + _px( 6 ), rcStatus1.top + 2, cBadge );
			const bool bPx = bProbes && _near( cBar, RGB( 0xff, 0xff, 0xff ), 12 ) && _near( cAbove, RGB( 0xff, 0xff, 0xff ), 12 ) && _near( cFar, RGB( 0x07, 0xc1, 0x60 ), 12 )
			                 && _near( cFab, RGB( 0x07, 0xc1, 0x60 ), 12 ) && _near( cBadge, RGB( 0xf0, 0xfa, 0xf5 ), 8 );
			printf( "      my-market probes: bar %06x above %06x far %06x fab %06x badge %06x ( plus %ld,%ld %ldx%ld )\n", (unsigned)cBar, (unsigned)cAbove, (unsigned)cFar, (unsigned)cFab, (unsigned)cBadge,
			        rcPlus.left, rcPlus.top, rcPlus.right - rcPlus.left, rcPlus.bottom - rcPlus.top );
			printf( "      my-market: rects %d texts %d pixels %d\n", (int)bRects, (int)bTexts, (int)bPx );
			CHECK( bRects, "mymarketpage the list ( 100vh + its padding, under the bar ), the cards with a status badge under the title and the location / date row, the offline item's republish button; the floating button 50 x 50 at 20 / 20 and its 16 x 2 bar" );
			CHECK( bTexts && bPx, "mymarketpage the date and the location by the host's formatters, the badge of an offline item; the plus is the bar AND its ::after turned 90 degrees ( a white stroke above the bar ), the button green" );
			CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_mymarket.png" ) ), "mymarketpage page painted to wcmp_mymarket.png" );
		}
	} else if ( bMinePage ) {
		// ---- lllclient's mine page ( roadmap step 3 ) through the loader chain: the user card with a 1rpx
		// border and a gradient avatar ring, the menu lists with hairlines between their items and none under
		// the last one, the logout button, the custom tab bar with the fifth item selected ( the host's word ).
		// the boxes are those measured in the devtools at 390 ( style v2, lllclient's own app.wxss ), scaled
		// to this page's 376 ( 1rpx = 1px here )
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		std::wstring strMine;
		if ( _read_utf8_file( L"wcmp\\pages\\mine\\mine.sample.json", strMine ) )   // the headless path reads no sample: the host's data
			hm_page_set_data( pRoot, strMine.c_str() );
		hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 4 }" );   // what the page's onShow hands ( updateTabBarSelected( 4 ) )
		_pump( hWnd );
		RECT rcCard, rcRing, rcInner, rcDetail, rcSection, rcList, rcItem1, rcItem3, rcIcon, rcTitle, rcBtn, rcTab, rcTabText;
		const bool bRects = hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcCard ) && hm_wcmp_query_rect( pRoot, _T( "avatar-gradient-ring" ), 0, &rcRing )
		                    && hm_wcmp_query_rect( pRoot, _T( "avatar-ring-inner" ), 0, &rcInner ) && hm_wcmp_query_rect( pRoot, _T( "user-detail" ), 0, &rcDetail )
		                    && hm_wcmp_query_rect( pRoot, _T( "menu-section" ), 0, &rcSection ) && hm_wcmp_query_rect( pRoot, _T( "menu-list" ), 0, &rcList )
		                    && hm_wcmp_query_rect( pRoot, _T( "menu-item" ), 0, &rcItem1 ) && hm_wcmp_query_rect( pRoot, _T( "menu-item" ), 2, &rcItem3 )
		                    && hm_wcmp_query_rect( pRoot, _T( "menu-icon" ), 0, &rcIcon ) && hm_wcmp_query_rect( pRoot, _T( "menu-title" ), 0, &rcTitle )
		                    && hm_wcmp_query_rect( pRoot, _T( "btn-logout" ), 0, &rcBtn ) && hm_wcmp_query_rect( pRoot, _T( "tab-bar" ), 0, &rcTab )
		                    && hm_wcmp_query_rect( pRoot, _T( "tabbar_text" ), 4, &rcTabText );
		printf( "      rects: card (%ld,%ld %ldx%ld) ring (%ld,%ld %ldx%ld) inner (%ldx%ld) detail (%ld,%ld %ldx%ld) section (%ld,%ld %ldx%ld) list (%ld,%ld %ldx%ld) item1 (%ldx%ld) item3 (%ldx%ld) icon (%ld,%ld %ldx%ld) title (%ld,%ld) btn (%ld,%ld %ldx%ld) tab (%ldx%ld) text4 (%ld,%ld %ldx%ld)\n",
		        rcCard.left, rcCard.top, rcCard.right - rcCard.left, rcCard.bottom - rcCard.top, rcRing.left, rcRing.top, rcRing.right - rcRing.left, rcRing.bottom - rcRing.top,
		        rcInner.right - rcInner.left, rcInner.bottom - rcInner.top, rcDetail.left, rcDetail.top, rcDetail.right - rcDetail.left, rcDetail.bottom - rcDetail.top,
		        rcSection.left, rcSection.top, rcSection.right - rcSection.left, rcSection.bottom - rcSection.top, rcList.left, rcList.top, rcList.right - rcList.left, rcList.bottom - rcList.top,
		        rcItem1.right - rcItem1.left, rcItem1.bottom - rcItem1.top, rcItem3.right - rcItem3.left, rcItem3.bottom - rcItem3.top,
		        rcIcon.left, rcIcon.top, rcIcon.right - rcIcon.left, rcIcon.bottom - rcIcon.top, rcTitle.left, rcTitle.top, rcBtn.left, rcBtn.top, rcBtn.right - rcBtn.left, rcBtn.bottom - rcBtn.top,
		        rcTab.right - rcTab.left, rcTab.bottom - rcTab.top, rcTabText.left, rcTabText.top, rcTabText.right - rcTabText.left, rcTabText.bottom - rcTabText.top );
		const bool bCard = bRects && _qr2( rcCard, 16, 56, 344, 100 ) && _qr2( rcRing, 33, 73, 66, 66 ) && _qr2( rcInner, 36, 76, 60, 60 )
		                    && abs( (int)rcDetail.left - _px( 111 ) ) <= 2 && rcDetail.right <= rcCard.right - _px( 16 );
		CHECK( bCard, "minepage the user card: 16 from the left under the 44px navigation bar, its 1rpx border and 32rpx padding inside its box ( content-box: the 120rpx ring is 60 + its 6rpx padding twice, measured in the devtools ), the 6rpx gradient rim around the 60px avatar" );
		const bool bMenu = bRects && _qr2( rcItem1, 0, 202, 376, 58 ) && _rc_sz( rcItem3, 376, 57 ) && _qr2( rcIcon, 16, -1, 22, 22 ) && abs( (int)rcTitle.left - _px( 48 ) ) <= 2
		                    && abs( (int)rcIcon.top - (int)rcItem1.top - _px( 17.6 ) ) <= 2 && _qr2( rcBtn, ( W - 184.0 ) / 2.0, -1, 184, 44 ) && _qr2( rcTab, 0, 618, 376, 50 );
		CHECK( bMenu, "minepage the menu: an item is padding 16 + the 25px line of its 36rpx arrow ( the icon centred in it ) + 16 + the 1px hairline, the last item of a list has no hairline ( :last-child ), the icon at 16 and its title at 48, the logout button 88rpx high and 184 wide, centred ( the author's 100% loses to the base library's button:not([size=mini]) by specificity, measured in the devtools: x 103..287 at 390 ), the tab bar 50px over the page's bottom" );
		COLORREF clr = 0;
		const int nCx = ( rcRing.left + rcRing.right ) / 2, nCy = ( rcRing.top + rcRing.bottom ) / 2;
		const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, rcCard.left + 1, nCy, clr ) && _near( clr, RGB( 240, 251, 245 ), 12 )   // rgba(7,193,96,.06) over white: the faint green border
		                 && _pixel_at( hWnd, pKeelObjRoot, rcCard.left + _px( 3 ), nCy, clr ) && clr == RGB( 255, 255, 255 );
		int nTR = 0, nTL = 0, nTop = 0, nGreen = 0, nLine = 0, nNoLine = 0, nText = 0, nAvatarTL = 0, nAvatarBR = 0;
		// the rim's visible band is r 30..33 ( the avatar covers the rest ): the probes sit at r 31
		const bool bPx2 = bRects && _pixel_at( hWnd, pKeelObjRoot, nCx + _px( 22 ), nCy - _px( 22 ), clr ) && ( nTR = GetRValue( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, nCx - _px( 22 ), nCy - _px( 22 ), clr ) && ( nTL = GetRValue( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, nCx, nCy - _px( 31 ), clr ) && ( nTop = GetRValue( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcItem1.left + _px( 100 ), rcItem1.bottom - 1, clr ) && ( nLine = GetRValue( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcItem3.left + _px( 100 ), rcItem3.bottom - 1, clr ) && ( nNoLine = GetRValue( clr ) )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcInner.left + _px( 12 ), rcInner.top + _px( 12 ), clr ) && ( nAvatarTL = (int)clr )
		                  && _pixel_at( hWnd, pKeelObjRoot, rcInner.right - _px( 12 ), rcInner.bottom - _px( 12 ), clr ) && ( nAvatarBR = (int)clr );
		{
			_Dib dib( hWnd, pKeelObjRoot );
			if ( bRects && dib.m_bOk ) {
				for ( int y = max( rcIcon.top, 0 ); y < min( rcIcon.bottom, dib.m_cy ); ++y ) for ( int x = max( rcIcon.left, 0 ); x < min( rcIcon.right, dib.m_cx ); ++x ) {
					const COLORREF c = dib.At( x, y );
					if ( GetGValue( c ) > 150 && GetGValue( c ) > GetRValue( c ) + 50 ) ++nGreen;
				}
				for ( int y = max( rcTabText.top, 0 ); y < min( rcTabText.bottom, dib.m_cy ); ++y ) for ( int x = max( rcTabText.left, 0 ); x < min( rcTabText.right, dib.m_cx ); ++x ) {
					const COLORREF c = dib.At( x, y );
					if ( GetGValue( c ) > 150 && GetGValue( c ) > GetRValue( c ) + 50 ) ++nText;
				}
			}
		}
		printf( "      px: border %06lx | rim tr %d tl %d top %d | line %d ( last %d ) | avatar tl %06x br %06x | icon green %d tab text green %d\n",
		        (unsigned long)clr, nTR, nTL, nTop, nLine, nNoLine, nAvatarTL, nAvatarBR, nGreen, nText );
		CHECK( bPx, "minepage the card's border is rgba(7,193,96,.06) over white: a faint green line a pixel wide, the fill inside it white" );
		CHECK( bPx2 && nTR >= 215 && nTR <= 226 && nTL >= 194 && nTL <= 210 && nTop >= 199 && nTop <= 213 && abs( nLine - 245 ) <= 4 && nNoLine >= 250
		       && nAvatarTL == RGB( 0xff, 0x00, 0x00 ) && nAvatarBR == RGB( 0x00, 0x00, 0xff ),
		       "minepage the ring is the 135deg gradient ( #ddd at 50: the top right and bottom left, 199 / 206 on the diagonal and the top ), the hairline between two items is #f5f5f5 and there is none under the last one, the avatar picture fills its circle" );
		CHECK( nGreen >= 10 && nText >= 10, "minepage the menu icons are the page's inline svg in WeChat's green; the fifth tab bar item ( 我的 ) is the selected one - the host's data" );
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_mine.png" ) ), "minepage page painted to wcmp_mine.png" );
		// the fixed tab bar covers the logout button at the bottom of the page ( as in WeChat ): a wheel notch
		// on the list brings it into view; the logout text's ink ( #ff4d4f on white ) is its rows in the button
		POINT ptList = { ( rcList.left + rcList.right ) / 2, ( rcList.top + rcList.bottom ) / 2 };
		_wheel( hWnd, ptList, -WHEEL_DELTA );
		_pump( hWnd );
		int nInkTop = -1, nInkBottom = -1, nInkL = -1, nInkR = -1;
		const bool bBtnSeen = hm_wcmp_query_rect( pRoot, _T( "btn-logout" ), 0, &rcBtn ) && rcBtn.bottom <= rcTab.top;
		{
			_Dib dib( hWnd, pKeelObjRoot );
			if ( bBtnSeen && dib.m_bOk ) {
				for ( int y = max( rcBtn.top, 0 ); y < min( rcBtn.bottom, dib.m_cy ); ++y ) {
					for ( int x = max( rcBtn.left, 0 ); x < min( rcBtn.right, dib.m_cx ); ++x ) {
						const COLORREF c = dib.At( x, y );
						if ( GetRValue( c ) > 200 && GetGValue( c ) < 150 && GetBValue( c ) < 150 ) {
							if ( nInkTop < 0 )
								nInkTop = y - rcBtn.top;
							nInkBottom = y - rcBtn.top;
							if ( nInkL < 0 || x < nInkL )
								nInkL = x;
							if ( x > nInkR )
								nInkR = x;
						}
					}
				}
			}
		}
		_wheel( hWnd, ptList, WHEEL_DELTA );
		_pump( hWnd );
		const int nInkW = nInkR - nInkL;   // four CJK glyphs: their advance is the font size
		printf( "      logout after a wheel notch: seen %d, ink top %d bottom %d of %ld, ink %d px wide\n", (int)bBtnSeen, nInkTop, nInkBottom, rcBtn.bottom - rcBtn.top, nInkW );
		CHECK( bBtnSeen && nInkTop >= 16 && nInkTop <= 26 && nInkBottom <= _px( 32 ), "minepage the v2 button ( app.json style v2 ): padding 8 + line-height 1.41 with its half leading - the logout text's line box at the top of the content box ( the ink 12..27 under the top in WeChat; YaHei\'s glyphs sit lower ); the fixed tab bar covers the button until the list scrolls" );
		// the author's 30rpx font ( 15 here ) stands: the base library's 17px is a tag rule, a class outranks it
		// ( measured in the devtools: .btn-logout computed font-size 15px ); only the 184px comes from the :not() rule
		CHECK( bBtnSeen && nInkW >= _px( 54.0 ) && nInkW <= _px( 63.0 ), "minepage the logout text keeps the author's 30rpx font - four glyphs about 60 wide, not the base library's 17px ( about 68 )" );
		// logged out ( the page's other sample ): the hint in green, the default avatar with its svg, no logout button
		hm_page_set_data( pRoot, L"{ \"isLoggedIn\": false, \"userInfo\": { \"avatar\": \"\", \"nick\": \"\u672a\u767b\u5f55\", \"mobile\": \"\", \"avatarError\": false } }" );
		_pump( hWnd );
		RECT rcHint, rcDefault;
		const bool bOut = hm_wcmp_query_rect( pRoot, _T( "login-hint" ), 0, &rcHint ) && hm_wcmp_query_rect( pRoot, _T( "user-avatar-default" ), 0, &rcDefault )
		                  && hm_wcmp_query_rect( pRoot, _T( "btn-logout" ), 0, &rcBtn ) == false;
		int nHintGreen = 0, nDefGreen = 0;
		{
			_Dib dib( hWnd, pKeelObjRoot );
			if ( bOut && dib.m_bOk ) {
				for ( int y = max( rcHint.top, 0 ); y < min( rcHint.bottom, dib.m_cy ); ++y ) for ( int x = max( rcHint.left, 0 ); x < min( rcHint.right, dib.m_cx ); ++x ) {
					const COLORREF c = dib.At( x, y );
					if ( GetGValue( c ) > 150 && GetGValue( c ) > GetRValue( c ) + 50 ) ++nHintGreen;
				}
				for ( int y = max( rcDefault.top, 0 ); y < min( rcDefault.bottom, dib.m_cy ); ++y ) for ( int x = max( rcDefault.left, 0 ); x < min( rcDefault.right, dib.m_cx ); ++x ) {
					const COLORREF c = dib.At( x, y );
					if ( GetGValue( c ) > 150 && GetGValue( c ) > GetRValue( c ) + 50 ) ++nDefGreen;
				}
			}
		}
		printf( "      logged out: hint (%ld,%ld %ldx%ld) green %d, default avatar (%ldx%ld) green %d, logout gone %d\n", rcHint.left, rcHint.top, rcHint.right - rcHint.left, rcHint.bottom - rcHint.top,
		        nHintGreen, rcDefault.right - rcDefault.left, rcDefault.bottom - rcDefault.top, nDefGreen, (int)( hm_wcmp_query_rect( pRoot, _T( "btn-logout" ), 0, &rcBtn ) == false ) );
		CHECK( bOut && _rc_sz( rcHint, 226, 18 ) && _rc_sz( rcDefault, 60, 60 ) && nHintGreen >= 10 && nDefGreen >= 10, "minepage logged out: the hint ( 点击登录, a block: the detail column's width, its line 13 x 1.4 ) in the green, the default avatar 60px drawn with its svg, no logout button" );
	} else if ( bBtnPage ) {
		// a page app.json's tabBar does not list gets no custom tab bar ( step 4-3 )
		{
			hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder( pRoot );
			CHECK( hm_wcmp_query_rect( pRoot, _T( "tab-bar" ), 0, &rc ) == false
			       && pDecoder && pDecoder->m_pDoc && _find_tag( pDecoder->m_pDoc->getRoot(), L"tab-bar" ) == NULL,
			       "wcmpbtncase a page that is not a tab page has no custom tab bar" );
		}
		// ---- <button> through hm_wmp_button: the look, the pressed look ( the
		// default darkening - nobody styled hover-class ), the disabled look ----
		// the author's width: 200px loses to the base library's
		// button:not([size=mini]) { width: 184px; margin-left / right: auto } (
		// specificity 0,1,1 over 0,1,0 - measured in the devtools: a 200px button
		// is 184 wide, at x 103 on a 390 screen ): 184, centred in the column
		const double dBtnX = ( W - 184.0 ) / 2.0;
		CHECK( hm_wcmp_query_rect( pRoot, _T( "btn" ), 0, &rc )
		       && abs( (int)( rc.left - _px( dBtnX ) ) ) <= 1 && abs( (int)( rc.top - _px( 20 ) ) ) <= 1
		       && abs( (int)( rc.right - _px( dBtnX + 184.0 ) ) ) <= 1 && abs( (int)( rc.bottom - _px( 70 ) ) ) <= 1,
		       "wcmpbtncase button rect: 184 wide whatever the author's width ( the base library's button:not([size=mini]) wins by specificity, measured ), centred by its auto margins, top 20" );
		COLORREF clr = 0;
		POINT ptBg = { rc.left + 6, rc.top + 6 };   // inside the padding: background only
		POINT ptMid = { ( rc.left + rc.right ) / 2, ( rc.top + rc.bottom ) / 2 };
		CHECK( hm_get_keelobj( pRoot, 1000, &pKeelObjRoot ) && pKeelObjRoot
		       && _pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr ) && clr == RGB( 0, 0, 255 ),
		       "wcmpbtncase normal look ( the author's background )" );
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptMid.x, ptMid.y ) );
		_pixel_at( hWnd, pKeelObjRoot, ptBg.x, ptBg.y, clr );
		printf( "      pressed pixel ( COLORREF 0x00bbggrr ): %06x ( want ff0000: a styled button keeps its look )\n", (unsigned int)clr );
		// the author declared background-color and color: WeChat's default pressed look gives way ( measured in the devtools )
		CHECK( clr == RGB( 0, 0, 255 ),
		       "wcmpbtncase pressed look of a button the author styled: unchanged ( WeChat, measured - the base library's hover rule loses to the page's rule )" );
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
		       && abs( (int)( rcDis.left - _px( dBtnX ) ) ) <= 1 && abs( (int)( rcDis.top - _px( 70 ) ) ) <= 1
		       && _pixel_at( hWnd, pKeelObjRoot, rcDis.left + 6, rcDis.top + 6, clr ) && clr == RGB( 0xf7, 0xf7, 0xf7 ),
		       "wcmpbtncase disabled button shows the disabled look ( centred like the first one )" );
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

		// the mouse over / out: an enabled button shows its pressed look on hover ( desktop feedback ), the disabled
		// one never changes. the plain button ( nobody declared its colours ) carries the default pressed look: 10% black
		RECT rcPlain;
		const bool bPlain = hm_wcmp_query_rect( pRoot, _T( "pbtn" ), 0, &rcPlain );
		const POINT ptPlain = { rcPlain.left + 6, rcPlain.top + 6 }, ptPlainMid = { ( rcPlain.left + rcPlain.right ) / 2, ( rcPlain.top + rcPlain.bottom ) / 2 };
		const bool bPlainIdle = bPlain && _pixel_at( hWnd, pKeelObjRoot, ptPlain.x, ptPlain.y, clr ) && clr == RGB( 0xf8, 0xf8, 0xf8 );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptPlainMid.x, ptPlainMid.y ) );
		CHECK( bPlainIdle && _pixel_at( hWnd, pKeelObjRoot, ptPlain.x, ptPlain.y, clr ) && clr == RGB( 223, 223, 223 ),
		       "wcmpbtncase mouse over a plain button shows the default pressed look: #f8f8f8 with 10 percent black over it ( WeChat, measured )" );
		::SendMessage( hWnd, WM_MOUSELEAVE, 0, 0 );
		CHECK( _pixel_at( hWnd, pKeelObjRoot, ptPlain.x, ptPlain.y, clr ) && clr == RGB( 0xf8, 0xf8, 0xf8 ),
		       "wcmpbtncase mouse out of the plain button restores the look" );
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptDis.x, ptDis.y ) );
		::SendMessage( hWnd, WM_MOUSELEAVE, 0, 0 );
		CHECK( _pixel_at( hWnd, pKeelObjRoot, rcDis.left + 6, rcDis.top + 6, clr ) && clr == RGB( 0xf7, 0xf7, 0xf7 ),
		       "wcmpbtncase mouse over and out of the disabled button leaves it disabled" );
		// a hover-class with a rule of its own: the author's look gives way to it
		// while hovered and pressed ( the "OK" button above names a class nobody
		// wrote: as in WeChat, nothing changes there - its look is the author's )
		RECT rcH;
		const COLORREF clrH = RGB( 0x00, 0xaa, 0x00 ), clrHHover = RGB( 0x00, 0x88, 0x00 );
		const bool bH = hm_wcmp_query_rect( pRoot, _T( "hbtn" ), 0, &rcH ) && abs( (int)( rcH.right - rcH.left ) - _px( 184.0 ) ) <= 1
		                && abs( (int)rcH.left - _px( 160 ) ) <= 1 && abs( (int)rcH.top - _px( 610 ) ) <= 1;
		const POINT ptH = { rcH.left + 6, rcH.top + 6 }, ptHMid = { ( rcH.left + rcH.right ) / 2, ( rcH.top + rcH.bottom ) / 2 };
		bool bHIdle = false, bHHover = false, bHPress = false, bHOut = false;
		if ( bH ) {
			bHIdle = _pixel_at( hWnd, pKeelObjRoot, ptH.x, ptH.y, clr ) && clr == clrH;
			::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptHMid.x, ptHMid.y ) );
			bHHover = _pixel_at( hWnd, pKeelObjRoot, ptH.x, ptH.y, clr ) && clr == clrHHover;
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptHMid.x, ptHMid.y ) );
			bHPress = _pixel_at( hWnd, pKeelObjRoot, ptH.x, ptH.y, clr ) && clr == clrHHover;
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptHMid.x, ptHMid.y ) );
			::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptPlainMid.x, ptPlainMid.y ) );   // onto the plain button: the move is not cut
			bHOut = _pixel_at( hWnd, pKeelObjRoot, ptH.x, ptH.y, clr ) && clr == clrH;
			::SendMessage( hWnd, WM_MOUSELEAVE, 0, 0 );
		}
		printf( "      hover-class button: rect %d (%ld, %ld, %ld, %ld), idle %d, hovered %d, pressed %d, left %d\n", (int)bH, rcH.left, rcH.top, rcH.right, rcH.bottom, (int)bHIdle, (int)bHHover, (int)bHPress, (int)bHOut );
		CHECK( bH && bHIdle && bHHover && bHPress && bHOut,
		       "wcmpbtncase a hover-class with a rule of its own: the author's green darkens while hovered and pressed ( #00aa00 -> #008800 ) and is back once the pointer leaves it; 184 wide at its left ( margin 0 )" );
		// a <navigation-bar> inside wx:for: every clone gets what the script
		// would set ( the device decides its branch ) - step 4
		{
			bool bNavs = hm_page_set_data( pRoot, L"{ \"navs\": [ \"a\", \"b\" ] }" );
			_pump( hWnd );
			RECT rcN1, rcN2;
			CHECK( bNavs && hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__inner" ), 0, &rcN1 )
			       && hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__inner" ), 1, &rcN2 )
			       && hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__inner" ), 2, &rc ) == false
			       && rcN1.left == _px( 20 ) && rcN1.right == _px( W - 20 ) && rcN2.left == _px( 20 ) && rcN2.right == _px( W - 20 )
			       && abs( (int)( ( rcN1.bottom - rcN1.top ) - _px( 44 ) ) ) <= 1 && abs( (int)( ( rcN2.bottom - rcN2.top ) - _px( 44 ) ) ) <= 1
			       && abs( (int)( rcN2.top - rcN1.bottom ) ) <= 1
			       && _qr( pRoot, _T( "weui-navigation-bar__left" ), 1, 20, rcN2.top / hm_layout_scale(), 16.0, 44.0, 1 )
			       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 1, 36, rcN2.top / hm_layout_scale(), W - 72.0, 44.0, 1 ),
			       "wcmpbtncase navigation bars inside wx:for take the device's branch too ( 44px, the title centred ), one per item" );
		}
	} else if ( bFixedPage ) {
		// ---- position: fixed through the loader chain ( step 4-2b ). the bar and
		// the badge are written INSIDE the scroll-view, which ends above them;
		// the bar's own place is also where an earlier absolute box ( onUnder )
		// lies, and a later absolute sibling ( late ) can be laid over it ----
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		COLORREF clr = 0;
		const COLORREF clrBar = RGB( 0x00, 0x00, 0xff ), clrBadge = RGB( 0xff, 0x00, 0xff );
		hm_page_set_data( pRoot, L"{ \"cards\": [ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19 ] }" );
		_pump( hWnd );
		CHECK( _qr( pRoot, _T( "list" ), 0, 0, 0, W, 500.0 )
		       && _qr( pRoot, _T( "bar" ), 0, 0, H - 50.0, W, 50.0 )
		       && _qr( pRoot, _T( "badge" ), 0, W - 50.0, H - 110.0, 40.0, 40.0 )
		       && _qr( pRoot, _T( "under" ), 0, 0, H - 50.0, W, 50.0 ),
		       "fixedpage a fixed box is placed against the viewport: the bar spans the window's width at its bottom, the badge sits 10 / 70 from its edges ( both written inside the scroll-view, which ends above them ); an absolute box is where it was" );
		CHECK( pKeelObjRoot && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "bar" ), 0, 10, 10, clr ) && clr == clrBar
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "badge" ), 0, 10, 10, clr ) && clr == clrBadge,
		       "fixedpage both are painted outside their scroll-view's box: no ancestor's clip reaches a fixed box, and it covers the absolute box lying under it" );
		// the wheel over the list: the cards move, the fixed boxes do not
		RECT rcCard0, rcCard;
		POINT ptList = { _px( W / 2 ), _px( 200 ) };
		hm_wcmp_query_rect( pRoot, _T( "card" ), 0, &rcCard0 );
		_wheel( hWnd, ptList, -WHEEL_DELTA );
		bool bMoved = hm_wcmp_query_rect( pRoot, _T( "card" ), 0, &rcCard ) && rcCard.top == rcCard0.top - _px( 100 );
		_pump( hWnd );
		CHECK( bMoved
		       && _qr( pRoot, _T( "bar" ), 0, 0, H - 50.0, W, 50.0 )
		       && _qr( pRoot, _T( "badge" ), 0, W - 50.0, H - 110.0, 40.0, 40.0 ),
		       "fixedpage the wheel scrolls the cards ( a notch = 100 logical px ); the fixed bar and badge stay where the viewport puts them" );
		// a tap on the bar: the fixed box is asked first, the box under it never
		const int nBefore = listener.m_nPageEvent;
		hm_wcmp_query_rect( pRoot, _T( "bar" ), 0, &rc );
		_click_pt( hWnd, _center( rc ) );
		CHECK( _count_handlers( listener, nBefore, L"onBar" ) == 1 && _count_handlers( listener, nBefore, L"onUnder" ) == 0,
		       "fixedpage a tap on the bar reaches the bar and never the absolute box lying under it ( asked first, the way it paints )" );
		// a later absolute sibling over the bar: the fixed box still shows
		hm_page_set_data( pRoot, L"{ \"late\": true }" );
		_pump( hWnd );
		CHECK( _qr( pRoot, _T( "late" ), 0, 0, H - 50.0, W, 50.0 )
		       && pKeelObjRoot && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "bar" ), 0, _px( 100 ), 10, clr ) && clr == clrBar,
		       "fixedpage a later absolute sibling lies under a fixed box as well ( css: a fixed box paints above what is merely in the page )" );
		if ( pKeelObjRoot )
			_save_png( hWnd, pKeelObjRoot, _T( "wcmp_fixedtest.png" ) );
		// another window size: the bar follows the viewport
		::MoveWindow( hWnd, 100, 100, 450, 900, FALSE );
		::GetClientRect( hWnd, &rcClient );
		::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
		_pump( hWnd );
		CHECK( _qr( pRoot, _T( "bar" ), 0, 0, rcClient.bottom / hm_layout_scale() - 50.0, rcClient.right / hm_layout_scale(), 50.0 ),
		       "fixedpage another window size: the bar spans the new width at the new bottom" );
		::MoveWindow( hWnd, 100, 100, 564, 1002, FALSE );
		::GetClientRect( hWnd, &rcClient );
		::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
		_pump( hWnd );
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
				if ( !hm_wcmp_query_rect( pRoot, _T( "c-t" ), i, &rcS ) || abs( ( rcS.right - rcS.left ) - (int)_px( 160 * r ) ) > 1
				    || abs( ( rcS.bottom - rcS.top ) - (int)_px( 60 * r ) ) > 1 )   // a fractional rpx box may straddle a pixel
					bSizes = false;
			}
			CHECK( bSizes, "isocase a component's own size rules reach its nodes, whatever its isolation" );
		}
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_isotest.png" ) ), "isocase page painted to wcmp_isotest.png" );
	} else if ( bSvgPage ) {
		// ---- svg backgrounds through the loader chain ( the step before 4-3 ):
		// every icon is the same red rounded square ( 24 x 24 viewBox, written
		// without width / height ) placed by background-size / position on the
		// dark page; the png specimens show a file picture under the same rules.
		// the numbers are those measured in the devtools ----
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		const COLORREF clrPage = RGB( 0x20, 0x20, 0x20 ), clrRed = RGB( 0xff, 0x00, 0x00 ), clrBlue = RGB( 0x00, 0x00, 0xff ), clrDark = RGB( 0x00, 0x00, 0xc6 );
		COLORREF clr = 0;
		CHECK( _qro( pRoot, _T( "ic27" ), 0, 20, 20, 27, 27, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 13.5 ), rc.top + _px( 13.5 ), clr ) && clr == clrRed
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 4 ), rc.top + _px( 4 ), clr ) && clr == clrRed,
		       "svgcase a 27 x 27 box, contain / center: the icon fills it, its own transparent margin shows the page, the inside is red" );
		CHECK( _qro( pRoot, _T( "ic27b" ), 0, 200, 170, 27, 27, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 13.5 ), rc.top + _px( 13.5 ), clr ) && clr == clrRed,
		       "svgcase the same svg used twice: both boxes draw it ( one resource, its picture cached per size )" );
		CHECK( _qro( pRoot, _T( "icRect" ), 0, 20, 60, 60, 24, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 5 ), rc.top + _px( 12 ), clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 30 ), rc.top + _px( 12 ), clr ) && clr == clrRed
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 55 ), rc.top + _px( 12 ), clr ) && clr == clrPage,
		       "svgcase contain / center in a 60 x 24 box: the 24 x 24 icon sits in the middle, the strips beside it show the page" );
		CHECK( _qro( pRoot, _T( "ic60" ), 0, 20, 100, 50, 50, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 5 ), rc.top + _px( 5 ), clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 25 ), rc.top + _px( 25 ), clr ) && clr == clrRed
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 45 ), rc.top + _px( 25 ), clr ) && clr == clrPage,
		       "svgcase background-size: 60% in a 50 x 50 box: a 30 x 30 icon centred, the rim the page" );
		CHECK( _qro( pRoot, _T( "ic100" ), 0, 20, 170, 16, 16, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 8 ), rc.top + _px( 8 ), clr ) && clr == clrRed
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage,
		       "svgcase background-size: 100% ( position 0 0 ): the icon fills the 16 x 16 box" );
		CHECK( _qro( pRoot, _T( "icAuto" ), 0, 20, 200, 40, 20, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 3 ), rc.top + _px( 10 ), clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 20 ), rc.top + _px( 10 ), clr ) && clr == clrRed
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 37 ), rc.top + _px( 10 ), clr ) && clr == clrPage,
		       "svgcase background-size: auto for an svg without width / height: contained ( 20 x 20 in a 40 x 20 box ), not its viewBox size tiled" );
		CHECK( _qro( pRoot, _T( "icRpx" ), 0, _rpx( 100.0, W ), _rpx( 20.0, W ), _rpx( 40.0, W ), _rpx( 40.0, W ), rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( _rpx( 20.0, W ) ), rc.top + _px( _rpx( 20.0, W ) ), clr ) && clr == clrRed,
		       "svgcase an rpx-sized icon box at this window width: drawn crisp at its size" );
		// a file picture under the same rules ( the quoted url is the fix of an old gap )
		CHECK( _qro( pRoot, _T( "pngQ" ), 0, 100, 100, 60, 60, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 30 ), rc.top + _px( 30 ), clr ) && clr == clrBlue
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 30 ), rc.top + _px( 58 ), clr ) && clr == clrBlue
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 58 ), rc.top + _px( 2 ), clr ) && clr == clrBlue,
		       "svgcase a quoted file url draws ( 200 x 150 px = css px, auto + repeat: the top-left 60 x 60 of the picture, its bright part )" );
		CHECK( _qro( pRoot, _T( "pngRep" ), 0, 100, 170, 70, 50, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 15 ), rc.top + _px( 2 ), clr ) && clr == clrBlue
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 15 ), rc.top + _px( 13 ), clr ) && clr == clrDark
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 15 ), rc.top + _px( 17 ), clr ) && clr == clrBlue
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 5 ), rc.top + _px( 13 ), clr ) && clr == clrDark
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 65 ), rc.top + _px( 47 ), clr ) && clr == clrBlue,
		       "svgcase background-size: 20px with background-position: -10px -5px, repeat: the 20px tiles start at -10 / -5 ( the picture's dark lower third at each tile's bottom ), no phase alignment" );
		CHECK( _qro( pRoot, _T( "pngContain" ), 0, 100, 240, 60, 30, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 5 ), rc.top + _px( 15 ), clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 30 ), rc.top + _px( 15 ), clr ) && clr == clrBlue
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 55 ), rc.top + _px( 15 ), clr ) && clr == clrPage,
		       "svgcase contain / center / no-repeat of a file picture in a 60 x 30 box: 30 x 30 in the middle" );
		CHECK( _qro( pRoot, _T( "zero" ), 0, 200, 20, 30, 30, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 15 ), rc.top + _px( 15 ), clr ) && clr == clrPage,
		       "svgcase background-size: 0 draws nothing" );
		CHECK( _qro( pRoot, _T( "imgSvg" ), 0, 200, 60, 30, 30, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 15 ), rc.top + _px( 15 ), clr ) && clr == clrPage,
		       "svgcase an <image> with an svg data url draws nothing, as WeChat does not ( measured )" );
		CHECK( _qro( pRoot, _T( "round60" ), 0, 200, 100, 50, 50, rc )
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left, rc.top, clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 25 ), rc.top + _px( 25 ), clr ) && clr == clrRed
		       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 12 ), rc.top + _px( 12 ), clr ) && clr == clrPage,
		       "svgcase a round box ( 50% ) with a 60% icon: the icon inside the circle, the corner and the rim the page" );
		// lllclient's real tab-bar icon ( a 2px stroke, rounded ), unselected and selected
		{
			const COLORREF clrGrey = RGB( 0x7A, 0x7E, 0x83 ), clrGreen = RGB( 0x07, 0xc1, 0x60 );
			bool bRects = _qro( pRoot, _T( "tabN" ), 0, 200, 240, 27, 27, rc );
			const RECT rcN = rc;
			bRects = _qro( pRoot, _T( "tabH" ), 0, 240, 240, 27, 27, rc ) && bRects;
			const RECT rcH = rc;
			const int nInkN = _count_near( hWnd, pKeelObjRoot, rcN, clrPage, 0 ), nInkH = _count_near( hWnd, pKeelObjRoot, rcH, clrPage, 0 );
			const int nGrey = _count_near( hWnd, pKeelObjRoot, rcN, clrGrey, 6 ), nGreenH = _count_near( hWnd, pKeelObjRoot, rcH, clrGreen, 6 ),
			          nGreenN = _count_near( hWnd, pKeelObjRoot, rcN, clrGreen, 6 ), nGreyH = _count_near( hWnd, pKeelObjRoot, rcH, clrGrey, 6 );
			CHECK( bRects && nInkN >= 0 && nInkH >= 0 && 41 * 41 - nInkN >= 100 && 41 * 41 - nInkH >= 100 && nGrey >= 40 && nGreenH >= 40 && nGreenN == 0 && nGreyH == 0,
			       "svgcase lllclient's tab-bar icon, a 2px stroke at 27px: drawn in its own gray, the selected copy in its green, nothing of the other colour" );
		}
		// ---- a css mask image over a colour ( roadmap step 5 ): the weui back chevron - the svg's
		// shape in the colour, the box's corners the page; the colour's transparency; mask-size
		{
			RECT rcM, rcH, rcB;
			const COLORREF clrPage2 = RGB( 0x20, 0x20, 0x20 );
			const bool bMRects = _qro( pRoot, _T( "mk" ), 0, 20.0, 320.0, 12.0, 24.0, rcM ) && _qro( pRoot, _T( "mkHalf" ), 0, 60.0, 320.0, 12.0, 24.0, rcH )
			                     && _qro( pRoot, _T( "mkBig" ), 0, 100.0, 320.0, 24.0, 48.0, rcB );
			int nWhiteM = 0, nRedM = 0, nGreenB = 0, nSat = 0;
			COLORREF cCorner = 0;
			if ( bMRects ) {
				nWhiteM = _count_near( hWnd, pKeelObjRoot, rcM, RGB( 110, 110, 110 ), 70 );   // a 1.3px stroke antialiased: its pixels are 70..130 grey
				_count_hues( hWnd, pKeelObjRoot, rcH, nRedM, nSat, nSat );
				_count_hues( hWnd, pKeelObjRoot, rcB, nSat, nGreenB, nSat );
				_pixel_at( hWnd, pKeelObjRoot, rcM.left, rcM.top, cCorner );
			}
			printf( "      mask: bright pixels in the chevron %d, red in the half one %d, green in the big one %d; corner %06x\n", nWhiteM, nRedM, nGreenB, (unsigned)cCorner );
			CHECK( bMRects && nWhiteM >= 40 && cCorner == clrPage2,
			       "svgcase -webkit-mask: an svg over a background colour draws the svg's shape in the colour ( the weui back chevron: a light stroke of the colour's brightness, the corners stay the page )" );
			CHECK( bMRects && nRedM >= 6 && nGreenB >= 20, "svgcase the mask keeps the colour's transparency ( half red over the dark page ) and mask-size scales the shape ( contain in a 24 x 48 box )" );
		}
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_svgtest.png" ) ), "svgcase page painted to wcmp_svgtest.png" );
		// the window narrows: an rpx box changes its size, its picture is rasterized anew
		::MoveWindow( hWnd, 100, 100, 750, 1200, FALSE );   // 500 x 800 logical
		::GetClientRect( hWnd, &rcClient );
		::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
		_pump( hWnd );
		{
			const double r2 = ( rcClient.right / hm_layout_scale() ) / 750.0;
			const double dRpx = floor( 40.0 * r2 + 1e-4 );
			CHECK( _qro( pRoot, _T( "icRpx" ), 0, floor( 100.0 * r2 + 1e-4 ), floor( 20.0 * r2 + 1e-4 ), dRpx, dRpx, rc )
			       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( dRpx / 2 ), rc.top + _px( dRpx / 2 ), clr ) && clr == clrRed
			       && _qro( pRoot, _T( "ic27" ), 0, 20, 20, 27, 27, rc )
			       && _pixel_at( hWnd, pKeelObjRoot, rc.left + _px( 13.5 ), rc.top + _px( 13.5 ), clr ) && clr == clrRed,
			       "svgcase after the window narrowed the rpx box is smaller and its icon rasterized for the new size; the px box is as it was" );
		}
	} else if ( bXformPage ) {
		// ---- transform: translate through the loader chain ( step 4-4 ): the
		// centered dialog, a box moved inside its flow ( the layout untouched ),
		// nested translates; opacity 0 painted not but hit, visibility hidden
		// neither, a pointer-events none cover passing the tap on ----
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		const COLORREF clrPage = RGB( 0x20, 0x20, 0x20 ), clrRed = RGB( 0xff, 0x00, 0x00 ), clrCyan = RGB( 0x00, 0xff, 0xff );
		COLORREF clr = 0;
		// the button's own 100px loses to the base library's button:not([size=mini]) ( 184, as in WeChat ); the dialog's align-items: center centres it
		CHECK( _qr( pRoot, _T( "dlg" ), 0, 88.0, 284.0, 200.0, 100.0 ) && _qr( pRoot, _T( "dlgbtn" ), 0, 96.0, 314.0, 184.0, 40.0 ),
		       "xformpage a fixed dialog at left / top 50% with translate( -50%, -50% ) is centred in the viewport, its 184px button centred in it ( measured in the devtools )" );
		CHECK( _qr( pRoot, _T( "fa" ), 0, 10.0, 110.0, 60.0, 40.0 ) && _qr( pRoot, _T( "fb" ), 0, 0.0, 140.0, 60.0, 40.0 )
		       && _pixel_at( hWnd, pKeelObjRoot, _px( 2 ), _px( 102 ), clr ) && clr == clrPage
		       && _pixel_at( hWnd, pKeelObjRoot, _px( 16 ), _px( 116 ), clr ) && clr == clrRed,
		       "xformpage translate( 10px, 20rpx ) in the flow moves the box ( 20rpx = 10 at 376 ) and leaves the next sibling where the layout put it; the box's old place shows the page" );
		CHECK( _qr( pRoot, _T( "n1" ), 0, 110.0, 200.0, 80.0, 80.0 ) && _qr( pRoot, _T( "n2" ), 0, 110.0, 205.0, 40.0, 40.0 ),
		       "xformpage nested translates add up: the inner box sits at the outer one's shift plus its own" );
		{
			RECT rcFade, rcKeep, rcGhost, rcUnder, rcCover;
			const bool bRects = _qro( pRoot, _T( "fade" ), 0, 200.0, 200.0, 60.0, 40.0, rcFade ) && _qro( pRoot, _T( "keep" ), 0, 200.0, 240.0, 60.0, 40.0, rcKeep )
			                    && _qro( pRoot, _T( "ghost" ), 0, 20.0, 300.0, 60.0, 40.0, rcGhost ) && _qro( pRoot, _T( "under" ), 0, 20.0, 400.0, 200.0, 50.0, rcUnder )
			                    && _qro( pRoot, _T( "cover" ), 0, 20.0, 400.0, 200.0, 50.0, rcCover );
			const bool bPixels = bRects && _pixel_at( hWnd, pKeelObjRoot, _px( 230 ), _px( 220 ), clr ) && clr == clrPage   // opacity 0: not painted
			                     && _pixel_at( hWnd, pKeelObjRoot, _px( 50 ), _px( 320 ), clr ) && clr == clrPage       // visibility hidden: not painted
			                     && _pixel_at( hWnd, pKeelObjRoot, _px( 120 ), _px( 425 ), clr ) && clr == clrRed;       // the cover paints
			CHECK( bPixels, "xformpage opacity 0 and visibility hidden boxes keep their rects and paint nothing ( the page shows ); a pointer-events none cover paints as any box" );
			const int nBefore = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcFade ) );
			_click_pt( hWnd, _center( rcGhost ) );
			_click_pt( hWnd, _center( rcCover ) );
			const bool bEvents = listener.m_nPageEvent == nBefore + 2 && listener.m_aryHandlers[ nBefore ] == L"onFade" && listener.m_aryHandlers[ nBefore + 1 ] == L"onUnder";
			CHECK( bEvents, "xformpage taps: the opacity 0 box reports its handler ( css: it takes taps ), the hidden box nothing, the cover passes the tap to the bar under it" );
			// a class turns the opacity on: painted at the next render, the layout around it still
			const bool bSet = hm_page_set_data( pRoot, L"{ \"shown\": true }" );
			_pump( hWnd );
			const bool bOn = bSet && _qro( pRoot, _T( "fade" ), 0, 200.0, 200.0, 60.0, 40.0, rcFade ) && _qro( pRoot, _T( "keep" ), 0, 200.0, 240.0, 60.0, 40.0, rcKeep )
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 230 ), _px( 220 ), clr ) && clr == clrCyan;
			CHECK( bOn, "xformpage opacity 0 turned to 1 by a bound class ( setData ): painted after the re-render, the neighbour where it was" );
		}
		// ---- ::before / ::after boxes and rotate( 90deg ) on a leaf ( roadmap step 5 ): the
		// FAB's cross - the bar and its ::after turned about the centre; a rule with no
		// content makes no box; a class the data turns on makes one
		{
			RECT rcPlus, rcPb, rcTg;
			const COLORREF clrDark = RGB( 0x20, 0x20, 0x20 );
			bool bDot = hm_page_set_data( pRoot, L"{ \"dot\": true }" );
			_pump( hWnd );
			const bool bRects = _qro( pRoot, _T( "plus" ), 0, 20.0, 480.0, 16.0, 2.0, rcPlus ) && _qro( pRoot, _T( "pb" ), 0, 100.0, 470.0, 60.0, 40.0, rcPb )
			                     && _qro( pRoot, _T( "tg" ), 0, 200.0, 470.0, 20.0, 20.0, rcTg );
			// the cross: white on the bar's row at its centre, white 6px above it ( the turned ::after ), the page 10px above ( past the stroke )
			COLORREF c1 = 0, c2 = 0, c3 = 0, c4 = 0, c5 = 0;
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, rcPlus.left + _px( 8 ), rcPlus.top + 1, c1 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcPlus.left + _px( 8 ), rcPlus.top - _px( 6 ), c2 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcPlus.left + _px( 8 ), rcPlus.top - _px( 10 ), c3 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcTg.left + _px( 10 ), rcTg.top + _px( 10 ), c4 );
			hm_page_set_data( pRoot, L"{ \"dot\": false }" );
			_pump( hWnd );
			const bool bPxOff = bRects && _pixel_at( hWnd, pKeelObjRoot, rcTg.left + _px( 10 ), rcTg.top + _px( 10 ), c5 );
			printf( "      pseudo: bar %06x above %06x far %06x; dot on %06x off %06x; pb %ldx%ld\n", (unsigned)c1, (unsigned)c2, (unsigned)c3, (unsigned)c4, (unsigned)c5,
			        rcPb.right - rcPb.left, rcPb.bottom - rcPb.top );
			CHECK( bDot && bPx && _near( c1, RGB( 0xff, 0xff, 0xff ), 30 ) && _near( c2, RGB( 0xff, 0xff, 0xff ), 30 ) && c3 == clrDark,
			       "xformpage ::after with content: a box - the FAB's second stroke, rotate( 90deg ) turning the 16 x 2 leaf into 2 x 16 about its centre" );
			CHECK( bPx && bPxOff && _near( c4, RGB( 0xff, 0x00, 0xff ), 10 ) && _near( c5, RGB( 0x55, 0x55, 0x55 ), 10 ),
			       "xformpage a pseudo box comes and goes with the class its rule names ( the data ): magenta over the grey while dot is on, grey when off" );
			CHECK( bRects && _rc_sz( rcPb, 60, 40 ), "xformpage a pseudo rule without content ( a button reset ) makes no box: the element is as it was" );
		}
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_xformtest.png" ) ), "xformpage page painted to wcmp_xformtest.png" );
		// the window changes size: the centred dialog follows ( percentages of the viewport and of its own box )
		::MoveWindow( hWnd, 100, 100, 450, 900, FALSE );   // 300 x 600 logical
		::GetClientRect( hWnd, &rcClient );
		::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
		_pump( hWnd );
		CHECK( _qr( pRoot, _T( "dlg" ), 0, 50.0, 250.0, 200.0, 100.0 ), "xformpage the dialog stays centred when the window narrows" );
		::MoveWindow( hWnd, 100, 100, 564, 1002, FALSE );
		::GetClientRect( hWnd, &rcClient );
		::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
		_pump( hWnd );
	} else if ( bSettingsPage || bAboutPage || bCompleteProfilePage || bEditProfilePage || bIndexPage || bVerifyPage ) {
		// ---- roadmap step 6 ( doc/WCMP.md 9.6 ): lllclient's settings / about / complete-profile /
		// edit-profile / index / verify through the loader chain - the pages whose masks and popups
		// are z-indexed fixed boxes, with a fixed submit bar that the z-index keeps under the open
		// popup ( edit-profile declares it AFTER the popup ); the page's own scroll ( about ), a leaf's
		// opacity ( about's hints ), a dashed border ( verify ). the boxes are the devtools' ( 390, a
		// status bar of 47 ) scaled to this window ( 376, the desktop profile: the weui bar 44 high,
		// its back chevron 12 x 24 at 16 / 10; the rpx terms round down one by one )
		const wchar_t* szPageName = bSettingsPage ? L"settings" : bAboutPage ? L"about" : bCompleteProfilePage ? L"complete-profile" : bEditProfilePage ? L"edit-profile" : bIndexPage ? L"index" : L"verify";
		const bool bModalPage = !bVerifyPage;   // every page but verify has a mask + popup pair the data opens
		wchar_t szSample[ 160 ];
		if ( bModalPage )
			swprintf_s( szSample, 160, L"wcmp\\pages\\%s\\%s.modal.sample.json", szPageName, szPageName );   // the popup open from the start
		else
			swprintf_s( szSample, 160, L"wcmp\\pages\\%s\\%s.sample.json", szPageName, szPageName );   // verify's form shows for status 0 only
		std::wstring strSample;
		const bool bHaveSample = _read_utf8_file( szSample, strSample );
		CHECK( bHaveSample && hm_page_set_data( pRoot, strSample.c_str() ), "roadmap6 the page's data is the host's word ( Page( { data } ) ): the sample taken, the popup open" );
		_pump( hWnd );
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		COLORREF clr = 0;
		// the weui navigation bar: 44 high; with back = true the left slot is the button wrapper's
		// 46 and the chevron is the svg mask 16 from the left, 10 down ( index's bar has no back
		// button: centred slots of 16 )
		RECT rcBar, rcCentre, rcChevron, rcMask, rcPopup;
		const double dSlot = bIndexPage ? 16.0 : 46.0;
		const bool bBar = _qro( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0.0, 0.0, 376.0, 44.0, rcBar )
		                  && _qro( pRoot, _T( "weui-navigation-bar__center" ), 0, dSlot, 0.0, 376.0 - 2.0 * dSlot, 44.0, rcCentre );
		const bool bChevron = !bIndexPage && bBar && _qro( pRoot, _T( "weui-navigation-bar__btn_goback" ), 0, 16.0, 10.0, 12.0, 24.0, rcChevron );
		const int nTitleInk = bBar ? _count_dark( hWnd, pKeelObjRoot, rcCentre ) : -1;
		const int nChevronInk = bChevron ? _count_dark( hWnd, pKeelObjRoot, rcChevron ) : -1;
		CHECK( bBar && nTitleInk >= 20 && ( bIndexPage || ( bChevron && nChevronInk >= 10 ) ),
		       "roadmap6 the weui navigation bar: 44 high with the title drawn; with back = true the chevron in its 46 slot, without it the centred slots of 16 ( index )" );
		const COLORREF clrWhite = RGB( 0xff, 0xff, 0xff ), clrGrey = RGB( 0x7f, 0x7f, 0x7f );
		if ( bSettingsPage ) {
			// a locked flex column ( overflow: hidden - no page scroll ): the info card's labels, the
			// danger button at the bottom ( margin-top: auto ); the popup 560rpx wide centred over a
			// 50% mask; the mask's tap and the cancel button close it, the confirm button is
			// disabled ( confirmText empty )
			RECT rcContainer, rcCard, rcLabel, rcBtnDanger, rcTitle, rcInput, rcCancel, rcConfirm;
			const bool bRects = _qro( pRoot, _T( "page-container" ), 0, 0.0, 44.0, 376.0, 624.0, rcContainer )
			                    && _qro( pRoot, _T( "info-card" ), 0, 16.0, 104.0, 344.0, 135.3333, rcCard )
			                    && _qro( pRoot, _T( "version-label" ), 0, 134.0, 134.0, 108.0, 25.3333, rcLabel, 2 )
			                    && _qro( pRoot, _T( "btn-danger" ), 0, 96.0, 608.0, 184.0, 44.0, rcBtnDanger )
			                    && _qro( pRoot, _T( "modal-mask" ), 0, 0.0, 0.0, 376.0, 668.0, rcMask )
			                    && _qro( pRoot, _T( "modal-popup" ), 0, 48.0, 235.3333, 280.0, 197.3333, rcPopup )
			                    && _qro( pRoot, _T( "modal-title" ), 0, 64.0, 259.3333, 248.0, 22.0, rcTitle, 2 )
			                    && _qro( pRoot, _T( "confirm-input" ), 0, 64.0, 324.0, 248.0, 36.0, rcInput )
			                    && _qro( pRoot, _T( "btn-modal-cancel" ), 0, 48.0, 384.0, 140.6667, 48.0, rcCancel )
			                    && _qro( pRoot, _T( "btn-modal-confirm" ), 0, 188.6667, 384.0, 139.3333, 48.0, rcConfirm );
			printf( "      settings: container %ldx%ld popup %ldx%ld\n", ( rcContainer.right - rcContainer.left ) / 3 * 2, ( rcContainer.bottom - rcContainer.top ) / 3 * 2,
			        ( rcPopup.right - rcPopup.left ) / 3 * 2, ( rcPopup.bottom - rcPopup.top ) / 3 * 2 );
			COLORREF cMaskS = 0, cBtnS = 0, cPopupS = 0;
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, _px( 4 ), _px( 300 ), cMaskS ) && _near( cMaskS, RGB( 122, 122, 122 ), 4 )    // the 50% mask over #f5f5f5
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 110 ), _px( 630 ), cBtnS ) && _near( cBtnS, clrGrey, 4 )                      // ... and over the white danger button ( beside its text )
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 195 ), _px( 245 ), cPopupS ) && cPopupS == clrWhite;                           // the popup above the mask
			printf( "      settings: mask %06x over the button %06x popup %06x\n", (unsigned)cMaskS, (unsigned)cBtnS, (unsigned)cPopupS );
			const int nMark = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcBtnDanger ) );
			_click_pt( hWnd, _center( rcCancel ) );
			_click_pt( hWnd, _center( rcConfirm ) );
			const bool bTaps = _count_handlers( listener, nMark, L"onCancelDelete" ) == 2 && _count_handlers( listener, nMark, L"onDeleteAccount" ) == 0
			                   && _count_handlers( listener, nMark, L"onConfirmDelete" ) == 0;
			printf( "      settings: taps - cancel %d delete %d confirm %d\n", _count_handlers( listener, nMark, L"onCancelDelete" ), _count_handlers( listener, nMark, L"onDeleteAccount" ), _count_handlers( listener, nMark, L"onConfirmDelete" ) );
			// the mask gone: the button is white again and answers its own tap
			const bool bClosed = hm_page_set_data( pRoot, L"{ \"showDeleteModal\": false }" );
			_pump( hWnd );
			const bool bOff = bClosed && hm_wcmp_query_rect( pRoot, _T( "modal-mask" ), 0, &rcMask ) == NULL
			                  && _pixel_at( hWnd, pKeelObjRoot, _px( 110 ), _px( 630 ), clr ) && clr == clrWhite;
			const int nMark2 = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcBtnDanger ) );
			CHECK( bRects && bPx && bTaps && bOff && _count_handlers( listener, nMark2, L"onDeleteAccount" ) == 1,
			       "settingspage a locked column: the card's labels, the danger button at the bottom; the open popup ( 560rpx, centred ) over a 50% mask that covers the page and the button - the mask's tap and the cancel button close it, the disabled confirm gives nothing; the mask gone the button answers again" );
			CHECK( bRects && bPx && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_settings.png" ) ), "settingspage page painted to wcmp_settings.png" );
		} else if ( bEditProfilePage || bCompleteProfilePage ) {
			// the profile pages: a scroll area under the bar, a fixed submit bar at the bottom
			// ( edit-profile declares it AFTER the popup: the z-index alone keeps it under the
			// open mask ), the popup 600rpx wide centred; taps on the bar's buttons under the mask
			// reach the mask's handler only, the popup's own buttons are theirs
			const bool bEdit = bEditProfilePage;
			RECT rcScroll, rcBar, rcBtnL, rcBtnR, rcTitle, rcSkip, rcConfirm, rcSend, rcField, rcAvatar;
			const bool bRects = _qro( pRoot, _T( "scrollarea" ), 0, 0.0, 44.0, 376.0, 624.0, rcScroll )
			                    && _qro( pRoot, _T( "submit-bar" ), 0, 0.0, 608.0, 376.0, 60.0, rcBar )
			                    && _qro( pRoot, bEdit ? _T( "cancel-btn" ) : _T( "skip-btn" ), 0, 16.0, 616.0, 94.6667, 44.0, rcBtnL )
			                    && _qro( pRoot, _T( "submit-btn" ), 0, 122.6667, 616.0, 237.3333, 44.0, rcBtnR )
			                    && _qro( pRoot, _T( "phone-verify-mask" ), 0, 0.0, 0.0, 376.0, 668.0, rcMask )
			                    && _qro( pRoot, _T( "phone-verify-popup" ), 0, 38.0, 182.6667, 300.0, 302.6667, rcPopup )
			                    && _qro( pRoot, _T( "popup-title" ), 0, 54.0, 198.6667, 268.0, 25.3333, rcTitle, 2 )
			                    && _qro( pRoot, _T( "input-field" ), 0, 130.0, 281.3333, 184.0, 48.0, rcField )
			                    && _qro( pRoot, _T( "btn-send-code" ), 0, 234.0, 351.3333, 80.0, 28.0, rcSend )
			                    && _qro( pRoot, _T( "btn-skip" ), 0, 54.0, 425.3333, 101.3333, 44.0, rcSkip )
			                    && _qro( pRoot, _T( "btn-confirm" ), 0, 167.3333, 425.3333, 154.6667, 44.0, rcConfirm )
			                    && _qro( pRoot, bEdit ? _T( "avatar" ) : _T( "avatar-default" ), 0, 148.0, 64.0, 80.0, 80.0, rcAvatar );
			printf( "      %ls: scroll %ldx%ld bar %ldx%ld popup %ldx%ld\n", szPageName, ( rcScroll.right - rcScroll.left ) / 3 * 2, ( rcScroll.bottom - rcScroll.top ) / 3 * 2,
			        ( rcBar.right - rcBar.left ) / 3 * 2, ( rcBar.bottom - rcBar.top ) / 3 * 2, ( rcPopup.right - rcPopup.left ) / 3 * 2, ( rcPopup.bottom - rcPopup.top ) / 3 * 2 );
			// the bar's strip and its button under the 50% mask: the white bar 127, the green button half its green
			COLORREF cBar = 0, cBtn = 0, cPopup = 0, cMask = 0;
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, rcBar.left + _px( 6 ), rcBar.top + _px( 6 ), cBar ) && _near( cBar, clrGrey, 3 )
			                 && _pixel_at( hWnd, pKeelObjRoot, rcBtnR.left + _px( 20 ), rcBtnR.top + _px( 6 ), cBtn ) && GetRValue( cBtn ) < 64 && GetGValue( cBtn ) > 60 && GetGValue( cBtn ) < 128
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 195 ), _px( 250 ), cPopup ) && cPopup == clrWhite
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 4 ), _px( 300 ), cMask ) && _near( cMask, RGB( 127, 127, 127 ), 4 );
			printf( "      %ls: bar %06x button %06x popup %06x page %06x\n", szPageName, (unsigned)cBar, (unsigned)cBtn, (unsigned)cPopup, (unsigned)cMask );
			const int nMark = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcBtnL ) );
			_click_pt( hWnd, _center( rcBtnR ) );
			_click_pt( hWnd, _center( rcConfirm ) );
			const bool bTaps = _count_handlers( listener, nMark, L"onClosePhoneModal" ) == 2   // both the bar's buttons' places: the mask
			                   && _count_handlers( listener, nMark, L"onConfirmPhone" ) == 1
			                   && _count_handlers( listener, nMark, bEdit ? L"onCancel" : L"onSkip" ) == 0 && _count_handlers( listener, nMark, L"onSave" ) == 0 && _count_handlers( listener, nMark, L"onSubmit" ) == 0;
			printf( "      %ls: rects %d px %d taps %d - close %d confirm %d left %d right %d\n", szPageName, (int)bRects, (int)bPx, (int)bTaps, _count_handlers( listener, nMark, L"onClosePhoneModal" ), _count_handlers( listener, nMark, L"onConfirmPhone" ),
			        _count_handlers( listener, nMark, bEdit ? L"onCancel" : L"onSkip" ), _count_handlers( listener, nMark, bEdit ? L"onSave" : L"onSubmit" ) );
			CHECK( bRects && bPx && bTaps,
			       "profilepage the fixed submit bar ( declared after the popup on edit-profile, before it on complete-profile ) is under the open 50% mask either way: dimmed, and taps on its buttons reach the mask's handler only; the 600rpx popup above the mask, its confirm button its own" );
			CHECK( bRects && _save_png( hWnd, pKeelObjRoot, bEdit ? _T( "wcmp_editprofile.png" ) : _T( "wcmp_completeprofile.png" ) ), "profilepage page painted" );
		} else if ( bIndexPage ) {
			// the login page: the page's own gradient behind everything, the brand, the green
			// login button; the popup pair over it ( the bar has no back button: centred slots )
			RECT rcContainer, rcLogo, rcLogin, rcLinks, rcConfirm;
			const bool bRects = _qro( pRoot, _T( "login-container" ), 0, 0.0, 44.0, 376.0, 668.0, rcContainer )
			                    && _qro( pRoot, _T( "brand-logo" ), 0, 148.0, 104.0, 80.0, 80.0, rcLogo )
			                    && _qro( pRoot, _T( "btn-wechat-login" ), 0, 96.0, 297.3333, 184.0, 48.0, rcLogin )
			                    && _qro( pRoot, _T( "agreement-links" ), 0, 72.6667, 397.3333, 230.6667, 16.6667, rcLinks, 2 )
			                    && _qro( pRoot, _T( "phone-verify-mask" ), 0, 0.0, 0.0, 376.0, 668.0, rcMask )
			                    && _qro( pRoot, _T( "phone-verify-popup" ), 0, 38.0, 182.6667, 300.0, 302.6667, rcPopup )
			                    && _qro( pRoot, _T( "btn-confirm" ), 0, 167.3333, 425.3333, 154.6667, 44.0, rcConfirm );
			COLORREF cTop = 0, cBottom = 0, cMask = 0, cPopup = 0;
			// the gradient shows at the window's edge under the mask: its top darker than its bottom, each half of what it was
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, _px( 4 ), _px( 50 ), cTop ) && _near( cTop, RGB( 124, 124, 125 ), 3 )
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 4 ), _px( 600 ), cBottom ) && _near( cBottom, RGB( 127, 127, 127 ), 3 )
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 195 ), _px( 250 ), cPopup ) && cPopup == clrWhite
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 4 ), _px( 660 ), cMask ) && _near( cMask, RGB( 127, 127, 127 ), 3 );   // the gradient's bottom under the mask
			// the mask's own tap ( a point the popup leaves free ): preventClose; the login button's place is
			// the popup's input now - no tap of the button's; the popup's confirm button is its own
			POINT ptMask = { _px( 10 ), _px( 600 ) };
			const int nMark = listener.m_nPageEvent;
			_click_pt( hWnd, ptMask );
			_click_pt( hWnd, _center( rcLogin ) );
			_click_pt( hWnd, _center( rcConfirm ) );
			const bool bTaps = _count_handlers( listener, nMark, L"preventClose" ) == 1 && _count_handlers( listener, nMark, L"onWechatLogin" ) == 0
			                   && _count_handlers( listener, nMark, L"onConfirmPhoneVerify" ) == 1;
			printf( "      index: top %06x bottom %06x popup %06x; taps - preventClose %d login %d confirm %d\n", (unsigned)cTop, (unsigned)cBottom, (unsigned)cPopup,
			        _count_handlers( listener, nMark, L"preventClose" ), _count_handlers( listener, nMark, L"onWechatLogin" ), _count_handlers( listener, nMark, L"onConfirmPhoneVerify" ) );
			const bool bClosed = hm_page_set_data( pRoot, L"{ \"showPhoneVerify\": false }" );
			_pump( hWnd );
			const int nMark2 = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcLogin ) );
			// the agreement box: two plain views and a tap - the tick is the page's data ( the host flips it )
			RECT rcCheck;
			const int nMark3 = listener.m_nPageEvent;
			if ( hm_wcmp_query_rect( pRoot, _T( "agreement-checkbox" ), 0, &rcCheck ) )
				_click_pt( hWnd, _center( rcCheck ) );
			CHECK( _count_handlers( listener, nMark3, L"toggleAgreement" ) == 1, "indexpage the agreement box's tap is the page event toggleAgreement: the box is the page's own data, the host flips agreedToTerms and the tick appears" );
			// the tick itself: with agreedToTerms on, the white check glyph sits centred in its 18px square
			{
				const bool bAgreed = hm_page_set_data( pRoot, L"{ \"agreedToTerms\": true }" );
				_pump( hWnd );
				RECT rcBox, rcIcon;
				const bool bBoxes = bAgreed && hm_wcmp_query_rect( pRoot, _T( "checkbox" ), 0, &rcBox ) && hm_wcmp_query_rect( pRoot, _T( "check-icon" ), 0, &rcIcon );
				int nInk = 0; long lMinX = 0, lMaxX = 0, lMinY = 0, lMaxY = 0;
				_Dib dibT( hWnd, pKeelObjRoot );
				if ( bBoxes && dibT.m_bOk ) {
					const int nInset = _px( 3 );   // past the border and the rounded corners ( the page shows there )
					for ( int y = max( rcBox.top + nInset, 0 ); y < min( rcBox.bottom - nInset, dibT.m_cy ); ++y )
						for ( int x = max( rcBox.left + nInset, 0 ); x < min( rcBox.right - nInset, dibT.m_cx ); ++x ) {
							COLORREF c = dibT.At( x, y );
							if ( GetRValue( c ) > 0xc0 && GetGValue( c ) > 0xc0 ) {   // white on the green
								if ( nInk == 0 ) { lMinX = lMaxX = x; lMinY = lMaxY = y; }
								else { if ( x < lMinX ) lMinX = x; if ( x > lMaxX ) lMaxX = x; if ( y < lMinY ) lMinY = y; if ( y > lMaxY ) lMaxY = y; }
								++nInk;
							}
						}
				}
				const long lDx = ( lMinX + lMaxX ) / 2 - ( rcBox.left + rcBox.right ) / 2, lDy = ( lMinY + lMaxY ) / 2 - ( rcBox.top + rcBox.bottom ) / 2;
				printf( "      index: the tick - ink %d px in the box %ldx%ld: ink %ld..%ld x %ld..%ld ( icon box %ldx%ld at %ld,%ld ), centre off by (%ld, %ld)\n", nInk, rcBox.right - rcBox.left, rcBox.bottom - rcBox.top,
				        lMinX - rcBox.left, lMaxX - rcBox.left, lMinY - rcBox.top, lMaxY - rcBox.top, rcIcon.right - rcIcon.left, rcIcon.bottom - rcIcon.top, rcIcon.left - rcBox.left, rcIcon.top - rcBox.top, lDx, lDy );
				CHECK( nInk >= 4 && abs( (int)lDx ) <= _px( 2 ) && abs( (int)lDy ) <= _px( 2 ), "indexpage the tick is centred in its square ( a flex box centring its text item, the fallback run as wide as the glyph )" );
				hm_page_set_data( pRoot, L"{ \"agreedToTerms\": false }" );
				_pump( hWnd );
			}
			CHECK( bRects && bPx && bTaps && bClosed && _count_handlers( listener, nMark2, L"onWechatLogin" ) == 1,
			       "indexpage the page's own gradient behind everything ( seen at the edges, dimmed by the open 50% mask ); the mask's tap is preventClose, the login button under it reaches nothing, the popup's confirm is its own; the mask gone the button answers" );
			CHECK( bRects && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_index.png" ) ), "indexpage page painted to wcmp_index.png" );
		} else if ( bAboutPage ) {
			// no scroll-view: the page scrolls by itself ( min-height 100vh under the 44 bar: a
			// bar's worth to scroll ), the footer below the fold until it does; the modal is one
			// fixed layer ( z 1000, rgba .6 ) with the remote picture the engine does not fetch (
			// widthFix leaves the default height ); the hints are text leaves under opacity .7 / .85
			RECT rcContainer, rcLogo, rcCard, rcHint, rcDesc, rcName, rcFooter, rcModal, rcQr;
			const bool bRects = _qro( pRoot, _T( "page-container" ), 0, 0.0, 44.0, 376.0, 668.0, rcContainer )
			                    && _qro( pRoot, _T( "logo" ), 0, 148.0, 108.0, 80.0, 80.0, rcLogo )
			                    && _qro( pRoot, _T( "developer-card" ), 0, 12.0, 321.3333, 352.0, 142.0, rcCard )
			                    && _qro( pRoot, _T( "copy-hint" ), 0, 252.6667, 418.6667, 95.3333, 23.3333, rcHint, 2 )
			                    && _qro( pRoot, _T( "developer-name" ), 0, 28.0, 341.3333, 320.0, 25.3333, rcName, 2 )
		                    && _qro( pRoot, _T( "developer-desc" ), 0, 28.0, 372.6667, 320.0, 18.0, rcDesc, 2 )
			                    && _qro( pRoot, _T( "footer" ), 0, 12.0, 636.0, 352.0, 76.0, rcFooter )
			                    && _qro( pRoot, _T( "qrcode-modal" ), 0, 0.0, 0.0, 376.0, 668.0, rcModal )
			                    && _qro( pRoot, _T( "qrcode-image" ), 0, 88.0, 219.3333, 200.0, 240.0, rcQr );
			COLORREF cMask = 0, cCard = 0;
			const bool bPx = bRects && _pixel_at( hWnd, pKeelObjRoot, _px( 4 ), _px( 300 ), cMask ) && _near( cMask, RGB( 98, 98, 98 ), 4 )    // rgba( 0, 0, 0, .6 ) over #f5f5f5
			                 && _pixel_at( hWnd, pKeelObjRoot, _px( 195 ), _px( 170 ), cCard ) && _near( cCard, clrWhite, 2 );        // the card's header strip
			const int nMark = listener.m_nPageEvent;
			_click_pt( hWnd, _center( rcModal ) );
			const bool bTap = _count_handlers( listener, nMark, L"hideQrcode" ) == 1;
			CHECK( bRects && bPx && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_about_modal.png" ) ), "aboutpage the open modal painted to wcmp_about_modal.png" );
			// the close button: a 24px circle with its x centred ( a flex box centring its own text ) - the ink's box
			RECT rcClose, rcInk;
			if ( _qro( pRoot, _T( "qrcode-close" ), 0, 304.0, 179.3333, 24.0, 24.0, rcClose ) ) {
				_Dib dibC( hWnd, pKeelObjRoot );
				int nInk = 0; long lMinX = 0, lMaxX = 0, lMinY = 0, lMaxY = 0;
				if ( dibC.m_bOk ) {
					for ( int y = rcClose.top; y < rcClose.bottom && y < dibC.m_cy; ++y )
						for ( int x = rcClose.left; x < rcClose.right && x < dibC.m_cx; ++x ) {
							if ( GetRValue( dibC.At( x, y ) ) < 0xc0 ) {   // the grey x on the #f5f5f5 disc ( the disc's own edge is white: not ink )
								if ( nInk == 0 ) { lMinX = lMaxX = x; lMinY = lMaxY = y; }
								else { if ( x < lMinX ) lMinX = x; if ( x > lMaxX ) lMaxX = x; if ( y < lMinY ) lMinY = y; if ( y > lMaxY ) lMaxY = y; }
								++nInk;
							}
						}
				}
				const long lDx = ( lMinX + lMaxX ) / 2 - ( rcClose.left + rcClose.right ) / 2, lDy = ( lMinY + lMaxY ) / 2 - ( rcClose.top + rcClose.bottom ) / 2;
				printf( "      about: the close x - ink %d px, box %ld..%ld x %ld..%ld in %ld x %ld: centre off by (%ld, %ld)\n", nInk, lMinX - rcClose.left, lMaxX - rcClose.left, lMinY - rcClose.top, lMaxY - rcClose.top, rcClose.right - rcClose.left, rcClose.bottom - rcClose.top, lDx, lDy );
				CHECK( nInk > 20 && abs( (int)lDx ) <= _px( 2 ) && abs( (int)lDy ) <= _px( 2 ), "aboutpage the close button's x is centred in its circle ( a flex box's own text is an anonymous item: justify-content / align-items place it )" );
			}
			const bool bClosed = hm_page_set_data( pRoot, L"{ \"showQrcodeModal\": false }" );
			_pump( hWnd );
			const bool bGone = bClosed && hm_wcmp_query_rect( pRoot, _T( "qrcode-modal" ), 0, &rcModal ) == NULL && hm_wcmp_query_rect( pRoot, _T( "footer" ), 0, &rcFooter );
			CHECK( bRects && bPx && bTap && bGone, "aboutpage the qrcode modal is one fixed layer at z 1000: rgba( 0, 0, 0, .6 ) over the page, the white card centred ( the remote picture not fetched: widthFix leaves 240 ); a tap anywhere on it hides it" );
			// a leaf's opacity: the hint's ink is its colour at .7 - lighter than the solid text beside it
			_Dib dib( hWnd, pKeelObjRoot );
			int nHintMax = -1, nDescMax = -1, nNameMax = -1;   // the brightest red in each: white ink is 255, ink at alpha a over the green card is a x 255
			if ( dib.m_bOk ) {
				nHintMax = nDescMax = nNameMax = 0;
				for ( int y = max( rcHint.top, 0 ); y < min( rcHint.bottom, dib.m_cy ); ++y )
					for ( int x = max( rcHint.left, 0 ); x < min( rcHint.right, dib.m_cx ); ++x )
						nHintMax = max( nHintMax, (int)GetRValue( dib.At( x, y ) ) );   // the white background behind the green ink: the lighter the ink, the higher
				for ( int y = max( rcDesc.top, 0 ); y < min( rcDesc.bottom, dib.m_cy ); ++y )
					for ( int x = max( rcDesc.left, 0 ); x < min( rcDesc.right, dib.m_cx ); ++x )
						nDescMax = max( nDescMax, (int)GetRValue( dib.At( x, y ) ) );
				for ( int y = max( rcName.top, 0 ); y < min( rcName.bottom, dib.m_cy ); ++y )
					for ( int x = max( rcName.left, 0 ); x < min( rcName.right, dib.m_cx ); ++x )
						nNameMax = max( nNameMax, (int)GetRValue( dib.At( x, y ) ) );
			}
			printf( "      about: brightest red - the name ( solid white ) %d, the description ( .85 ) %d, the hint ( .7 ) %d\n", nNameMax, nDescMax, nHintMax );
			// the page scroll: wheel steps take the footer to the window's bottom, no further; the logo goes up by the same
			POINT ptPage = { _px( 188 ), _px( 300 ) };
			for ( int i = 0; i < 3; ++i )
				_wheel( hWnd, ptPage, -WHEEL_DELTA );
			_pump( hWnd );
			RECT rcFooter2, rcLogo2;
			const bool bScrolled = bGone && hm_wcmp_query_rect( pRoot, _T( "footer" ), 0, &rcFooter2 ) && hm_wcmp_query_rect( pRoot, _T( "logo" ), 0, &rcLogo2 )
			                       && rcFooter2.top == rcFooter.top - _px( 44 ) && rcLogo2.top == rcLogo.top - _px( 44 ) && rcFooter2.bottom == _px( 668 );
			printf( "      about: footer top %ld -> %ld, bottom %ld ( window bottom %ld ); logo top %ld -> %ld\n", rcFooter.top, rcFooter2.top, rcFooter2.bottom, _px( 668 ), rcLogo.top, rcLogo2.top );
			CHECK( nNameMax > 200 && nDescMax < nNameMax - 8 && nHintMax < nDescMax, "aboutpage a text leaf's opacity scales its ink's alpha: the .85 description and the .7 hint are dimmer white than the solid name beside them, each by its own share" );
			CHECK( bScrolled, "aboutpage the page scrolls by itself: the footer ( below the fold by the bar's 44 ) comes up to the window's bottom and stops there; the content above moves with it" );
			CHECK( bRects && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_about.png" ) ), "aboutpage page painted to wcmp_about.png" );
		} else if ( bVerifyPage ) {
			// the upload tile with its dashed border ( drawn in dashes now ), the thumbnail with
			// its delete badge at the corner ( relative + absolute ), the submit button disabled
			// while no image is chosen ( one is: enabled, green )
			RECT rcItem, rcDelete, rcAdd, rcSubmit, rcIntro;
			const bool bRects = _qro( pRoot, _T( "intro-section" ), 0, 0.0, 44.0, 376.0, 141.3333, rcIntro )
			                    && _qro( pRoot, _T( "image-item" ), 0, 16.0, 267.3333, 100.0, 100.0, rcItem )
			                    && _qro( pRoot, _T( "delete-btn" ), 0, 101.0, 261.3333, 20.0, 20.0, rcDelete )
			                    && _qro( pRoot, _T( "add-image-btn" ), 0, 124.0, 267.3333, 102.0, 102.0, rcAdd )
			                    && _qro( pRoot, _T( "submit-btn" ), 0, 96.0, 385.3333, 184.0, 44.0, rcSubmit );
			printf( "      verify: item (%g,%g %gx%g) delete (%g,%g %gx%g) add (%g,%g %gx%g) submit (%g,%g %gx%g)\n",
			        rcItem.left / 1.5, rcItem.top / 1.5, ( rcItem.right - rcItem.left ) / 1.5, ( rcItem.bottom - rcItem.top ) / 1.5,
			        rcDelete.left / 1.5, rcDelete.top / 1.5, ( rcDelete.right - rcDelete.left ) / 1.5, ( rcDelete.bottom - rcDelete.top ) / 1.5,
			        rcAdd.left / 1.5, rcAdd.top / 1.5, ( rcAdd.right - rcAdd.left ) / 1.5, ( rcAdd.bottom - rcAdd.top ) / 1.5,
			        rcSubmit.left / 1.5, rcSubmit.top / 1.5, ( rcSubmit.right - rcSubmit.left ) / 1.5, ( rcSubmit.bottom - rcSubmit.top ) / 1.5 );
			// the dashes along the tile's top edge: a dash is #ddd, the gap the white tile
			int nDash = 0, nGap = 0;
			_Dib dib( hWnd, pKeelObjRoot );
			if ( dib.m_bOk && rcAdd.right > rcAdd.left ) {
				for ( int x = rcAdd.left + ( rcAdd.right - rcAdd.left ) / 4; x < rcAdd.right - ( rcAdd.right - rcAdd.left ) / 4; ++x ) {   // the straight middle of the edge
					COLORREF c = dib.At( x, rcAdd.top + 1 );
					if ( GetRValue( c ) <= 235 && GetRValue( c ) >= 200 ) ++nDash;      // #ddd and its antialiased edge
					else if ( GetRValue( c ) >= 245 ) ++nGap;                         // the white tile
				}
			}
			printf( "      verify: top edge - dash px %d gap px %d of %ld\n", nDash, nGap, rcAdd.right - rcAdd.left - 1 );
			CHECK( bRects && nDash > 30 && nGap > 15 && nDash > nGap, "verifypage the upload tile's border is drawn in dashes ( 3 on, 2 off at 1px - Chromium's pattern, measured in the devtools ), the delete badge at the thumbnail's corner, the submit button enabled" );
			CHECK( bRects && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_verify.png" ) ), "verifypage page painted to wcmp_verify.png" );
		}
	} else if ( bZPage ) {
		// ---- z-index through the loader chain ( roadmap step 6 ): the paint order of a
		// keelobj's children is hm_wcmp_stacked_kids's - fixed boxes in the page root's list by
		// z, an absolute after a fixed on top, a negative z under the in-flow content,
		// relative in the positioned layer; the taps ask the same order; a z 100 mask covers a
		// fixed bar declared after it ----
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		COLORREF clr = 0;
		CHECK( _qr( pRoot, _T( "za" ), 0, 10.0, 40.0, 80.0, 40.0 ) && _qr( pRoot, _T( "zb" ), 0, 50.0, 40.0, 80.0, 40.0 ) && _qr( pRoot, _T( "zf" ), 0, 190.0, 40.0, 80.0, 40.0 )
		       && _qr( pRoot, _T( "zg" ), 0, 150.0, 100.0, 100.0, 40.0 ) && _qr( pRoot, _T( "zh" ), 0, 150.0, 100.0, 80.0, 40.0 ) && _qr( pRoot, _T( "zin" ), 0, 160.0, 170.0, 80.0, 20.0 )
		       && _qr( pRoot, _T( "zo" ), 0, 10.0, 220.0, 80.0, 40.0 ) && _qr( pRoot, _T( "zp" ), 0, 50.0, 230.0, 80.0, 40.0 ) && _qr( pRoot, _T( "zbar" ), 0, 0.0, 618.0, 376.0, 50.0 ),
		       "zpage the boxes where the css puts them: fixed ones against the viewport, the absolute one at the page's edge, the in-flow column from the top, the bar at the bottom" );
		// the nine pairs, each probe in the overlap of two boxes
		const bool bPx = _pixel_at( hWnd, pKeelObjRoot, _px( 70 ), _px( 60 ), clr ) && clr == RGB( 0, 0, 255 )            // b ( 101, declared first ) over a ( 100 )
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 70 ), _px( 120 ), clr ) && clr == RGB( 0, 255, 0 )          // c ( 100 ) over d ( auto, declared after )
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 230 ), _px( 60 ), clr ) && clr == RGB( 0xff, 0x80, 0 )     // f ( absolute auto ) over e ( fixed auto )
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 190 ), _px( 120 ), clr ) && clr == RGB( 0x44, 0x44, 0x44 )  // h ( in-flow ) over g ( -1 )
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 240 ), _px( 120 ), clr ) && clr == RGB( 0xff, 0, 0xff )     // g ( -1 ) over the page
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 340 ), _px( 180 ), clr ) && clr == RGB( 0, 0x80, 0x80 )     // j over i ( same z, later )
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 70 ), _px( 180 ), clr ) && clr == RGB( 0, 255, 0 )         // l over k ( z on a static box is nothing )
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 220 ), _px( 180 ), clr ) && clr == RGB( 0, 255, 0 )        // n ( 2 ) over zin ( 1000 inside m's 1 )
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 170 ), _px( 180 ), clr ) && clr == RGB( 0xff, 0xff, 0xff )  // zin painted
		                 && _pixel_at( hWnd, pKeelObjRoot, _px( 70 ), _px( 240 ), clr ) && clr == RGB( 0xff, 0, 0 );       // o ( relative ) over p ( later in-flow )
		CHECK( bPx, "zpage the paint order is css's ( measured in the devtools ): z decides whatever the document order, auto by document order, an absolute after a fixed on top, a negative z under the in-flow content and over the page, equal z later on top, z on a static box nothing, a z-indexed box a stacking context, relative in the positioned layer" );
		// the taps ask the same order: each probe's tap reaches the box that paints there
		const int nBefore = listener.m_nPageEvent;
		const POINT pts[ 10 ] = { { _px( 70 ), _px( 60 ) }, { _px( 70 ), _px( 120 ) }, { _px( 230 ), _px( 60 ) }, { _px( 190 ), _px( 120 ) }, { _px( 340 ), _px( 180 ) },
		                          { _px( 70 ), _px( 180 ) }, { _px( 220 ), _px( 180 ) }, { _px( 170 ), _px( 180 ) }, { _px( 70 ), _px( 240 ) }, { _px( 240 ), _px( 120 ) } };
		for ( int i = 0; i < 10; ++i )
			_click_pt( hWnd, pts[ i ] );
		const wchar_t* szWant[ 11 ] = { L"onZb", L"onZc", L"onZf", L"onZh", L"onZj", L"onZl", L"onZn", L"onZin", L"onZm", L"onZo", L"onZg" };
		bool bTaps = ( listener.m_nPageEvent == nBefore + 11 );   // zin's tap bubbles to zm
		if ( !bTaps ) {
			printf( "      zpage: taps:" );
			for ( int i = nBefore; i < listener.m_nPageEvent && i < nBefore + 12; ++i )
				printf( " %ls", listener.m_aryHandlers[ i ].c_str() );
			printf( " ( %d events )\n", listener.m_nPageEvent - nBefore );
		}
		for ( int i = 0; bTaps && i < 11; ++i )
			bTaps = ( listener.m_aryHandlers[ nBefore + i ] == szWant[ i ] );
		CHECK( bTaps, "zpage the hit test walks the paint order backwards: every probe's tap reaches the box that paints there ( a negative z still takes its own tap )" );
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_ztest.png" ) ), "zpage page painted to wcmp_ztest.png" );
		// the z 100 mask over the fixed bar declared after it: dimmed, and the bar's tap is the mask's
		RECT rcBar;
		const bool bOn = hm_page_set_data( pRoot, L"{ \"maskOn\": true }" );
		_pump( hWnd );
		const bool bMask = bOn && _qro( pRoot, _T( "zbar" ), 0, 0.0, 618.0, 376.0, 50.0, rcBar )
		                   && _pixel_at( hWnd, pKeelObjRoot, _px( 195 ), _px( 640 ), clr ) && _near( clr, RGB( 127, 127, 127 ), 2 )   // the white bar under the 50% mask
		                   && _pixel_at( hWnd, pKeelObjRoot, _px( 20 ), _px( 60 ), clr ) && _near( clr, RGB( 128, 0, 0 ), 2 )          // za ( 100, before the mask ) under it
		                   && _pixel_at( hWnd, pKeelObjRoot, _px( 70 ), _px( 60 ), clr ) && clr == RGB( 0, 0, 255 )                    // zb ( 101 ) above it
		                   && _pixel_at( hWnd, pKeelObjRoot, _px( 300 ), _px( 60 ), clr ) && _near( clr, RGB( 16, 16, 16 ), 2 );       // the page dimmed
		const int nBefore2 = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcBar ) );
		const bool bMaskTap = ( listener.m_nPageEvent == nBefore2 + 1 ) && ( listener.m_aryHandlers[ nBefore2 ] == L"onMask" );
		hm_page_set_data( pRoot, L"{ \"maskOn\": false }" );
		_pump( hWnd );
		const bool bOff = _pixel_at( hWnd, pKeelObjRoot, _px( 195 ), _px( 640 ), clr ) && clr == RGB( 0xff, 0xff, 0xff );
		const int nBefore3 = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcBar ) );
		CHECK( bMask && bMaskTap && bOff && listener.m_nPageEvent == nBefore3 + 1 && listener.m_aryHandlers[ nBefore3 ] == L"onBar",
		       "zpage a z 100 mask declared before a fixed bar with z auto: the bar is under it - dimmed, and its tap is the mask's; a z 101 box stays above the mask; the mask gone the bar is white and answers again ( edit-profile's open popup )" );
	} else if ( bFontPage ) {
		// ---- font fallback through the loader chain ( step 7.6 ): the pin the primary
		// face lacks is drawn with Segoe UI Emoji, alone and inside text, at every
		// alignment; its box is the advance the layout measured ----
		hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
		const COLORREF clrWhite = RGB( 0xff, 0xff, 0xff );
		hm_css_text_metrics_i* pMetrics = hm_css_shared_metrics();
		const double dPx = _rpx( 24.0, W ), dPx28 = _rpx( 28.0, W );
		const double dPinW = pMetrics ? pMetrics->Measure( L"\U0001F4CD", dPx, 400, -1.0, L"Microsoft YaHei UI" ).m_dW : 0.0;
		const double dMixW = pMetrics ? pMetrics->Measure( L"A\U0001F4CDB", dPx28, 400, -1.0, L"Microsoft YaHei UI" ).m_dW : 0.0;
		const double dRightW = pMetrics ? pMetrics->Measure( L"\U0001F4CDB", dPx28, 400, -1.0, L"Microsoft YaHei UI" ).m_dW : 0.0;
		RECT rcLoc, rcMix, rcCenter, rcRight, rcMany, rcInk;
		const bool bRects = hm_wcmp_query_rect( pRoot, _T( "loc" ), 0, &rcLoc ) && hm_wcmp_query_rect( pRoot, _T( "mix" ), 0, &rcMix )
		                 && hm_wcmp_query_rect( pRoot, _T( "center" ), 0, &rcCenter ) && hm_wcmp_query_rect( pRoot, _T( "right" ), 0, &rcRight )
		                 && hm_wcmp_query_rect( pRoot, _T( "many" ), 0, &rcMany );
		// the pin alone: a box as wide as its advance, ink as tall as the font ( the tofu box YaHei would draw is a quarter shorter ) and no sliver
		const bool bPin = bRects && _ink_box( hWnd, pKeelObjRoot, rcLoc, clrWhite, rcInk )
		                && abs( (int)( rcLoc.right - rcLoc.left ) - _px( dPinW ) ) <= 2 && ( rcInk.bottom - rcInk.top ) * 10 >= _px( dPx ) * 9
		                && ( rcInk.right - rcInk.left ) * 10 >= _px( dPx ) * 5;
		CHECK( bPin, "fontpage the emoji the primary face lacks is drawn with the fallback face: a pin as tall as the font ( no tofu box ), its text box as wide as the measured advance" );
		// inside text, left / centred / right: the whole text aligned as one, the pen on its left edge
		RECT rcInkMix = { 0, 0, 0, 0 }, rcInkCenter = { 0, 0, 0, 0 };
		const int rcRightW = _px( dRightW );
		const bool bMix = bRects && _ink_box( hWnd, pKeelObjRoot, rcMix, clrWhite, rcInkMix )
		              && abs( (int)( rcMix.right - rcMix.left ) - _px( dMixW ) ) <= 2 && abs( (int)rcInkMix.left - (int)rcMix.left ) <= 2
		              && abs( (int)rcInkMix.right - (int)rcMix.right ) <= 3;
		const bool bCenter = bRects && _ink_box( hWnd, pKeelObjRoot, rcCenter, clrWhite, rcInkCenter )
		                && abs( (int)rcInkCenter.left - (int)( rcCenter.left + ( ( rcCenter.right - rcCenter.left ) - _px( dMixW ) ) / 2 ) ) <= 2;
		const bool bRightInk = bRects && _ink_box( hWnd, pKeelObjRoot, rcRight, clrWhite, rcInk );
		// the pin's ink starts a few px inside its advance ( its side bearing ): the ink lies within the text's box and fills most of it
		const bool bRight = bRightInk && rcInk.left >= rcRight.right - rcRightW - 2 && abs( (int)rcInk.right - (int)rcRight.right ) <= 2
		               && ( rcInk.right - rcInk.left ) * 10 >= rcRightW * 6;
		printf( "      mix box %ld..%ld ink %ld..%ld ( %d px wide ); center box %ld..%ld ink %ld..%ld; right box %ld..%ld ink %ld..%ld ( %d px wide )\n",
		        rcMix.left, rcMix.right, rcInkMix.left, rcInkMix.right, _px( dMixW ), rcCenter.left, rcCenter.right, rcInkCenter.left, rcInkCenter.right,
		        rcRight.left, rcRight.right, rcInk.left, rcInk.right, rcRightW );
		CHECK( bMix && bCenter && bRight, "fontpage the pin inside text: the text box is the measured advance, the ink starts on the box\'s left edge, centred and right-aligned text sits where its alignment puts it" );
		const bool bMany = bRects && _ink_box( hWnd, pKeelObjRoot, rcMany, clrWhite, rcInk ) && ( rcInk.right - rcInk.left ) * 10 >= _px( _rpx( 32.0, W ) ) * 90;
		CHECK( bMany, "fontpage the community page\'s emoji line is drawn, every one of them" );
		// in colour: the font's own colours for the colour glyphs, the css colour for a monochrome one of the same face
		int nRed = 0, nGreen = 0, nSat = 0;
		RECT rcCheck;
		_count_hues( hWnd, pKeelObjRoot, rcLoc, nRed, nGreen, nSat );
		const int nRedPin = nRed;
		_count_hues( hWnd, pKeelObjRoot, rcMix, nRed, nGreen, nSat );
		const int nRedMix = nRed;
		_count_hues( hWnd, pKeelObjRoot, rcMany, nRed, nGreen, nSat );
		const int nSatMany = nSat;
		const bool bCheckRect = hm_wcmp_query_rect( pRoot, _T( "check" ), 0, &rcCheck );
		int nRedCheck = 0, nGreenCheck = 0;
		if ( bCheckRect )
			_count_hues( hWnd, pKeelObjRoot, rcCheck, nRedCheck, nGreenCheck, nSat );
		CHECK( nRedPin >= 30 && nRedMix >= 20, "fontpage the pin is drawn in the colour font\'s own colour ( red ), alone and inside text" );
		CHECK( nSatMany >= 100, "fontpage the community page\'s emoji line is in colour" );
		CHECK( bCheckRect && nGreenCheck >= 10 && nRedCheck == 0,
		       "fontpage a check mark of the colour font ( a monochrome glyph ) takes the css colour: green, nothing of the font\'s red" );
		// a placeholder that holds the pin ( a run in the fallback face ): typing replaces the
		// text, the layer must draw the typed text and nothing of the old runs ( they would
		// reach past the new text )
		RECT rcInp, rcInkInp = { 0, 0, 0, 0 };
		const bool bInpRect = hm_wcmp_query_rect( pRoot, _T( "inp" ), 0, &rcInp );
		if ( bInpRect )
			_click_pt( hWnd, _center( rcInp ) );
		const bool bTyped = hm_page_input_text( pRoot, L"abc" );
		const bool bInkInp = bInpRect && _ink_box( hWnd, pKeelObjRoot, rcInp, RGB( 0xf5, 0xf5, 0xf5 ), rcInkInp );   // paints the layer: a stale run would throw here
		printf( "      input box (%ld, %ld)-(%ld, %ld), ink (%ld, %ld)-(%ld, %ld), typed %d, limit %d\n", rcInp.left, rcInp.top, rcInp.right, rcInp.bottom,
		        rcInkInp.left, rcInkInp.top, rcInkInp.right, rcInkInp.bottom, (int)bTyped, _px( 60.0 ) );
		CHECK( bTyped && bInkInp && rcInkInp.left >= rcInp.left && rcInkInp.right - rcInkInp.left <= _px( 60.0 ) && rcInkInp.bottom - rcInkInp.top >= _px( 10.0 ),
		       "fontpage an input whose placeholder holds the pin: typing shows the typed text ( three letters wide ), the placeholder\'s runs are gone" );
		CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_fonttest.png" ) ), "fontpage page painted to wcmp_fonttest.png" );
	} else if ( bTabPage ) {
	// ---- the custom tab bar through the loader chain ( step 4-3 ): app.json
	// lists this page under tabBar.custom, so the engine instantiated
	// custom-tab-bar/index at the end of the page by itself; the bar is the
	// component's own fixed markup, the highlight came from the host before the
	// window existed. the boxes are those measured in the devtools ----
	hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
	const COLORREF clrGrey = RGB( 0x7A, 0x7E, 0x83 ), clrGreen = RGB( 0x07, 0xc1, 0x60 );
	const double dInset = szDeviceFirst ? 34.0 : 0.0;   // env( safe-area-inset-bottom ): the ios profile's
	const double dBarTop = H - 50.0 - dInset;
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder( pRoot );
	hm_css_node* pDocRoot = ( pDecoder && pDecoder->m_pDoc ) ? pDecoder->m_pDoc->getRoot() : NULL;
	hm_css_node* pHost = pDocRoot ? _find_tag( pDocRoot, L"tab-bar" ) : NULL;
	hm_css_node* pBar = pHost ? _find_cls( pHost, L"tab-bar" ) : NULL;
	const bool bTree = pHost && pHost->m_bHost && pHost->m_uStandIn == HM_WCMP_STANDIN_TAB_BAR
	                   && pDocRoot->m_containerChildren.back() == pHost   // the last child of the page root
	                   && pBar && pBar->m_pParent == pHost && pBar->m_style.m_ePosition == HM_CSS_POSITION_FIXED;
	CHECK( bTree, "wcmptabcase a tab page's last element is the custom tab bar component's host ( the stand-in marked ), its root a fixed box" );
	CHECK( _qr( pRoot, _T( "tab-bar" ), 0, 0, dBarTop, W, 50.0 + dInset )
	       && _qr( pRoot, _T( "tabtest-body" ), 0, 0, 0, W, dBarTop ),
	       "wcmptabcase the bar is fixed to the viewport's bottom: 50px over the page's own padding, plus env( bottom ) on a phone; the page body ends above it" );
	{
		bool bItems = true;
		for ( int i = 0; i < 5; ++i )
			bItems = _qr( pRoot, _T( "tab-bar-item" ), i, i * W / 5.0, dBarTop, W / 5.0, 50.0, 2 ) && bItems;
		CHECK( bItems, "wcmptabcase five items of equal width across the bar, 50px tall" );
	}
	{
		// the icons are squeezed: 27 + 2 + the text outgrow the item's 40px content box
		RECT rcIcon, rcItem;
		bool bIcons = true;
		for ( int i = 0; i < 4; ++i ) {
			const int nItem = ( i < 2 ) ? i : i + 1;   // the publish button holds the middle place
			if ( !hm_wcmp_query_rect( pRoot, _T( "tabbar_icon" ), i, &rcIcon ) || !hm_wcmp_query_rect( pRoot, _T( "tab-bar-item" ), nItem, &rcItem ) ) {
				bIcons = false;
				continue;
			}
			const bool bFit = abs( (int)( rcIcon.right - rcIcon.left ) - _px( 27 ) ) <= 1
			              && abs( (int)( rcIcon.bottom - rcIcon.top ) - _px( 21.5 ) ) <= 3
			              && abs( (int)( rcIcon.left + rcIcon.right ) - (int)( rcItem.left + rcItem.right ) ) <= 2
			              && abs( (int)rcIcon.top - _px( dBarTop + 5.0 ) ) <= 2;
			if ( !bFit )
				printf( "      tabbar_icon[%d]: got (%ld, %ld, %ld, %ld) %ldx%ld, want 27 x 21.5 logical at top %ld, centred in item (%ld, %ld, %ld, %ld)\n",
				        i, rcIcon.left, rcIcon.top, rcIcon.right, rcIcon.bottom, rcIcon.right - rcIcon.left, rcIcon.bottom - rcIcon.top, _px( dBarTop + 5.0 ),
				        rcItem.left, rcItem.top, rcItem.right, rcItem.bottom );
			bIcons = bFit && bIcons;
		}
		CHECK( bIcons, "wcmptabcase the icons: 27px wide, squeezed to the room the text leaves ( measured 21.5 ), centred in their items, 5px under the item's top" );
	}
	{
		RECT rcBtn;
		COLORREF clr = 0;
		const bool bBtn = hm_wcmp_query_rect( pRoot, _T( "special-btn" ), 0, &rcBtn );
		const bool bGreen = bBtn   // beside the white plus sign, inside the ellipse
		                   && _pixel_at( hWnd, pKeelObjRoot, ( rcBtn.left + rcBtn.right ) / 2 + _px( 15 ), ( rcBtn.top + rcBtn.bottom ) / 2, clr ) && clr == clrGreen;
		const bool bBtnShape = bBtn && abs( (int)( rcBtn.right - rcBtn.left ) - _px( 48 ) ) <= 1
		                       && abs( (int)( rcBtn.bottom - rcBtn.top ) - _px( 34.5 ) ) <= 3
		                       && abs( (int)rcBtn.top - _px( dBarTop - 10.0 ) ) <= 2 && bGreen;
		if ( !bBtnShape )
			printf( "      special-btn: got (%ld, %ld, %ld, %ld) %ldx%ld, want 48 x 34.5 logical at top %ld; green beside the plus: %s ( %06x )\n",
			        rcBtn.left, rcBtn.top, rcBtn.right, rcBtn.bottom, rcBtn.right - rcBtn.left, rcBtn.bottom - rcBtn.top, _px( dBarTop - 10.0 ), bGreen ? "yes" : "no", (unsigned)clr );
		CHECK( bBtnShape, "wcmptabcase the publish button: 48px wide, squeezed too ( measured 34.5 ), poking 10px above the bar, green at its centre" );
	}
	// the highlight follows the host's data ( item 1, set before the window existed )
	{
		RECT rcIcon;
		bool bSel = true;
		int nGrey[ 4 ] = { 0, 0, 0, 0 }, nGreen[ 4 ] = { 0, 0, 0, 0 };
		for ( int i = 0; i < 4; ++i ) {
			if ( !hm_wcmp_query_rect( pRoot, _T( "tabbar_icon" ), i, &rcIcon ) ) {
				bSel = false;
				continue;
			}
			nGrey[ i ] = _count_near( hWnd, pKeelObjRoot, rcIcon, clrGrey, 6 );
			nGreen[ i ] = _count_near( hWnd, pKeelObjRoot, rcIcon, clrGreen, 6 );
		}
		CHECK( bSel && nGreen[ 1 ] >= 40 && nGrey[ 1 ] == 0 && nGrey[ 0 ] >= 40 && nGreen[ 0 ] == 0
		       && nGrey[ 2 ] >= 40 && nGreen[ 2 ] == 0 && nGrey[ 3 ] >= 40 && nGreen[ 3 ] == 0,
		       "wcmptabcase the selected item's icon is green, the others gray: the data the host set before the first frame is what the bar shows" );
	}
	// after the connect the re-render is posted: the pixels move once pumped
	{
		RECT rcIcon;
		hm_wcmp_query_rect( pRoot, _T( "tabbar_icon" ), 2, &rcIcon );   // item 3\'s: the third icon, the publish item has none
		const bool bSet = hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 3 }" );
		const int nBeforePump = _count_near( hWnd, pKeelObjRoot, rcIcon, clrGreen, 6 );
		_pump( hWnd );
		const int nAfterPump = _count_near( hWnd, pKeelObjRoot, rcIcon, clrGreen, 6 );
		const bool bBad = hm_page_set_tab_bar_data( pRoot, L"[1]" );
		_pump( hWnd );
		const int nAfterBad = _count_near( hWnd, pKeelObjRoot, rcIcon, clrGreen, 6 );
		if ( !( bSet && nBeforePump == 0 && nAfterPump >= 40 && !bBad && nAfterBad >= 40 ) )
			printf( "      set %d, green on item 3\'s icon before the pump %d, after %d, bad payload taken %d, after it %d\n", bSet, nBeforePump, nAfterPump, bBad, nAfterBad );
		CHECK( bSet && nBeforePump == 0 && nAfterPump >= 40 && !bBad && nAfterBad >= 40,
		       "wcmptabcase hm_page_set_tab_bar_data after the connect: the re-render is posted ( the pixels change once pumped ); a payload that is not an object is refused and changes nothing" );
	}
	// taps: the component's handlers with the items' datasets; nothing on the bar's blank
	{
		RECT rcItem, rcBtn, rcText;
		POINT pt;
		const bool bRects = hm_wcmp_query_rect( pRoot, _T( "tab-bar-item" ), 3, &rcItem ) && hm_wcmp_query_rect( pRoot, _T( "special-btn" ), 0, &rcBtn )
		                    && hm_wcmp_query_rect( pRoot, _T( "tabbar_text" ), 0, &rcText );
		const int nBefore = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcItem ) );
		_click_pt( hWnd, _center( rcBtn ) );
		_click_pt( hWnd, _center( rcText ) );
		const bool bEvents = bRects && listener.m_nPageEvent == nBefore + 3
		                     && listener.m_aryHandlers[ nBefore ] == L"switchTab" && listener.m_aryDatasets[ nBefore ] == L"{\"index\":3,\"path\":\"/pages/community/community\"}"
		                     && listener.m_aryHandlers[ nBefore + 1 ] == L"goToPublish" && listener.m_aryDatasets[ nBefore + 1 ] == L"{}"
		                     && listener.m_aryHandlers[ nBefore + 2 ] == L"switchTab" && listener.m_aryDatasets[ nBefore + 2 ] == L"{\"index\":0,\"path\":\"/pages/parking/parking\"}";
		if ( !bEvents )
			for ( size_t k = (size_t)nBefore; k < listener.m_aryHandlers.size(); ++k )
				printf( "      event %u: %ls dataset [%ls]\n", (unsigned)k, listener.m_aryHandlers[ k ].c_str(), listener.m_aryDatasets[ k ].c_str() );
		CHECK( bEvents, "wcmptabcase a tap on an item reports switchTab with its dataset ( the visual index and the path ), the publish button goToPublish with no dataset, an item's text its item's switchTab" );
		if ( dInset > 0.0 ) {   // the safe-area padding under the items is the bar's blank
			const int nBefore2 = listener.m_nPageEvent;
			pt.x = _px( W / 2.0 );
			pt.y = _px( H - 17.0 );
			_click_pt( hWnd, pt );
			CHECK( listener.m_nPageEvent == nBefore2, "wcmptabcase the bar's blank ( the safe-area padding under the items on a phone ) reports nothing" );
		}
	}
	// a button half under the fixed bar ( 40 high, its lower 20 under the 50px bar ): the
	// pointer over the bar's part never reaches it - no hover ( the user saw the logout
	// button light up through the bar in the preview ), no press - the bar's own item gets
	// the tap; pressed on its visible part it shows the default darkening and reports its tap
	if ( dInset == 0.0 ) {
		RECT rcUnder;
		COLORREF clr = 0;
		// the button's own width ( 60px ) loses to the base library's button:not([size=mini]) ( 184, as in WeChat ); margin: 0 keeps it at its left
		const bool bUnder = hm_wcmp_query_rect( pRoot, _T( "tabtest-under" ), 0, &rcUnder ) && _qr( pRoot, _T( "tabtest-under" ), 0, 10, H - 70.0, 184, 40 );
		const int nX = ( rcUnder.left + rcUnder.right ) / 2;
		POINT ptVis = { nX, rcUnder.top + _px( 10 ) }, ptHid = { nX, rcUnder.bottom - _px( 10 ) };   // above the bar / under it
		const int nBeforeU = listener.m_nPageEvent;
		// probed before pumping: a headless window is never under the cursor, so the leave tracking the
		// hover starts posts its WM_MOUSELEAVE at once - pumped, it would undo the hover before the probe
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptHid.x, ptHid.y ) );
		const int nHover = ( bUnder && _pixel_at( hWnd, pKeelObjRoot, ptVis.x, ptVis.y, clr ) ) ? (int)GetRValue( clr ) : -1;
		_pump( hWnd );
		_click_pt( hWnd, ptHid );
		const int nHiddenTap = ( bUnder && _pixel_at( hWnd, pKeelObjRoot, ptVis.x, ptVis.y, clr ) ) ? (int)GetRValue( clr ) : -1;
		// the 184px button reaches into the bar's second item: that is the tap the bar reports
		const bool bBarTap = listener.m_nPageEvent == nBeforeU + 1 && listener.m_aryHandlers[ nBeforeU ] == L"switchTab"
		                     && listener.m_aryDatasets[ nBeforeU ] == L"{\"index\":1,\"path\":\"/pages/market/market\"}";
		::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptVis.x, ptVis.y ) );
		const int nPressed = ( bUnder && _pixel_at( hWnd, pKeelObjRoot, ptVis.x, ptVis.y, clr ) ) ? (int)GetRValue( clr ) : -1;
		::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptVis.x, ptVis.y ) );
		_pump( hWnd );
		const int nReleased = ( bUnder && _pixel_at( hWnd, pKeelObjRoot, ptVis.x, ptVis.y, clr ) ) ? (int)GetRValue( clr ) : -1;   // never hovered here: back to normal
		::SendMessage( hWnd, WM_MOUSEMOVE, 0, MAKELPARAM( ptVis.x, ptVis.y ) );   // a move over its own visible part: the desktop hover feedback, through the tree
		const int nOut = ( bUnder && _pixel_at( hWnd, pKeelObjRoot, ptVis.x, ptVis.y, clr ) ) ? (int)GetRValue( clr ) : -1;
		_pump( hWnd );
		const bool bOwnTap = listener.m_nPageEvent == nBeforeU + 2 && listener.m_aryHandlers[ nBeforeU + 1 ] == L"onUnder";
		printf( "      button under the bar: rect %d, after a move over the bar %d, after a tap on the bar %d ( the bar's tap %d ), pressed on its own part %d, released %d, moved over its own part %d, own tap %d\n",
		        (int)bUnder, nHover, nHiddenTap, (int)bBarTap, nPressed, nReleased, nOut, (int)bOwnTap );
		CHECK( bUnder && abs( nHover - 248 ) <= 2 && abs( nHiddenTap - 248 ) <= 2 && bBarTap, "wcmptabcase a button under the fixed bar: the pointer over the bar neither hovers nor presses it ( its visible part stays 248 ), the bar's own item gets the tap" );
		CHECK( abs( nPressed - 223 ) <= 2 && abs( nReleased - 248 ) <= 2 && abs( nOut - 223 ) <= 2 && bOwnTap, "wcmptabcase pressed on its own visible part the button darkens ( the default pressed look 223 ) and is back at 248 once released, its tap is reported; the pointer over its own part hovers it ( the desktop feedback, as btntest pins )" );
	}
	CHECK( pKeelObjRoot && _save_png( hWnd, pKeelObjRoot, _T( "wcmp_tabtest.png" ) ), "wcmptabcase page painted to wcmp_tabtest.png" );
	} else {
	// real fonts: only the boxes that do not depend on text metrics
	CHECK( hm_keelobj_get_layout_rect( pRoot, 1000, &rc )   // 1000 = the page root ( first id )
		       && rc.left == 0 && rc.top == 0 && rc.right == rcClient.right && rc.bottom == rcClient.bottom,
	       "wcmpcase page root == client area" );
	// the navigation bar follows the device ( step 4 ): the weui component's
	// script is not run - the engine computes what its attached() would set:
	// the ios branch ( 44px ) unless the platform is android ( 48px ), the
	// status bar's height on top, and room on the right for WeChat's capsule (
	// the client's own "..." and close buttons, which the skin does not draw
	// ). no device = the desktop: the ios branch, no status bar, no capsule -
	// the title is centred, the left slot keeps only its own 16px padding
	const double dBarH = 88 * r;
	double dNavH = 44.0, dNavPadTop = 0.0, dInsetBottom = 0.0, dRoom = 0.0;
	if ( szDeviceFirst && wcscmp( szDeviceFirst, L"android" ) == 0 ) {
		dNavH = 48.0 + 24.0;   // measured branch + a typical status bar ( the profile )
		dNavPadTop = 24.0;
		dInsetBottom = 32.0;
		dRoom = 94.0;
	} else if ( szDeviceFirst ) {   // ios / devtools: the devtools' iPhone 12 / 13
		dNavH = 44.0 + 47.0;
		dNavPadTop = 47.0;
		dInsetBottom = 34.0;
		dRoom = 94.0;
	}
	const double dBarY = dNavH, dAreaY = dBarY + dBarH, dSide = ( dRoom > 0.0 ? dRoom : 16.0 );
	CHECK( _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, dNavH )
	       && _qr( pRoot, _T( "weui-navigation-bar__left" ), 0, 0, dNavPadTop, dSide, dNavH - dNavPadTop, 1 )
	       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, dSide, dNavPadTop, W - 2 * dSide, dNavH - dNavPadTop, 1 ),
	       "wcmpcase navigation bar follows the device: 44px ( android 48px ) + the status bar; the title centred, or room for a capsule on the right" );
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
	CHECK( _qr( pRoot, _T( "scrollarea" ), 0, 0, dAreaY, W, H - 50 - dInsetBottom - dAreaY ),   // the page's padding-bottom ( 50px + env( bottom ) ) ends it
	       "wcmpcase scroll area fills the rest of the page" );
	CHECK( _qr( pRoot, _T( "tab-bar" ), 0, 0, H - 50.0 - dInsetBottom, W, 50.0 + dInsetBottom ),
	       "pagedata parking is a tab page: the custom tab bar lies fixed over the page's own bottom padding ( plus env( bottom ) on a phone )" );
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

	// ---- step 4-2a: the window decides the viewport. WM_SIZE alone lays the
	// page out again for the new size with the units it already has; the
	// re-render that recomputes them ( rpx / vw / vh ) runs from the posted
	// message ----
	printf( "pageviewport: begin\n" );
	const int nFonts0 = _count_page_fonts();
	::MoveWindow( hWnd, 100, 100, 750, 1200, FALSE );   // 500 x 800 logical
	::GetClientRect( hWnd, &rcClient );
	::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
	CHECK( hm_keelobj_get_layout_rect( pRoot, 1000, &rc )
		       && rc.right == rcClient.right && rc.bottom == rcClient.bottom
		       && _qr( pRoot, _T( "filter-bar" ), 0, 0, dBarY, rcClient.right / hm_layout_scale(), dBarH ),
		       "pageviewport WM_SIZE alone: laid out again for the new size, the rpx boxes still as they were ( the re-render is posted )" );
	LARGE_INTEGER liFreq, liBegin, liEnd;   // GetTickCount is too coarse for one render
	::QueryPerformanceFrequency( &liFreq );
	::QueryPerformanceCounter( &liBegin );
	_pump( hWnd );
	::QueryPerformanceCounter( &liEnd );
	printf( "pageviewport: the posted re-render for a 500 x 800 page took %.1f ms\n",
	       ( liEnd.QuadPart - liBegin.QuadPart ) * 1000.0 / (double)liFreq.QuadPart );
	{
		// rpx is rounded down value by value ( step 4-2c ): a box is the sum of its rounded parts
		const double W2 = rcClient.right / hm_layout_scale();
		const double dPad24 = _rpx( 24.0, W2 ), dPad12 = _rpx( 12.0, W2 ), dFont = _rpx( 28.0, W2 );
		const double dChipW = 2 * dPad24 + 2 * dFont, dChipH = 2 * _rpx( 10.0, W2 ) + 1.4 * dFont;
		const double dBarH2 = 2 * dPad12 + _rpx( 64.0, W2 );   // the search box is the bar's tallest child
		RECT rcSearch;
		CHECK( _qr( pRoot, _T( "filter-bar" ), 0, 0, dBarY, W2, dBarH2 )
		       && _qr( pRoot, _T( "filter-item" ), 0, dPad24, dBarY + dPad12 + ( dBarH2 - 2 * dPad12 - dChipH ) / 2, dChipW, dChipH )
		       && hm_wcmp_query_rect( pRoot, _T( "search-box" ), 0, &rcSearch )
		       && abs( (int)( rcSearch.left - _px( dPad24 + 3 * ( dChipW + _rpx( 16.0, W2 ) ) + _rpx( 8.0, W2 ) ) ) ) <= 1,
		       "pageviewport rpx follows the window: the filter bar, its items and the search box are of the new width" );
		CHECK( _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W2, dNavH )
		       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, dSide, dNavPadTop, W2 - 2 * dSide, dNavH - dNavPadTop, 1 ),
		       "pageviewport px stays: the navigation bar keeps its height, the title keeps its room" );
		CHECK( _count_page_fonts() > nFonts0,
		       "pageviewport a wider window needs other fonts ( the rpx font sizes grew )" );
	}
	// an odd size: the page root is exactly the client area ( 100vh )
	::MoveWindow( hWnd, 100, 100, 561, 999, FALSE );
	::GetClientRect( hWnd, &rcClient );
	::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
	_pump( hWnd );
	CHECK( hm_keelobj_get_layout_rect( pRoot, 1000, &rc )
	       && rc.left == 0 && rc.top == 0 && rc.right == 561 && rc.bottom == 999,
	       "pageviewport 100vh: the page root is the client area at any size" );
	// a device set now moves the navigation bar only: the window keeps the say
	{
		hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder( pRoot );
		bool bIos = hm_page_set_device( pRoot, _device_profile( L"ios" ) );
		_pump( hWnd );
		CHECK( bIos && pDecoder && pDecoder->m_pDoc && pDecoder->m_pDoc->isViewportFromWindow()
		       && pDecoder->m_pDoc->getViewportWidth() == 561.0 / 1.5
		       && _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, 561.0 / 1.5, 91.0 ),
		       "pageviewport a device after the window spoke: the bar follows it, the viewport stays the window's" );
		hm_page_set_device( pRoot, szDeviceFirst ? _device_profile( szDeviceFirst ) : NULL );   // the run's own again
	}
	// back to the first size: the page as it was, the fonts of the other sizes let go
	::MoveWindow( hWnd, 100, 100, 564, 1002, FALSE );
	::GetClientRect( hWnd, &rcClient );
	::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
	_pump( hWnd );
	CHECK( hm_keelobj_get_layout_rect( pRoot, 1000, &rc )
	       && rc.right == rcClient.right && rc.bottom == rcClient.bottom
	       && _qr( pRoot, _T( "filter-bar" ), 0, 0, dBarY, W, dBarH )
	       && _qr( pRoot, _T( "filter-item" ), 0, 24 * r, dBarY + 12 * r + 2.4 * r, 104 * r, 59.2 * r, 1 )
	       && _count_page_fonts() == nFonts0,
	       "pageviewport back to the first size: the page as it was, the fonts of the other sizes released" );

	// ---- step 4: the device decides the navigation bar and
	// env( safe-area-inset-* ); hm_page_set_device re-renders in place ----
	if ( !szDeviceFirst && !bBtnPage ) {
		printf( "pagedevice: begin\n" );
		// the devtools' iPhone 12 / 13: the status bar's 47 on top of the bar (
		// env( top ) ), room for the capsule on the right, env( bottom ) under
		// the page
		bool bSetIos = hm_page_set_device( pRoot, _device_profile( L"ios" ) );
		_pump( hWnd );
		CHECK( bSetIos && _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, 91.0 )
		       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, 94.0, 47.0, W - 188.0, 44.0, 1 )
		       && _qr( pRoot, _T( "scrollarea" ), 0, 0, 91.0 + dBarH, W, H - 84.0 - 91.0 - dBarH )
		       && _qr( pRoot, _T( "tab-bar" ), 0, 0, H - 84.0, W, 84.0 ),
		       "pagedevice an ios device: the bar is 44 + the status bar's 47 ( env( top ) ), room for the capsule on the right, env( bottom ) pads the page and the tab bar" );
		// a narrower window: the room for the capsule is a device constant
		::MoveWindow( hWnd, 100, 100, 450, 900, FALSE );
		::GetClientRect( hWnd, &rcClient );
		::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
		_pump( hWnd );   // the size is rendered for before anything is asked
		{
			const double W2 = rcClient.right / hm_layout_scale();
			CHECK( _qr( pRoot, _T( "weui-navigation-bar__left" ), 0, 0, 47.0, 94.0, 44.0, 1 )
			       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, 94.0, 47.0, W2 - 188.0, 44.0, 1 ),
			       "pagedevice a narrower window: the bar keeps the capsule's room" );
		}
		::MoveWindow( hWnd, 100, 100, 564, 1002, FALSE );
		::GetClientRect( hWnd, &rcClient );
		::SendMessage( hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM( rcClient.right, rcClient.bottom ) );
		_pump( hWnd );   // the size is rendered for before anything is asked
		// android: the 48px branch; there the component's script writes the
		// status bar's height into the bar itself
		bool bSetAndroid = hm_page_set_device( pRoot, _device_profile( L"android" ) );
		_pump( hWnd );
		CHECK( bSetAndroid && _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, 72.0 )
		       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, 94.0, 24.0, W - 188.0, 48.0, 1 ),
		       "pagedevice an android device: the bar is 48 + the status bar's 24 through the script's inline style" );
		// the devtools: the same bar as ios, but through that inline style (
		// env( top ) is 0 there )
		bool bSetDevtools = hm_page_set_device( pRoot, _device_profile( L"devtools" ) );
		_pump( hWnd );
		CHECK( bSetDevtools && _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, 91.0 )
		       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, 94.0, 47.0, W - 188.0, 44.0, 1 ),
		       "pagedevice the devtools device: the bar is 44 + 47 through the inline style the component writes there" );
		// a desktop that names a menu button: no status bar, but the bar
		// leaves room for it ( a host that keeps something of its own there )
		bool bSetRoom = hm_page_set_device( pRoot, L"{ \"platform\": \"windows\", \"screenWidth\": 390, \"menuButton\": { \"width\": 87, \"right\": 383 } }" );
		_pump( hWnd );
		CHECK( bSetRoom && _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, 44.0 )
		       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, 94.0, 0, W - 188.0, 44.0, 1 ),
		       "pagedevice a desktop that names a menuButton: no status bar, but the bar leaves room for it" );
		// back to the desktop default: no status bar, no room, the title centred
		bool bReset = hm_page_set_device( pRoot, NULL );
		_pump( hWnd );
		CHECK( bReset && _qr( pRoot, _T( "weui-navigation-bar__inner" ), 0, 0, 0, W, 44.0 )
		       && _qr( pRoot, _T( "weui-navigation-bar__center" ), 0, 16.0, 0, W - 32.0, 44.0, 1 ),
		       "pagedevice NULL: back to the desktop default - no status bar, no room, the title centred" );
	}

	// ---- step 3: the data. hm_page_set_data merges it, the page re-renders
	// from the posted message - in place ----
	printf( "pagedata: begin\n" );
	hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
	COLORREF clr = 0;
	CHECK( pKeelObjRoot && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 0, 4, 4, clr ) && clr == RGB( 0xff, 0xff, 0xff )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 1, _px( 16 ), 4, clr ) && clr == RGB( 0xff, 0xff, 0xff )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 2, _px( 16 ), 4, clr ) && clr == RGB( 0xff, 0xff, 0xff ),
	       "pagedata no activeType: no filter item is active ( the bar's white )" );
	RECT rcTitle;
	int nDarkTitle = hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__center" ), 0, &rcTitle ) ? _count_dark( hWnd, pKeelObjRoot, rcTitle ) : -1;
	bool bSet = hm_page_set_data( pRoot, L"{ \"activeType\": 1, \"navTitle\": \"\u8f66\u4f4d\" }" );
	bool bDeferred = _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 1, _px( 16 ), 4, clr ) && clr == RGB( 0xff, 0xff, 0xff );
	_pump( hWnd );
	CHECK( nDarkTitle == 0 && bSet && bDeferred, "pagedata setData merges the data; the render waits for the posted message" );
	CHECK( _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 1, _px( 16 ), 4, clr ) && clr == RGB( 0x07, 0xc1, 0x60 )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item" ), 2, _px( 16 ), 4, clr ) && clr == RGB( 0xff, 0xff, 0xff )
		       && _pixel_of( hWnd, pKeelObjRoot, pRoot, _T( "filter-item active" ), 0, 0, 0, clr ) && clr == RGB( 0xff, 0xff, 0xff )   // its capsule corners show the bar
		       && hm_wcmp_query_rect( pRoot, _T( "filter-item active" ), 0, &rc )
		       && hm_wcmp_query_rect( pRoot, _T( "filter-item" ), 1, &rcClient ) && ::EqualRect( &rc, &rcClient ),
	       "pagedata activeType = 1: the second filter item turns green, its corners stay round ( addressed by two classes )" );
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
			const COLORREF clrBg = dib.At( rcChip.left + 1, ( rcChip.top + rcChip.bottom ) / 2 );
			for ( int x = rcChip.left; x < rcChip.right; ++x ) {
				// the chip is rounded: read the rows its corners do not reach
				const int nBand = ( rcChip.bottom - rcChip.top ) / 3;
				for ( int y = rcChip.top + nBand; y < rcChip.bottom - nBand; ++y ) {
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
		// the navigation title has no listener ( the page's bottom is the tab bar's now )
		RECT rcTitle;
		hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__center" ), 0, &rcTitle );
		ptNone = _center( rcTitle );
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
		// ---- drag and fling ( step 7.5 ): a press on the list moves it with the
		// pointer, a flick coasts on; a drag is never a tap, a tap forgives up to 10px ----
		{
			hm_page_set_data( pRoot, strEight.c_str() );
			_pump( hWnd );
			for ( int i = 0; i < 12; ++i )
				_wheel( hWnd, ptList, WHEEL_DELTA );   // back to the top
			_pump( hWnd );
			::Sleep( 250 );   // the 200ms windows close
			const int nBeforeDrag = listener.m_nPageEvent;
			RECT rcCard1;
			hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 1, &rcCard1 );
			POINT ptD = { ( rcCard1.left + rcCard1.right ) / 2, rcCard1.top + 8 };   // the card's own strip: a few px up is still the card
			RECT rcCard0d;
			// up by 200 device px in ten steps, then a pause and the release: the content followed, nothing fired
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y ) );
			for ( int i = 1; i <= 10; ++i )
				::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y - 20 * i ) );
			::Sleep( 150 );   // held still: no fling at the release
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptD.x, ptD.y - 200 ) );
			_pump( hWnd );
			const bool bFollow = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0d ) && rcCard0d.top == nTop0 - 200;
			CHECK( bFollow && listener.m_nPageEvent == nBeforeDrag,
			       "pagedata a press on the list dragged up 200px moves the content 200px with the pointer; a drag fires no tap and no scrolltolower ( far from the bottom )" );
			// back down past the top: clamped at 0, and on past the bottom: clamped there, scrolltolower reported
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y ) );
			for ( int i = 1; i <= 4; ++i )
				::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y + 60 * i ) );
			::Sleep( 150 );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptD.x, ptD.y + 240 ) );
			_pump( hWnd );
			const bool bTop = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0d ) && rcCard0d.top == nTop0;
			::Sleep( 250 );
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y ) );
			for ( int i = 1; i <= 30; ++i )
				::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y - 100 * i ) );
			::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y - 4000 ) );   // dragged out of the window: still following
			::Sleep( 150 );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptD.x, ptD.y - 4000 ) );   // released outside: no tap
			_pump( hWnd );
			RECT rcLastD, rcCard0e;
			const bool bBottom = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 7, &rcLastD ) && rcLastD.bottom <= rcArea.bottom + 1
			                     && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0e ) && rcCard0e.bottom <= rcArea.top + 1;
			const int nLowerD = _count_events( listener, nBeforeDrag, L"scrolltolower" );
			const int nTapsD = _count_events( listener, nBeforeDrag, L"goToDetail" );
			CHECK( bTop && bBottom && nLowerD >= 1 && nTapsD == 0,
			       "pagedata dragged down past the top it stops at 0; dragged up past the bottom - out of the window - it stops there and reported scrolltolower; released outside, nothing is tapped" );
			// the tap slop: a press that moved 15 logical px before the release is no tap, 5px still is
			::Sleep( 250 );
			for ( int i = 0; i < 12; ++i )
				_wheel( hWnd, ptList, WHEEL_DELTA );
			_pump( hWnd );
			const int nBeforeSlop = listener.m_nPageEvent;
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y ) );
			::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y - _px( 15 ) ) );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptD.x, ptD.y - _px( 15 ) ) );
			_pump( hWnd );
			const bool bNoTap = listener.m_nPageEvent == nBeforeSlop;
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y ) );
			::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y - _px( 5 ) ) );
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptD.x, ptD.y - _px( 5 ) ) );
			_pump( hWnd );
			CHECK( bNoTap && _count_events( listener, nBeforeSlop, L"tap" ) == 1,
			       "pagedata the tap slop: 15 logical px of movement before the release is no tap, 5px still is ( WeChat: 10 )" );
			// a flick: eight steps and the release at once - the list coasts on, then rests at the bottom.
			// the steps stop 30 device px short of the bottom ( where the over-drag above
			// left the first card ): the release reads the speed off the samples, and a slow
			// host ( a Sleep( 15 ) of four clock ticks, the first run of a fresh exe ) must
			// still see the coast arrive - the slowest fling there is covers 60 device px
			const int nStep = ( nTop0 - rcCard0e.top - 30 ) / 8, nFlick = nStep * 8;
			::Sleep( 250 );
			for ( int i = 0; i < 12; ++i )
				_wheel( hWnd, ptList, WHEEL_DELTA );
			_pump( hWnd );
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y ) );
			const DWORD dwT0 = ::GetTickCount();
			for ( int i = 1; i <= 8; ++i ) {
				::Sleep( 15 );
				::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y - nStep * i ) );
			}
			const DWORD dwDragMs = ::GetTickCount() - dwT0;
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptD.x, ptD.y - nFlick ) );
			_pump( hWnd );
			const bool bAtRelease = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0d ) && abs( (int)rcCard0d.top - ( nTop0 - nFlick ) ) <= 1;   // the drag in logical px, the rects per edge: a pixel
			const LONG nTopRel = rcCard0d.top;
			::Sleep( 120 );
			_pump( hWnd );
			const bool bCoasting = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0d ) && rcCard0d.top < nTop0 - nFlick;
			const LONG nTop120 = rcCard0d.top;
			int nStill = 0;   // a fling advances one timer message per pump: pump until the position holds
			for ( LONG nPrev = rcCard0d.top; nStill < 3 && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0d ); ) {
				::Sleep( 20 );
				_pump( hWnd );
				hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0d );
				nStill = ( rcCard0d.top == nPrev ) ? nStill + 1 : 0;
				nPrev = rcCard0d.top;
			}
			// at the bottom: where the over-drag above left the first card ( the list clamps there )
			const bool bRested = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard0d ) && rcCard0d.top == rcCard0e.top;
			const int nScrollsF = listener.m_nPageEvent;
			::Sleep( 300 );
			_pump( hWnd );
			printf( "      flick: card top %ld -> at release %ld ( want %d ), after 120ms %ld, final %ld ( the bottom: %ld ); drag %d px in %lu ms, speed ~ %.2f logical px/ms; events %d -> %d\n",
			        nTop0, nTopRel, nTop0 - nFlick, nTop120, rcCard0d.top, rcCard0e.top, nFlick, dwDragMs,
			        dwDragMs ? ( (double)nFlick / 1.5 ) / (double)dwDragMs : 0.0, nScrollsF, listener.m_nPageEvent );
			CHECK( bAtRelease && bCoasting && bRested && listener.m_nPageEvent == nScrollsF,
			       "pagedata a flick: at the release the content is where the pointer left it, 120ms later it moved on by itself, and it rests at the bottom ( no event after it )" );
			// a press stops a coasting list
			for ( int i = 0; i < 12; ++i )
				_wheel( hWnd, ptList, WHEEL_DELTA );
			_pump( hWnd );
			::Sleep( 250 );
			RECT rcTitle;
			hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__center" ), 0, &rcTitle );
			POINT ptTitle = _center( rcTitle );
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y ) );
			for ( int i = 1; i <= 8; ++i ) {
				::Sleep( 15 );
				::SendMessage( hWnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM( ptD.x, ptD.y - 40 * i ) );
			}
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptD.x, ptD.y - 320 ) );
			::Sleep( 60 );
			_pump( hWnd );   // a timer tick: the list is coasting
			RECT rcCoasting, rcAfterPress, rcLater;
			const bool bCoasting2 = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCoasting ) && rcCoasting.top < nTop0 - 320;
			::SendMessage( hWnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ptTitle.x, ptTitle.y ) );   // a press anywhere: the fling ends
			::SendMessage( hWnd, WM_LBUTTONUP, 0, MAKELPARAM( ptTitle.x, ptTitle.y ) );
			_pump( hWnd );   // the timer messages queued before the press find no fling
			::Sleep( 500 );
			_pump( hWnd );
			const bool bStopped = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcLater ) && hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcAfterPress )
			                     && rcLater.top == rcAfterPress.top;
			CHECK( bCoasting2 && bStopped, "pagedata a press stops a coasting list where it is" );
		}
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
		// the placeholder's line sits in the middle of the input's box ( a browser's input does; measured in the devtools )
		{
			hm_get_keelobj( pRoot, 1000, &pKeelObjRoot );
			const COLORREF clrPlaceholder = RGB( 0x80, 0x80, 0x80 );
			RECT rcTop = rcInput, rcBottom = rcInput;
			rcTop.bottom = rcInput.top + ( rcInput.bottom - rcInput.top ) / 2;
			rcBottom.top = rcTop.bottom;
			const int nInkTop = _count_near( hWnd, pKeelObjRoot, rcTop, clrPlaceholder, 6 ), nInkBottom = _count_near( hWnd, pKeelObjRoot, rcBottom, clrPlaceholder, 6 );
			CHECK( bRect && nInkTop > 0 && nInkBottom > 0 && 2 * nInkBottom >= nInkTop && 2 * nInkTop >= nInkBottom,
			       "pagedata the placeholder's line sits in the middle of the search input's box, as a browser's input centers its text" );
		}
		const size_t nFocus = listener.m_aryInputFocus.size();
		const int nBefore = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcInput ) );
		CHECK( bRect && listener.m_aryInputFocus.size() == nFocus + 1 && listener.m_aryInputFocus.back() == L"focus"
		       && ::EqualRect( &listener.m_aryInputRects.back(), &rcInput ) && listener.m_aryInputMaxLen.back() == 7
		       && listener.m_aryInputFont.back() == 14.0 && listener.m_aryInputBack.back() == RGB( 0xf5, 0xf5, 0xf5 )   // 28rpx at 376; the capsule under it
		       && listener.m_aryInputType.back() == L"text" && listener.m_aryInputConfirm.back() == L"search"
		       && listener.m_aryInputPlaceholder.back() == L"\u641c\u7d22" && listener.m_aryInputValue.back().empty()
		       && listener.m_nPageEvent == nBefore,
		       "pagedata a tap on the search box tells the host focus ( the rect, the placeholder, maxlength, the types, the font size, the colour under it ); the input has no tap handler" );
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

	// ---- the program ( doc/WCMP.md section 10 ): "--program" started on wcmp\app.json, the entry
	// page ( pages[0] ) is parking - the parking gate above ran on it as on any startup. now what
	// the host does on switchTab: hm_page_show builds the page on its first use and brings it to
	// the front; the page behind keeps its data, its scroll and its objects, paints nothing and
	// takes no pointer; each page's tab bar is its own
	if ( bProgram ) {
		printf( "programcase: begin\n" );
		const unsigned int uIdMine = HM_WCMP_KEELOBJID_BASE + HM_WCMP_PAGE_SLOT;
		hm_get_keelobj( pRoot, HM_WCMP_KEELOBJID_BASE, &pKeelObjRoot );
		hm_keel_obj* pRootMine = NULL;
		const bool bNotBuiltYet = !hm_get_keelobj( pRoot, uIdMine, &pRootMine ) || !pRootMine;
		// parking's state before the switch: the full sample ( the gate above left a filtered
		// list that fits ), its list at the top, then one notch down; the filter bar's place
		RECT rcCard, rcFilter, rcUser, rcTab, rcText, rcItem, rcEmpty;
		POINT ptList = { _px( W / 2.0 ), _px( H / 2.0 ) };
		std::wstring strParking;
		if ( _read_utf8_file( L"wcmp\\pages\\parking\\parking.sample.json", strParking ) )
			hm_page_set_data( pRoot, strParking.c_str() );
		hm_page_set_data( pRoot, L"{ \"activeType\": 0 }" );
		_pump( hWnd );
		for ( int i = 0; i < 12; ++i )
			_wheel( hWnd, ptList, WHEEL_DELTA );
		_pump( hWnd );
		const int nTopP0 = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard ) ? rcCard.top : -1;
		_wheel( hWnd, ptList, -WHEEL_DELTA );
		_pump( hWnd );
		const int nTopP1 = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard ) ? rcCard.top : -1;
		const bool bFilter = hm_wcmp_query_rect( pRoot, _T( "filter-item" ), 0, &rcFilter ) != NULL;
		const POINT ptFilter = _center( rcFilter );
		const int nFontsP0 = _count_page_fonts();
		hm_layoutdecoder_css* pDec0 = hm_wcmp_page_decoder_at( pRoot, 0 );
		const bool bEntry = bNotBuiltYet && pDec0 && pDec0->m_pDoc && pDec0->m_pDoc->rootId() == HM_WCMP_KEELOBJID_BASE
		                    && pKeelObjRoot && pKeelObjRoot->isVisible() && nTopP0 != nTopP1;   // the list scrolled: parking is live
		// the switch, then what the host does in the page's onShow: its data, its bar's highlight
		std::wstring strMine;
		const bool bHaveMine = _read_utf8_file( L"wcmp\\pages\\mine\\mine.sample.json", strMine );
		const bool bShown = hm_page_show( pRoot, L"/pages/mine/mine" );
		if ( bHaveMine )
			hm_page_set_data( pRoot, strMine.c_str() );
		hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 4 }" );
		_pump( hWnd );
		const bool bMineRoot = hm_get_keelobj( pRoot, uIdMine, &pRootMine ) && pRootMine != NULL;
		const bool bSwitched = bShown && bHaveMine && bMineRoot && !pKeelObjRoot->isVisible() && pRootMine->isVisible();
		int nPainted = -1;
		{
			_Dib dib( hWnd, pKeelObjRoot );
			if ( dib.m_bOk ) {
				nPainted = 0;
				for ( int y = 0; y < dib.m_cy; ++y ) for ( int x = 0; x < dib.m_cx; ++x ) {
					if ( dib.At( x, y ) != RGB( 255, 0, 255 ) )
						++nPainted;
				}
			}
		}
		CHECK( bEntry, "programcase app.json starts the program: the entry page ( pages[0] ) is the page in front, its numbers at the plain base, its list scrolls" );
		CHECK( bSwitched && nPainted == 0, "programcase hm_page_show builds a page on its first use and brings it to the front: the entry page's root is invisible and its subtree paints nothing ( 0 pixels )" );
		// the front page is mine, with the mine gate's numbers
		COLORREF clr = 0;
		const bool bMineRects = hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcUser ) && hm_wcmp_query_rect( pRoot, _T( "tab-bar" ), 0, &rcTab );
		const bool bMinePixels = bMineRects && _pixel_at( hWnd, pRootMine, rcUser.left + 1, ( rcUser.top + rcUser.bottom ) / 2, clr )
		                         && _near( clr, RGB( 240, 251, 245 ), 12 );
		CHECK( bMineRects && _qr2( rcUser, 16, 56, 344, 100 ) && _qr2( rcTab, 0, 618, 376, 50 ) && bMinePixels,
		       "programcase the front page answers the queries and the pixels: mine's card (16,56) 344x100 with its border, its tab bar at the bottom" );
		// the pointer reaches the front page only; the bar's highlight is this page's own
		int nRed = 0, nGreen4 = 0, nSat = 0, nGreen0 = 0;
		if ( bMineRects && hm_wcmp_query_rect( pRoot, _T( "tabbar_text" ), 4, &rcText ) )
			_count_hues( hWnd, pRootMine, rcText, nRed, nGreen4, nSat );
		if ( bMineRects && hm_wcmp_query_rect( pRoot, _T( "tabbar_text" ), 0, &rcText ) )
			_count_hues( hWnd, pRootMine, rcText, nRed, nGreen0, nSat );
		const int nMarkA = listener.m_nPageEvent;
		_click_pt( hWnd, ptFilter );   // where the hidden page's filter bar is
		const int nMarkB = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcUser ) );   // mine's card
		const bool bHits = bFilter && bMineRects && _count_handlers( listener, nMarkA, L"onTypeChange" ) == 0
		                   && _count_handlers( listener, nMarkB, L"onEditProfile" ) == 1;
				CHECK( bHits, "programcase a tap reaches the page in front only: where the hidden page's filter bar is nothing answers, mine's card reports its tap" );
		CHECK( nGreen4 >= 10 && nGreen0 <= 2, "programcase the tab bar's data is the front page's own: mine's bar shows the fifth item green, the first grey" );
		// the pages keep their own state: mine scrolls; mine re-renders release nothing of parking's
		const int nKeelobjs = _count_keelobjs( pRoot ), nFontsM0 = _count_page_fonts();
		const int nTopM0 = hm_wcmp_query_rect( pRoot, _T( "menu-item" ), 0, &rcItem ) ? rcItem.top : -1;
		_wheel( hWnd, ptList, -WHEEL_DELTA );
		_pump( hWnd );
		const int nTopM1 = hm_wcmp_query_rect( pRoot, _T( "menu-item" ), 0, &rcItem ) ? rcItem.top : -1;
		hm_page_set_data( pRoot, L"{ \"isLoggedIn\": true }" );
		_pump( hWnd );
		hm_page_set_data( pRoot, L"{ \"isLoggedIn\": true }" );
		_pump( hWnd );
		const bool bNoOrphans = _count_keelobjs( pRoot ) == nKeelobjs;
		hm_page_show( pRoot, L"pages/parking/parking" );
		hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 0 }" );
		_pump( hWnd );
		const int nTopP2 = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard ) ? rcCard.top : -1;
		const int nFontsP2 = _count_page_fonts();
		int nGreenP0 = 0, nGreenP4 = 0;
		if ( hm_wcmp_query_rect( pRoot, _T( "tabbar_text" ), 0, &rcText ) )
			_count_hues( hWnd, pKeelObjRoot, rcText, nRed, nGreenP0, nSat );
		if ( hm_wcmp_query_rect( pRoot, _T( "tabbar_text" ), 4, &rcText ) )
			_count_hues( hWnd, pKeelObjRoot, rcText, nRed, nGreenP4, nSat );
		const int nMarkC = listener.m_nPageEvent;
		_click_pt( hWnd, ptFilter );
		hm_page_show( pRoot, L"/pages/mine/mine" );
		_pump( hWnd );
		const int nTopM2 = hm_wcmp_query_rect( pRoot, _T( "menu-item" ), 0, &rcItem ) ? rcItem.top : -1;
		const int nFontsM2 = _count_page_fonts();
		printf( "      parking card top %d -> %d -> %d, mine item top %d -> %d -> %d, keelobjs %d, fonts parking %d -> %d, mine %d -> %d\n",
		        nTopP0, nTopP1, nTopP2, nTopM0, nTopM1, nTopM2, nKeelobjs, nFontsP0, nFontsP2, nFontsM0, nFontsM2 );
		CHECK( bNoOrphans && nTopP1 != nTopP0 && nTopP2 == nTopP1 && nTopM1 != nTopM0 && nTopM2 == nTopM1,
		       "programcase pages keep their own state: back on parking its list is where it was left ( not where mine's went ), mine's is still scrolled; re-renders of one page release nothing of the other" );
		CHECK( _count_handlers( listener, nMarkC, L"onTypeChange" ) == 1 && nGreenP0 >= 10 && nGreenP4 == 0,
		       "programcase back on parking its filter answers again and its own bar shows the first item green, the fifth grey - the bars are the pages'" );
		CHECK( nFontsP2 >= nFontsP0 && nFontsM2 >= nFontsM0, "programcase the pages' fonts survive each other's renders ( the prune is the program's )" );
		// the data of a page behind
		hm_page_set_data_at( pRoot, L"pages/parking/parking", L"{ \"parkingList\": [] }" );
		const bool bFrontKept = hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcUser ) != NULL;
		hm_page_show( pRoot, L"pages/parking/parking" );
		_pump( hWnd );
		const bool bEmptied = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcCard ) == false
		                      && hm_wcmp_query_rect( pRoot, _T( "empty-state" ), 0, &rcEmpty ) != NULL;
		CHECK( bFrontKept && bEmptied, "programcase hm_page_set_data_at changes a page behind without touching the front one; shown next, the page has the new data ( parking's empty state )" );
		// a page whose file is not there
		hm_page_show( pRoot, L"/pages/mine/mine" );
		_pump( hWnd );
		const int nKeelobjs3 = _count_keelobjs( pRoot );
		const bool bMissing = hm_page_show( pRoot, L"pages/feedback/feedback" ) == false
		                      && hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcUser ) && pRootMine && pRootMine->isVisible()
		                      && _count_keelobjs( pRoot ) == nKeelobjs3;
		CHECK( bMissing, "programcase hm_page_show of a page whose file is not there: false, nothing built, the front page unchanged" );
		// the demo host's way: hm_page_show from INSIDE the tab bar's switchTab handler -
		// the page is built while the message is still being dispatched, its keelobjs
		// joining the window's observers mid-walk ( the demo's second tab asserted on
		// that: a deque's iterators die on push_back )
		listener.m_bSwitchOnTab = true;
		RECT rcItem1, rcItem0, rcPh;
		const bool bItems = hm_wcmp_query_rect( pRoot, _T( "tab-bar-item" ), 1, &rcItem1 ) && hm_wcmp_query_rect( pRoot, _T( "tab-bar-item" ), 0, &rcItem0 );
		_click_pt( hWnd, _center( rcItem1 ) );   // the bar's second item: the market page ( roadmap step 5: the real one )
		hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 1 }" );
		_pump( hWnd );
		// built during the dispatch, shown at once: the page without data shows its empty
		// state; the host's sample makes the cards ( the formatters were registered at the startup )
		RECT rcSearch, rcMkCard;
		std::wstring strMarket;
		const bool bReadMarket = _read_utf8_file( L"wcmp\\pages\\market\\market.sample.json", strMarket );
		hm_page_set_data( pRoot, bReadMarket ? strMarket.c_str() : L"{}" );
		_pump( hWnd );
		const bool bMarketBox = hm_wcmp_query_rect( pRoot, _T( "search-box" ), 0, &rcSearch ) != NULL;
		const bool bMarketCard = hm_wcmp_query_rect( pRoot, _T( "market-card" ), 0, &rcMkCard );
		const bool bMarketTab = hm_wcmp_query_rect( pRoot, _T( "tab-bar" ), 0, &rcPh );
		const bool bMarket = bItems && bMarketBox && bMarketCard && bMarketTab && rcPh.bottom <= _px( 668.0 ) + 1;
		printf( "      program market: items %d box %d card %d tab %d ( bottom %ld ), sample read %d\n", (int)bItems, (int)bMarketBox, (int)bMarketCard, (int)bMarketTab, bMarketTab ? rcPh.bottom : -1L, (int)bReadMarket );
		_click_pt( hWnd, _center( rcItem0 ) );   // back to the first item: parking, its empty state as left
		const bool bBack = hm_wcmp_query_rect( pRoot, _T( "empty-state" ), 0, &rcEmpty ) != NULL;
		CHECK( bMarket && bBack, "programcase hm_page_show from inside a page event's handler ( the demo answers switchTab right there ): the market page is built during the dispatch and shown at once - its search box, cards from the host's data, its own bar - and the way back works" );
		// the search box focused, then the bar's tap ( the demo on 2026-12-28: the host's editor
		// stayed over mine's user card ): the tap posts switchTab and then the blur, the host
		// switches the page inside the first - the blur still reaches it before the page goes
		// behind, nothing of the page stays focused, and back on the page the box is not focused
		// either ( WeChat: the keyboard went with the tab; a tap brings it back )
		RECT rcInputP, rcItem4, rcUserP;
		const size_t nFocusP = listener.m_aryInputFocus.size();
		const bool bInputP = hm_wcmp_query_rect( pRoot, _T( "search-input" ), 0, &rcInputP ) && hm_wcmp_query_rect( pRoot, _T( "tab-bar-item" ), 4, &rcItem4 );
		_click_pt( hWnd, _center( rcInputP ) );
		const bool bFocused = bInputP && listener.m_aryInputFocus.size() == nFocusP + 1 && listener.m_aryInputFocus.back() == L"focus";
		_click_pt( hWnd, _center( rcItem4 ) );   // the bar's fifth item: mine, shown from inside switchTab
		hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 4 }" );
		_pump( hWnd );
		const bool bBlurred = bFocused && listener.m_aryInputFocus.size() == nFocusP + 2 && listener.m_aryInputFocus.back() == L"blur";
		const bool bMineFront = hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcUserP ) != NULL;
		const bool bNoTyping = hm_page_input_text( pRoot, L"z" ) == false;
		_click_pt( hWnd, _center( rcItem0 ) );   // back to parking
		hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 0 }" );
		_pump( hWnd );
		const bool bNotRefocused = listener.m_aryInputFocus.size() == nFocusP + 2 && hm_page_input_text( pRoot, L"z" ) == false
			&& hm_wcmp_query_rect( pRoot, _T( "search-input" ), 0, &rcInputP ) != NULL;
		CHECK( bBlurred && bMineFront && bNoTyping && bNotRefocused,
		       "programcase the bar's tap with the search box focused: the blur the tap posted reaches the host although the handler switched the page first; no input stays focused, and back on the page the box is not focused either" );
		// mine's menu names the page in its dataset ( item.path ): the host shows it the
		// same way; the bar's back brings mine back ( roadmap step 5 )
		hm_page_show( pRoot, L"/pages/mine/mine" );
		_pump( hWnd );
		std::wstring strMine2;
		if ( _read_utf8_file( L"wcmp\\pages\\mine\\mine.sample.json", strMine2 ) )
			hm_page_set_data( pRoot, strMine2.c_str() );
		_pump( hWnd );
		listener.m_bSwitchOnMenu = true;
		RECT rcMenuItem, rcGoBack, rcMyCard, rcMineCard;
		const bool bMenu = hm_wcmp_query_rect( pRoot, _T( "menu-item" ), 1, &rcMenuItem );   // my_parking ( menuList's order )
		const int nMarkMenu = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcMenuItem ) );
		std::wstring strMyParking;
		if ( _read_utf8_file( L"wcmp\\pages\\my-parking\\my-parking.sample.json", strMyParking ) )
			hm_page_set_data( pRoot, strMyParking.c_str() );
		_pump( hWnd );
		const bool bMenuTap = _count_handlers( listener, nMarkMenu, L"onMenuTap" ) == 1;
		const bool bGoBackRect = hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__btn_goback" ), 0, &rcGoBack );
		const bool bMyCardRect = hm_wcmp_query_rect( pRoot, _T( "parking-card" ), 0, &rcMyCard );
		const bool bMineHidden = hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcMineCard ) == false;   // mine is behind: its card is not the front page's
		const bool bMyShown = bMenu && bMenuTap && bGoBackRect && bMyCardRect && bMineHidden;
		printf( "      program my-parking parts: menu %d tap %d goback %d card %d mine hidden %d\n", (int)bMenu, (int)bMenuTap, (int)bGoBackRect, (int)bMyCardRect, (int)bMineHidden );
		hm_keel_obj* pRootMy = NULL;   // the fourth page built here: parking, mine, market, then it - its slot's root
		hm_get_keelobj( pRoot, hm_wcmp_page_id_base( 3 ), &pRootMy );
		int nGoBackInk = ( bMyShown && pRootMy ) ? _count_dark( hWnd, pRootMy, rcGoBack ) : -1;
		const int nMarkBack = listener.m_nPageEvent;
		_click_pt( hWnd, _center( rcGoBack ) );   // the weui bar's back: the host shows mine again
		const bool bBackHome = bMyShown && _count_handlers( listener, nMarkBack, L"back" ) == 1 && hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcMineCard );
		printf( "      program my-parking: shown %d ( back ink %d ), back home %d\n", (int)bMyShown, nGoBackInk, (int)bBackHome );
		CHECK( bMyShown && nGoBackInk >= 10, "programcase mine's menu item ( onMenuTap, the dataset's item.path ) shows my-parking from inside the dispatch: its bar with the back chevron, its cards from the host's data, mine behind" );
		CHECK( bBackHome, "programcase the bar's back ( the handler back ) shows mine again from inside the dispatch" );
		listener.m_bSwitchOnMenu = false;
		hm_page_show( pRoot, L"/pages/mine/mine" );
		_pump( hWnd );
		// roadmap step 6: three more pages from mine the same way - settings and about by the
		// setting menu ( items 3 and 5 ), edit-profile by the user card; each in its slot, each
		// answering for its own boxes, the bar's back on mine again after each
		listener.m_bSwitchOnMenu = true;
		struct _ProgPage { const wchar_t* m_szName; const wchar_t* m_szClass; int nMenu; bool bCard; } pages6[ 3 ] = {
			{ L"settings", L"info-card", 3, false }, { L"about", L"footer", 5, false }, { L"edit-profile", L"submit-bar", -1, true } };
		bool bPages6 = true;
		for ( int k = 0; k < 3; ++k ) {
			RECT rcItem, rcBox;
			const bool bItem = pages6[ k ].bCard ? hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcItem ) : hm_wcmp_query_rect( pRoot, _T( "menu-item" ), pages6[ k ].nMenu, &rcItem );
			const int nMark6 = listener.m_nPageEvent;
			if ( bItem )
				_click_pt( hWnd, _center( rcItem ) );
			wchar_t szSample6[ 160 ];
			swprintf_s( szSample6, 160, L"wcmp\\pages\\%ls\\%ls.sample.json", pages6[ k ].m_szName, pages6[ k ].m_szName );
			std::wstring strSample6;
			if ( _read_utf8_file( szSample6, strSample6 ) )
				hm_page_set_data( pRoot, strSample6.c_str() );
			_pump( hWnd );
			hm_keel_obj* pRoot6 = NULL;
			hm_get_keelobj( pRoot, hm_wcmp_page_id_base( 4 + k ), &pRoot6 );
			RECT rcGoBack6;
			const bool bShown6 = bItem && pRoot6 && pRoot6->isVisible() && hm_wcmp_query_rect( pRoot, pages6[ k ].m_szClass, 0, &rcBox )
			                     && hm_wcmp_query_rect( pRoot, _T( "weui-navigation-bar__btn_goback" ), 0, &rcGoBack6 );
			const int nMarkBack6 = listener.m_nPageEvent;
			if ( bShown6 )
				_click_pt( hWnd, _center( rcGoBack6 ) );
			const bool bBack6 = bShown6 && _count_handlers( listener, nMarkBack6, L"back" ) == 1 && hm_wcmp_query_rect( pRoot, _T( "user-card" ), 0, &rcItem );
			printf( "      program %ls: shown %d ( box %ldx%ld ), back home %d\n", pages6[ k ].m_szName, (int)bShown6, rcBox.right - rcBox.left, rcBox.bottom - rcBox.top, (int)bBack6 );
			bPages6 = bPages6 && bBack6;
		}
		listener.m_bSwitchOnMenu = false;
		CHECK( bPages6, "programcase mine leads to settings and about by its setting menu ( onMenuTap ) and to edit-profile by the user card ( onEditProfile ): each page built in its own slot from inside the dispatch, its own boxes in front, the bar's back on mine again" );
		// the tree dump names every root; the picture for the eye
		const unsigned int nDump = hm_keelobj_dump_tree( pRoot, hWnd, L"wcmp_program_tree.json" );
		std::wstring strDump;
		int nRoots = -1;
		if ( _read_utf8_file( L"wcmp_program_tree.json", strDump ) ) {
			nRoots = 0;
			for ( size_t q = strDump.find( L"\"parentId\": -1" ); q != std::wstring::npos; q = strDump.find( L"\"parentId\": -1", q + 1 ) )
				++nRoots;
		}
		CHECK( nDump == (unsigned int)_count_keelobjs( pRoot ) && nRoots == 7, "programcase the tree dump lists every keelobj with a root per page - seven pages ( parking, mine, market, my-parking, settings, about, edit-profile )" );
		CHECK( _save_png( hWnd, pRootMine, _T( "wcmp_program_mine.png" ) ), "programcase mine in front painted to wcmp_program_mine.png" );
	}

	CHECK( hm_wndpropid_disconnect( pRoot, hWnd, 258 ) == true, "wcmpcase disconnect" );
	::DestroyWindow( hWnd );

	hm_lib_shutdown( pRoot );
	++s_nPass; printf( "PASS shutdown\n" );

	printf( "HMSkinRegressionWcmp: %d passed, %d failed\n", s_nPass, s_nFail );
	printf( "HMSkinRegressionWcmp: %s\n", s_nFail ? "FAILED" : "ALL GREEN" );
	return s_nFail;
}
