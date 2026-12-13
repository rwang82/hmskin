#ifndef __HM_WCMP_RUNTIME_H__
#define __HM_WCMP_RUNTIME_H__
#include <windows.h>
#include "win\hm_export_defs.h"

class hm_css_node;
class hm_wcmp_doc;
class hm_uiroot;
class hm_keel_obj;
class hm_layoutdecoder_css;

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
// shows only what lies inside its own box. ppUnclipped ( optional ) gets the
// deepest box ignoring that, i.e. the one a scroll hides there. NULL = none
HMLIB_API hm_css_node* hm_wcmp_hit_test( hm_uiroot* pUIRoot, const POINT& ptClient, hm_css_node** ppUnclipped = NULL );
// the page root's decoder: the one holding the document ( NULL = no page )
HMLIB_API hm_layoutdecoder_css* hm_wcmp_page_decoder( hm_uiroot* pUIRoot );
// a re-render: bind, resources, visibility, surfaces, the layout, the repaint
bool HMLIB_API hm_wcmp_render( hm_uiroot* pUIRoot );

#endif //__HM_WCMP_RUNTIME_H__
