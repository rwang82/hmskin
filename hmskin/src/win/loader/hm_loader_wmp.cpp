#include "stdafx.h"
#include "win\frame\hm_uiroot.h"
#include "win\loader\hm_loader_wmp.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_wcmp_ids.h"
#include "win\wcmp\hm_css_layout.h"
#include "win\loader\hm_wmp_loader_depot.h"
#include "win\loader\hm_wmp_loader_base.h"
#include "AtlConv.h"
#include <assert.h>

hm_loader_wmp::hm_loader_wmp()
: m_pWMPLoaderDepot( new hm_wmp_loader_depot() ) {

}

hm_loader_wmp::~hm_loader_wmp() {
	if ( m_pWMPLoaderDepot ) {
		delete m_pWMPLoaderDepot;
		m_pWMPLoaderDepot = NULL;
	}
}

bool hm_loader_wmp::load( hm_manifest_json* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData || !pHMUIRoot ) return false;
	Json::Value& rootVal = pManifestData->getRootVal();
	Json::Value aryWMPVal;
	Json::Value wmpVal;
	Json::Value valTmp;
	unsigned int uIndex, uCount;
	hm_wndmsgprocessor_i* pWMPNew = NULL;
	hm_wmp_loader_base* pWMPLoader = NULL;

	aryWMPVal = rootVal[ "WndMsgProcessor" ];
	if ( !aryWMPVal.isArray() ) {
		assert( FALSE );
		return false;
	}
	uCount = aryWMPVal.size();
	for ( uIndex = 0; uIndex < uCount; ++uIndex ) {
		wmpVal = aryWMPVal[ uIndex ];
		if ( !wmpVal.isObject() ) {
			assert( FALSE );
			return false;
		}
		// get pWMPLoader.
		pWMPLoader = m_pWMPLoaderDepot->getWMPLoader( wmpVal );
		if ( !pWMPLoader ) {
			HM_LOADER_SKIP();
			continue;
		}
		// create pWMPNew.
		pWMPNew = pWMPLoader->createWMP( wmpVal, pHMUIRoot );
		if ( !pWMPNew ) {
			HM_LOADER_SKIP();
			continue;
		}
	}

	return true;
}

static void _PushShowObj( std::vector< hm_wcmp_showobj >& showobjs, hm_wcmp_showobj::TYPE eType, unsigned int uRawId ) {
	hm_wcmp_showobj so;
	so.m_eType = eType;
	so.m_uRawId = uRawId;
	showobjs.push_back( so );
}

static hm_wxss_string _Attr( const hm_css_node* pNode, const TCHAR* szName ) {
	std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.find( szName );
	return ( it == pNode->m_mapAttrs.end() ) ? hm_wxss_string() : it->second;
}

// an attribute that is simply present, or a literal {{true}} ( a data
// binding nobody can decide yet counts as not set )
static bool _AttrTrue( const hm_css_node* pNode, const TCHAR* szName ) {
	std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.find( szName );
	if ( it == pNode->m_mapAttrs.end() )
		return false;
	hm_wxss_string v = it->second;
	size_t l = v.find_first_not_of( _T( " \t\r\n" ) );
	if ( l == hm_wxss_string::npos )
		return true;   // present without a value
	size_t r = v.find_last_not_of( _T( " \t\r\n" ) );
	v = v.substr( l, r - l + 1 );
	if ( v.compare( 0, 2, _T( "{{" ) ) == 0 && v.compare( v.size() - 2, 2, _T( "}}" ) ) == 0 )
		return v.substr( 2, v.size() - 4 ) == _T( "true" );
	return false;
}

// the layers of one look, in this order: background ( image, color ), an
// <image> src, the text
static void _PushSurface( hm_manifest_wcmp* pManifestData, hm_css_node* pNode, const hm_css_style& s,
                          std::vector< hm_wcmp_showobj >& showobjs ) {
	unsigned int uPicBg = 0, uPic = 0;
	if ( !s.m_strBackgroundImage.empty() )   // "background: url(..)" alone sets no color flag
		uPicBg = hm_wcmp_pic_id( pManifestData->resolvePath( s.m_strBackgroundImage ).c_str() );   // 0 = not on disk
	if ( pNode->m_strTag == _T( "image" ) && !pNode->m_strSrc.empty() )
		uPic = hm_wcmp_pic_id( pManifestData->resolvePath( pNode->m_strSrc ).c_str() );
	if ( uPicBg )
		_PushShowObj( showobjs, hm_wcmp_showobj::PIC, uPicBg );
	if ( s.m_bBackground )
		_PushShowObj( showobjs, hm_wcmp_showobj::COLOR, hm_wcmp_color_id( s.m_clrBackground ) );
	if ( uPic )
		_PushShowObj( showobjs, hm_wcmp_showobj::PIC, uPic );
	if ( pNode->IsTextLeaf() ) {
		hm_wcmp_showobj so;
		so.m_eType = hm_wcmp_showobj::TEXT;
		so.m_strText = pNode->m_strText;
		so.m_uFontId = hm_wcmp_font_id( hm_css_resolve_font_family( s.m_strFontFamily ), hm_wcmp_font_px( s.m_dFontSize ), s.m_nFontWeight >= 600 );
		so.m_uColorId = hm_wcmp_color_id( s.m_clrText );
		so.m_nAlignment = ( s.m_eTextAlign == HM_CSS_TEXT_ALIGN_CENTER ) ? 1 : ( ( s.m_eTextAlign == HM_CSS_TEXT_ALIGN_RIGHT ) ? 2 : 0 );
		showobjs.push_back( so );
	}
}

