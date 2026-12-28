\---
\# gstack: design-md-format=spec  
name: hmskin Gallery  
description: industrial-instrument "Win32 skin benchmark bench" - carbon-black deck, 1px hairlines, one live signal orange; restrained, precise, electric  
colors:  
  primary: "#FF5C1F"        # signal orange: actionable / focus, the only saturated interactive color  
  on-primary: "#141414"     # text / glyphs on the orange  
  bg: "#0F1216"             # window base  
  surface: "#161B21"        # panels / title bar / menus  
  raised: "#1C2229"         # raised ( active tab, secondary buttons )  
  sunken: "#11151A"         # recessed ( scroll views, checkbox wells, scrollbar tracks )  
  line: "#262C34"           # hairlines  
  line-strong: "#363E48"    # strong borders ( checkbox outline, popup menu frame )  
  text: "#E8ECF1"           # body text  
  text-muted: "#8B939E"     # secondary text  
  text-faint: "#5B636E"     # weak text / disabled  
  text-title: "#D8E0E7"      # title text ( title bar / panel headers, slightly dimmer than body )  
  accent: "#FF5C1F"         # same source as primary; hover #FF7A47 / press #CC4817  
  success: "#3DDC97"        # status green: only "state is true" ( checks, active marks )  
  error: "#E5484D"          # close-button hover and destructive items only  
  inner-highlight: "#FFFFFF0F"  # alpha inner stroke ( top 1px highlight )  
  outer-edge: "#54626C9C"   # window outer stroke ( follows the Win11 8px rounded corners )  
typography:  
  display:  
    fontFamily: "Microsoft YaHei UI"  
    fontWeight: 600  
    fontSize: 22px  
    letterSpacing: 0.01em  
  display-light:  
    fontFamily: "Microsoft YaHei UI"  
    fontWeight: 300  
    fontSize: 28px  
  body:  
    fontFamily: "Microsoft YaHei UI"  
    fontWeight: 400  
    fontSize: 13px  
    lineHeight: 1.6  
  label:  
    fontFamily: "Microsoft YaHei UI"  
    fontWeight: 400  
    fontSize: 12px  
  mono:  
    fontFamily: "Cascadia Code"  
    fontWeight: 400  
    fontSize: 12px  
    letterSpacing: 0em  
  mono-micro:  
    fontFamily: "Cascadia Code"  
    fontWeight: 400  
    fontSize: 11px  
    letterSpacing: 0.08em  
rounded:  
  sm: 3px  
  md: 4px  
  lg: 8px  
spacing:  
  xs: 4px  
  sm: 8px  
  md: 16px  
  lg: 24px  
  xl: 32px  
  measure: 28px            # left alignment baseline  
components:  
  title-bar:  
    height: 44px  
    backgroundColor: "{colors.surface}"  
    textColor: "{colors.text-title}"  
    innerHighlight: "{colors.inner-highlight}"  
  caption-close-hover:  
    backgroundColor: "{colors.error}"  
  root-menu-bar:  
    height: 28px  
    backgroundColor: "{colors.surface}"  
  button-primary:  
    backgroundColor: "{colors.primary}"  
    textColor: "{colors.on-primary}"  
    borderColor: "#C97F0C"  
    height: 32px  
    rounded: "{rounded.md}"  
  button-secondary:  
    backgroundColor: "{colors.raised}"  
    borderColor: "#303A42"  
    height: 32px  
  checkbox:  
    size: 16px  
    rounded: "{rounded.md}"  
    borderColor: "{colors.line-strong}"  
    backgroundColor: "{colors.sunken}"  
  checkbox-checked:  
    backgroundColor: "{colors.success}"  
  tab-active:  
    backgroundColor: "{colors.raised}"  
    topMarker: "2px {colors.primary}"  
    height: 34px  
  menu-item:  
    height: 26px  
  menu-item-hover:  
    backgroundColor: "#2E3A43"  
  scrollbar-thumb:  
    width: 6px  
    rounded: "{rounded.sm}"  
    backgroundColor: "#4A5660"  
  status-rail:  
    height: 30px  
    backgroundColor: "{colors.surface}"  
\---

# hmskin Gallery

[中文](DESIGN.zh-CN.md) | **English**

## Overview

**Creative North Star:** a measuring instrument that makes you want to flip its switches - not a marketing page; every control is a specimen on the calibration bench.  
**Product context:** the demo application of hmskin ( a C++ Win32 skinning library ); the audience is C++ developers integrating the library; the peer category is the major systems' control-gallery samples, but the temperament is an "inspection record sheet", not a product catalog.  
**Mode per surface:** all Operate surfaces ( interactive control displays ), no marketing pages.  
**Reference sites:** system-level control galleries ( information-architecture reference ), mainstream design systems ( sizing / corner-radius conventions ).  
**Key characteristics:** one signal orange on a carbon-black deck; every control carries a mono specimen code ( BTN-01 ) and a 1px leader line; the skin title bar / close button is exhibit #1; the bottom status rail reads out engine capabilities ( 9-PATCH . ALPHA . D2D ).

## Colors

**Strategy:** restrained - one saturated interactive color + neutral graphite surfaces. Color scarcity is what gives it meaning.  
**Light or dark:** dark. The users are developers - long stares, mostly in dim rooms.  
Naming rules: orange = actionable / focus ( buttons, pressed-state thumb, focus stroke, active markers ); green = "state is true" ( checks, menu selection marks ) and never decoration; red = close-button hover and destructive items, banned elsewhere. Neutral surfaces step up bg->surface->raised->sunken; depth comes only from 1px hairlines and the alpha inner stroke.

