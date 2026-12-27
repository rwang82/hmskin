#ifndef __LIBHM_H__
#define __LIBHM_H__
#include "tchar.h"
#include "win\hm_event_defs.h"
#include "win\hm_export_defs.h"

//
EXTERN_C_START

//////////////////////////////////////////////////////////////////////////
//uuid define
#define UUID_TSTR_WNDPROP_ID _T("170AEF81-E698-4313-B2CA-FD13FFDDF6B0")
//////////////////////////////////////////////////////////////////////////
class hmskin_event_listener_base;
struct hm_startup_param {
	// uDpi: the DPI the skin should be laid out for ( manifests are
	// authored on a 96dpi baseline, the loader scales geometry up ).
	// default 96 = no scaling.
	// uPageWndPropId: the window property id a PAGE skin ( wcmp ) binds its
	// coordinate system and message sink to - the id the host connects its
	// window with. JSON skins declare theirs inside the document, a page
	// file cannot; default 258 = the main-window convention of the demo.
	hm_startup_param( HINSTANCE hInst, hmskin_event_listener_base* pHMSkinEventListener, unsigned int uDpi = 96,
	                  unsigned int uPageWndPropId = 258 )
		: m_hInst( hInst )
		, m_pHMSkinEventListener( pHMSkinEventListener )
		, m_uDpi( uDpi )
		, m_uPageWndPropId( uPageWndPropId ) {}
	~hm_startup_param(){}

