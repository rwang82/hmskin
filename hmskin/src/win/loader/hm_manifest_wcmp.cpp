#include "stdafx.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_loader_base.h"
#include "win\wcmp\hm_wxml.h"
#include "hmskin.h"
#include <vector>

#define HM_WCMP_DESIGN_WIDTH ( 375.0 )  // logical px of the full-screen phone page ( rpx base )
#define HM_WCMP_DESIGN_HEIGHT ( 667.0 )

// the page's DOCUMENT is built here and nothing else: every section loader
// reads its own part of the css tree ( doc/WCMP.md ).

// base-library component defaults: below every author style
static const TCHAR s_szBuiltinWxss[] =
	_T( "button { display: block; position: relative; margin-left: auto; margin-right: auto;" )
	_T( " padding-left: 14px; padding-right: 14px; box-sizing: border-box; font-size: 18px;" )
	_T( " text-align: center; line-height: 2.55555556; overflow: hidden; color: #000000; background-color: #f8f8f8; }" )
	_T( "input { display: block; overflow: hidden; }" )
	// the disabled look ( WeChat: button[disabled] ); a class the engine adds, written
	// twice so it outranks the author's class rules like the attribute selector does
	_T( "." HM_WXSS_BTN_DISABLED_CLS "." HM_WXSS_BTN_DISABLED_CLS " { color: #aeaeae; background-color: #f7f7f7; }" );

hm_manifest_wcmp::hm_manifest_wcmp( const TCHAR* szManifestFilePath )
: m_strPagePath( szManifestFilePath ? szManifestFilePath : _T( "" ) )
, m_bAvailable( false )
, m_bPrepared( false )
, m_bPreparedOk( false )
, m_pCssRoot( NULL )
, m_dDesignWidth( HM_WCMP_DESIGN_WIDTH )
, m_dDesignHeight( HM_WCMP_DESIGN_HEIGHT ) {
	size_t p = m_strPagePath.find_last_of( _T( '.' ) );
	m_bAvailable = !m_strPagePath.empty()
	               && p != std::basic_string< TCHAR >::npos && m_strPagePath.compare( p, 5, _T( ".wxml" ) ) == 0
	               && _taccess( m_strPagePath.c_str(), 0 ) == 0;
}

hm_manifest_wcmp::~hm_manifest_wcmp() {
	delete m_pCssRoot;
}

bool hm_manifest_wcmp::isAvailable() {
	return m_bAvailable;
}

bool hm_manifest_wcmp::visit( hm_loader_base* pLoader, hm_uiroot* pHMUIRoot ) {
	if ( !pLoader || !pHMUIRoot )
		return false;
	if ( !m_bPrepared ) {
		m_bPrepared = true;   // hm_manifest_loader visits once per section loader
		m_bPreparedOk = _prepare();
	}
	if ( !m_bPreparedOk )
		return false;
	return pLoader->load( this, pHMUIRoot );
}

hm_wxss_string hm_manifest_wcmp::resolvePath( const hm_wxss_string& strSrc ) const {
	if ( !strSrc.empty() && ( strSrc[ 0 ] == _T( '/' ) || strSrc[ 0 ] == _T( '\\' ) ) )
		return m_strRoot + strSrc.substr( 1 );
	return m_strPageDir + strSrc;
}

hm_css_node* hm_manifest_wcmp::detachCssRoot() {
	hm_css_node* pRoot = m_pCssRoot;
	m_pCssRoot = NULL;
	return pRoot;
}

// pre-order: the page root first, every parent before its children
void hm_manifest_wcmp::_indexNodes( hm_css_node* pNode ) {
	m_nodes.push_back( pNode );
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_indexNodes( pNode->m_containerChildren[ i ] );
}

// the document: the page as hm_wxml reads it ( markup + styles in cascade
// order ), the builtin component defaults below every author style
bool hm_manifest_wcmp::_prepare() {
	hm_wxml_page page;
	if ( !hm_wxml_load_page( m_strPagePath.c_str(), page ) )
		return false;
	m_strPageDir = page.m_strPageDir;
	m_strRoot = page.m_strRoot;
	hm_wxss_parse( s_szBuiltinWxss, m_sheet );
	for ( size_t i = 0; i < page.m_styles.size(); ++i )
		hm_wxss_parse( page.m_styles[ i ].c_str(), m_sheet );
	m_pCssRoot = new hm_css_node();
	m_pCssRoot->m_strTag = _T( "page" );
	if ( !hm_wxml_parse( page.m_strMarkup.c_str(), m_pCssRoot, page.m_ctx ) )
		::OutputDebugString( _T( "hmskin: page markup is not balanced, the rest of it is used as parsed.\n" ) );
	if ( !hm_wxss_compute( m_sheet, m_pCssRoot, m_dDesignWidth, m_dDesignHeight ) )
		return false;
	hm_wxss_compute_states( m_sheet, m_pCssRoot, m_dDesignWidth, m_dDesignHeight );
	_indexNodes( m_pCssRoot );
	return true;
}
