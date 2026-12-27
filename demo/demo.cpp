// demo.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "demo.h"
#include "hmskin_cpp.h"
#include "hmskin_event_listener_demo.h"
#include "win\hm_wndmsg_defs.h"
#include "win\hm_ui_defaults.h"
#include "win\wmp\hm_wmp_scrollbar.h"
#include "win\wmp\hm_wmp_checkbox.h"
#include "win\wmp\hm_wndmsgprocessor_i.h"
#include "win\wmp\hm_wmp_display.h"
#include "win\frame\hm_uiroot.h"
#include "win\frame\hm_debug_utils.h"
#include <vector>
#include <exception>
#include <stdio.h>
#include <gdiplus.h>
#pragma comment( lib, "gdiplus.lib" )

//////////////////////////////////////////////////////////
#define MAINWND_WNDPROPID (258)
#define WIN2_WNDPROPID    (300)
#define WIN2_KEELOBJ_BTN  (60)
#define KEELOBJID_MAINBKGND (1)
#define KEELOBJID_OWNDRAWBTN (3)
#define KEELOBJID_MAINTAB (4)
#define WMPID_MAINBKGND (1)
#define WMPID_MAINBKGND_LAYOUT (2)
#define WMPID_MAINBKGND_DRAWTRIGGER (3)
#define WMPID_OWNDRAWBTN (4)
#define WMPID_MAINTAB (6)
#define WMPID_MAINTAB_LAYOUT (7)
#define WMPID_MAINTAB_DRAWTRIGGER (8)
#define RAWID_RESBMP_BTN_NOR (1)
#define RAWID_RESBMP_BTN_HOV (2)
#define RAWID_RESBMP_BTN_PRE (3)
#define RAWID_RESBMP_TABBTNS (4)
#define KEELOBJID_EVENTLOG (18)
#define WMPID_EVENTLOG (35)

//hm_rawres_pic_factory::obj_id_type RAWID_RESBMP_BTN_PRE;
bool createUI( HWND hWndParent );
void AppendEventLog( const TCHAR* szLine );
void SwitchChapter( unsigned int uChapterIndex );
hmskin_event_listener_demo g_HMSkinEventListener;
hm_uiroot* g_pHMRoot = NULL;
//////////////////////////////////////////////////////////
#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;								// current instance
TCHAR szTitle[MAX_LOADSTRING];					// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];			// the main window class name
HWND g_hWnd;
HWND g_hWnd2 = NULL;                      // second skin window ( WP2 )
volatile LONG g_nWin2Cmd = 0;             // agent win2 op: 0 open / 1 close / 2 toggle
HWND g_hBtnTest1 = NULL;
// "--dump-tree <path>" mode: dump the keelobj tree after the first frame
// settles and exit ( empty = interactive mode, no dump ).
TCHAR g_szDumpTreePath[ MAX_PATH ] = _T("");
TCHAR g_szAgentDumpPath[ MAX_PATH ] = _T("");   // WM_APP+3 target, set by the agent thread
TCHAR g_szAgentEvtText[ 1024 ];                 // WM_APP+4 fills, agent thread reads
volatile LONG g_nAgentEvtReady = 0;

// ---- tab chapters ( sec.1..sec.4 ) : keelobj groups switched by visibility ----
static const unsigned int arrChapterGroups[4][17] = {
	{ 3, 19, 10, 11, 29, 30, 31, 32, 33, 34, 35, 36, 48, 49, 50, 51, 0 },	// sec.1 basics (+ native-adoption button + 8-state checkbox grid)
	{ 21, 22, 23, 24, 25, 26, 52, 53, 0, 0, 0, 0, 0, 0, 0, 0, 0 },	// sec.2 text & data ( type-scale specimens + PRG progress )
	{ 27, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 0, 0, 0, 0, 0, 0 },	// sec.3 menus ( popup card + live button )
	{ 2, 28, 47, 72, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },	// sec.4 scrolling & containers ( viewport + rows + scrollbar )
};

// image\msg_screenshot.png next to the exe, resolved once: the working
// directory belongs to the launcher ( shortcut, scheduled task ), not to us.
static const TCHAR* DemoImagePath() {
	static TCHAR s_szPath[ MAX_PATH ] = _T("");
	if ( !s_szPath[ 0 ] ) {
		TCHAR szExe[ MAX_PATH ];
		if ( ::GetModuleFileName( NULL, szExe, MAX_PATH ) ) {
			TCHAR* posSlash = _tcsrchr( szExe, _T('\\') );
			if ( posSlash ) {
				*( posSlash + 1 ) = _T('\0');
				_tcscat_s( szExe, MAX_PATH, _T("image\\msg_screenshot.png") );
				_tcscpy_s( s_szPath, szExe );
			}
		}
	}
	return s_szPath;
}

void SwitchChapter( unsigned int uChapterIndex ) {
	if ( !g_pHMRoot || uChapterIndex >= 4 )
		return;
	for ( int nChapter = 0; nChapter < 4; ++nChapter ) {
		BOOL bVisible = ( nChapter == (int)uChapterIndex );
		for ( unsigned int i = 0; i < ( sizeof( arrChapterGroups[ 0 ] ) / sizeof( arrChapterGroups[ 0 ][ 0 ] ) ); ++i ) {
			unsigned int idKeelObj = arrChapterGroups[ nChapter ][ i ];
			if ( !idKeelObj )
				break;
			hm_keelobj_set_visible( g_pHMRoot, idKeelObj, bVisible );
		}
	}
	// the native-adoption button ( sec.1 contrast specimen ) follows chapter visibility.
	if ( g_hBtnTest1 )
		::ShowWindow( g_hBtnTest1, ( uChapterIndex == 0 ) ? SW_SHOW : SW_HIDE );
	// sec.4 = MsgOutEditor specimen: script a conversation on first entry,
	// then a slow drip demonstrates stick-to-bottom ( at bottom ) vs
	// do-not-disturb ( scrolled up ).
	if ( uChapterIndex == 3 ) {
		hm_msgout_clear( g_pHMRoot, 2, 88 );
		hm_msgout_append_text( g_pHMRoot, 2, 88, 2, _T("12:00 — conversation started") );
		for ( int i = 1; i <= 8; ++i ) {
			hm_msgout_append_text( g_pHMRoot, 2, 88, ( i % 2 ) ? 0 : 1,
				( i % 2 ) ? _T("Got it, let me take a look and get back to you.")
				          : _T("Sure - this one runs longer to demo the bubble wrapping: past 80% "
					           "of the max width the text folds at word boundaries and the "
					           "bubble height grows to fit.") );
		}
		hm_msgout_append_text( g_pHMRoot, 2, 88, 2, _T("12:05") );
		// the refill auto-scrolled to the bottom ( stick-to-bottom ); this
		// chapter's first frame should open at the TOP with a thumb that is
		// actually draggable - the 8 messages overflow the viewport, so the
		// range is real and the bar responds from the first interaction.
		hm_msgout_set_scroll_top( g_pHMRoot, 2, 88, 0 );
		SetTimer( g_hWnd, 2, 6000, NULL );
	} else {
		KillTimer( g_hWnd, 2 );
	}
	hm_util_invlog( _T("chapter"), NULL );
	::InvalidateRect( g_hWnd, NULL, FALSE );
}

