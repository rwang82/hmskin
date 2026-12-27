// demo_wcmp - a WXML/WXSS mini-program PROJECT as the skin of a window.
//
// everything a host writes is in this file, in five steps:
//   1. startup     - the program's app.json is the manifest; pages[0] is the entry page
//   2. the window  - connected to the skin, its first frame painted before it shows
//   3. the data    - what Page( { data } ) holds, the custom tab bar's highlight,
//                    and the <wxs> helpers the markup calls ( the host's functions )
//   4. the events  - the page's handlers are the host's: switchTab shows another page,
//                    mine's menu and its user card show the page they name, the weui bar's back
//                    shows mine, a filter tap is answered with data, an <input>'s typing is the host's
//   5. shutdown
// the pages are the mini program itself ( assets\wcmp, copied next to the exe at build
// time ): app.json, app.wxss, custom-tab-bar\, components\navigation-bar\, pages\.
// the engine reads wxml / wxss as they are - nothing is generated ( doc/WCMP.md ).

#include "stdafx.h"
#include <stdio.h>
#include "hmskin.h"
#include "hmskin_event_listener_base.h"
#include "hmskin_event_defs.h"
#include "win\wcmp\hm_wxss_expr.h"   // hm_js_value: the host's copy of a page's list
#include <string>
#include <algorithm>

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

// the exe's own directory: the program manifest and the sample data live
// next to the binary, but the working directory belongs to the launcher
// ( a shortcut, a scheduled task ) - resolve instead of trusting the cwd.
static std::wstring _ExeDir() {
	TCHAR szExe[ MAX_PATH ];
	if ( !::GetModuleFileName( NULL, szExe, MAX_PATH ) )
		return std::wstring( L".\\" );
	std::wstring str( szExe );
	size_t pos = str.find_last_of( L'\\' );
	return ( pos == std::wstring::npos ) ? std::wstring( L".\\" ) : str.substr( 0, pos + 1 );
}

static std::wstring s_strProgram = _ExeDir() + L"wcmp\\app.json";   // the skin: the mini program
static const unsigned int s_uPageWndPropId = 258;           // the window the page skin binds to

// a UTF-8 text file as TCHAR text ( a sample's JSON )
static bool _ReadTextFile( const TCHAR* szPath, std::wstring& strOut ) {
	FILE* fp = _tfopen( szPath, _T( "rb" ) );
	if ( !fp )
		return false;
	std::string strBytes;
	char szBuf[ 4096 ];
	size_t n;
	while ( ( n = fread( szBuf, 1, sizeof( szBuf ), fp ) ) > 0 )
		strBytes.append( szBuf, n );
	fclose( fp );
	if ( strBytes.compare( 0, 3, "\xef\xbb\xbf" ) == 0 )
		strBytes.erase( 0, 3 );   // the byte order mark
	int nWide = ::MultiByteToWideChar( CP_UTF8, 0, strBytes.c_str(), (int)strBytes.size(), NULL, 0 );
	if ( nWide <= 0 )
		return false;
	strOut.resize( nWide );
	::MultiByteToWideChar( CP_UTF8, 0, strBytes.c_str(), (int)strBytes.size(), &strOut[ 0 ], nWide );
	return true;
}

// a number / a string out of a dataset's JSON: small flat objects as the engine
// prints them, { "index": 1, "path": "/pages/market/market" } without the spaces
static int _JsonNumber( const TCHAR* szJson, const TCHAR* szKey ) {
	std::wstring strKey = std::wstring( L"\"" ) + szKey + L"\":";
	const TCHAR* p = szJson ? wcsstr( szJson, strKey.c_str() ) : NULL;
	return p ? _wtoi( p + strKey.size() ) : -1;
}

static bool _JsonString( const TCHAR* szJson, const TCHAR* szKey, std::wstring& strOut ) {
	std::wstring strKey = std::wstring( L"\"" ) + szKey + L"\":\"";
	const TCHAR* p = szJson ? wcsstr( szJson, strKey.c_str() ) : NULL;
	if ( !p )
		return false;
	p += strKey.size();
	const TCHAR* e = wcschr( p, L'"' );
	if ( !e )
		return false;
	strOut.assign( p, (size_t)( e - p ) );
	return true;
}

