# hmskin Integration Guide

[中文](INTEGRATION.zh-CN.md) | **English**

hmskin is a Win32 skinning library: **hooks existing windows + GDI/GDI+
bitmap self-drawing + a declarative skin** - a JSON manifest, or a WXML/WXSS
mini-program project read as written ( section 9 ).
This guide targets C++ integrators: minimal hookup, manifest syntax, the
control (WMP) catalog, the event table, page skins and known pitfalls.
Living examples: the whole `demo/` application ( JSON skin ) and `demo_wcmp/`
( a page skin ) are runnable integration samples.

---

> *Trademark note*: WeChat is a trademark of Tencent Holdings Ltd. This project is
> independent and is not affiliated with or endorsed by Tencent. WXML / WXSS
> are used as format names only.

## 1. Minimal hookup ( five steps )

```cpp
#include "hmskin_cpp.h"                 // hmskin.h + the listener base + the helpers the demo uses;
#include "hmskin_event_listener_base.h"  // hmskin.h + this + hmskin_event_defs.h alone is enough ( demo_wcmp, the gate )

// (1) implement an event listener - every control interaction surfaces here
class my_listener : public hmskin_event_listener_base {
public:
    virtual void onHKSkinEvent( unsigned int uEventId, void* lParam1, void* lParam2 ) {
        // see the section-5 event table; lParam1 is usually the keelobj pointer
    }
};
static my_listener g_listener;

// (2) start the engine: host instance + listener + manifest path ( exe-relative )
hm_startup_param param( hInstance, &g_listener );
hm_uiroot* pRoot = NULL;
hm_lib_startup( &param, _T("myapp.hm.manifest"), &pRoot );

// (3) connect the skin after creating the window ( PropId is your pick;
//     the manifest's MsgSink / CoordinateSystem entries reference it )
CreateWindow( ... );                       // your window
hm_wndpropid_connect( pRoot, hWnd, 258 );  // 258 = the value the demo main window uses

// (4) receive events and drive your app; fetch controls by id for
//     runtime control
hm_keel_obj* pKeelObj = NULL;
hm_get_keelobj( pRoot, 47, &pKeelObj );    // an idKeelObj from the manifest
hm_wmp_scrollbar* pBar = dynamic_cast< hm_wmp_scrollbar* >( pKeelObj->getWMP( 70 ) );
pBar->setValRange( 0, 100 );
hm_wmp_set_text( pRoot, 47, 62, _T("READY") );  // text WMP: public API, cache
                                                // invalidates itself

// (5) at exit ( popup-class windows with self-managed lifetimes must
//     disconnect first - see section 3, iron rule 3 )
hm_lib_shutdown( pRoot );
```

You never forward window messages - the engine hooks/subclasses and
dispatches on its own ( `hm_hs_wnd_msg_dispatch` ).
Linking: `hmskin.lib` ( import library ); at runtime `hmskin.dll` + the
manifest + the skin bitmap directory sit next to the exe.

### Runtime front-door quick reference ( hmskin.h, all addressed by manifest id )