// sec.3 : open the skinned popup menu for root menu item uRootItemIndex.
// creates a borderless popup window, connects it to the skin ( prop id 21 ->
// MsgSink 12 / keelobj K46 / hm_wmp_popupmenu ), then HMWM_BINDMENU binds the
// submenu HMENU - the WMP resizes the window to fit and draws the items.
void OpenSkinPopupMenu( unsigned int uRootItemIndex ) {
	// sec.3 menu-bar items: resolve the submenu and let the ENGINE popup take
	// over ( window/skin slot/command delivery are all engine-side now ).
	HMENU hRootMenu = ::GetMenu( g_hWnd );
	HMENU hSubMenu = ::GetSubMenu( hRootMenu, (int)uRootItemIndex );
	if ( !hSubMenu )
		return;
	RECT rcWnd;
	::GetWindowRect( g_hWnd, &rcWnd );
	hm_lib_popupmenu_show( g_pHMRoot, hSubMenu,
		rcWnd.left + hm_layout_scale_px( 20 + 5 + (int)uRootItemIndex * 60 ),
		rcWnd.top + hm_layout_scale_px( 80 ), g_hWnd );
}

// ---- second skin window ( WP2 ): PropId 300, K59 root + K60 button + K61
// label in the manifest. close = explicit disconnect + destroy ( the
// rolled-back NCDESTROY auto-clean means manual disconnect is the contract ).
// own window class: sharing the main class ran the main WndProc here too -
// WM_DESTROY re-destroyed win2 from its own teardown ( recursive, 31 deep )
// and posted WM_QUIT when win2 alone was closed.
static const TCHAR szWindowClass2[] = _T("HmskinGallerySecondWnd");
static LRESULT CALLBACK Wnd2Proc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	switch ( message )
	{
	case WM_RBUTTONDOWN: {
		// win2 popup specimen: the engine popup served from the second window
		POINT ptCursor;
		MENUITEMINFO menuInfo;
		HMENU hPopMenu;
		::GetCursorPos( &ptCursor );
		hPopMenu = ::CreatePopupMenu();
		memset( &menuInfo, 0, sizeof( MENUITEMINFO ) );
		menuInfo.cbSize = sizeof( MENUITEMINFO );
		menuInfo.fMask = MIIM_STRING | MIIM_ID;
		menuInfo.fType = MFT_STRING;
		menuInfo.dwTypeData = _T("win2 sub menu");
		menuInfo.wID = 209;
		::InsertMenuItem( hPopMenu, 0, TRUE, &menuInfo );
		hm_lib_popupmenu_show( g_pHMRoot, hPopMenu,
			ptCursor.x, ptCursor.y, g_hWnd2 );
		break;
	}
	case WM_COMMAND:
		if ( LOWORD( wParam ) == 209 )
			AppendEventLog( _T("WIN2-MENU 209 via WM_COMMAND") );
		break;
	case WM_CLOSE:
		::DestroyWindow( hWnd );
		break;
	case WM_ERASEBKGND:
		// the win2 skin paints the whole client - skip the class-brush flash
		return 1;
	case WM_DESTROY:
		// single death path: unbind the skin, drop the global
		hm_wndpropid_disconnect( g_pHMRoot, g_hWnd2, WIN2_WNDPROPID );
		g_hWnd2 = NULL;
		break;
	default:
		return ::DefWindowProc( hWnd, message, wParam, lParam );
	}
	return 0;
}

void Win2Open() {
	if ( g_hWnd2 && ::IsWindow( g_hWnd2 ) ) {
		::SetForegroundWindow( g_hWnd2 );
		return;
	}
	// frameless specimen ( user ruling 2026-11-01 ): born WITHOUT any
	// non-client area - WS_POPUP draws no frame, WS_SYSMENU keeps Alt+F4.
	// popups ignore CW_USEDEFAULT, so position relative to the main window.
	RECT rcMain;
	::GetWindowRect( g_hWnd, &rcMain );
	g_hWnd2 = ::CreateWindow( szWindowClass2, _T("hmskin Gallery - second window"),
		WS_POPUP | WS_SYSMENU,
		rcMain.left + hm_layout_scale_px( 60 ), rcMain.top + hm_layout_scale_px( 180 ),
		hm_layout_scale_px( 560 ), hm_layout_scale_px( 480 ),
		g_hWnd, NULL, NULL, NULL );
	if ( !g_hWnd2 )
		return;
	hm_wndpropid_connect( g_pHMRoot, g_hWnd2, WIN2_WNDPROPID );
	::ShowWindow( g_hWnd2, SW_SHOW );
	::UpdateWindow( g_hWnd2 );
}

void Win2Close() {
	if ( g_hWnd2 && ::IsWindow( g_hWnd2 ) )
		::DestroyWindow( g_hWnd2 );   // WM_DESTROY does the disconnect
}

// event log ( EVT-08 ) : prepend newest line, keep last 12, refresh the text WMP.
void AppendEventLog( const TCHAR* szLine ) {
	static std::vector< std::basic_string<TCHAR> > arrLines;
	static unsigned int uSeq = 0;
	if ( !g_pHMRoot || !szLine )
		return;
	TCHAR szPrefixed[ 80 ];
	_stprintf_s( szPrefixed, 80, _T("%03d  %s"), ++uSeq, szLine );
	arrLines.insert( arrLines.begin(), std::basic_string<TCHAR>( szPrefixed ) );
	if ( arrLines.size() > 12 )
		arrLines.resize( 12 );
	std::basic_string<TCHAR> strAll;
	for ( size_t i = 0; i < arrLines.size(); ++i ) {
		if ( i ) strAll += _T("\n");
		strAll += arrLines[i];
	}
	TCHAR szBuf[ 1024 ];
	_tcsncpy_s( szBuf, 1024, strAll.c_str(), _TRUNCATE );
	hm_wmp_set_text( g_pHMRoot, KEELOBJID_EVENTLOG, WMPID_EVENTLOG, szBuf );
	// invalidate ONLY the event log panel: scrollbar dragging logs one event
	// per mousemove, and a full-window invalidate here made every control
	// repaint on each of those ( set_text resolves K18 by id ).
	RECT rcEvtLog;
	if ( hm_keelobj_get_layout_rect( g_pHMRoot, KEELOBJID_EVENTLOG, &rcEvtLog ) ) {
		hm_util_invlog( _T("evtlog"), &rcEvtLog );
		::InvalidateRect( g_hWnd, &rcEvtLog, FALSE );
	}
}



// ============================================================
// AI-agent service thread ( v4 architecture, see tools/hmskin_mcp.py ):
// the ENGINE stays network-free - it only offers hmsh_* interfaces; the
// DEMO, as the host application, serves them over a local TCP endpoint
// ( 127.0.0.1:9321, one JSON request line in -> one JSON response line
// out ). the mac-side shell reaches it through an ssh -L tunnel, which
// sidesteps every logon-session / window-station wall.
// ops: ping | live | click <x,y> | drag <x1,y1,x2,y2> | realdrag <...> |
//       msgoutclear | resize <w,h> | shot | shotscreen | rclick | ncclick |
//       wheel <x,y,delta> | dump <path> | quit
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdarg.h>
#pragma comment( lib, "ws2_32.lib" )