//---------------------------------------------------------------- the host
// what a host does about a page's events. the page's script is not run: its
// handlers are the host's ( doc/WCMP.md section 6 )
class page_host : public hmskin_event_listener_base {
public:
	page_host() : m_pRoot( NULL ), m_hWndPage( NULL ), m_hInst( NULL ), m_hWndEdit( NULL ), m_pfnEditProc( NULL ),
	               m_hFont( NULL ), m_nFontPx( 0 ), m_brBack( NULL ), m_clrBack( CLR_INVALID ), m_nActiveType( 0 ), m_bAgreed( false ) {}

	// step 3 + 4: a page shown - the entry page at the startup, or the one a tab
	// bar's switchTab names. hm_page_show builds it on its first use and brings it
	// to the front afterwards ( a tab page stays alive: its data, its scroll and
	// its focus are as they were ). then what a tab page's onShow does: the bar's
	// highlight ( getTabBar().setData ), and the data the page starts with
	// ( Page( { data } ) - here the page's "<page>.sample.json" when there is one )
	void showPage( const TCHAR* szPagePath, int nTab ) {
		if ( !m_pRoot || !hm_page_show( m_pRoot, szPagePath ) )
			return;   // no such page file: nothing changed
		if ( nTab >= 0 ) {   // a tab page: the bar's highlight ( a page reached by a menu has no bar )
			TCHAR szBar[ 48 ];
			swprintf_s( szBar, 48, L"{ \"selected\": %d }", nTab );
			hm_page_set_tab_bar_data( m_pRoot, szBar );
		}
		std::wstring strPage( szPagePath );
		if ( !strPage.empty() && strPage[ 0 ] == L'/' )
			strPage.erase( 0, 1 );
		std::replace( strPage.begin(), strPage.end(), L'/', L'\\' );
		std::wstring strData;
		if ( !_ReadTextFile( ( _ExeDir() + L"wcmp\\" + strPage + L".sample.json" ).c_str(), strData ) )
			return;
		hm_page_set_data( m_pRoot, strData.c_str() );   // the page re-renders from a posted message
		// the list the page shows is the host's to answer from ( a filter tap picks from it )
		hm_wxss_string strErr;
		hm_js_value data;
		m_sample.SetUndefined();
		m_nActiveType = 0;
		if ( hm_js_parse_json( strData.c_str(), data, &strErr ) ) {
			const hm_js_value* pList = data.Member( _T( "parkingList" ) );
			if ( pList )
				m_sample = *pList;
			const hm_js_value* pActive = data.Member( _T( "activeType" ) );
			if ( pActive )
				m_nActiveType = (int)pActive->ToNumber();
		}
	}