| Domain | Functions |
|---|---|
| Session | `hm_lib_startup` / `hm_lib_shutdown` |
| Window binding | `hm_wndpropid_connect` / `hm_wndpropid_disconnect` |
| keelobj control | `hm_get_keelobj` ( advanced-face pointer ) / `hm_keelobj_set_visible` / `hm_keelobj_set_clip_children` / `hm_keelobj_get_layout_rect` / `hm_keelobj_dump_tree` ( JSON tree dump, agent/debug ) |
| Text | `hm_wmp_set_text` / `hm_wmp_set_text_at` ( multi-text targeting ) / `hm_wmp_get_text` ( two-call read ) |
| Message list | `hm_msgout_append_text` / `hm_msgout_append_item` ( host item class deriving `hm_msgout_item_i`, the list owns it ) / `hm_msgout_append_image` ( file path or HBITMAP ) / `hm_msgout_clear` / `hm_msgout_get_scroll_top` / `hm_msgout_set_scroll_top` |
| Rendering | `hm_set_drawtool_all` ( `HM_DRAWTOL_GDI/GDIPLUS/D2D` backend swap for every WMP ) / `hm_lib_warm_render` ( offscreen first-render warm-up between connect and ShowWindow - kills the startup flash ) / `hm_layout_scale`, `hm_layout_scale_px` ( 96-baseline conversion ) |
| Menus | `hm_lib_enable_trackpopupmenu_hook` / `hm_lib_popupmenu_show` |
| Page skins ( section 9 ) | `hm_page_set_data` / `hm_page_set_data_at` / `hm_page_show` / `hm_page_set_tab_bar_data` / `hm_page_set_device` / `hm_page_set_formatter` / `hm_page_input_text` / `hm_page_input_confirm` / `hm_wcmp_query_rect` / `hm_wcmp_query_node` |

Common operations ( chapter switching, scroll containers, text, invalidation
rects ) **never need an engine pointer** - ids in, results out;
control-level and layout-level configuration goes through the section-3
"advanced face".

---

## 2. Core concepts ( five-minute version )

| Concept | What it is |
| --- | --- |
| **keelobj** | A node of the control tree ( has layout, visibility and parent/child ownership ). `idKeelObj` is its numeric identity in the manifest |
| **WMP** | Window message processor = the control behavior class ( button / checkbox / scrollbar ... ). Attached to a keelobj; one keelobj can carry several |
| **manifest** | The JSON skin description: bitmap table, font table, color table, coordinate systems, the control tree, per-WMP drawing config |
| **MsgSink** | Message-source binding: PropId ( window property mark ) or CtrlId ( child control id ) - decides which window's messages a WMP receives |
| **CoordinateSystem** | A coordinate system: some window's client or window area; layout decoder rects are expressed inside it |
| **district** | A drawing partition inside a WMP: a group of showobjs ( bitmap / text / solid color + optional posdecoder ) |

## 3. Manifest section quick reference

```
RawPic           { DirPath, PicFiles:[{id, name}] }   bitmap table ( PNG, alpha ok )
Font             [{id, FaceName, Style, SizeUnit, Size}]   Style: REGULAR|BOLD|ITALIC
Color            [{id, R, G, B}]
CoordinateSystem [{CSId, WndMarkFlag:PropId|CtrlId, Type:Client|Window}]
MsgSink          [{idMsgSink, WndMark:PropId|CtrlId}]
WndMsgProcessor  [{idWMP, WMPClsName, DrawTool, DistrictObjs, ...various Cfg}]
KeelObj          [{idKeelObj, WndMsgSource, ParentKeelObjId, LayoutObj{CSId, LayoutDecoder}, WMP:[{id, RegEvts}]}]
```

**Three iron rules**:
1. `ParentKeelObjId` decides **draw-tree ownership** ( a child outside its
   parent's subtree never draws ); `RefKeelObjId` ( inside the
   LayoutDecoder ) only sets the **positioning reference**. They are
   independent - do not conflate.
2. The KeelObj array order = load order; an object referenced by
   `RefKeelObjId` must already exist.
3. **One PropId <-> one HWND** ( `hm_rs_hwnddepository` asserts it );
   popup-class windows with self-managed lifetimes must
   `hm_wndpropid_disconnect` on both death paths.

### Layout decoder quick reference

| Decoder | Semantics | On window resize |
| --- | --- | --- |
| `hm_layoutdecoder_corner` | anchored to a corner of the reference rect + **fixed size** | follows the corner, size unchanged |
| `hm_layoutdecoder_dock` | docked to an edge + **fixed thickness**, fills the rest | thickness axis unchanged, rest follows |
| `hm_layoutdecoder_offset` | **inset** on four sides ( right/bottom are insets, positive = inward ) | width and height stretch with the reference |
| `hm_layoutdecoder_clientarea` | = the host window's client area ( for adopted native control skins ) | follows |