	HINSTANCE m_hInst;	
	hmskin_event_listener_base* m_pHMSkinEventListener;
	unsigned int m_uDpi;
	unsigned int m_uPageWndPropId;
};
class hm_uiroot;
// one skin session per process: a second hm_lib_startup is refused
// ( layout scale, the GDI+ token and the hooks are process-global ).
// szResFilePath names the skin: a JSON skin manifest; a page's .wxml ( a
// one-page program ); or the mini program's app.json - the PROGRAM ( doc/WCMP.md
// section 10 ), whose entry page ( pages[0] ) is built as the page in front
HMLIB_API bool hm_lib_startup( hm_startup_param* pParam, const TCHAR* szResFilePath, hm_uiroot** ppHMUIRoot );
//////////////////////////////////////////////////////////////////////////
HMLIB_API void hm_lib_shutdown( hm_uiroot* pHMUIRoot );
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_connect( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp );
//////////////////////////////////////////////////////////////////////////
// transparent TrackPopupMenu skinning ( opt-in ): patches user32!TrackPopupMenu;
// native calls are redirected to HMSKIN_EVENT_TRACKPOPUPMENU so the app
// listener can open its skinned popup. the listener MUST handle the event
// ( there is no forwarding trampoline ). disable before shutdown is not
// required - hm_lib_shutdown unhooks itself.
// transparent mode: native calls are handled ENGINE-side ( hm_lib_popupmenu_show
// with the manifest "PopupSkin" slot ); selection is delivered as native
// WM_COMMAND - apps need NO listener code for hooked menus.
HMLIB_API bool hm_lib_enable_trackpopupmenu_hook( hm_uiroot* pHMUIRoot, BOOL bEnable );
// engine popup: show a skinned popup menu for hMenu at SCREEN x/y; the
// selected command is delivered to hWndOwner as native WM_COMMAND ( plus
// HMSKIN_EVENT_POPUPMENU_CLICK ). requires the manifest "PopupSkin" slot.
HMLIB_API bool hm_lib_popupmenu_show( hm_uiroot* pHMUIRoot, HMENU hMenu, int x, int y, HWND hWndOwner );
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_disconnect( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp );
//////////////////////////////////////////////////////////////////////////
class hm_keel_obj;
HMLIB_API bool hm_get_keelobj( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, hm_keel_obj** ppKeelObj );
//////////////////////////////////////////////////////////////////////////
// id-based keelobj runtime controls ( chapter switching, scroll-view
// container assembly ): hosts speak manifest ids, no keelobj pointers.
HMLIB_API bool hm_keelobj_set_visible( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, BOOL bVisible );
HMLIB_API bool hm_keelobj_set_clip_children( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, BOOL bClip );
// read a keelobj's current layout rect ( expressed in its coordinate
// system - directly usable with InvalidateRect for client-area systems ).
// returns false when the keelobj or its layout is absent.
HMLIB_API bool hm_keelobj_get_layout_rect( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, RECT* prc );
//////////////////////////////////////////////////////////////////////////
// wcmp skins ( mini-program pages ): the nIndex-th element in document
// order carrying the css class szClass - how hosts and the gate address
// page nodes ( pages carry no manifest ids ). szClass may name several
// classes separated by spaces: all must be present ( "filter-item active" ).
// a hidden element ( wx:if not taken, hidden ) counts as non-existent.
// false when no page is loaded or there is no such element.
HMLIB_API bool hm_wcmp_query_rect( hm_uiroot* pHMUIRoot, const TCHAR* szClass, int nIndex, RECT* prc );
// the same element with more to read: its rect, whether a control is
// disabled, and its bound text ( copied into m_szText when given ).
struct hm_wcmp_node_info {
	RECT m_rc;                 // in the page's coordinate system
	BOOL m_bDisabled;
	LPTSTR m_szText;           // NULL = not wanted
	int m_nTextMax;            // the buffer's size in TCHARs
};
HMLIB_API bool hm_wcmp_query_node( hm_uiroot* pHMUIRoot, const TCHAR* szClass, int nIndex, hm_wcmp_node_info* pInfo );
//////////////////////////////////////////////////////////////////////////
// page skins, step 3: the page's data ( doc/WCMP.md ). szJson = a JSON OBJECT
// merged the setData way: its keys are the page's own data fields ( what the
// mini-program's Page( { data } ) holds and its wxml binds against - the
// page's "<page>.sample.json" is one ), and a key may be a path into them (
// "parkingList[1].parking_no": 999 ). the north-star parking page, for instance:
//   {
//     "navTitle": "Parking list", "activeType": 0, "isLoading": false, "hasMore": true,
//     "parkingList": [
//       { "id": "1", "block": "A", "parking_no": 101, "type": 1, "price": 5,
//         "community_name": "East Gate", "images": [ "/image/pic_red.png" ] },
//       { "id": "2", "block": "B", "parking_no": 102, "type": 2, "price": 8,
//         "community_name": "West Gate", "images": [] }
//     ]
//   }
// the page re-renders from a posted message, so a host may call this from
// inside an event handler. false = not a JSON object.
HMLIB_API bool hm_page_set_data( hm_uiroot* pHMUIRoot, const TCHAR* szJson );
//////////////////////////////////////////////////////////////////////////
// page skins, section 10 ( doc/WCMP.md ): the program's pages. a page is built
// the first time it is shown and stays alive - mini-program tab pages do - so
// showing it again only brings it to the front: its data, its scroll and its
// focus are as they were. the page in front goes behind it ( its focus ends:
// the blur reaches the host at once ). the host decides what to show when:
// the custom tab bar's switchTab is a page event whose dataset names the page
// ( { "index": 1, "path": "/pages/market/market" } ), the host answers it
// with this call and the new page's data. szPagePath however it was written:
//   hm_page_show( pRoot, L"/pages/mine/mine" );     // as the switchTab dataset has it
//   hm_page_show( pRoot, L"pages/mine/mine" );
// false = the program is full ( 16 pages ) or the page's wxml is not on disk
// ( nothing changes ). at most 16 pages may be alive
HMLIB_API bool hm_page_show( hm_uiroot* pHMUIRoot, const TCHAR* szPagePath );
// the data of a page that is not in front ( hm_page_set_data is the front
// page's ): merged the setData way into that page's data, the page renders
// when it is shown next ( in front already: posted like hm_page_set_data ).
// false = no such page, or not a JSON object
HMLIB_API bool hm_page_set_data_at( hm_uiroot* pHMUIRoot, const TCHAR* szPagePath, const TCHAR* szJson );
//////////////////////////////////////////////////////////////////////////
// page skins, step 3-4: what the user typed into the focused <input> ( the
// host collects the text its own way - HMSKIN_EVENT_PAGE_INPUT tells it
// where the input is ). the engine shows the text ( never past maxlength )
// and reports it the platform way: hm_page_input_text fires the input's
// bindinput, hm_page_input_confirm its bindconfirm. false = none is focused.
HMLIB_API bool hm_page_input_text( hm_uiroot* pHMUIRoot, const TCHAR* szValue );
HMLIB_API bool hm_page_input_confirm( hm_uiroot* pHMUIRoot, const TCHAR* szValue );
//////////////////////////////////////////////////////////////////////////
// page skins, step 4: the device the page believes it runs on ( doc/WCMP.md
// 8 ). szJson = a JSON OBJECT with the platform's field names ( wx.getWindowInfo /
// getDeviceInfo / getMenuButtonBoundingClientRect ), logical px; every field
// optional ( a missing one keeps its default ), the whole profile replaces
// the previous one, NULL or "" = the desktop default. the devtools' iPhone
// 12 / 13, for instance:
//   {
//     "platform": "ios",
//     "pixelRatio": 3,
//     "screenWidth": 390, "screenHeight": 844,
//     "windowWidth": 390, "windowHeight": 844,
//     "statusBarHeight": 47,
//     "safeArea":       { "left": 0, "top": 47, "right": 390, "bottom": 810 },
//     "safeAreaInsets": { "top": 0, "left": 0, "right": 0, "bottom": 34 },
//     "menuButton":     { "width": 87, "left": 296, "top": 51, "right": 383, "bottom": 83 }
//   }
// a phone's platform ( ios / android / devtools / ohos ) gives the page
// the platform's capsule room and its safe areas ( the capsule itself is never
// drawn ), and is the page's viewport while the page has no window; the
// render is posted - at once while no window is connected ( doc/WCMP.md
// 8.1, 8.3 ). false = not a JSON object.
HMLIB_API bool hm_page_set_device( hm_uiroot* pHMUIRoot, const TCHAR* szJson );
//////////////////////////////////////////////////////////////////////////
// page skins, step 4-3 ( doc/WCMP.md 8.7 ): the data of the custom tab bar a
// tab page carries ( app.json tabBar.custom lists the page: the engine
// instantiates custom-tab-bar/index at the end of the page itself ). szJson =
// a JSON OBJECT merged the setData way into that component's data - what
// the platform's this.getTabBar().setData( {...} ) does in a tab page's onShow; its
// keys are the component's own ( whatever its markup binds against ). the
// north-star program's bar takes one field, the highlighted item's place in
// the bar's own numbering ( 0 parking, 1 market, 3 community, 4 mine; the
// publish button in the middle holds place 2 ):
//   {
//     "selected": 3
//   }
// the host calls it whenever its tab changes; the render is posted - at once
// while no window is connected ( the first frame already shows the highlight ).
// untouched = nothing is highlighted. false = not a JSON object.
HMLIB_API bool hm_page_set_tab_bar_data( hm_uiroot* pHMUIRoot, const TCHAR* szJson );
//////////////////////////////////////////////////////////////////////////
// page skins, roadmap step 5 ( doc/WCMP.md 9.5 ): a <wxs> helper. the engine
// runs no wxs; a binding like "{{ utils.joinLocation( item.block, item.building,
// item.room ) }}" - a call on a module the data does not hold - asks the host's
// formatters by the FUNCTION's name ( the module's name is not looked at ).
// register once per session, before the first render of a page that uses it;
// the pages alive re-render. fn = NULL drops the name. false = no program.
// the north-star program's two ( pages/market/market.wxs ), as a host writes them:
//
//   static bool join_location( void* pUser, const hm_js_value* const* args, size_t n, hm_js_value& out ) {
//       hm_wxss_string s;                        // "block building\u680b room\u5ba4", the falsy parts left out
//       static const TCHAR* suffix[ 3 ] = { _T( "" ), L"\u680b", L"\u5ba4" };
//       for ( size_t i = 0; i < n && i < 3; ++i ) {
//           if ( !args[ i ]->IsTruthy() ) continue;
//           if ( !s.empty() ) s += _T( ' ' );
//           s += args[ i ]->ToString() + suffix[ i ];
//       }
//       out.SetString( s );
//       return true;
//   }
//   hm_page_set_formatter( pRoot, L"joinLocation", join_location, NULL );
//
class hm_js_value;
typedef bool ( *hm_page_formatter_fn )( void* pUser, const hm_js_value* const* pArgs, size_t nArgs, hm_js_value& out );
HMLIB_API bool hm_page_set_formatter( hm_uiroot* pHMUIRoot, const TCHAR* szName, hm_page_formatter_fn fn, void* pUser );
//////////////////////////////////////////////////////////////////////////
// agent/debug aid: dump the live keelobj tree as JSON - one node per
// keelobj { id, parentId, visible, rect } where rect is mapped into the
// CLIENT area of hWndMain ( null + rectRaw when the mapping is
// unavailable, e.g. a popup slot whose window does not exist yet ).
// known wrinkle: cross-window CLIENT->CLIENT mapping uses window-rect
// deltas, so popup-slot rects may be off by the non-client height.
// returns the node count written, or 0 on failure.
HMLIB_API unsigned int hm_keelobj_dump_tree( hm_uiroot* pHMUIRoot, HWND hWndMain, const TCHAR* szJsonPath );
//////////////////////////////////////////////////////////////////////////
// startup flash elimination: render every tree root once into a throwaway
// memory DC, burning the first-run costs ( GDI+ init, DWrite font loads,
// 9-patch first draws ). hidden windows never receive WM_PAINT, so hosts
// call this between hm_wndpropid_connect and ShowWindow - the first VISIBLE
// frame then rides the warm path instead of exposing the empty redirection
// surface for the cold-path duration.
HMLIB_API bool hm_lib_warm_render( hm_uiroot* pHMUIRoot, HWND hWnd );
//////////////////////////////////////////////////////////////////////////
// runtime renderer override for EVERY display WMP ( A/B perf runs,
// environment adaptation ) - the engine-side equivalent of the manifest
// "DrawTool" names, applied after load.
enum { HM_DRAWTOL_GDI = 0, HM_DRAWTOL_GDIPLUS = 1, HM_DRAWTOL_D2D = 2 };
HMLIB_API bool hm_set_drawtool_all( hm_uiroot* pHMUIRoot, int eTool );
//////////////////////////////////////////////////////////////////////////
// host-facing DPI conversion ( 96-baseline ): manifests are authored at
// 96dpi, the loader scales geometry at parse time, runtime APIs speak px.
HMLIB_API double hm_layout_scale();
HMLIB_API int hm_layout_scale_px( int nValue96 );
//////////////////////////////////////////////////////////////////////////
// host text API: change a WMP's text by the ids the host wrote into its
// manifest - no engine internals. set_text targets the FIRST text uires in
// declaration order ( single-text WMPs ); set_text_at targets the text
// showobj at ( manifest district id, declaration index ) for multi-text
// WMPs. both invalidate the WMP's pixel cache automatically.
HMLIB_API bool hm_wmp_set_text( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, const TCHAR* szText );
HMLIB_API bool hm_wmp_set_text_at( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int nDistrictId, unsigned int uShowObjIndex, const TCHAR* szText );
// read back the FIRST text uires of a WMP ( counterpart of set_text ):
// lpszBuf NULL returns the needed char count; otherwise copies ( truncated )
// and returns the copied length. 0 = WMP/text not found.
HMLIB_API unsigned int hm_wmp_get_text( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, LPTSTR lpszBuf, int nMaxTextCount );
class hm_msgout_item_i;
//////////////////////////////////////////////////////////////////////////
// MsgOutEditor ( chat message list ): append one message to the
// hm_wmp_msgout WMP addressed by manifest ids. eSender: 0 = peer, 1 = self,
// 2 = system. the WMP measures the text, grows the content extent and the
// bound scrollview ( AnchorBottom ) sticks to / preserves the position.
HMLIB_API bool hm_msgout_append_text( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int eSender, const TCHAR* szText );
HMLIB_API bool hm_msgout_clear( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId );
// extensible content: host item classes plug in ( the list owns the item );
// image items accept a file path OR an HBITMAP; scroll position readback.
HMLIB_API bool hm_msgout_append_item( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, hm_msgout_item_i* pItem, int eSender );
HMLIB_API bool hm_msgout_append_image( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int eSender, const TCHAR* szImagePath, HBITMAP hBmp );
HMLIB_API bool hm_msgout_get_scroll_top( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int* pnTop );
// set the scroll position ( clamped to the content; false when out of range
// or already there ) - a refill that should open at the top uses this.
HMLIB_API bool hm_msgout_set_scroll_top( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int nTop );
//////////////////////////////////////////////////////////////////////////


EXTERN_C_END
#endif //__LIBHM_H__