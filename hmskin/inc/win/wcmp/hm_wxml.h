#ifndef __HM_WXML_H__
#define __HM_WXML_H__
#include <windows.h>
#include <map>
#include <vector>
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_wxss.h"

// WeChat mini-program WXML subset -> hm_css_node tree ( step 2 of the wcmp
// skin source ). parsing is pure: the caller preloads the text of every
// custom component. the parser builds STRUCTURE only: every element goes
// into the tree, wx:if / hidden / "{{ ... }}" stay as written ( hm_wcmp_doc
// decides them against the data ). <block> and <page-meta> are transparent
// nodes, a <wxs> module is skipped.

// a custom component's style facts ( its json's "styleIsolation"; the
// defaults are WeChat's ). its markup and wxss belong to the scope m_uScope
// ( by path: every use of the component shares it ); its class rules reach
// whoever accepts shared styles only when `shared`; page and shared styles
// reach its own nodes when it is apply-shared or shared
struct HMLIB_API hm_wxml_component {
	unsigned int m_uScope;
	bool m_bShared;          // styleIsolation == shared
	bool m_bAcceptShared;    // apply-shared or shared
	hm_wxml_component() : m_uScope( 0 ), m_bShared( false ), m_bAcceptShared( false ) {}
};

struct HMLIB_API hm_wxml_ctx {
	// tag -> wxml text of the custom component ( page json usingComponents )
	std::map< hm_wxss_string, hm_wxss_string > m_mapComponents;
	std::map< hm_wxss_string, hm_wxml_component > m_mapStyles;   // tag -> its style scope and isolation
	std::vector< hm_wxss_string > m_strScopes;                  // scope n = m_strScopes[ n - 1 ] ( a component path ); filled while loading
};

// one stylesheet and who wrote it
struct HMLIB_API hm_wxml_style {
	hm_wxss_string m_strText;
	unsigned int m_uScope;                 // 0 = the page, n = a component
	bool m_bShared;                        // its class rules reach every node that accepts shared styles
	hm_wxml_style() : m_uScope( 0 ), m_bShared( true ) {}
	hm_wxml_style( const hm_wxss_string& strText, unsigned int uScope, bool bShared )
	: m_strText( strText ), m_uScope( uScope ), m_bShared( bShared ) {}
};

// one page of a mini-program PROJECT with everything it references: the
// page's markup, the wxss texts in cascade order ( app.wxss < the page's
// own < the components' - measured in WeChat's devtools ) and the
// components' markup
struct HMLIB_API hm_wxml_page {
	hm_wxml_ctx m_ctx;                     // custom components: tag -> wxml text, and their style scopes
	std::vector< hm_wxml_style > m_styles;
	hm_wxss_string m_strMarkup;
	hm_wxss_string m_strPageDir;           // trailing separator
	hm_wxss_string m_strRoot;              // the directory holding app.json
	bool m_bAppStyles;                     // page-isolated / page-apply-shared / page-shared: app.wxss is off in this page
	bool m_bPageAcceptShared;              // page-isolated: the page's own nodes take no shared class styles
	bool m_bTabBar;                        // app.json's tabBar is custom and lists this page: it gets custom-tab-bar/index ( registered under the tag "tab-bar" )
	bool m_bStyleV2;                       // app.json's "style": "v2": the base library's newer component looks ( the button's )
	hm_wxml_page() : m_bAppStyles( true ), m_bPageAcceptShared( true ), m_bTabBar( false ), m_bStyleV2( false ) {}
};

// reads the page named by its .wxml path: "usingComponents" of the page /
// component json files ( recursively ), app.wxss, every wxss and wxml
// involved - and app.json's tabBar ( which says whether the page is a tab
// page: then the custom tab bar component is registered too ) and style.
// missing optional files are skipped; false = the page's own wxml cannot
// be read.
bool HMLIB_API hm_wxml_load_page( const TCHAR* szPagePath, hm_wxml_page& page );

// szText's top-level elements become children of pRoot ( pRoot = the page ),
// bound as without data. false = the markup is not balanced ( a mismatched
// closing tag, a truncated element ); the nodes parsed so far stay under
// pRoot.
// uScope / bAcceptShared = the style scope the top-level elements are written
// in ( the page's: 0 / whether its nodes take shared class styles )
bool HMLIB_API hm_wxml_parse( const TCHAR* szText, hm_css_node* pRoot, const hm_wxml_ctx& ctx,
                              unsigned int uScope = 0, bool bAcceptShared = true );

// a custom component's usage with no markup of its own - as "<tag/>" written
// at the end of pParent would parse: the HOST node becomes pParent's last
// child, the component's markup below it. not bound ( the document binds ).
// NULL = the context does not know the tag ( no markup was read for it )
HMLIB_API hm_css_node* hm_wxml_spawn( const TCHAR* szTag, hm_css_node* pParent, const hm_wxml_ctx& ctx,
                                      unsigned int uScope = 0, bool bAcceptShared = true );

#endif //__HM_WXML_H__