## Typography

Type comes from the instrument's world: the terminals developers read all day. Chinese uses Microsoft YaHei UI ( Win11 built-in, mature ClearType rendering, Regular only below 12px, Light allowed only above 20px ); Latin / codes / measurements use Cascadia Code ( the Windows Terminal font - monospace, the "machine" voice outside the CJK feel ). The display voice is YaHei UI 600/300 size contrast; no extra fonts ( deploying private GDI+ fonts costs more than the demo gains - an explicit trade-off ). Neighboring levels of the scale differ by at least one size step or two weight steps.

## Layout

A single window split by a **fixed-width right inspector**: the left "benchmark bench" is left-anchored ( 16px margin ) and takes the remaining width, with a fixed 20px gutter before the inspector; the right "specimen index" is **418px wide and anchored to the right edge** ( 16px margin ), so the gutter and the inspector's width stay put as the window grows - the left column absorbs the resize. Both columns share one bottom edge, 50px above the status rail. On top a 44px skin title bar + a 28px root menu bar ( both are exhibits ); a 30px status rail at the bottom. One structural hairline between the two columns - no second kind of divider exists.

## Gallery Information Architecture

Five layers top to bottom, unified specimen prefixes:

| Layer | Specimens | Notes |
| --- | --- | --- |
| (1) skin title bar 44px | WND-00 | permanent exhibit: close / minimize / maximize trio, close hover = red |
| (2) root menu bar 28px | BAR-00 | permanent exhibit: File / View / Help open real popup menus ( items cover checks / hover / disabled / separators / shortcut keys ) |
| (3) left benchmark bench 64% | TAB-01 + four chapters | chapter tabs do real navigation ( the tab is itself a specimen ): sec.1 basics / sec.2 text & data / sec.3 menus / sec.4 scrolling & containers |
| (4) right specimen index 36% | EVT-08 / TOK-09 | fixed across chapters: event log + token readouts |
| (5) status rail 30px | RAIL | engine capability readout |

The four chapters:

- **sec.1 basics**: BTN-01 button matrix ( 32/26/40 heights x normal/hover/press/disable - all states displayed statically plus live instances ); CHK-02 checkboxes grouped by semantics into two single columns ( render engine / interaction options ) with focus and disabled specimens in-group; TGL-10 toggle specimen ( 36x20 pill, OFF = recessed gray knob / ON = signal-orange knob, reskinned checkbox engine, all four states ); RAD-11 radio group specimen ( 15x15 circles, selected = status-green dot, same semantics as the check family; GDI / GDI+ / AUTO options - a dedicated engine class `hm_wmp_radio` inherits the checkbox state machine: no flip on re-click [ no mid-state flicker ] + an independent RADIO_CLICK event; select-one-uncheck-siblings is listener-driven ).
- **sec.2 text & data**: TXT-03 type-scale specimens ( display/body/label/mono/micro on one screen ); TOK-04 token table - text left-aligned, values right-aligned mono, row hover highlight ( table mode ); PRG-12 progress bar specimen ( 260x8 track + signal-orange 64% fill, pure manifest assembly with zero engine changes - the fill thickness IS the dock thickness, changing the percentage is manifest-only ).
- **sec.3 menus**: MENU-05 popup menu specimen ( triggered from the root menu bar; covers checked items / hover / disabled / semantic separators / right-aligned mono shortcuts ).
- **sec.4 scrolling & containers**: MSG-09 chat message list ( MsgOutEditor v1b: WeChat-style peer/self/system bubbles that hug their text, avatar blocks, a shared-screenshot image message, stick-to-bottom vs do-not-disturb on the 3s drip, drag-select highlight, Ctrl+A / Ctrl+C; the list self-owns its scrolling and drives the scrollbar - thumb drag / arrow buttons / wheel with inertia all scroll it, range = content height - viewport height ); SB-07 standalone scrollbar specimen ( thumb states side by side ). The earlier VIEW-06 static scroll view stays available as `hm_wmp_scrollview` ( shared `hm_scroll_core` ) but is no longer exhibited; the 2016 viewbkcontent/keelctrl_scrollview skeleton has been removed.

Right column: the TOK-04 interactive token table ( the button row gets hover highlight for free; left column semantic labels, right column mono hex values right-aligned ); the status rail reads out measured engine capabilities ( `* LIVE 9-PATCH . 3-SEG . ALPHA . D2D . DPI <live value>` ).

sec.3 addendum: the right-click menu is the transparent-takeover specimen - the demo's native `TrackPopupMenu` call is intercepted and skinned by the engine, selection delivered as native `WM_COMMAND` ( zero host cooperation ).

Right column event log ( the core use of feedback mode ): every interaction appends one mono line, e.g. `BTN-01 CLICK`, `CHK-02 -> true`, `TAB-01 -> sec.3` - turning the library's `HMSKIN_EVENT_*` callback API into a visible event stream; the most direct demonstration for integrators.

Interaction rules: tabs cycle with arrow keys; focus-ring system ( engine focus model, backlog - arrow cycling shipped ); every chapter carries at least one disabled specimen ( dedicated disabled palette, no opacity tricks ).

## Elevation & Depth

The engine has no shadows / blur - a stance, not a constraint: depth is entirely surface tiers ( bg->sunken->surface->raised ) + 1px hairlines + a 6% white alpha inner highlight. Recessed reads as "content well" ( scroll view ); raised reads as "selected surface" ( active tab ). Zero-offset glows never appear.