Rules of thumb: edge-following controls use dock ( scrollbar = DOCK_RIGHT,
fixed width, full height ); row-style text uses DOCK_TOP ( horizontal flow,
height pinned ). A reference smaller than the insets collapses to an empty
rect ( cleanly hidden - the 2016 vintage used to invert into negative-width
rects; fixed ).

### WMP class catalog

| WMPClsName | Purpose | Key API / notes |
| --- | --- | --- |
| `hm_wmp_bkgnd` | pure surface ( solid color / 9-patch bitmap ) | one district, no text semantics |
| `hm_wmp_static` | text-bearing static ( the Win32 STATIC role ) with optional background | text via the public API `hm_wmp_set_text`/`_at` ( pixel cache invalidates itself ) |
| `hm_wmp_button` | button | tri-state bitmaps |
| `hm_wmp_checkbox` | checkbox / toggle | `setCheck(BOOL)` ( interactive substates kept across the check family ); `setRadioStyle` superseded by the radio class |
| `hm_wmp_radio` | radio ( inherits checkbox ) | a checked radio does not flip on re-click ( no mid-state flicker ); fires its own RADIO_CLICK; group semantics ( select one, uncheck siblings ) is app-driven |
| `hm_wmp_tabheader` | tab strip | `left/right` arrow cycling ( wrap ); sprite tri-state + SEL |
| `hm_wmp_scrollbar` | scrollbar | `setValRange/setCurValue/setTrackThumbLen/setStartThumbLen/setEndThumbLen`; wheel auto-steps while hovering the parent container; hit-test synced to the value on press |
| `hm_wmp_scrollview` | static subtree scroller | translates a manifest-declared content subtree inside a ClipChildren viewport; `ScrollViewCfg` ( bar / content ids, `FixedThumbLen`, `WheelStep`…, all 96-baseline px ); vertical state in the shared `hm_scroll_core` |
| `hm_wmp_msgout` | chat message list ( MsgOutEditor v1b ) | self-owns scrolling on the viewport keelobj ( `hm_scroll_core` embed, drives the bar directly, no content keelobj ); items plug in through `hm_msgout_item_i` ( text + GDI+ image built in, `hm_msgout_append_item` / `append_image` ); peer/self/system rows with bubbles hugging the content and avatar blocks; stick-to-bottom / do-not-disturb; inertial wheel; drag-select + Ctrl+A / Ctrl+C ( `HMSKIN_EVENT_MSGOUT_COPY` ); `hm_msgout_append_text` / `clear` / `get_scroll_top` / `set_scroll_top` |
| `hm_wmp_rootmenu` | skin menu bar | labels read straight from the HMENU ( GetMenuItemInfo ) |
| `hm_wmp_popupmenu` | skin popup menu | `HMWM_BINDMENU` binds an HMENU; self-sizing, self-drawn items; work-area edge flip, keyboard navigation (arrows/Enter/Esc), disabled items and hairline separators ( native parity ); label font/colors configurable via MenuCfg `FontId` / `TextColor` / `TextColorDisabled` / `SeparatorColor` |
| `hm_wmp_button_nca`/`bkgnd_nca`/`drawtrigger_nca` | the non-client trio | title-bar buttons / borders; NC tracking uses `TME_LEAVE\|TME_NONCLIENT` |
| `hm_wmp_drawtrigger` | WM_PAINT taker | composites the tree offscreen, one blit; on WM_SIZE the whole client area is invalidated ( the host's window class need not carry `CS_HREDRAW` / `CS_VREDRAW` ); pair with `layouttrigger` for the relayout |
| `hm_wmp_movewnd` | **layout drives a native window's position** | see section 6, pit 5 |
| `hm_wmp_layouttrigger` | relayout on size | `WM_SIZE` / `WM_WINDOWPOSCHANGED` -> the layout decoder runs again ( every page root carries one, section 9 ) |
| `hm_wmp_page` | page controller ( page skins ) | on a page's root: re-render on data, scroll / drag / fling, hit testing, the page events of section 9 |

### The advanced face ( pointer flows ), standard posture

For **control-level / layout-level configuration**, go through
`hm_get_keelobj` and dive in ( the demo is the living textbook ):

```cpp
// (1) control configuration flow: keelobj -> WMP -> concrete control class
hm_keel_obj* pKeelObj = NULL;
hm_get_keelobj( pRoot, 47, &pKeelObj );
hm_wmp_scrollbar* pBar = dynamic_cast< hm_wmp_scrollbar* >( pKeelObj->getWMP( 70 ) );
pBar->setValRange( 0, 100 );

// (2) runtime layout adjustment ( transitional ): decoder parameters are
//     the same knobs the manifest authors; three-step contract =
//     change the parameter -> calcPosition() -> invalidate the target rect
hm_layout_obj* pLayout = pKeelObj->getLayoutObj();
hm_layoutdecoder_corner* pDecoder =
    dynamic_cast< hm_layoutdecoder_corner* >( pLayout->getLayoutDecoder() );
pDecoder->m_space2 = nNewSpace;
pLayout->calcPosition();
RECT rc;
hm_keelobj_get_layout_rect( pRoot, id, &rc );
::InvalidateRect( hWnd, &rc, FALSE );
```

Event callbacks are inherently pointer flows ( `lParam1` = keelobj*,
`getId()` identifies the source ).

---

## 4. Drawing model ( why it never flickers )

The buffering rules ( enforced by the `hm_wmp_display` base; controls only
implement `_render` ):

| Path | Buffering |
| --- | --- |
| Full-window WM_PAINT ( stretch / chapter switch ) | root canvas offscreen composite, single blit; BUF_CACHE_SIZE controls blt their cached bitmap directly |
| Interactive direct draw ( click / hover ) | control-declared strategy: BUF_ALLOC ( build per click-rate draw ) / BUF_CACHE_SIZE ( true pixel cache: render once, blt afterwards ) |

**The invalidation contract ( fully automatic, two channels )**:
(1) control state changes ( `setCheck` etc. ) - the state-aware cache
snapshots and compares, any change re-renders; (2) host text updates
( `hm_wmp_set_text`/`_at` ) - the uires observer chain broadcasts
TEXTCHANGED and the owning WMP invalidates its pixel cache by itself.
Neither hosts nor control authors ever touch InvalidateRect.

Writing a new control: inherit `hm_wmp_display`, implement
`_render(hDC, rcCanvas)` ( local coordinates, oblivious to screen vs
offscreen ), call `drawSelf(pKeelObj, hwnd)` from interaction handlers, and
declare `m_eBufStrategy` in the constructor. Stateful controls follow the
button/tabheader snapshot pattern ( cache the drawn state, call
`invalidateBuffer` on switch ). Hover-leave tracking uses the base-class
`armMouseLeaveTracking/onLeaveArrived`.

---

## 5. Event table ( `hmskin_event_defs.h` )

| Event | lParam1 | lParam2 |
| --- | --- | --- |
| `HMSKIN_EVENT_BTN_CLICK` (1) | keelobj* | - |
| `HMSKIN_EVENT_CHECKBOX_CLICK` (2) | keelobj* | checked BOOL |
| `HMSKIN_EVENT_NCABTN_CLICK` (3) | keelobj* ( id tells min/max/close apart ) | - |
| `HMSKIN_EVENT_TABBTN_CLICK` (4) | keelobj* | selected index ( 0-based ) |
| `HMSKIN_EVENT_ROOTMENU_CLICK` (5) | keelobj* | menu bar item index |
| `HMSKIN_EVENT_POPUPMENU_CLICK` (6) | keelobj* ( the popup ) | command id ( the menu item id ) - the engine popup also posts native WM_COMMAND to the owner on selection |
| `HMSKIN_EVENT_SCROLLBAR_CHANGED` (7) | keelobj* | current value |
| `HMSKIN_EVENT_RADIO_CLICK` (8) | keelobj* | always TRUE ( radios do not flip ) |
| `HMSKIN_EVENT_TRACKPOPUPMENU` (9) | `hm_trackpopupmenu_param*` ( menu, screen x/y, owner ) | - - open your skinned popup, the native menu is not shown |
| `HMSKIN_EVENT_MSGOUT_COPY` (0xA) | - | copied char count ( Ctrl+C in the chat list ) |
| `HMSKIN_EVENT_PAGE_EVENT` (0xB) | `hm_page_event*` ( type, handler name, dataset JSON, detail JSON ) | - - posted, section 9 |
| `HMSKIN_EVENT_PAGE_INPUT` (0xC) | `hm_page_input*` ( focus / blur, rect, value, font, colour ) | - - posted, section 9 |

Changing control state externally ( e.g. unchecking radio siblings ) goes
through `setCheck` - it broadcasts the state event internally, the owning
keelobj invalidates and repaints, **the app layer never touches
InvalidateRect**. Text likewise: `hm_wmp_set_text`/`_at` ride the uires
observer chain ( section-4 invalidation contract ); multi-text WMPs use
the `_at` variant targeting ( district id, declaration index ).

---

## 6. Known pitfalls ( all stepped on for real )

1. **Text rect height**: GDI+ single-line mode with
   `StringFormatFlagsLineLimit` - a line that does not fit the line height
   is not drawn at all. Text districts must be >= the font's line height
   ( 12pt ~ 19px ). "Vanishes when I change the font" is almost always a
   too-short rect.
2. **Bitmaps are 1:1**: district bitmaps draw stretched as a whole;
   non-native sizes deform and blur. `gen_skin.py` and the manifest sizes
   must stay in sync ( the scrollbar thumb/endbutton lesson ).
3. **Nine-patch has no erase**: NOR-state bitmaps must be opaque ( a
   transparent NOR leaves the previous state bleeding through ). Transparent
   corners are only allowed at rounded corners.
4. **TrackMouseEvent is window-global shared state**: arming is idempotent
   and harmless; **cancelling ( TME_CANCEL ) pulls the rug from under the
   whole window** - controls must not cancel; leave-restoration goes
   through geometry or the base-class leave framework.
5. **Window positions may be manifest-driven**: `hm_wmp_movewnd` +
   `WndMark` calls `MoveWindow` on marked windows during host keelobj
   layout calc. Check the manifest for movewnd bindings before moving
   native windows yourself.
6. **Source encodings**: old comments are GBK - never re-save whole files;
   new files with Chinese need UTF-8 BOM; `.rc` Chinese needs
   `code_page(65001)` + BOM; menu labels ( raw DrawText ) need an explicit
   CJK font.
7. **Teardown order**: uiroot destroys the keelobj factory before the WMP
   factory ( the dependency direction decides the death order ) - do not
   change it back.

---

## 7. Capability boundaries ( the honest list )

- **Not supported**: shadows / blur ( by design stance: depth comes from
  surface tiers + hairlines ), retained-mode compositing, alpha-blended
  windows.
- **DPI**: Phase 1 shipped - `hm_startup_param`'s third argument `uDpi`
  ( 96-baseline manifests scale at the loader choke point; GDI+ point-size
  fonts convert automatically through the Graphics DPI - **never multiply
  by the scale yourself** ); dedicated Cfg geometry ( menu item / NC border
  thicknesses ) scales in step. Phase 2 backlog: per-monitor dynamic
  switching + multi-scale bitmap sets, plus the 9-patch fix-edge split
  ( `m_ufixL/T/R/B` currently serve BOTH source-bitmap cutting and
  destination-canvas geometry with one raw value - at scale != 1 borders
  render at authored px instead of scaled px; needs a source-raw /
  dest-scaled dual set, designed together with multi-scale bitmaps ).
- **Transparent menu takeover** ( opt-in ): after
  `hm_lib_enable_trackpopupmenu_hook(root, TRUE)`, the host's native
  `TrackPopupMenu` calls are intercepted and skinned by the engine;
  selections return to the owner with **native semantics** via
  `PostMessage(WM_COMMAND, id)` - zero host cooperation, existing
  WM_COMMAND handlers work untouched. The manifest needs
  `"PopupSkin": {"PropId": N}` ( the skin slot the engine popup connects
  to ). Direct popups go through
  `hm_lib_popupmenu_show(root, hMenu, x, y, hWndOwner)` ( same engine
  path ). The engine popup sizes itself from the HMENU and flips back
  inside the monitor work area at screen edges ( native TrackPopupMenu
  behavior ).
- **Three rendering backends**: per-WMP declaration
  `"DrawTool": "Gdiplus" ( default ) | "Gdi" | "D2D"`. D2D is the hybrid
  ( M1 ): text via DirectWrite; bitmaps / solids / `calcRect` forward to
  GDI+ ( text measurement stays GDI+-metric - switching backends moves no
  layout ). Hosts can also override globally ( the demo's `--drawtool D2D`
  swaps every WMP at runtime ). Perf telemetry is always on: process exit
  drops `hmskin_perf.log` next to the exe ( text draw count/avg/p50/p95/
  histogram ).
- **Not done yet**: a full focus model + focus ring ( backlog ); the D2D
  native bitmap path ( M2 - the discrimination experiment concluded: the
  DCRT BindDC/EndDraw round trip dominates; TextLayout/Brush caching only
  saves another ~30% ).
- The correct scroll-view recipe: container keelobj
  `setClipChildren(TRUE)` + content keelobj taller than the container +
  scrollbar range = content height - container height; all three input
  paths ( drag / arrow buttons / wheel ) work out of the box.
- **Diagnostics APIs ( always on, zero cost )**: drop a `hmskin.trace`
  marker file next to the exe and the whole family wakes up -
  `hmskin_trace.log` ( every dispatched message; first char `2` = include
  the mousemove flood ), `hmskin_invalidate.log` ( invalidation-rect
  census; hosts can add custom points via `hm_util_invlog` ),
  `hmskin_perf.log` ( text-drawing perf stats dumped at process exit ).
  Without the marker everything stays silent.

More design detail in the repo-root `DESIGN.md`; behavioral baseline in
`demo/`.

## 8. Multi-window hosting ( one process, several skinned windows )

The contract is **one uiroot, one manifest, one PropId per window** ( see
`hmskin.h` ): the second ( and further ) windows are just another subtree
in the same manifest, connected with their own `hm_wndpropid_connect`
call. The demo carries a live specimen - the frameless "second window"
( `PropId 300`, `K59..K61`, `MsgSink 13`, `CS 5`, demo menu
`Window -> Second window` ).

Rules learned the hard way:

- **Own window class per wndproc**: never share the main window's class
  for an extra window - the main `WndProc` then runs for it too ( a
  recursive self-destroy on `WM_DESTROY`, a stray `PostQuitMessage` when
  the extra window alone closes ).
- **No NC unless you skin it**: a connected window with no
  `hm_wmp_bkgnd_nca` WMP keeps its native frame. The demo's second window
  is born frameless instead ( `WS_POPUP | WS_SYSMENU` ) - that is a
  legitimate form for tool/specimen windows.
- **Per-window instances**: every trigger WMP instance belongs to exactly
  one window - sharing a drawtrigger across windows cross-stomps canvases.
- **Teardown from event callbacks must defer**: closing a window from
  inside an engine event ( e.g. a skinned close button ) must
  `PostMessage( hWnd, WM_CLOSE )`, never destroy/disconnect inline - the
  callback runs inside the dispatcher's sink iteration and tearing the
  containers down mid-loop trips an assert
  ( `hm_hs_wnd_msg_dispatch.cpp` ). Explicit paths ( your own message
  handlers, shutdown ) are fine.
- `WM_DESTROY` of the extra window is the single death path: disconnect
  there, null the global handle.

---

## 9. Page skins ( a mini-program project as the skin )

The second skin source. The manifest handed to `hm_lib_startup` may be a
mini program's `app.json` instead of a JSON skin: the engine then reads the
pages' `.wxml` / `.wxss` / `.json` and their components **as written** - no
code generation - and the five steps of section 1 stay the same ( listener,
startup, connect, events, shutdown ). What changes is the vocabulary:

| Mini-program | Host side |
| --- | --- |
| `app.json` ( pages, tabBar, window, style ) | the manifest: `hm_lib_startup( &param, L"wcmp\\app.json", &pRoot )`; `pages[0]` is the entry page |
| `Page( { data } )` / `this.setData( {...} )` | `hm_page_set_data( pRoot, json )` - merged the setData way, the page re-renders from a posted message ( safe inside an event handler ) |
| another page's `setData` | `hm_page_set_data_at( pRoot, L"pages/x/x", json )` |
| `wx.switchTab( { url } )` | `hm_page_show( pRoot, L"/pages/x/x" )` - built on first use, then brought to the front; a tab page stays alive ( data, scroll, focus as they were ); at most 16 pages |
| `this.getTabBar().setData( { selected } )` | `hm_page_set_tab_bar_data( pRoot, json )` - the custom tab bar the engine instantiates on a tab page |
| `wx.getWindowInfo()` / the device | `hm_page_set_device( pRoot, json )` - a phone profile ( platform, safe areas, the capsule's room ); omitted = the desktop default |
| `<wxs module="utils">` | `hm_page_set_formatter( pRoot, L"joinLocation", fn, pUser )` - the engine runs no wxs: a binding's `utils.joinLocation( .. )` on a module the data does not hold calls the host's function registered under that name ( roadmap step 5 ) |
| `bindtap="onXxx"` | `HMSKIN_EVENT_PAGE_EVENT` - the handler NAME + the element's dataset ( JSON ); what it means is the host's |
| `<input>` typing | `HMSKIN_EVENT_PAGE_INPUT` ( focus / blur with the rect, font, colour ) - the host brings an editor, feeds text back with `hm_page_input_text` / `hm_page_input_confirm` |
| where an element is | `hm_wcmp_query_rect( pRoot, L"class", n, &rc )` / `hm_wcmp_query_node( .. )` |

A host answers a tab bar tap like this ( the dataset carries the path ):

```cpp
void onHKSkinEvent( unsigned int uEvent, void* p1, void* ) {
    if ( uEvent == HMSKIN_EVENT_PAGE_EVENT ) {
        const hm_page_event* e = ( const hm_page_event* )p1;   // valid during the call only
        if ( wcscmp( e->m_szHandler, L"switchTab" ) == 0 ) {  // dataset: { "index": 1, "path": "/pages/market/market" }
            int nTab = ...;  std::wstring strPath = ...;        // read "index" / "path" out of e->m_szDataset
            hm_page_show( pRoot, strPath.c_str() );             // then, as the page's onShow would: the bar + the data
            hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 1 }" );
            hm_page_set_data( pRoot, strData );
        }
    }
}
```

What the engine does not do ( the host's policy ): the page stack
( `navigateTo` / `navigateBack` ), page lifecycles, `app.js`. Layout is a flex
subset of what the pages use; the known gaps and the measured mini-program
behaviours behind every rule are in `doc/WCMP.md` ( sections 9 and 10 for the
roadmap and the program ).

`demo_wcmp/` is the complete host - about 400 lines in five commented steps,
its `ReadMe.txt` the walkthrough; `HMSkinRegressionWcmp` ( run by
`run_regression.cmd` ) is the gate behind it, `tools\\show_wcmp.cmd` the
page preview host.