// a page element as a WMP. the class follows the content: text ->
// hm_wmp_static, a bare surface -> hm_wmp_bkgnd, <button> -> hm_wmp_button
// with its four states ( further control kinds join here ). every look is
// read from the document - the resource loaders booked what they use
static bool _DescribeWMP( hm_manifest_wcmp* pManifestData, hm_css_node* pNode, hm_wcmp_wmp& wmp ) {
	const hm_css_style& s = pNode->m_style;
	if ( pNode->m_strTag == _T( "button" ) && pNode->m_stateStyles.size() >= 2 ) {
		// four states: the look, the pressed look ( hm_wxss_compute_states
		// resolved hover-class / the default darkening ), the disabled look
		wmp.m_districts.resize( 4 );
		for ( int k = 0; k < 4; ++k )
			wmp.m_districts[ k ].m_nId = k;
		_PushSurface( pManifestData, pNode, s, wmp.m_districts[ 0 ].m_showobjs );
		_PushSurface( pManifestData, pNode, pNode->m_stateStyles[ 0 ], wmp.m_districts[ 1 ].m_showobjs );
		wmp.m_districts[ 2 ].m_showobjs = wmp.m_districts[ 1 ].m_showobjs;
		_PushSurface( pManifestData, pNode, pNode->m_stateStyles[ 1 ], wmp.m_districts[ 3 ].m_showobjs );
		wmp.m_bDisabled = _AttrTrue( pNode, _T( "disabled" ) );
		wmp.m_szClsName = _T( "hm_wmp_button" );
		return true;
	}
	wmp.m_districts.resize( 1 );
	_PushSurface( pManifestData, pNode, s, wmp.m_districts[ 0 ].m_showobjs );
	if ( wmp.m_districts[ 0 ].m_showobjs.empty() )
		return false;   // a bare container: no WMP
	wmp.m_szClsName = pNode->IsTextLeaf() ? _T( "hm_wmp_static" ) : _T( "hm_wmp_bkgnd" );
	return true;
}

bool hm_loader_wmp::load( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData || !pHMUIRoot ) return false;
	for ( size_t i = 0; i < pManifestData->getNodeCount(); ++i ) {
		hm_css_node* pNode = pManifestData->getNode( i );
		hm_wcmp_wmp wmp;
		if ( !_DescribeWMP( pManifestData, pNode, wmp ) )
			continue;
		wmp.m_uId = HM_WCMP_WMPID_SURFACE_BASE + (unsigned int)i;
		hm_wmp_loader_base* pWMPLoader = m_pWMPLoaderDepot->getWMPLoader( wmp.m_szClsName );
		if ( !pWMPLoader || !pWMPLoader->createWMP( wmp, pHMUIRoot ) ) {
			HM_LOADER_SKIP();
		}
	}
	// the page root also re-lays the tree out and paints it
	hm_css_node* pRoot = pManifestData->getNode( 0 );
	if ( pRoot ) {
		static const TCHAR* s_aryTrigger[] = { _T( "hm_wmp_layouttrigger" ), _T( "hm_wmp_drawtrigger" ) };
		for ( int t = 0; t < 2; ++t ) {
			hm_wcmp_wmp wmp;
			wmp.m_uId = ( t == 0 ) ? HM_WCMP_WMPID_LAYOUTTRIGGER : HM_WCMP_WMPID_DRAWTRIGGER;
			wmp.m_szClsName = s_aryTrigger[ t ];
			hm_wmp_loader_base* pWMPLoader = m_pWMPLoaderDepot->getWMPLoader( s_aryTrigger[ t ] );
			if ( !pWMPLoader || !pWMPLoader->createWMP( wmp, pHMUIRoot ) )
				HM_LOADER_SKIP();
		}
	}
	return true;
}
