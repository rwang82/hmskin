#ifndef __HM_WCMP_RUNTIME_H__
#define __HM_WCMP_RUNTIME_H__
#include <windows.h>
#include "win\hm_export_defs.h"
#include "win\paint_system\hm_ps_drawtool_i.h"   // hm_box_radius
#include "win\wcmp\hm_wxss.h"   // HM_CSS_IMG_MODE ( <image mode> )

class hm_css_node;
struct hm_css_style;
class hm_wcmp_doc;
class hm_uiroot;
class hm_keel_obj;
class hm_layoutdecoder_css;

// an element's corner radii as its style declares them ( logical px, or a
// percentage of its box ); all 0 when it has none
HMLIB_API hm_box_radius hm_wcmp_radius_of( const hm_css_style& s );

// how the style places its background picture: background-size / position /
// repeat as hm_rs_uires_pic resolves them ( logical px and percentages )
HMLIB_API hm_bg_fit hm_wcmp_bgfit_of( const hm_css_style& s );
// how an <image mode> places its picture ( aspectFit = contain, aspectFill = cover, the
// crop modes unscaled at their region; stretch otherwise )
HMLIB_API hm_bg_fit hm_wcmp_imgfit_of( HM_CSS_IMG_MODE eMode );
// a css mask image's placement in its element: mask-size / position / repeat read like a background's
HMLIB_API hm_bg_fit hm_wcmp_maskfit_of( const hm_css_style& s );

// the engine objects of a page skin, all derived from its document ( ids
// by hm_wcmp_ids.h ). each section loader's load( hm_manifest_wcmp* ) calls
// its own part, and hm_wcmp_render visits the document with the registered
// chain again after the data changed ( the tree is bound anew and
// everything is brought up to date IN PLACE ). what a node needs is written
// here once - nowhere else.

// the resources the bound tree uses now ( a booked id is skipped )
HMLIB_API bool hm_wcmp_sync_pics( hm_wcmp_doc& doc );
HMLIB_API bool hm_wcmp_sync_fonts( hm_wcmp_doc& doc );
HMLIB_API bool hm_wcmp_sync_colors( hm_wcmp_doc& doc );
// the WMPs: a surface per element ( a <button> with its states, every other
// element one district - empty allowed ), and on the page root the page
// controller and the two triggers ( once ). an existing WMP is refilled
bool HMLIB_API hm_wcmp_sync_wmps( hm_wcmp_doc& doc, hm_uiroot* pUIRoot );
// an element's surface WMP ( hm_wcmp_sync_wmps creates it ) joins its keelobj
bool HMLIB_API hm_wcmp_attach_surface( hm_uiroot* pUIRoot, hm_keel_obj* pKeelObj, unsigned int uNodeId );
// the element under a point of the page window ( client px ): the deepest
// box there that is rendered now, later siblings on top - a scroll-view
// shows only what lies inside its own box. a fixed box lies on top of
// everything and is never cut by a scroll-view: asked first. ppUnclipped (
// optional ) gets the deepest box ignoring that, i.e. the one a scroll hides
// there. NULL = none. asked of the page in front ( doc/WCMP.md section 10 ),
// or of the page in slot uPageIndex
HMLIB_API hm_css_node* hm_wcmp_hit_test( hm_uiroot* pUIRoot, const POINT& ptClient, hm_css_node** ppUnclipped = NULL );
HMLIB_API hm_css_node* hm_wcmp_hit_test_at( hm_uiroot* pUIRoot, unsigned int uPageIndex, const POINT& ptClient,
                                            hm_css_node** ppUnclipped = NULL );
// the page root's decoder: the one holding the document - the page in front's,
// or the one in slot uPageIndex ( NULL = no such page )
HMLIB_API hm_layoutdecoder_css* hm_wcmp_page_decoder( hm_uiroot* pUIRoot );
HMLIB_API hm_layoutdecoder_css* hm_wcmp_page_decoder_at( hm_uiroot* pUIRoot, unsigned int uPageIndex );
// the page window tells its size ( client px -> logical ): the viewport every
// rpx / vw / vh of every alive page resolves against. true = the page in
// front's changed ( its styles are stale until the next bind ); false = no
// page window, a minimized one, or the size it already has
bool HMLIB_API hm_wcmp_sync_viewport( hm_uiroot* pUIRoot );
// a re-render of the page in front, or of the page in slot uPageIndex: bind,
// resources, visibility, surfaces, the layout, the repaint
bool HMLIB_API hm_wcmp_render( hm_uiroot* pUIRoot );
bool HMLIB_API hm_wcmp_render_at( hm_uiroot* pUIRoot, unsigned int uPageIndex );

#endif //__HM_WCMP_RUNTIME_H__
