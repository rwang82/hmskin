#ifndef __HM_WXML_H__
#define __HM_WXML_H__
#include <windows.h>
#include <map>
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_wxss.h"

// WeChat mini-program WXML subset -> hm_css_node tree ( step 2 of the wcmp
// skin source ). parsing is pure: the caller preloads the text of every
// custom component. data bindings are NOT evaluated here ( step 3 ):
// "{{...}}" is stripped from attribute values and text. the wx:if / wx:elif /
// wx:else sibling chains and hidden are decided as far as no data allows:
// literal true / false, literal props of the enclosing component, bare data
// fields ( unset = false ); every other expression counts as true and
// wx:for renders once.

struct HMLIB_API hm_wxml_ctx {
	// tag -> wxml text of the custom component ( page json usingComponents )
	std::map< hm_wxss_string, hm_wxss_string > m_mapComponents;
};

// one page of a mini-program PROJECT with everything it references: the
// page's markup, the wxss texts in cascade order ( app.wxss < the used
// components' wxss < the page's own ) and the components' markup
struct HMLIB_API hm_wxml_page {
	hm_wxml_ctx m_ctx;                     // custom components: tag -> wxml text
	std::vector< hm_wxss_string > m_styles;
	hm_wxss_string m_strMarkup;
	hm_wxss_string m_strPageDir;           // trailing separator
	hm_wxss_string m_strRoot;              // the directory holding app.json
};

// reads the page named by its .wxml path: "usingComponents" of the page /
// component json files ( recursively ), app.wxss, every wxss and wxml
// involved. missing optional files are skipped; false = the page's own
// wxml cannot be read.
bool HMLIB_API hm_wxml_load_page( const TCHAR* szPagePath, hm_wxml_page& page );

// szText's top-level elements become children of pRoot ( pRoot = the page ).
// false = the markup is not balanced ( a mismatched closing tag, a truncated
// element ); the nodes parsed so far stay under pRoot.
bool HMLIB_API hm_wxml_parse( const TCHAR* szText, hm_css_node* pRoot, const hm_wxml_ctx& ctx );

#endif //__HM_WXML_H__