## Shapes

Three corner tiers: window 8px ( Win11 DWM enforced; the skin only traces a 1px inner stroke along the arc ); controls 4px ( buttons, checkboxes, popup menus ); widgets 3px ( scrollbar thumb ). Nested: inner radius = outer radius - gap.

## Components

Every control carries all four states: normal / hover / press / disable ( disabled = surface #161B21 + text #5B636E, never opacity fudges ). Button heights 32/26/40. Checkbox 16px, green well with a dark check. Active tab = raised + 2px orange top marker, no nested cards. Popup menu 26px item height, mono shortcuts right-aligned, 1px separators between semantic groups. The title-bar close hover turning red is the single red moment of the whole UI. The window is the exhibit: title bar, menu bar, close button are the demo's first three specimens.

## Do's and Don'ts

- Do: give every control a mono specimen code + 1px leader line ( BTN-01/CHK-02/TAB-03/SB-04 )
- Do: make the status rail read real engine capabilities ( 9-PATCH . 3-SEG . ALPHA . D2D . live DPI value )
- Do: build depth from surface tiers and hairlines; orange/green/red strictly by semantics
- Don't: purple gradients, three-column card grids, centered layouts, glowing edges, rounded icon badges
- Don't: fake disabled states with opacity instead of a dedicated palette ( bitmap skins need their own disabled swatches )
- Don't: use Light/thin weights for Chinese below 12px

## Motion

- **Approach:** minimal-functional - immediate GDI rendering, only state switches ( hover/press surface-color changes ), no animation. That itself is part of the "instrument" temperament.
- **Easing:** none ( instant state switching )
- **Duration:** 0ms
- **The one authored moment:** the "* LIVE" green dot on the status rail, always on - the window's only breath ( may be static ).

## Engine evolution: the drawing-buffer framework ( backlog; priority rises with control count )

**Problem:** the knowledge of "drawing to screen vs offscreen" lived with callers ( the WM_PAINT drawtrigger vs the interactive GetDC ), yet each control reverse-engineered it via `WindowFromDC` and hand-rolled its own buffering - the checkbox incident ( 2026-10-16 state-switch flicker ) proved every new control adds another inconsistency and regression surface. The more controls, the higher the price - **the earlier the consolidation, the cheaper**.

**The transitional three-tier rule** ( in effect ):

| Draw frequency | Buffer strategy | Examples |
| --- | --- | --- |
| Click/hover rate ( a few per second ) | build a small bitmap, composite, one blt | checkbox / button class |
| Drag rate ( every mousemove ) | cache by size and reuse - never rebuild | scrollbar thumb |
| Full-window redraw ( stretch / chapter switch ) | root canvas only; controls skip ( `WindowFromDC == NULL` detects the memory DC ) | drawtrigger path |

**Target shape**: consolidated into the `hm_wmp_display` base; controls implement only "how to draw":

```
hm_wmp_display
|-- drawSelf()                 <- the only thing interaction handlers call;
|                                 GetDC / destination detection / buffering / release all in the frame
|-- buffer strategy ( control declares, framework executes )
|     BUF_NONE        draw into the root canvas ( WM_PAINT path lands here automatically )
|     BUF_ALLOC       click rate: build and destroy per draw
|     BUF_CACHE_SIZE  true pixel cache: render once then blt ( dirty-flag invalidation )
|-- _render(hDC, rcCanvas) pure virtual <- the only part a control writes
```

**Current state** ( 2026-10-18 ): the framework fully landed - the checkbox family / button / tabheader / bkgnd all ride the base-class buffering; BUF_CACHE_SIZE has been upgraded to a **true pixel cache** ( m_bBufDirty dirty flag, render once then blt, the WM_PAINT path hits it too ); stateful controls use the **state-aware snapshot** pattern ( button/tabheader: snapshot the state when drawing, invalidateBuffer on switch ). Measured on the scroll path, text draws dropped 1355->131 ( -90% ). Invalidation is fully automatic on two channels: control state events + the uires observer chain ( text TEXTCHANGED -> WMPs invalidate their caches themselves ); hosts do zero InvalidateRect.

**Addition: dirty-rect clipping** ( 2026-10-17 ): the doDrawAll dirty-rect overload - subtrees without intersection are skipped whole, the drawtrigger clips its traversal with ps.rcPaint, BitBlt copies only the damaged region. Paint cost dropped from control count to damaged area ( 33 lines of change; verified at the 125% tier with no white flashes ).

**Migration discipline**: no dedicated refactor commits; whoever is touched next migrates - one control, one commit, with measured verification.

**Explicitly not doing**: a retained-mode compositor ( controls invalidate, the framework composites dirty regions ) - that is rewriting the interaction model; direct draw exists precisely to give instant feedback without full-window redraws, and the three-tier rule already extracts that architecture's value.

**Sibling cross-cutting concern - hover-leave tracking** ( opened after the 2026-10-16 tabheader stuck-hover incident ): the mechanism now lives in the base ( `hm_wmp_display::armMouseLeaveTracking/onLeaveArrived`; NC controls pass `TME_LEAVE|TME_NONCLIENT` ), controls keep only the "what state to clear on leave" semantics. Same migration discipline as buffering ( tabheader migrated; checkbox/button/scrollbar on next touch ). Ultimate form, backlog: the dispatch layer synthesizes leave events via a WH_MOUSE hook ( the dispatcher sees every mousemove and naturally knows the last-hit-vs-current delta ) - controls would not even call TrackMouseEvent; but it touches the dispatch core for marginal gain, deferred.

## Decisions Log

| Date | Decision | Rationale |
| ---------- | --- | --- |
| 2026-10-13 | initial design system "benchmark bench" | synthesis of three /design-consultation proposals ( Codex Graphite Bench + Claude sub-agent Calibration Bench + the main proposal ); user finalized the signal orange #FF5C1F |
| 2026-10-13 | fonts: Win11 built-in YaHei UI + Cascadia Code | zero-deploy GDI+ CreateFont; bundling fonts costs more than the demo friction |
| 2026-10-13 | banning shadows/blur as a stance, not a constraint | hairline + surface-tier instrument feel; matches engine capability |
| 2026-10-16 | sec.1 adds TGL-10 toggle specimen ( reskinned checkbox ) | 36x20 pill, eight states; proves the checkbox bitmap family = toggle semantics with zero engine changes |
| 2026-10-16 | three-tier buffering rule + framework backlog ( see the evolution section ) | root cause of the checkbox flicker = unbuffered direct draw; rule set, consolidation chartered - migration price grows with control count |
| 2026-10-16 | RAD-11 becomes its own class hm_wmp_radio | user architecture ruling: the concept deserves a name in the type system; inherits the checkbox state machine + template-method hooks, independent RADIO_CLICK event |
| 2026-10-16 | drawing-buffer framework lands ( hm_wmp_display base, drawSelf + three strategies ) | checkbox migrated first, verified; checkbox->radio->button in progress |
| 2026-10-17 | transparent TrackPopupMenu takeover ( M1-4 verdict: on ) | user ruled "do it"; engine owns everything ( PopupSkin manifest slot + modal loop + native WM_COMMAND delivery ); zero host cooperation; ARM64 patcher first-verified |
| 2026-10-17 | DPI Phase 1 ( load choke-point scaling ) | 96-baseline manifests straight to physical pixels; GDI+ point fonts auto-convert ( never hand-multiply ); three dedicated-Cfg geometries scaled in step |
| 2026-10-17 | dirty-rect clipping ( doDrawAll overload + ps.rcPaint ) | BeginPaint's update region had been ignored for 9 years - wiring it up dropped paint cost from control count to damaged area |
| 2026-10-17 | smoke-test infrastructure ( tools/smoke_test.py, three phases ) | manifest validation / event-chain asserts / golden-image tolerance compare; the safety net for dangerous changes |
| 2026-10-17 | D2D-M1 hybrid backend lands ( hm_ps_drawtool_d2d ) | text self-drawn via DirectWrite; bitmap/solid/calcRect forwarded to gdiplus ( measurement stays GDI+ = zero layout shift ); Debug manifest's 53 WMPs switched, goldens rebuilt as the D2D baseline ( 0.3% -> 4.1% full switch -> rebuilt ); glyph quality on par with GDI+ ( no visible difference on small text at 100% ) |
| 2026-10-17 | renderer A/B perf facility, always on | hm_perf_stats zero-overhead aggregation + demo --drawtool runtime override + smoke --perf scenario; measured D2D 1394us vs GDI+ 166us ( 8.4x; the per-draw DCRT BindDC/EndDraw round trip the prime suspect ) - the input for the M2 bitmap-path and TextLayout/batching verdicts |
| 2026-10-17 | load-order root-cause fix ( 9-year latent debt ) | _fillWMP order swap: districts filled first, DrawTool loaded after - under the old order the resource-preload loop never ran, the unload path went 9 years unexecuted, and the first runtime setDrawTrip underflowed refcounts; also fixed a D2D static-destruction crash ( releasing D2D in DllMain context is forbidden ) |
| 2026-10-18 | BUF_CACHE_SIZE becomes a true pixel cache ( Milestone A ) | m_bBufDirty flag + invalidateBuffer; the WM_PAINT path hits it too; manifest `"BufStrategy":"CACHE_SIZE"`; goldens 0.0% verified |
| 2026-10-18 | state-aware pixel cache + scroll path close-out ( Milestone B ) | button/tabheader snapshot their drawn state, invalidate on switch; real-wheel text draws 1355->131 ( -90% ) |
| 2026-10-18 | D2D discrimination experiment closed | TextLayout/Brush caches stay ( ~30% saved ); verdict = the DCRT BindDC/EndDraw round trip dominates ( cache-hit p50 still >=500us vs GDI+ <100us ) - three M2 exits await a ruling |
| 2026-10-18 | invalidation-chain instrument hm_util_invlog | hmskin.trace marker gates hmskin_invalidate.log; the scroll-time "tabheader repaints" claim proven a sample-ring parallax, culling healthy |
| 2026-10-18 | observer invalidation chain + public text API | uires text made observable ( TEXTCHANGED broadcast ), an embedded WMP observer invalidates the pixel cache on arrival; hm_wmp_set_text/_at - hosts hand over manifest ids only |
| 2026-10-18 | E2E interaction regression suite | tools/e2e_test.py, nine asserts ( chapter goldens + interaction EVT + pixel diff ), remotely drivable via the demo's embedded agent service |
| 2026-10-19 | API-surface review: front door 11 -> 18 functions | register of 21 touch points adjudicated one by one: 11 promoted to the id-addressed front door ( visibility/clipping/layout rect/tree dump/text read-write/global backend swap/DPI conversion ); the rest stay transitional advanced face ( root cause = incomplete controls; re-evaluate per control as each is completed ); demo engine penetrations zeroed, hmskin_helper retired |
| 2026-10-19 | group-A hardening: five small fixes | UnRegMsgSinks snapshot iteration; single-uiroot startup guard; shutdown popup guard + one s_pMenuRoot for the menu subsystem; depository release diagnostics; coordsys template-name fix - the ⑤ audit backlog cleared |
| 2026-11-01 | headless regression gate ( HMSkinRegression ) | hmeditor-style console gate, 22 engine cases, exit code = failure count; runnable over ssh - the GUI suites keep needing a desktop session |
| 2026-10-19 | #32768 in-place menu skinning experiment ( rolled back ) | verdict: the skin's own bar takeover suppresses native menu mode ( NC click / SC_MOUSEMENU / injected Alt all rejected ); capturing menu windows needs WH_CBT, not WH_CALLWNDPROC - recorded for the retrofit scenario |
| 2026-11-01 | coordinate-conversion fix + gate NC-aware mapping cases | the legacy WndToClient/ClientToWnd pair was input-dependent ( one cancelled the input, one doubled it ); dormant until the mapPosition rewrite routed WINDOW->WINDOW through them - NC hit-rects landed off-band, menu/caption clicks dead while rendering stayed fine; gate 23->28 cases that go red on the broken pair ( test-the-test verified ) |
| 2026-11-01 | main-window shell form reaffirmed: skin-drawn NC stays | "keep the non-client area" means present AND skinned, not back to the native chrome - a one-day excursion to a native shell was reverted; direction changes are confirmed with appearance-level language from now on |
| 2026-11-01 | win2 final form: born frameless ( WS_POPUP\|WS_SYSMENU ), bare specimen | user ruling x2 - no NC at all, no skin menu/title parts, created without a frame instead of stripping one; teardown from event callbacks must defer ( PostMessage WM_CLOSE ) - third proof of the dispatch-stack rule ( sink-iterator assert, hm_hs_wnd_msg_dispatch.cpp:359 ) |
| 2026-12-13 | page skins ( wcmp ) text: measured with DirectWrite, drawn by GDI+ from the pen on the box's edge ( `TEXTFLAG_EXACT_ADVANCE` ) | GDI+ MeasureString / CharacterRanges carry a layout inset of ( px + 2 ) / 6 per side plus the last glyph's overhang - text boxes 10-20% wide; probe verdict: shifting a driver string by exactly that inset reproduces DrawString pixel for pixel, and DrawString drops a last glyph whose layout box no longer fits, while DrawDriverString ( same advances, same rows ) has no font fallback - so the layout rect hands the inset back and keeps its room on the far side; JSON skins keep the old path ( 108 cases pin it ) |
| 2026-12-13 | page skins ( wcmp ) learn their device: hm_page_set_device + a script stand-in; the capsule is NOT drawn ( only the room it takes ) | measured in the devtools: the weui navigation-bar is the only layout consumer of device info ( its attached() sets ios / innerPaddingRight / leftWidth / safeAreaTop from wx.getWindowInfo & getMenuButtonBoundingClientRect ) and env( top ) is 0 there while safeArea.top is 47 - so the host hands over one JSON profile, the engine computes what that script would set for any component whose markup reads those names, and env() reads the profile. the capsule ( WeChat's own menu / close buttons ) was drawn by a first version ( hm_wmp_capsule ); the user asked "is it needed at all?" - it is the client's chrome and the host has its own, so it was removed and only its room stays ( a phone has one, the desktop has none: the title is centred ) |
| 2026-12-13 | page skins ( wcmp ): css border-radius is drawn, and clips under overflow: hidden ( the step the user asked for while reviewing the device one: "the rounded corners seem not to be implemented yet" ) | measured in the devtools: 1-4 values spread the css way, a percentage is of the box ( an ellipse on a rectangle ), radii whose pair overflows a side shrink by one common factor, children are cut by the corners only under overflow: hidden, the builtin <button> is 4px. the value had been parsed since step 1 and read nowhere - so a box's radii travel with its colour / picture layers, GDI+ fills a rounded path ( antialiased; a whole picture through a texture brush ), and an overflow: hidden keelobj clips its children to a rounded region ( GDI regions are not antialiased - recorded, deferred ); JSON skins keep FillRectangle / DrawImage ( 108 cases pin it ) |
| 2026-12-13 | page skins ( wcmp ) follow their window: rpx / vw / vh are of the page's viewport and a resize re-renders ( step 4-2a ); the engine invalidates the whole client area on WM_SIZE | found while the user stretched the preview window ("it does not refresh, the picture smears"): ( a ) the host's window class carried no CS_HREDRAW / CS_VREDRAW, so Windows repainted only the newly exposed part - the two draw triggers now invalidate the client area themselves ( a host need not know ); ( b ) WM_SIZE only re-laid the page out, the units stayed resolved for a hard-coded 375 x 667 - read in the base library source: every rpx-bearing stylesheet is regenerated in place on wx.onWindowResize ( live, once per frame ), so the page document now carries its viewport ( the device profile's window until the page window has a size ), a changed one asks for the usual posted re-render, and the fonts a width leaves behind are released. resizable ( app.json ) is the host's business by the user's ruling |
| 2026-12-13 | page skins ( wcmp ): position: fixed is its own position - placed against the viewport, painted above, never clipped by an ancestor ( step 4-2b ); the core stays untouched | fixed had been folded into absolute at parse time ( anchored to the nearest box, scrolling with the content ). measured in the devtools: a fixed bar inside a scroll-view keeps its place when the scroll-view scrolls, both edges named with an auto width is the viewport's width, height: 100% is the viewport's height there, and a fixed box paints above later non-positioned content too. so the layout carries the viewport in its context and lays fixed boxes out in viewport coordinates, the decoder writes their rects from the viewport origin, the keelobj loader hangs their keelobjs off the page root's END ( painted last, outside any scroll-view's clip; the document tree is untouched ), and the hit test asks them first. z-index and transform are not done ( the centred dialogs of the north-star page need translate ) |
| 2026-12-13 | page skins ( wcmp ): rpx rounds the way WeChat's does ( step 4-2c ) - whole px, down, term by term | measured in the devtools against the base library source: calc( 7rpx + 7rpx ) is 6px ( every term rounds on its own ), 0rpx is 0 ( the source reads as if it became 1px - the measurement wins ), and a length below 1px is 1px everywhere but on an iPhone ( 0.5 there, by the platform - the simulator's own platform is "devtools" ). one conversion in the parser's context; three gate expectations moved by the rounding, and the 500-wide formulas became sums of rounded parts |
| 2026-12-19 | page skins ( wcmp ): inline SVG backgrounds are rasterized ( nanosvg, vendored ) and background-size / position / repeat place a background picture the css way ( the step before custom-tab-bar ) | every icon of the north-star program is an svg data url ( 34 in 8 wxss files ), which the engine could not draw at all - the background picture knew disk files only, and a quoted url() never resolved either. measured in the devtools: an svg written with a viewBox but no width / height fills a 100 x 100 box under background-size: auto ( a proportion only - "auto" means contain ), 60% / contain / cover and a negative background-position behave by the css formulas, and an <image> with an svg data url draws nothing at all. so one thin adapter ( svg text + size -> rgba, the only translation unit that knows the rasterizer ), one raw resource per svg ( parsed once, a bitmap per size it is drawn at, released with the generation ), and the picture's placement resolved where the box is known - the vector is rasterized at the device pixels it is drawn at, 1 : 1. a wcmp background picture's default changes from stretched to css auto / repeat; json skins and <image> keep stretching |
| 2026-12-19 | page skins ( wcmp ): the custom tab bar - app.json's tabBar makes a page a tab page, the engine instantiates the developer's custom-tab-bar/index itself, the host hands the highlight over ( step 4-3 ); no WMP class of its own | the bar is an ordinary custom component rendered in the page ( fixed markup from the developer's wxss, the items reporting bindtap with their datasets ), so what the engine adds is reading app.json, the instantiation at the end of a tab page, and a data frame the host fills through hm_page_set_tab_bar_data ( what getTabBar().setData does in each tab page's onShow ) - the user chose that shape over a component-instance class. measured in the devtools: the bar's 50px items squeeze their 27px icons to 21px and the 48px publish button to 34px, which exposed two flex gaps - a definite cross size was outgrown by content ( the automatic minimum is a main-axis matter ), and an item's own main size counted as its content size; both follow css now, and the shrink loop counts margins as the first sum did |
| 2026-12-19 | page skins ( wcmp ): transform: translate moves a box after layout, and opacity 0 / visibility hidden / pointer-events none decide whether a box paints and takes taps ( step 4-4 ); scale / rotate / half transparency / animation deferred | the dialogs of six pages are centred with left / top 50% and translate( -50%, -50% ), and the engine accepted transform silently - their top-left corner sat at the screen centre. transform is not layout: the flex result stands, percentages are of the own border box ( measured in the devtools: a padded box translates by its border box, the next sibling stays ), so the shift is folded into the one place a layout becomes pixels, the rect written per node - painting, hit testing, queries and the input rect follow for free. what the cascade says about painting and hitting is derived once per bind: visibility hidden and opacity 0 paint nothing of the subtree, visibility hidden and pointer-events none take no taps while an opacity 0 box still does ( css ). the user kept the step small: scale / rotate and 0 < opacity < 1 need subtree compositing the engine has no alpha blending for yet - deferred, like animation |
| 2026-12-19 | page skins ( wcmp ): an <input>'s text sits in the middle of its box, and the input notification carries the font size and the colour under the input | the user clicked the parking search capsule in the preview and saw the typing area sit at the top of the capsule, not its middle: the engine drew an input's text like any box's text, from the top, while a browser's input - and WeChat - centers the line ( measured in the devtools: the placeholder ink leaves 10.8 px above and 9.4 below in a 33 px capsule ). one text flag ( line alignment centred, the horizontal alignment untouched ) fixes the page's own text; the host's editor over the input needs the input's font size and the colour the page paints under it, so the input notification carries both, and the preview host's edit control centers its line, uses that font and paints that colour instead of a white block |
| 2026-12-19 | page skins ( wcmp ): a scroll-view drags with the mouse and coasts after a flick, as a finger would; a drag is never a tap and a tap forgives up to 10px | the user asked for press-and-drag scrolling on the parking list like a phone's. the wheel path already did the work ( find the scroll-view under the pointer, clamp, rewrite the rects without re-laying out, fire the scroll events ), so a drag only feeds it the pointer's movement divided by the scale: past a 10px slop the content follows 1:1 under a mouse capture, the release takes the speed of the last 100ms and a 16ms timer carries the list on while it decays exponentially ( 400ms ), stopping at an end, on a press or a wheel notch. the slop is the tap-cancel distance measured for WeChat earlier, and the tap now cancels on movement too, not only on landing elsewhere. no devtools measurement exists for a real drag - the automation's synthetic touch does not scroll - so the decay constants are a feel, documented as such |
| 2026-12-20 | page skins ( wcmp ): a character the primary face lacks ( the parking card's pin, the community page's emoji ) is drawn with a fallback face - the text is split into runs by glyph availability ( DirectWrite HasCharacter ), each run measured and drawn in its own face through GDI+ ( Segoe UI Emoji first ), monochrome; text the face covers keeps the one-font path | the user spotted the box next to every card's location; measured in a spike on the VM: YaHei lacks all 14 emoji and symbols the north-star program writes, Segoe UI Emoji has them all and GDI+ draws them monochrome; DirectWrite on the D2D back-end's DCRenderTarget draws the same monochrome glyphs with 0 coloured pixels, so colour emoji would take a D3D / WIC device context ( deferred ); the ( px + 2 ) / 6 inset holds for the Emoji face too; a whole text is its runs ( a first version kept only the fallback runs and the painter dropped the letters around the pin ) |
| 2026-12-20 | page skins ( wcmp ): a colour font's glyphs ( the pin, the community page's emoji ) are drawn in colour - rasterized once per ( text, face, size, colour ) through Direct2D's DC render target with ENABLE_COLOR_FONT into a transparent picture, composited by the GDI+ text run's draw on the text's baseline ( the faces' ascent difference ); a monochrome glyph of the same face ( a check mark ) takes the css colour | the user, accepting the monochrome fallback, asked for colour; two routes were weighed ( rasterize the installed colour font vs ship a png set ) and the first chosen: the native Windows look WeChat shows, no assets, no attribution; the first spike's 'DCRenderTarget draws no colour' was a missing flag; measured: a rasterization is ~1.1 ms whatever the size ( cached as a picture, warmed at render time ), alpha is written to a transparent DIB, GDI+ and DirectWrite agree on one face's baseline while the faces differ in ascent ( 1 px at 21 px, 4 px at 64 px ); no D3D anywhere |
| 2026-12-20 | page skins ( wcmp ): a colour keeps its alpha - rgba( .. , a ), an 8-digit hex, transparent, a percentage - through the cascade into the GDI+ brush ( SourceOver per channel ); a translucent colour is a hashed id and its raw colour carries the alpha; WeChat's default pressed look ( 10% black over the look, the text rgba(0,0,0,.6) ) applies only where the author declared nothing - a styled button does not change pressed ( measured in the devtools: 0 pixels differ, the base library's hover rule loses to the page's class rule by order ) | rgba used to drop its alpha: a modal mask rgba(0,0,0,.5) painted solid black ( 15 uses in the north-star program ); the engine had darkened any button without a hover-class, the real thing keeps the author's colours |
| 2026-12-20 | page skins ( wcmp ): <image mode> - aspectFit is contain, aspectFill is cover ( centred ), the nine crop modes show the picture unscaled at their region, widthFix / heightFix size the box by the picture's ratio ( the component defaults 320 x 240 stay where the picture never loads, a stretching flex row leaves such an image alone ), everything else stretches; the paint is the background picture's own placement | the engine stretched every image ( the default scaleToFill ): 15 card photos of the north-star program were squashed; measured in the devtools: the box numbers of widthFix / heightFix, the crops' unscaled placement, the missing picture's 240; the base library draws its images as a background div, so the background placement ( hm_bg_fit ) is the whole paint - one centre-by-default was the only catch |
| 2026-12-20 | page skins ( wcmp ): the css border is laid out and drawn ( its width folds into the layout's padding, an equal-width rounded border is an antialiased ring ), linear-gradient is a background layer under the picture, and the structural pseudo-classes :first-child / :last-child / :nth-child select by the parent's rendered children; app.json's "style": "v2" gives the button its newer base-library look and a text line taller than its font gets its half leading - lllclient's mine page is the specimen ( roadmap step 3 ); the default box-sizing stays content-box | measured in the devtools on the real page: a 1rpx border on the padded card takes a pixel each side outside the content ( content-box - an earlier probe that said border-box ran under a foreign reset stylesheet and was redone ), the 135deg three-stop ring reads the css gradient formula at every probe, the last menu item has no hairline, and the v2 logout button is 184 wide with its line box at the top of the content box ( the base library's :not([size=mini]) outranks a class rule - not reproduced until attribute selectors land, deferred ); a 12px text in a 60px line has its ink 26px down, so the half leading is real |
| 2026-12-20 | page skins ( wcmp ): the mini program's app.json is the manifest - the PROGRAM - and its pages are runtime instances that stay alive once shown ( WeChat's tab pages ); hm_page_show builds a page on its first use and otherwise brings it to the front with its data, its scroll and its focus as they were; hm_page_set_data_at reaches a page behind; the host decides what to show when ( switchTab is a page event ), the engine keeps the pages: each in its own slot of the number space, its own root in the keelobj tree, its own controller; JSON skins unchanged, a .wxml startup is a one-page program | proposed by the user while planning a teaching demo: \"hm_lib_startup is a program's initialization, not a page's\" - a single page file at the startup had baked \"a skin is one page\" into the entry point, and nothing could show or hide pages that were never built. the JSON side already has the shape ( one manifest = many windows alive, chapters toggled by visibility ), so app.json maps to the manifest and pages to windows; the stance stays: the engine is the mechanism ( build on demand, keep alive, show / hide, per-page data and state ), the host is the policy ( navigation, lifecycles ); found on the way: loop ids were one process-wide counter, the orphan scan of one page would release another page's instances, the font / emoji prune was per render and would starve a page behind, a hidden controller would never answer its own posted render |
| 2026-12-26 | page skins ( wcmp ): flex wraps - flex-wrap, gap / row-gap / column-gap, align-content, wrap-reverse, and auto margins take a line's free space before justify-content / align-items ( the base library's button: 184px, centred ); attribute selectors, the child combinator and :not() are parsed against the attributes after the bind; font-style: italic is a font of its own; letter-spacing deferred to the step that needs it, text-decoration deferred | measured in the devtools: a line breaks before the item that would outgrow the main size ( never before the first ), gap names the physical axes whatever flex-direction says, align-content normal stretches every line by the same share, wrap-reverse runs the lines from the cross end AND flips flex-start / flex-end inside them, disabled="{{false}}" leaves no attribute at all, button:not([size=mini]) beats a single-class width by specificity ( a 200px button is 184 ), size="mini" is inline-block with its own padding / size / line-height; the parking scroll area grew by the navbar and the tab bar's icons stopped squeezing until the shrink loop's free-set test was read the right way round - the single-line numbers are untouched ( csslayoutcase ). at acceptance the user found the preview's 184 button keeping its hover once the pointer left it for a non-button ( the page controller cut that move for every observer, the button included ): the controller now ends the hover of the button left behind; the base library's button look stays a TAG rule ( the author's class keeps its font size ), only the 184px centring sits in the :not() rule; the preview host takes --scale, the launchers open at 1; a styled button's hover-class naming an unwritten class shows no change ( WeChat, measured ) - the specimen page gained one with a real rule, and placing it showed absolute left / top had been measured from the parent's CONTENT edge: an absolute box's containing block is the padding box ( css ) |
| 2026-12-27 | page skins ( wcmp ) roadmap step 5: text-overflow: ellipsis cut at draw time ( the WMP layer is filled before the layout, only the district rect knows the box ), -webkit-line-clamp read the same way; a css mask image = the svg's shape in the element's colour ( hm_rs_rawres_mask ); <wxs> helpers are the host's - hm_page_set_formatter, a call on a module the data does not hold asks the host by the function's name; ::before / ::after boxes made by the bind where a pseudo rule applies and dropped when the cascade gives no content; rotate( 90deg ) on a leaf colour box = its rect with the sides swapped; the weui bar with a back button reserves the wrapper's 46px on both sides where no capsule does | measured in the devtools: the bar's back chevron 12 x 24 with a 2px stroke, the market card's two-line title 42 high ( the engine draws one line ), a long .parking-title overflows its card ( a flex item's min-width: auto with nowrap text - the engine acts as min-width: 0 and ellipsizes ), page is a flex column and page-meta a real 91px box, my-favorite's min-height: 100vh overflows the window; the gate caught three rebuilds: the pseudo box's ancestor walk starting at its own element, hidden no-content pseudo boxes turning a text leaf into a container, a text that exactly fills its box cut by a device pixel |
| 2026-12-27 | page skins ( wcmp ) roadmap step 6: z-index - the boxes under a keelobj are hung in css paint order ( `hm_wcmp_stacked_kids`: a negative z under the in-flow content, the in-flow in document order, then the positioned by z - relative counts as positioned ), a fixed box in the page root's list wherever it is written, the hit test walks the same list backwards; the page root scrolls by itself unless `page { overflow: hidden }`; a leaf's opacity scales its colours' alpha; dashed / dotted borders are a pen ( a rounded stroke follows the path ); a negative anchor ( right: -12rpx ) is an anchor; a flex box's own text is centred by justify-content / align-items; text-default symbols fall back to the symbol face first ( emoji by default to the emoji face ), and a text split into fallback runs is laid out by the runs' width | measured in the devtools: nine overlapping pairs all as CSS Appendix E says - a relative box declared before an overlapping in-flow sibling paints over it, a negative z stays under the in-flow content but over the page, a z 1000 inside a z 1 box loses to a z 2 sibling; edit-profile's fixed submit bar declared AFTER its popup is under the open 50% mask; about's footer sits a bar below the fold with no scroll-view ( the page scrolls ); a 1px dashed border runs 3 on 2 off in css px; the gate caught a collector that pushed every descendant into the root's list ( the scroll-view's clip chain broke ), a negative z sorted above the in-flow content, faded colours never booked ( a null raw resource on about / verify ), a GDI+ dash pattern without its custom style and counted in pen widths; at acceptance: the rounded clip region applied before a box's own surface cut its antialiased edge off ( now after ), the demo opened at the phone's ratio ( now scale 1 by default ), a flex box's own text was drawn from the corner ( now centred ), the agreement tick sat left of centre ( the emoji face's check mark and a whole-text measure of 12 against a run of 9 ) |
| 2026-12-28 | text ( the GDI+ drawtool ) is drawn in grayscale antialiasing, grid-fitted; `HMSKIN_TEXT_HINT=cleartype` asks for ClearType back | the user read the 1x demo as "compressed" on a 1080p panel: the window measured 1:1 ( 375 wide in a screen capture ), what was rough was ClearType's colour fringes on 15px CJK; measured on the VM, GDI+ system default = ClearTypeGridFit = GDI DrawText CLEARTYPE at 15 / 16px ( same ink, fringe and dark counts, same luma ), so grayscale is the one lever - and it is what the devtools / macOS reference looks like; README pictures re-shot at 1x ( the 1.5x phone ratio is gone from the demo, launchers and docs ) |