	// step 4: the page's events. every listener the tap reaches is one event with the
	// handler's NAME and the element's dataset - the host decides what each name does
	virtual void onHKSkinEvent( unsigned int uEvent, void* pParam1, void* ) {
		if ( uEvent == HMSKIN_EVENT_PAGE_EVENT ) {
			const hm_page_event* pEvent = ( const hm_page_event* )pParam1;   // valid during this call only
			if ( !pEvent->m_szHandler || !pEvent->m_szDataset )
				return;
			if ( wcscmp( pEvent->m_szHandler, L"switchTab" ) == 0 ) {
				// the custom tab bar's item: the component's script would highlight the
				// item and call wx.switchTab - both are the host's here
				std::wstring strPath;
				if ( _JsonString( pEvent->m_szDataset, L"path", strPath ) )
					showPage( strPath.c_str(), _JsonNumber( pEvent->m_szDataset, L"index" ) );
				return;
			}
			if ( wcscmp( pEvent->m_szHandler, L"onMenuTap" ) == 0 ) {
				// mine's menu: the item tapped is the dataset's ( its path ) - wx.navigateTo
				// in the page's script; the engine shows the page, nothing is stacked ( the
				// page behind stays alive: back is the weui bar's button below )
				std::wstring strPath;
				if ( _JsonString( pEvent->m_szDataset, L"path", strPath ) )
					showPage( strPath.c_str(), -1 );
				return;
			}
			if ( wcscmp( pEvent->m_szHandler, L"back" ) == 0 ) {
				// the weui navigation bar's back button: wx.navigateBack in the component's
				// script - here: back to the page the menu was on ( mine, the fourth tab )
				showPage( L"/pages/mine/mine", 4 );
				return;
			}
			if ( wcscmp( pEvent->m_szHandler, L"onEditProfile" ) == 0 ) {
				// mine's user card: wx.navigateTo to the profile page in the page's script - the
				// same way as a menu item ( roadmap step 6: the page whose popup needs the z-index )
				showPage( L"/pages/edit-profile/edit-profile", -1 );
				return;
			}
			// roadmap step 6's pages: their scripts answer a tap with a setData - a flag
			// flips, a popup opens or closes - and the page re-renders by itself. what the
			// page does next ( wx.login, a navigation, the account deletion ) is the host's own
			if ( wcscmp( pEvent->m_szHandler, L"toggleAgreement" ) == 0 ) {
				m_bAgreed = !m_bAgreed;   // index's agreement box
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
			if ( wcscmp( pEvent->m_szHandler, L"onTypeChange" ) == 0 ) {
				// parking's filter bar: the type tapped is the dataset's; the active one
				// reloads nothing, else the list becomes what the host has for the type
				// ( 0 = every item ) - setData, and the page re-renders by itself
				const int nType = _JsonNumber( pEvent->m_szDataset, L"type" );
				if ( nType < 0 || nType == m_nActiveType )
					return;
				hm_js_value answer;
				answer.SetObject();
				answer.ObjectSet( _T( "activeType" ) )->SetNumber( (double)nType );
				answer.ObjectSet( _T( "hasMore" ) )->SetBool( true );
				hm_js_value* pList = answer.ObjectSet( _T( "parkingList" ) );
				pList->SetArray();
				for ( size_t i = 0; i < m_sample.Size(); ++i ) {
					const hm_js_value* pItem = m_sample.Index( i );
					const hm_js_value* pItemType = ( pItem && nType != 0 ) ? pItem->Member( _T( "type" ) ) : NULL;
					if ( nType == 0 || ( pItemType && pItemType->ToNumber() == (double)nType ) )
						*pList->ArrayAppend() = *pItem;
				}
				hm_page_set_data( m_pRoot, hm_js_to_json( answer ).c_str() );
				m_nActiveType = nType;
				return;
			}
			// every other handler ( a card, a menu item, the publish button ... ): the
			// host's own navigation would go here - this demo only notes them
			TCHAR szNote[ 256 ];
			swprintf_s( szNote, 256, L"demo_wcmp: page event %ls -> %ls dataset %ls\n", pEvent->m_szType ? pEvent->m_szType : L"",
			            pEvent->m_szHandler, pEvent->m_szDataset );
			::OutputDebugString( szNote );
		} else if ( uEvent == HMSKIN_EVENT_PAGE_INPUT ) {
			const hm_page_input* pInput = ( const hm_page_input* )pParam1;
			if ( wcscmp( pInput->m_szType, L"focus" ) == 0 )
				_editOver( pInput );
			else if ( m_hWndEdit )
				::ShowWindow( m_hWndEdit, SW_HIDE );   // blur: the editor goes away
		}
	}

	hm_uiroot* m_pRoot;
	HWND m_hWndPage;
	HINSTANCE m_hInst;
	HWND m_hWndEdit;        // the editor over the focused <input>, NULL while none
	HBRUSH m_brBack;        // WM_CTLCOLOREDIT: the editor paints the page's colour under the input
	COLORREF m_clrBack;

private:
	// typing is the host's ( the engine only draws the input ): a borderless EDIT
	// over the focused <input>, moved to its rect, in its font over the colour the
	// page paints under it; what the user types goes back through
	// hm_page_input_text, Enter is hm_page_input_confirm - the page's bindinput /
	// bindconfirm follow
	void _editOver( const hm_page_input* pInput ) {
		if ( !m_hWndEdit ) {
			// multiline only for EM_SETRECT: the line sits in the middle of the box, where the page's own text sits
			m_hWndEdit = ::CreateWindowEx( 0, L"EDIT", L"", WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL, 0, 0, 0, 0, m_hWndPage, NULL, m_hInst, NULL );
			::SetWindowLongPtr( m_hWndEdit, GWLP_USERDATA, (LONG_PTR)this );
			m_pfnEditProc = (WNDPROC)::SetWindowLongPtr( m_hWndEdit, GWLP_WNDPROC, (LONG_PTR)_EditProc );
		}
		const int nPx = (int)( pInput->m_dFontSize * hm_layout_scale() + 0.5 );   // logical px -> device px
		if ( nPx != m_nFontPx ) {
			if ( m_hFont )
				::DeleteObject( m_hFont );
			m_hFont = ::CreateFontW( -nPx, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI" );
			m_nFontPx = nPx;
			::SendMessage( m_hWndEdit, WM_SETFONT, (WPARAM)m_hFont, FALSE );
		}
		if ( m_clrBack != pInput->m_clrBack ) {
			m_clrBack = pInput->m_clrBack;
			if ( m_brBack )
				::DeleteObject( m_brBack );
			m_brBack = ::CreateSolidBrush( m_clrBack );
		}
		::SendMessage( m_hWndEdit, EM_SETLIMITTEXT, (WPARAM)( pInput->m_nMaxLength < 0 ? 0 : pInput->m_nMaxLength ), 0 );
		::SetWindowText( m_hWndEdit, pInput->m_szValue );
		const int nW = pInput->m_rc.right - pInput->m_rc.left, nH = pInput->m_rc.bottom - pInput->m_rc.top;
		::SetWindowPos( m_hWndEdit, HWND_TOP, pInput->m_rc.left, pInput->m_rc.top, nW, nH, SWP_SHOWWINDOW );
		HDC hDC = ::GetDC( m_hWndEdit );
		HGDIOBJ hOld = ::SelectObject( hDC, m_hFont ? m_hFont : ::GetStockObject( DEFAULT_GUI_FONT ) );
		TEXTMETRIC tm;
		::GetTextMetrics( hDC, &tm );
		::SelectObject( hDC, hOld );
		::ReleaseDC( m_hWndEdit, hDC );
		RECT rcFmt = { 0, ( nH - tm.tmHeight ) / 2, nW, ( nH - tm.tmHeight ) / 2 + tm.tmHeight };
		::SendMessage( m_hWndEdit, EM_SETRECT, 0, (LPARAM)&rcFmt );
		::InvalidateRect( m_hWndEdit, NULL, TRUE );
		::SetFocus( m_hWndEdit );
	}
	static LRESULT CALLBACK _EditProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {
		page_host* pSelf = ( page_host* )::GetWindowLongPtr( hWnd, GWLP_USERDATA );
		if ( !pSelf )
			return ::DefWindowProc( hWnd, uMsg, wParam, lParam );
		if ( uMsg == WM_KEYDOWN && wParam == VK_RETURN ) {
			wchar_t sz[ 256 ];
			::GetWindowText( hWnd, sz, 256 );
			hm_page_input_confirm( pSelf->m_pRoot, sz );
			return 0;
		}
		if ( uMsg == WM_CHAR && wParam == VK_RETURN )
			return 0;   // handled above: no beep
		LRESULT lRes = ::CallWindowProc( pSelf->m_pfnEditProc, hWnd, uMsg, wParam, lParam );
		if ( uMsg == WM_CHAR && wParam != VK_TAB ) {
			wchar_t sz[ 256 ];
			::GetWindowText( hWnd, sz, 256 );
			hm_page_input_text( pSelf->m_pRoot, sz );
		}
		return lRes;
	}
	WNDPROC m_pfnEditProc;
	HFONT m_hFont;
	int m_nFontPx;
	hm_js_value m_sample;   // the parking list the host holds
	int m_nActiveType;      // the filter the page shows now
	bool m_bAgreed;         // index's agreement box: the host's answer to toggleAgreement
};

static LRESULT CALLBACK _wndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {
	if ( uMsg == WM_CTLCOLOREDIT ) {   // the editor over the page's input paints the page's colour under it
		page_host* pHost = ( page_host* )::GetWindowLongPtr( hWnd, GWLP_USERDATA );
		if ( pHost && (HWND)lParam == pHost->m_hWndEdit && pHost->m_brBack ) {
			::SetBkColor( (HDC)wParam, pHost->m_clrBack );
			::SetTextColor( (HDC)wParam, RGB( 0x33, 0x33, 0x33 ) );
			return (LRESULT)pHost->m_brBack;
		}
	}
	if ( uMsg == WM_DESTROY ) {
		::PostQuitMessage( 0 );
		return 0;
	}
	return ::DefWindowProc( hWnd, uMsg, wParam, lParam );
}

int APIENTRY _tWinMain( HINSTANCE hInstance, HINSTANCE, LPTSTR lpCmdLine, int nCmdShow ) {
	::SetProcessDPIAware();
	// the command line is the layout scale. none = 1.5, the phone's pixel ratio: a 562 x 1000 window,
	// the size the README screenshots show - a 375 x 667 window ( scale 1 ) is a bit small on a
	// desktop; pass 1 for it, the tools\show_wcmp*.cmd launchers open that size. every length of
	// the page is a logical px, the engine scales it, so fonts and boxes follow
	double dblCmdScale = 1.5;
	if ( lpCmdLine && _stscanf_s( lpCmdLine, _T( "%lf" ), &dblCmdScale ) != 1 )
		dblCmdScale = 1.5;
	if ( dblCmdScale < 0.5 || dblCmdScale > 3.0 )
		dblCmdScale = 1.5;
	const int nDpi = (int)( 96.0 * dblCmdScale + 0.5 );
	static page_host host;   // outlives the session: the events reach it until the shutdown

	// 1. startup - the PROGRAM's app.json is the manifest; the entry page ( pages[0] )
	//    is built now. the dpi is 96 x the scale: every length of the page is logical px, the
	//    engine scales it; the id is the window the page skin binds to ( step 2 )
	hm_startup_param param( hInstance, &host, nDpi, s_uPageWndPropId );
	hm_uiroot* pRoot = NULL;
	if ( !hm_lib_startup( &param, s_strProgram.c_str(), &pRoot ) || !pRoot ) {
		::MessageBox( NULL, _T( "hm_lib_startup failed - wcmp\\app.json next to the exe?" ), _T( "demo_wcmp" ), MB_ICONERROR );
		return 1;
	}
	host.m_pRoot = pRoot;
	host.m_hInst = hInstance;
	// 3. the <wxs> helpers before any page that calls them renders ( "{{ utils.joinLocation( .. ) }}",
	//    a module the data does not hold: the engine asks the host's formatters by name )
	hm_page_set_formatter( pRoot, L"joinLocation", _join_location, NULL );
	hm_page_set_formatter( pRoot, L"formatDate", _format_date, NULL );
	// 3. the entry page's data and highlight before the window exists: its first frame
	//    has them ( the same call a tab bar's switchTab answers to )
	host.showPage( L"pages/parking/parking", 0 );

	// 2. the window - 375 x 667 logical ( a phone page ) at the engine's scale; the
	//    skin paints every pixel, so the class has no background brush
	WNDCLASS wc;
	::ZeroMemory( &wc, sizeof( wc ) );
	wc.lpfnWndProc = _wndProc;
	wc.hInstance = hInstance;
	wc.hCursor = ::LoadCursor( NULL, IDC_ARROW );
	wc.hbrBackground = NULL;
	wc.lpszClassName = _T( "hm_demo_wcmp_page" );
	::RegisterClass( &wc );
	const double dblScale = hm_layout_scale();
	RECT rc = { 0, 0, (LONG)( 375.0 * dblScale ), (LONG)( 667.0 * dblScale ) };
	::AdjustWindowRectEx( &rc, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, FALSE, 0 );
	HWND hWnd = ::CreateWindowEx( 0, _T( "hm_demo_wcmp_page" ), _T( "hmskin - mini-program skin" ),
	                              WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
	                              rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, hInstance, NULL );
	if ( !hWnd ) {
		hm_lib_shutdown( pRoot );
		return 1;
	}
	::SetWindowLongPtr( hWnd, GWLP_USERDATA, (LONG_PTR)&host );
	host.m_hWndPage = hWnd;
	hm_wndpropid_connect( pRoot, hWnd, s_uPageWndPropId );   // the page skin takes this window over
	hm_lib_warm_render( pRoot, hWnd );                        // the cold first paint offscreen: no flash when it shows
	::ShowWindow( hWnd, nCmdShow );
	::UpdateWindow( hWnd );

	// the message loop - the page's taps, scrolling and typing are the engine's; what
	// they mean comes back through the host's events ( step 4 )
	MSG msg;
	while ( ::GetMessage( &msg, NULL, 0, 0 ) > 0 ) {
		::TranslateMessage( &msg );
		::DispatchMessage( &msg );
	}
	// 5. shutdown
	hm_lib_shutdown( pRoot );
	return (int)msg.wParam;
}
