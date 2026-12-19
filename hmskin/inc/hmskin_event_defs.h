#ifndef __HMSKIN_EVENT_DEFS_H__
#define __HMSKIN_EVENT_DEFS_H__
#include <tchar.h>
#include <windows.h>   // RECT
//////////////////////////////////////////////////////////////////////////
#define HMSKIN_EVENT_BEGIN (0x00000000)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_BTN_CLICK
// lParam1 - specify the pointer of keel object.
// lParam2 - none.
#define HMSKIN_EVENT_BTN_CLICK (0x00000001)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_CHECKBOX_CLICK
// lParam1 - specify the pointer of keel object.
// lParam2 - none.
#define HMSKIN_EVENT_CHECKBOX_CLICK (0x00000002) 
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_NCABTN_CLICK
// lParam1 - specify the pointer of keel object.
// lParam2 - none.
#define HMSKIN_EVENT_NCABTN_CLICK (0x00000003)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_TABBTN_CLICK
// lParam1 - specify the pointer of keel object.
// lParam2 - the uIndex of table button.
#define HMSKIN_EVENT_TABBTN_CLICK (0x00000004)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_ROOTMENU_CLICK
// lParam1 - specify the pointer of keel object.
// lParam2 - the index of the clicked root menu ( menu bar ) item.
#define HMSKIN_EVENT_ROOTMENU_CLICK (0x00000005)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_POPUPMENU_CLICK
// lParam1 - specify the pointer of keel object ( the popup menu window ).
// lParam2 - the command id of the clicked popup menu item.
#define HMSKIN_EVENT_POPUPMENU_CLICK (0x00000006)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_SCROLLBAR_CHANGED
// lParam1 - specify the pointer of keel object ( the scrollbar ).
// lParam2 - the current scrollbar value ( m_nValCur ).
#define HMSKIN_EVENT_SCROLLBAR_CHANGED (0x00000007)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_RADIO_CLICK
// lParam1 - specify the pointer of keel object ( the radio item ).
// lParam2 - always TRUE ( radio style: the clicked item stays checked ).
#define HMSKIN_EVENT_RADIO_CLICK (0x00000008)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_TRACKPOPUPMENU
// the app enabled the transparent TrackPopupMenu hook ( opt-in via
// hm_lib_enable_trackpopupmenu_hook ); a native TrackPopupMenu call was
// intercepted. the listener should open its skinned popup at the screen
// position and return - the native menu is NOT shown.
// lParam1 - hm_trackpopupmenu_param* ( hmskin.h ): menu, screen x/y, owner.
// lParam2 - NONE.
#define HMSKIN_EVENT_TRACKPOPUPMENU (0x00000009)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_MSGOUT_COPY
// a chat-list selection was copied to the clipboard ( Ctrl+C in
// hm_wmp_msgout ). lParam1 - NONE. lParam2 - the copied char count.
#define HMSKIN_EVENT_MSGOUT_COPY (0x0000000A)
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_PAGE_EVENT
// a mini-program page skin reports what the user did the WeChat way: every
// listener the event reaches on its way ( bind / catch / mut-bind / capture
// written as bind:tap="goToDetail" ) as one event carrying the handler NAME
// and the dataset of the element the listener is written on. posted, never
// inside the mouse message - a handler may call hm_page_set_data right away.
// lParam1 - hm_page_event* ( valid during the call only ). lParam2 - NONE.
#define HMSKIN_EVENT_PAGE_EVENT (0x0000000B)
// m_szDetail: a JSON object too - tap carries { "x": .., "y": .. } in
// logical px from the page's top-left; NULL when the type has no detail
struct hm_page_event {
	const TCHAR* m_szType;      // L"tap" / L"input" / L"confirm" / L"focus" / L"blur" / L"scroll" / L"scrolltolower" / L"scrolltoupper"
	const TCHAR* m_szHandler;   // the name written on the listener, as bound
	const TCHAR* m_szDataset;   // JSON: the listener element's data-* after the data bindings
	const TCHAR* m_szDetail;    // JSON or NULL
};
// m_szDetail: tap { "x": .., "y": .. } ( logical px from the page's top-left );
// input / blur { "value": .., "cursor": .. }; confirm { "value": .. }; focus
// { "value": .., "height": .. } ( the keyboard's height: 0 on a desktop );
// scroll { "scrollLeft", "scrollTop", "scrollHeight", "scrollWidth", "deltaX", "deltaY" };
// scrolltolower / scrolltoupper { "direction": "bottom" / "top" }
//////////////////////////////////////////////////////////////////////////
// HMSKIN_EVENT_PAGE_INPUT
// a mini-program page skin's <input> got or lost the keyboard focus. typing
// is the HOST's ( the engine only draws ): on "focus" it brings the text in
// its own way over hm_page_input's rect and hands what the user typed to
// hm_page_input_text / hm_page_input_confirm; on "blur" it takes its editor
// away. posted, like HMSKIN_EVENT_PAGE_EVENT.
// lParam1 - hm_page_input* ( valid during the call only ). lParam2 - NONE.
#define HMSKIN_EVENT_PAGE_INPUT (0x0000000C)
struct hm_page_input {
	const TCHAR* m_szType;        // L"focus" / L"blur"
	RECT m_rc;                    // the input's rect, client px of the page window
	const TCHAR* m_szValue;       // its value ( what the user typed, else the bound one )
	const TCHAR* m_szPlaceholder; // "" = none
	const TCHAR* m_szDataset;     // JSON: the input's data-* after the data bindings
	int m_nMaxLength;             // WeChat: 140 by default, -1 = unlimited
	const TCHAR* m_szInputType;   // L"text" / L"number" / L"digit" / L"idcard" ...
	const TCHAR* m_szConfirmType; // L"done" / L"search" / L"next" / L"go" / L"send"
	double m_dFontSize;          // logical px: the input's font, for the host's own text
	COLORREF m_clrBack;          // the colour the page paints under the input: its own background, else the nearest ancestor's
};

#endif //__HMSKIN_EVENT_DEFS_H__