#define HMSH_AGENT_PORT 9321

static void hmsh_agent_reply( SOCKET s, bool bOk, const char* szFmt, ... ) {
	// the wire protocol is pure ascii on purpose
	char szBody[ 512 ];
	va_list args;
	va_start( args, szFmt );
	vsprintf_s( szBody, 512, szFmt, args );
	va_end( args );
	char szLine[ 700 ];
	sprintf_s( szLine, 700, "{\"ok\": %s, \"data\": \"%s\"}\n", bOk ? "true" : "false", szBody );
	send( s, szLine, (int)strlen( szLine ), 0 );
}

static DWORD WINAPI hmsh_agent_thread( LPVOID ) {
	WSADATA wsa;
	if ( WSAStartup( MAKEWORD( 2, 2 ), &wsa ) != 0 )
		return 1;
	SOCKET sListen = socket( AF_INET, SOCK_STREAM, IPPROTO_TCP );
	if ( sListen == INVALID_SOCKET )
		return 1;
	sockaddr_in addr = { 0 };
	addr.sin_family = AF_INET;
	addr.sin_port = htons( HMSH_AGENT_PORT );
	InetPtonA( AF_INET, "127.0.0.1", &addr.sin_addr );
	if ( bind( sListen, ( sockaddr* )&addr, sizeof( addr ) ) != 0 || listen( sListen, 4 ) != 0 ) {
		closesocket( sListen );
		return 1;
	}
	for ( ; ; ) {
		SOCKET s = accept( sListen, NULL, NULL );
		if ( s == INVALID_SOCKET )
			continue;
		char szReq[ 1024 ] = { 0 };
		int n = recv( s, szReq, sizeof( szReq ) - 1, 0 );
		if ( n <= 0 ) { closesocket( s ); continue; }
		// parse: "op arg1 arg2" ( space separated, deliberately dumb )
		char szOp[ 32 ] = { 0 }, szA1[ MAX_PATH ] = { 0 };
		sscanf_s( szReq, "%31s %511s", szOp, (unsigned)sizeof( szOp ), szA1, (unsigned)sizeof( szA1 ) );
		if ( 0 == strcmp( szOp, "ping" ) ) {
			hmsh_agent_reply( s, true, "pong" );
		} else if ( 0 == strcmp( szOp, "quit" ) ) {
			hmsh_agent_reply( s, true, "bye" );
			closesocket( s );
			closesocket( sListen );
			::PostMessage( g_hWnd, WM_CLOSE, 0, 0 );
			return 0;
		} else if ( 0 == strcmp( szOp, "dump" ) ) {
			// narrow -> TCHAR into the global, then let the UI thread do the
			// walk ( WM_APP+3 ) - tree reads stay on the window thread
			size_t nConv = 0;
			mbstowcs_s( &nConv, g_szAgentDumpPath, MAX_PATH, szA1, _TRUNCATE );
			if ( g_szAgentDumpPath[ 0 ] ) {
				::PostMessage( g_hWnd, WM_APP + 3, 0, 0 );
				hmsh_agent_reply( s, true, "dumping" );
			} else {
				hmsh_agent_reply( s, false, "dump needs a path" );
			}
		} else if ( 0 == strcmp( szOp, "live" ) ) {
			::PostMessage( g_hWnd, WM_APP + 1, 0, 0 );   // async: poll the file
			hmsh_agent_reply( s, true, "hmskin_tree.live.json" );
		} else if ( 0 == strcmp( szOp, "shot" ) ) {
			::PostMessage( g_hWnd, WM_APP + 2, 0, 0 );
			hmsh_agent_reply( s, true, "_mcp_shot.png" );
		} else if ( 0 == strcmp( szOp, "shotscreen" ) ) {
			// desktop capture ( WM_APP+5 ): PrintWindow can serve a stale
			// redirection-surface frame after interaction direct draws -
			// the composed desktop cannot lie. e2e pixel diffs use this.
			::PostMessage( g_hWnd, WM_APP + 5, 0, 0 );
			hmsh_agent_reply( s, true, "_mcp_shot2.png" );
		} else if ( 0 == strcmp( szOp, "raise" ) ) {
			// topmost-toggle trick: reliably lifts the window above whatever
			// covers it ( e.g. the console running the tests ) without
			// needing foreground-activation rights
			::SetWindowPos( g_hWnd, HWND_TOPMOST, 0, 0, 0, 0,
			                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
			::SetWindowPos( g_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0,
			                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
			hmsh_agent_reply( s, true, "raised" );
		} else if ( 0 == strcmp( szOp, "lower" ) ) {
			// e2e epilogue: give the borrowed Z-order slot back ( sink below
			// the windows that covered the demo before the test raised it )
			::SetWindowPos( g_hWnd, HWND_BOTTOM, 0, 0, 0, 0,
			                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
			hmsh_agent_reply( s, true, "lowered" );
		} else if ( 0 == strcmp( szOp, "click" ) ) {
			// szA1 = "x,y" in CLIENT coords; posted from our own thread the
			// messages queue like real input
			int x = 0, y = 0;
			char szX[ 64 ] = { 0 };
			if ( sscanf_s( szA1, "%63[^,],%d", szX, (unsigned)sizeof( szX ), &y ) == 2 ) {
				x = atoi( szX );
				LPARAM lp = x | ( y << 16 );
				::PostMessage( g_hWnd, WM_LBUTTONDOWN, MK_LBUTTON, lp );
				Sleep( 60 );
				::PostMessage( g_hWnd, WM_LBUTTONUP, 0, lp );
				hmsh_agent_reply( s, true, "clicked %d,%d", x, y );
			} else {
				hmsh_agent_reply( s, false, "bad click args" );
			}
		} else if ( 0 == strcmp( szOp, "resize" ) ) {
			// szA1 = "w,h" in LOGICAL px ( scaled like the window's own size ) -
			// the layout tests resize the window to check the panel anchors.
			int w = 0, h = 0;
			if ( sscanf_s( szA1, "%d,%d", &w, &h ) == 2 && w > 0 && h > 0 ) {
				::SetWindowPos( g_hWnd, NULL, 0, 0,
					hm_layout_scale_px( w ), hm_layout_scale_px( h ),
					SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
				hmsh_agent_reply( s, true, "resized %dx%d", w, h );
			} else {
				hmsh_agent_reply( s, false, "bad resize args" );
			}
		} else if ( 0 == strcmp( szOp, "msgoutclear" ) ) {
			// sec.4 test hook: empty the list so the empty-range scrollbar
			// ( no thumb, no drag ) can be inspected without a rebuild.
			hm_msgout_clear( g_pHMRoot, 2, 88 );
			::KillTimer( g_hWnd, 2 );   // no drip while the empty bar is inspected
			hmsh_agent_reply( s, true, "msgout cleared" );
		} else if ( 0 == strcmp( szOp, "drag" ) ) {
			// szA1 = "x1,y1,x2,y2" in CLIENT coords: a posted press, eight
			// interpolated moves, a release - enough to exercise a scrollbar
			// thumb or a drag-select without a real mouse.
			int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
			if ( sscanf_s( szA1, "%d,%d,%d,%d", &x1, &y1, &x2, &y2 ) == 4 ) {
				::PostMessage( g_hWnd, WM_LBUTTONDOWN, MK_LBUTTON, x1 | ( y1 << 16 ) );
				Sleep( 60 );
				for ( int i = 1; i <= 8; ++i ) {
					int x = x1 + ( x2 - x1 ) * i / 8;
					int y = y1 + ( y2 - y1 ) * i / 8;
					::PostMessage( g_hWnd, WM_MOUSEMOVE, MK_LBUTTON, x | ( y << 16 ) );
					Sleep( 25 );
				}
				::PostMessage( g_hWnd, WM_LBUTTONUP, 0, x2 | ( y2 << 16 ) );
				hmsh_agent_reply( s, true, "dragged %d,%d -> %d,%d", x1, y1, x2, y2 );
			} else {
				hmsh_agent_reply( s, false, "bad drag args" );
			}
		} else if ( 0 == strcmp( szOp, "realdrag" ) ) {
			// szA1 = "x1,y1,x2,y2" in CLIENT coords; REAL input ( SetCursorPos +
			// SendInput ) so capture / hit-testing see the actual pointer.
			int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
			if ( sscanf_s( szA1, "%d,%d,%d,%d", &x1, &y1, &x2, &y2 ) == 4 ) {
				POINT pt = { x1, y1 };
				::ClientToScreen( g_hWnd, &pt );
				::SetCursorPos( pt.x, pt.y );
				Sleep( 80 );
				INPUT inp = { 0 };
				inp.type = INPUT_MOUSE;
				inp.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
				::SendInput( 1, &inp, sizeof( INPUT ) );
				Sleep( 60 );
				for ( int i = 1; i <= 10; ++i ) {
					int x = x1 + ( x2 - x1 ) * i / 10;
					int y = y1 + ( y2 - y1 ) * i / 10;
					POINT p2 = { x, y };
					::ClientToScreen( g_hWnd, &p2 );
					::SetCursorPos( p2.x, p2.y );
					Sleep( 25 );
				}
				inp.mi.dwFlags = MOUSEEVENTF_LEFTUP;
				::SendInput( 1, &inp, sizeof( INPUT ) );
				hmsh_agent_reply( s, true, "realdragged %d,%d -> %d,%d", x1, y1, x2, y2 );
			} else {
				hmsh_agent_reply( s, false, "bad realdrag args" );
			}
		} else if ( 0 == strcmp( szOp, "rclick" ) ) {
			// real-input RIGHT click at MAIN-client coords ( e2e win2 popup
			// specimen: the cursor really sits there, so GetCursorPos-based
			// popup placement in Wnd2Proc is deterministic )
			int x = 0, y = 0;
			char szX[ 64 ] = { 0 };
			if ( sscanf_s( szA1, "%63[^,],%d", szX, (unsigned)sizeof( szX ), &y ) == 2 ) {
				x = atoi( szX );
				POINT pt = { x, y };
				::ClientToScreen( g_hWnd, &pt );
				::SetCursorPos( pt.x, pt.y );
				Sleep( 80 );
				INPUT inp[ 2 ] = { 0 };
				inp[ 0 ].type = INPUT_MOUSE;
				inp[ 0 ].mi.dwFlags = MOUSEEVENTF_RIGHTDOWN;
				inp[ 1 ].type = INPUT_MOUSE;
				inp[ 1 ].mi.dwFlags = MOUSEEVENTF_RIGHTUP;
				::SendInput( 2, inp, sizeof( INPUT ) );
				hmsh_agent_reply( s, true, "rclicked %d,%d", x, y );
			} else {
				hmsh_agent_reply( s, false, "bad rclick args" );
			}
		} else if ( 0 == strcmp( szOp, "wheel" ) ) {
			// szA1 = "x,y,delta" in CLIENT coords ( delta in wheel notches,
			// e.g. -3 for three steps down ) - same synthetic-post pattern
			// as click; WM_MOUSEWHEEL carries the point in SCREEN coords,
			// so translate before posting
			int x = 0, y = 0, nDelta = 0;
			char szX[ 64 ] = { 0 };
			if ( sscanf_s( szA1, "%63[^,],%d,%d", szX, (unsigned)sizeof( szX ), &y, &nDelta ) == 3 ) {
				x = atoi( szX );
				POINT pt = { x, y };
				::ClientToScreen( g_hWnd, &pt );
				LPARAM lp = pt.x | ( pt.y << 16 );
				WPARAM wp = MAKEWPARAM( 0, (SHORT)( nDelta * WHEEL_DELTA ) );
				::PostMessage( g_hWnd, WM_MOUSEWHEEL, wp, lp );
				hmsh_agent_reply( s, true, "wheel %d,%d delta %d", x, y, nDelta );
			} else {
				hmsh_agent_reply( s, false, "bad wheel args" );
			}
		} else if ( 0 == strcmp( szOp, "ncclick" ) ) {
			// NC areas route through the real-input hook chain ( WH_MOUSE ),
			// not the subclass path - posted NC messages never reach the
			// rootmenu. so: real input. szA1 = "x,y" in CLIENT coords.
			int x = 0, y = 0;
			char szX[ 64 ] = { 0 };
			if ( sscanf_s( szA1, "%63[^,],%d", szX, (unsigned)sizeof( szX ), &y ) == 2 ) {
				x = atoi( szX );
				POINT pt = { x, y };
				::ClientToScreen( g_hWnd, &pt );
				::SetCursorPos( pt.x, pt.y );
				Sleep( 80 );
				INPUT inp[ 2 ] = { 0 };
				inp[ 0 ].type = INPUT_MOUSE;
				inp[ 0 ].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
				inp[ 1 ].type = INPUT_MOUSE;
				inp[ 1 ].mi.dwFlags = MOUSEEVENTF_LEFTUP;
				::SendInput( 2, inp, sizeof( INPUT ) );
				hmsh_agent_reply( s, true, "ncclicked %d,%d", x, y );
			} else {
				hmsh_agent_reply( s, false, "bad ncclick args" );
			}
		} else if ( 0 == strcmp( szOp, "evtlog" ) ) {
			// UI-thread snapshot of the EVT log text ( WM_APP+4 ), utf-8 wire.
			// the protocol is ONE json line: raw newlines inside the text
			// would break json parsing - emit backslash-n two-char escapes
			::InterlockedExchange( &g_nAgentEvtReady, 0 );
			g_szAgentEvtText[ 0 ] = _T('\0');
			::PostMessage( g_hWnd, WM_APP + 4, 0, 0 );
			for ( int nWait = 0; nWait < 50 && !g_nAgentEvtReady; ++nWait )
				Sleep( 20 );
			char szUtf8[ 3072 ] = { 0 };
			WideCharToMultiByte( CP_UTF8, 0, g_szAgentEvtText, -1, szUtf8, sizeof( szUtf8 ), NULL, NULL );
			char szEsc[ 6144 ] = { 0 };
			size_t nOut = 0;
			for ( size_t i = 0; szUtf8[ i ] && nOut < sizeof( szEsc ) - 2; ++i ) {
				if ( szUtf8[ i ] == '\n' ) {
					szEsc[ nOut++ ] = '\\';
					szEsc[ nOut++ ] = 'n';
				} else if ( szUtf8[ i ] != '\r' ) {
					szEsc[ nOut++ ] = szUtf8[ i ];
				}
			}
			hmsh_agent_reply( s, true, "%s", szEsc );
		} else if ( 0 == strcmp( szOp, "win2" ) ) {
			// szA1 = open|close|toggle; window work happens on the UI thread
			if ( 0 == strcmp( szA1, "open" ) )
				g_nWin2Cmd = 0;
			else if ( 0 == strcmp( szA1, "close" ) )
				g_nWin2Cmd = 1;
			else if ( 0 == strcmp( szA1, "toggle" ) )
				g_nWin2Cmd = 2;
			else {
				hmsh_agent_reply( s, false, "bad win2 args" );
				closesocket( s );
				continue;
			}
			::PostMessage( g_hWnd, WM_APP + 6, 0, 0 );
			hmsh_agent_reply( s, true, "win2 %s", szA1 );
		} else {
			hmsh_agent_reply( s, false, "unknown op" );
		}
		closesocket( s );
	}
}

static void hmsh_agent_start() {
	CreateThread( NULL, 0, hmsh_agent_thread, NULL, 0, NULL );
}

// Forward declarations of functions included in this code module:
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY _tWinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPTSTR    lpCmdLine,
                     int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);

	// DPI ( M1-1 ): declare awareness so DWM stops bitmap-stretching the
	// window on scaled displays; the skin lays out in physical pixels via
	// hm_startup_param::m_uDpi ( manifests stay 96dpi-authored ).
	// resolved dynamically: the header declarations are NTDDI-gated and
	// host apps may target older toolsets/SDKs.
	UINT uDpi = 96;
	{
		typedef BOOL (WINAPI *FN_SetDpiAwarenessCtx)( void* );
		typedef UINT (WINAPI *FN_GetDpiForSystem)( void );
		HMODULE hUser32 = ::GetModuleHandle( _T("user32.dll") );
		if ( hUser32 ) {
			FN_SetDpiAwarenessCtx pfnSetCtx = (FN_SetDpiAwarenessCtx)::GetProcAddress( hUser32, "SetProcessDpiAwarenessContext" );
			FN_GetDpiForSystem pfnGetDpi = (FN_GetDpiForSystem)::GetProcAddress( hUser32, "GetDpiForSystem" );
			if ( pfnSetCtx )
				pfnSetCtx( (void*)(INT_PTR)-4 );   // DPI_AWARENESS_CONTEXT_SYSTEM_AWARE
			if ( pfnGetDpi ) {
				UINT uDpiSys = pfnGetDpi();
				if ( uDpiSys )
					uDpi = uDpiSys;
			}
		}
	}
	MSG msg;
	HACCEL hAccelTable;
	hm_startup_param paramHMStartup( hInstance, &g_HMSkinEventListener, uDpi );
	TCHAR szCurModulePath[ MAX_PATH +1 ];
	DWORD dwRet;
	TCHAR* posT;
	std::basic_string< TCHAR > strModuleDirPath;
	std::basic_string< TCHAR > strUIManifest;

	dwRet = ::GetModuleFileName( NULL, szCurModulePath, MAX_PATH );
	if ( dwRet == 0 )
		return FALSE;
	posT = _tcsrchr( szCurModulePath, _T('\\') );
	posT+=1;
	*posT = _T('\0');
	strModuleDirPath = szCurModulePath;
	strUIManifest = strModuleDirPath + _T("demo.hm.manifest");

	//start up hm lib
	hm_lib_startup( &paramHMStartup, strUIManifest.c_str(), &g_pHMRoot );

#ifdef _DEBUG
	// debug dogfood: the single manifest stays Gdiplus ( portable default ),
	// debug builds flip the whole skin to D2D at runtime so the hybrid
	// backend gets daily use. --drawtool below still overrides both.
	// ON HOLD: hm_wmp_msgout's measure path ( calcRect with a NULL DC )
	// spins forever under D2D - the Debug demo stays Gdiplus until that is
	// fixed; --drawtool D2D still exercises the backend knowingly.
	//hm_set_drawtool_all( g_pHMRoot, HM_DRAWTOL_D2D );
#endif

	// "--drawtool D2D|Gdiplus|Gdi" - runtime backend override for A/B perf
	// runs ( tools/smoke_test.py --perf ). swaps the draw tool of every
	// display WMP after the manifest loaded; resource refcounts of both
	// backends are forwarding-compatible so no reload is needed.
	{
		const TCHAR* posArg = _tcsstr( lpCmdLine, _T("--drawtool") );
		if ( posArg && g_pHMRoot ) {
			posArg += _tcslen( _T("--drawtool") );
			while ( *posArg == _T(' ') )
				posArg++;
			int eTool = -1;
			if ( 0 == _tcsnicmp( posArg, _T("D2D"), 3 ) )
				eTool = HM_DRAWTOL_D2D;
			else if ( 0 == _tcsnicmp( posArg, _T("Gdiplus"), 7 ) )
				eTool = HM_DRAWTOL_GDIPLUS;
			else if ( 0 == _tcsnicmp( posArg, _T("Gdi"), 3 ) )
				eTool = HM_DRAWTOL_GDI;
			if ( eTool >= 0 )
				hm_set_drawtool_all( g_pHMRoot, eTool );
		}
	}

	// "--dump-tree <path>" - AI-agent tree-dump mode ( smoke --tree / hmskin_mcp ):
	// dump the keelobj tree after the first frame and exit. the same mode can
	// also be requested WITHOUT command-line args through a convention file
	// ( exe-dir "_dump_req", first line = output path ) - the shell launches
	// demo via explorer.exe which cannot pass arguments.
	{
		const TCHAR* posDump = _tcsstr( lpCmdLine, _T("--dump-tree") );
		if ( posDump ) {
			posDump += _tcslen( _T("--dump-tree") );
			while ( *posDump == _T(' ') || *posDump == _T('\"') )
				posDump++;
			int i = 0;
			while ( posDump[ i ] && posDump[ i ] != _T(' ') && posDump[ i ] != _T('\"') && i < MAX_PATH - 1 ) {
				g_szDumpTreePath[ i ] = posDump[ i ];
				i++;
			}
			g_szDumpTreePath[ i ] = _T('\0');
		}
		if ( !g_szDumpTreePath[ 0 ] ) {
			// convention-file variant: exe-dir "_dump_req" ( first line =
			// output path ), consumed and deleted. lets the explorer.exe
			// launch path request a dump ( explorer cannot pass args ).
			TCHAR szReq[ MAX_PATH + 32 ];
			if ( ::GetModuleFileName( NULL, szReq, MAX_PATH ) ) {
				TCHAR* posSlash = _tcsrchr( szReq, _T('\\') );
				if ( posSlash ) {
					*( posSlash + 1 ) = _T('\0');
					_tcscat_s( szReq, MAX_PATH + 32, _T("_dump_req") );
					FILE* fpReq = _tfopen( szReq, _T("r") );
					if ( fpReq ) {
						TCHAR szLine[ MAX_PATH ];
						if ( _fgetts( szLine, MAX_PATH, fpReq ) ) {
							TCHAR* posNl = _tcschr( szLine, _T('\n') );
							if ( posNl ) *posNl = _T('\0');
							TCHAR* posNl2 = _tcschr( szLine, _T('\r') );
							if ( posNl2 ) *posNl2 = _T('\0');
							if ( szLine[ 0 ] )
								_tcsncpy_s( g_szDumpTreePath, MAX_PATH, szLine, _TRUNCATE );
						}
						fclose( fpReq );
						::DeleteFile( szReq );
					}
				}
			}
		}
	}

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_DEMO, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow))
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_DEMO));

	// engine throws ( e.g. refcount underflow ) escaping a WndProc would hit
	// std::terminate with a bare "abort()" dialog. catch them at the pump and
	// show the reason instead - much easier to diagnose.
	try {
	// Main message loop:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	}
	catch ( const std::exception& e ) {
		::MessageBoxA( NULL, e.what(), "demo: uncaught engine exception", MB_ICONERROR );
	}
	catch ( ... ) {
		::MessageBox( NULL, _T("unknown exception"), _T("demo: uncaught engine exception"), MB_ICONERROR );
	}

	//
 	hm_lib_shutdown( g_pHMRoot );

	return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
//  COMMENTS:
//
//    This function and its usage are only necessary if you want this code
//    to be compatible with Win32 systems prior to the 'RegisterClassEx'
//    function that was added to Windows 95. It is important to call this function
//    so that the application will get 'well formed' small icons associated
//    with it.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, MAKEINTRESOURCE(IDI_DEMO));
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	// engine fallback bg ( DESIGN.md bg token ): the first visible frame of
	// a freshly shown window fills with the class brush - a white brush
	// flashed before the skin's first paint covered it.
	wcex.hbrBackground	= ::CreateSolidBrush( HM_UIDEF_BG_COLOR );
	wcex.lpszMenuName	= MAKEINTRESOURCE(IDC_DEMO);
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

	if ( !RegisterClassEx(&wcex) )
		return 0;
	// second skin window class ( WP2 ): same look, own proc - see Wnd2Proc
	wcex.lpfnWndProc	= Wnd2Proc;
	wcex.lpszMenuName	= NULL;                     // win2 carries no menu bar
	wcex.lpszClassName	= szWindowClass2;
	return RegisterClassEx(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

	//	
   ////
   //hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
   //   CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   // benchmark-bench layout: 1100x750, centered on screen ( see DESIGN.md )
   {
	   int nScrW = ::GetSystemMetrics( SM_CXSCREEN );
	   int nScrH = ::GetSystemMetrics( SM_CYSCREEN );
	   int nWndW = hm_layout_scale_px( 1100 );
	   int nWndH = hm_layout_scale_px( 750 );
	   g_hWnd = CreateWindow( szWindowClass, _T("hmskin Gallery — Skin Bench"), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		   ( nScrW - nWndW ) / 2, ( nScrH - nWndH ) / 2, nWndW, nWndH, NULL, NULL, hInstance, NULL);
   }

   if ( !g_hWnd )
   {
      return FALSE;
   }

   ::createUI( g_hWnd );

   //
   hm_wndpropid_connect( g_pHMRoot, g_hWnd, MAINWND_WNDPROPID );

   // transparent native-popup skinning: right-click TrackPopupMenu calls are
   // intercepted and handled ENGINE-side ( PopupSkin slot + WM_COMMAND back
   // to us ) - this demo carries zero popup code of its own.
   hm_lib_enable_trackpopupmenu_hook( g_pHMRoot, TRUE );

   // tab chapters : sec.1 basics is the default visible section.
   SwitchChapter( 0 );

   // sec.4 scroll view: fully engine-orchestrated - WMP87 ( hm_wmp_scrollview )
   // on the K2 well binds the K38 content and the K47 scrollbar. all sizing
   // ( clipping, arrow lengths, fixed 48px thumb, value range, wheel step )
   // lives in the manifest ScrollViewCfg - zero host glue here.

   // sec.1 RAD-11 radio group ( K49..K51 / WMP72..74, hm_wmp_radio ): GDI is
   // the default selection. stay-checked + RADIO_CLICK event are baked into
   // the radio class; sibling unchecking is driven by the event listener.
   {
	   hm_keel_obj* pKeelObjRadio = NULL;
	   if ( hm_get_keelobj( g_pHMRoot, 49, &pKeelObjRadio ) && pKeelObjRadio ) {
		   hm_wmp_checkbox* pWMPRadio = dynamic_cast< hm_wmp_checkbox* >( pKeelObjRadio->getWMP( 72 ) );
		   if ( pWMPRadio )
			   pWMPRadio->setCheck( TRUE );
	   }
   }

   // statusbar RAIL: live engine capability readout ( DESIGN.md ).
   {
	   // read the LIVE dpi via the same dynamic resolve as WinMain
	   UINT uRailDpi = 96;
	   {
		   typedef UINT (WINAPI *FN_GetDpiForSystem)( void );
		   HMODULE hUser32 = ::GetModuleHandle( _T("user32.dll") );
		   if ( hUser32 ) {
			   FN_GetDpiForSystem pfnGetDpi = (FN_GetDpiForSystem)::GetProcAddress( hUser32, "GetDpiForSystem" );
			   if ( pfnGetDpi && pfnGetDpi() )
				   uRailDpi = pfnGetDpi();
		   }
	   }
	   TCHAR szRail[ 128 ];
	   _stprintf_s( szRail, 128, _T("● LIVE   9-PATCH · 3-SEG · ALPHA · D2D · DPI %u"), uRailDpi );
	   hm_wmp_set_text( g_pHMRoot, 16, 37, szRail );
   }

   // startup flash elimination: burn the first-render costs offscreen
   // while still hidden ( see hm_lib_warm_render ).
   hm_lib_warm_render( g_pHMRoot, g_hWnd );

   ShowWindow( g_hWnd, nCmdShow );
   UpdateWindow( g_hWnd );

   hmsh_agent_start();

   // AI-agent hooks, armed HERE and not inside WM_PAINT: the skin's
   // dispatcher routes registered messages ( WM_PAINT belongs to the
   // drawtrigger WMP ), so the demo's own wndproc never sees a WM_PAINT -
   // a dump trigger placed there would silently never fire.
   if ( g_szDumpTreePath[ 0 ] ) {
	   SetTimer( g_hWnd, 1, 600, NULL );   // one-shot dump mode, fires via WM_TIMER
   } else {
	   // every launch publishes ONE initial live-tree dump ( with the hwnd )
	   // so the shell can discover the handle without any interaction.
	   // direct call ( not PostMessage ): the queue hop proved unreliable
	   // here, and the layout is already settled at this point anyway.
	   TCHAR szLive0[ MAX_PATH + 48 ];
	   if ( ::GetModuleFileName( NULL, szLive0, MAX_PATH ) ) {
		   TCHAR* posSlash0 = _tcsrchr( szLive0, _T('\\') );
		   if ( posSlash0 ) {
			   *( posSlash0 + 1 ) = _T('\0');
			   _tcscat_s( szLive0, MAX_PATH + 48, _T("hmskin_tree.live.json") );
			   hm_keelobj_dump_tree( g_pHMRoot, g_hWnd, szLive0 );
		   }
	   }
   }

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_COMMAND	- process the application menu
//  WM_PAINT	- Paint the main window
//  WM_DESTROY	- post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;

	switch (message)
	{
	case WM_RBUTTONDOWN:
		{	
			POINT ptCursor;
			MENUITEMINFO menuInfo;
			HMENU hPopMenu;
			
			::GetCursorPos( &ptCursor );
			hPopMenu = ::CreatePopupMenu();
			memset( &menuInfo, 0, sizeof( MENUITEMINFO ) );
			menuInfo.cbSize = sizeof( MENUITEMINFO );
			menuInfo.fMask = MIIM_STRING | MIIM_ID;   // without MIIM_ID InsertMenuItem ignores wID ( item id stays 0 = silent close )
			menuInfo.fType = MFT_STRING;
			menuInfo.dwTypeData = _T("rom sub menu1");
			menuInfo.wID = 208;   // transparent-hook specimen: id arrives via native WM_COMMAND
			::InsertMenuItem( hPopMenu, 0, TRUE, &menuInfo );
			menuInfo.dwTypeData = _T("rom sub menu2");
			menuInfo.wID = 210;
			::InsertMenuItem( hPopMenu, 1, TRUE, &menuInfo );
			menuInfo.dwTypeData = _T("rom sub menu3");
			menuInfo.wID = 211;
			::InsertMenuItem( hPopMenu, 2, TRUE, &menuInfo );
			menuInfo.fMask |= MIIM_STATE;   // disabled specimen: gray text, no hover/command
			menuInfo.dwTypeData = _T("rom disabled");
			menuInfo.wID = 212;
			menuInfo.fState = MF_DISABLED | MF_GRAYED;
			::InsertMenuItem( hPopMenu, 3, TRUE, &menuInfo );
			menuInfo.fMask = MIIM_STRING | MIIM_ID;
			menuInfo.fState = 0;
			menuInfo.fMask = MIIM_FTYPE;   // separator: no id, engine draws background only
			menuInfo.fType = MFT_SEPARATOR;
			menuInfo.dwTypeData = NULL;
			::InsertMenuItem( hPopMenu, 3, TRUE, &menuInfo );
			menuInfo.fMask = MIIM_STRING | MIIM_ID;
			menuInfo.fType = MFT_STRING;
			menuInfo.dwTypeData = _T("toggle win2");
			menuInfo.wID = IDM_WIN2;   // native handler reuse: existing case IDM_WIN2 fires
			::InsertMenuItem( hPopMenu, 4, TRUE, &menuInfo );
			::TrackPopupMenu( hPopMenu, TPM_LEFTALIGN|TPM_TOPALIGN, ptCursor.x, ptCursor.y, 0, hWnd, NULL );
		}
		break;
	case WM_COMMAND:
		wmId    = LOWORD(wParam);
		wmEvent = HIWORD(wParam);
		// Parse the menu selections:
		switch (wmId)
		{
		case 208:
			// right-click popup items ( transparent TrackPopupMenu hook ):
			// proof the engine delivers selections as native WM_COMMAND.
			AppendEventLog( _T("CTX-MENU 208 via WM_COMMAND") );
			break;
		case 210:
			AppendEventLog( _T("CTX-MENU 210 via WM_COMMAND") );
			break;
		case 211:
			AppendEventLog( _T("CTX-MENU 211 via WM_COMMAND") );
			break;
		case 240: SwitchChapter( 0 ); break;   // View > Basic Controls
		case 241: SwitchChapter( 1 ); break;   // View > Text and Data
		case 242: SwitchChapter( 2 ); break;   // View > Menus
		case 243: SwitchChapter( 3 ); break;   // View > Scrolling
		case 251: SwitchChapter( 1 ); break;   // Skin > Design Tokens
		case IDM_ABOUT:
			DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
			break;
		case IDM_EXIT:
			DestroyWindow(hWnd);
			break;
		case IDM_WIN2:
			if ( g_hWnd2 ) Win2Close(); else Win2Open();
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
		break;
	case WM_GETMINMAXINFO:
	{
		// the Gallery is a fixed-design specimen: the left column's widest
		// row is 580 logical px and the right inspector is 418 + margins, so
		// below ~1080 the content clips. clamp the tracking size instead.
		MINMAXINFO* pMMI = (MINMAXINFO*)lParam;
		pMMI->ptMinTrackSize.x = hm_layout_scale_px( 1080 );
		pMMI->ptMinTrackSize.y = hm_layout_scale_px( 720 );
		return 0;
	}
	case WM_ERASEBKGND:
		// the skin paints the whole client area - skipping the class-brush
		// erase kills the white flash on repaints ( e.g. scrollbar dragging ).
		return 1;
	case WM_PAINT:
		hdc = BeginPaint(hWnd, &ps);
		// TODO: Add any drawing code here...
		EndPaint(hWnd, &ps);
		break;
	case WM_TIMER:
		// sec.4 drip: one message every 3s ( stick-to-bottom while at the
		// bottom, silent while scrolled up - the scrollview decides ).
		if ( wParam == 2 ) {
			static int s_nDrip = 0;
			++s_nDrip;
			// every 4th drip is the image specimen so it stays in view.
			if ( s_nDrip % 4 == 3 )
				hm_msgout_append_image( g_pHMRoot, 2, 88, 0, DemoImagePath(), NULL );
			else
				hm_msgout_append_text( g_pHMRoot, 2, 88, ( s_nDrip % 2 ) ? 1 : 0,
					( s_nDrip % 2 ) ? _T("auto drip: follows the scroll while pinned to the bottom.")
					                : _T("scrolled up to read history? new messages never disturb you.") );
			if ( s_nDrip >= 40 )
				KillTimer( hWnd, 2 );
			break;
		}
		// dump-tree mode: one shot ( with a single retry when the tree came
		// out empty - e.g. the timer beat the skin loading ), then exit.
		if ( wParam == 1 && g_szDumpTreePath[ 0 ] ) {
			KillTimer( hWnd, 1 );
			static int nDumpAttempts = 0;
			unsigned int nNodes = hm_keelobj_dump_tree( g_pHMRoot, hWnd, g_szDumpTreePath );
			nDumpAttempts++;
			if ( nNodes > 0 || nDumpAttempts >= 2 ) {
				PostQuitMessage( 0 );
			} else {
				SetTimer( hWnd, 1, 600, NULL );
			}
		}
		break;
	case ( WM_APP + 1 ): {
		// AI-agent live-tree channel ( tools/hmskin_mcp.py ): dump the CURRENT
		// tree state ( visibility after chapter switches etc. ) next to the exe
		// without exiting. the shell polls the file mtime.
		TCHAR szLive[ MAX_PATH + 48 ];
		if ( ::GetModuleFileName( NULL, szLive, MAX_PATH ) ) {
			TCHAR* posSlash = _tcsrchr( szLive, _T('\\') );
			if ( posSlash ) {
				*( posSlash + 1 ) = _T('\0');
				_tcscat_s( szLive, MAX_PATH + 48, _T("hmskin_tree.live.json") );
				hm_keelobj_dump_tree( g_pHMRoot, hWnd, szLive );
			}
		}
		break;
	}
	case ( WM_APP + 2 ): {
		// AI-agent self-screenshot: PrintWindow OURSELVES into _mcp_shot.png
		// next to the exe ( GDI capture from another logon session is
		// unreliable - doing it in-session is exact ). triggered cross-session
		// via PostMessage, result consumed by file polling.
		TCHAR szShot[ MAX_PATH + 48 ];
		if ( ::GetModuleFileName( NULL, szShot, MAX_PATH ) ) {
			TCHAR* posSlash = _tcsrchr( szShot, _T('\\') );
			if ( posSlash ) {
				*( posSlash + 1 ) = _T('\0');
				_tcscat_s( szShot, MAX_PATH + 48, _T("_mcp_shot.png") );
				RECT rcWnd;
				::GetWindowRect( hWnd, &rcWnd );
				int nW = rcWnd.right - rcWnd.left;
				int nH = rcWnd.bottom - rcWnd.top;
				if ( nW > 0 && nH > 0 ) {
					HDC hDCMem = ::CreateCompatibleDC( NULL );
					HBITMAP hBmp = ::CreateCompatibleBitmap( ::GetDC( hWnd ), nW, nH );
					HGDIOBJ hOld = ::SelectObject( hDCMem, hBmp );
					::PrintWindow( hWnd, hDCMem, 2 /* PW_RENDERFULLCONTENT, NTDDI-gated in the SDK headers */ );
					::SelectObject( hDCMem, hOld );
					// save 32bpp BGRA as png via GDI+ ( already linked by the skin dll )
					Gdiplus::GdiplusStartupInput gdiplusStartupInput;
					ULONG_PTR ulGdiplusToken = 0;
					if ( Gdiplus::GdiplusStartup( &ulGdiplusToken, &gdiplusStartupInput, NULL ) == Gdiplus::Ok ) {
						{
							Gdiplus::Bitmap bmp( hBmp, NULL );
							CLSID clsidPng = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
							bmp.Save( szShot, &clsidPng, NULL );
						}
						Gdiplus::GdiplusShutdown( ulGdiplusToken );
					}
					::DeleteObject( hBmp );
					::DeleteDC( hDCMem );
				}
			}
		}
		break;
	}
	case ( WM_APP + 3 ): {
		// agent-requested one-shot dump to g_szAgentDumpPath ( stays alive,
		// unlike the --dump-tree boot mode which exits after dumping ).
		if ( g_szAgentDumpPath[ 0 ] ) {
			hm_keelobj_dump_tree( g_pHMRoot, hWnd, g_szAgentDumpPath );
			g_szAgentDumpPath[ 0 ] = _T('\0');
		}
		break;
	}
	case ( WM_APP + 4 ): {
		// agent evtlog read: copy the EVT log text on the window thread
		if ( g_pHMRoot ) {
			hm_wmp_get_text( g_pHMRoot, KEELOBJID_EVENTLOG, WMPID_EVENTLOG, g_szAgentEvtText, 1024 );
			::InterlockedExchange( &g_nAgentEvtReady, 1 );
		}
		break;
	}
	case ( WM_APP + 6 ): {
		// agent win2 op, executed on the UI thread ( window creation rules )
		switch ( g_nWin2Cmd ) {
		case 0: Win2Open(); break;
		case 1: Win2Close(); break;
		default: if ( g_hWnd2 ) Win2Close(); else Win2Open(); break;
		}
		break;
	}
	case ( WM_APP + 5 ): {
		// agent desktop capture: BitBlt the window rect off the real screen
		// into _mcp_shot2.png ( see the "shotscreen" op for the rationale )
		RECT rcWnd;
		if ( ::GetWindowRect( hWnd, &rcWnd ) ) {
			int nW = rcWnd.right - rcWnd.left;
			int nH = rcWnd.bottom - rcWnd.top;
			HDC hScreen = ::GetDC( NULL );
			HDC hDCMem = ::CreateCompatibleDC( hScreen );
			HBITMAP hBmp = ::CreateCompatibleBitmap( hScreen, nW, nH );
			HGDIOBJ hOld = ::SelectObject( hDCMem, hBmp );
			::BitBlt( hDCMem, 0, 0, nW, nH, hScreen, rcWnd.left, rcWnd.top, SRCCOPY );
			::SelectObject( hDCMem, hOld );
			TCHAR szShot[ MAX_PATH + 48 ];
			if ( ::GetModuleFileName( NULL, szShot, MAX_PATH ) ) {
				TCHAR* posSlash = _tcsrchr( szShot, _T('\\') );
				if ( posSlash ) {
					*( posSlash + 1 ) = _T('\0');
					_tcscat_s( szShot, MAX_PATH + 48, _T("_mcp_shot2.png") );
					Gdiplus::GdiplusStartupInput gdiplusStartupInput;
					ULONG_PTR ulGdiplusToken = 0;
					if ( Gdiplus::GdiplusStartup( &ulGdiplusToken, &gdiplusStartupInput, NULL ) == Gdiplus::Ok ) {
						{
							Gdiplus::Bitmap bmp( hBmp, NULL );
							CLSID clsidPng = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
							bmp.Save( szShot, &clsidPng, NULL );
						}
						Gdiplus::GdiplusShutdown( ulGdiplusToken );
					}
				}
			}
			::DeleteObject( hBmp );
			::DeleteDC( hDCMem );
			::ReleaseDC( NULL, hScreen );
		}
		break;
	}
	case WM_DESTROY:
		// win2 outliving the main window would leak its PropId binding -
		// destroy it first ( its WM_DESTROY does the disconnect )
		if ( g_hWnd2 && ::IsWindow( g_hWnd2 ) )
			::DestroyWindow( g_hWnd2 );
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(lParam);
	switch (message)
	{
	case WM_INITDIALOG:
		return (INT_PTR)TRUE;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
		{
			EndDialog(hDlg, LOWORD(wParam));
			return (INT_PTR)TRUE;
		}
		break;
	}
	return (INT_PTR)FALSE;
}


bool createUI( HWND hWndParent ) {
//button: test1 - contrast specimen: a native control adopted by the skin ( sec.1 ).
	// CLIENT coords ( not K12-relative ): the skin button row sits at client
	// y=152 ( K12 top 48 + space2 104 ), K19 ends at client x=352, so this
	// lands 16px to its right. 150x42 = bitmap native size, 1:1.
	{
		DWORD dwCtrlID = 20;
		g_hBtnTest1 = ::CreateWindow( _T( "Button" ), _T( "Native"), WS_VISIBLE | WS_CHILD,
			hm_layout_scale_px( 368 ), hm_layout_scale_px( 152 ), hm_layout_scale_px( 150 ), hm_layout_scale_px( 42 ), hWndParent, ( HMENU )dwCtrlID, NULL, NULL );
		if ( !g_hBtnTest1 ) {
			::OutputDebugString( _T("hBtnTest1 == NULL!\n") );
			return false;
		}
	}


	return true;
}