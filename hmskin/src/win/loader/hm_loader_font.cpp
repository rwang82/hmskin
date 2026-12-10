#include "stdafx.h"
#include "win\loader\hm_loader_font.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_wcmp_ids.h"
#include "win\wcmp\hm_css_layout.h"
#include "win\frame\hm_uiroot.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "win\hm_win_misc.h"

hm_loader_font::hm_loader_font() {

}

hm_loader_font::~hm_loader_font() {

}

bool hm_loader_font::load( hm_manifest_json* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData ) return false;
	Json::Value& rootVal = pManifestData->getRootVal();
	Json::Value aryFontVal;
	Json::Value fontVal;
	Json::Value valTmp;
	unsigned int uIndex, uCount;
	int nIdResFont;
	int nFontStyle;
	int nFontUnit;
	int nFontSize;
	std::string strTmp;
	std::basic_string< TCHAR > tstrFaceName;
	hm_rs_font_param fontParam;

	aryFontVal = rootVal[ "Font" ];
	if ( aryFontVal.isNull() )
		return false;
	if ( !aryFontVal.isArray() )
		return false;

	uCount = aryFontVal.size();
	for ( uIndex = 0; uIndex<uCount; ++uIndex ) {
		fontVal = aryFontVal[ uIndex ];
		if ( !fontVal.isObject() )
			return false;

		// id
		valTmp = fontVal["id"];
		if ( !valTmp.isInt() )
			return false;
		nIdResFont = valTmp.asInt();

		// face name
		valTmp = fontVal["FaceName"];
		if ( !valTmp.isString() )
			return false;
		strTmp = valTmp.asString();
		if ( !MultiByteToTChar( strTmp, tstrFaceName ) )
			return false;

		// style
		valTmp = fontVal["Style"];
		if ( !valTmp.isString() )
			return false;
		strTmp = valTmp.asString();
		if ( strcmp( "REGULAR", strTmp.c_str() ) == 0 ) {
			nFontStyle = FONTSTYLE_REGULAR;
		} else if ( strcmp( "BOLD", strTmp.c_str() ) == 0 ) {
			nFontStyle = FONTSTYLE_BOLD;
		} else if ( strcmp( "ITALIC", strTmp.c_str() ) == 0 ) {
			nFontStyle = FONTSTYLE_ITALIC;
		} else {
			return false;
		}

		// SizeUnit
		valTmp = fontVal["SizeUnit"];
		if ( !valTmp.isString() )
			return false;
		strTmp = valTmp.asString();
		if ( strcmp( "POINT", strTmp.c_str() ) == 0 ) {
			nFontUnit = FONTUNIT_POINT;
		} else if ( strcmp( "PIXEL", strTmp.c_str() ) == 0 ) {
			nFontUnit = FONTUNIT_PIXEL;
		} else {
			return false;
		}

		// Size
		valTmp = fontVal["Size"];
		if ( !valTmp.isInt() )
			return false;
		nFontSize = valTmp.asInt();  // NOT scaled: GDI+ Graphics reports the REAL display DPI ( probe: 120 @125% ) and converts POINTS natively - scaling here double-sizes

		//
		fontParam.m_strFaceName = tstrFaceName;
		fontParam.m_uFlagStyle = nFontStyle;
		fontParam.m_uFlagSizeUnit = nFontUnit;
		fontParam.m_uSize = nFontSize;
		RAWFONTFACTORY_INSTANCE->createObj< hm_rs_rawres_font, hm_rs_font_param >( nIdResFont, fontParam );
	}
	
	
	

	return true;
}

// the font of one look under the face every text of this page resolved to;
// true = it existed already ( the same face, px, weight serves every text )
static bool _CreateFont( const hm_css_style& s, const TCHAR* szFace ) {
	bool bBold = ( s.m_nFontWeight >= 600 );
	unsigned int uPx = hm_wcmp_font_px( s.m_dFontSize );
	unsigned int uIdFont = hm_wcmp_font_id( szFace, uPx, bBold );
	if ( RAWFONTFACTORY_INSTANCE->getObj( uIdFont ) )
		return true;
	hm_rs_font_param param;
	param.m_strFaceName = szFace;
	param.m_uSize = uPx;
	param.m_uFlagSizeUnit = FONTUNIT_PIXEL;
	param.m_uFlagStyle = bBold ? FONTSTYLE_BOLD : FONTSTYLE_REGULAR;
	RAWFONTFACTORY_INSTANCE->createObj< hm_rs_rawres_font, hm_rs_font_param >( uIdFont, param );
	return false;
}

// the page's fonts: every ( device px, weight ) its texts use, a button's
// pressed / disabled looks included
bool hm_loader_font::load( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData || !pHMUIRoot ) return false;
	for ( size_t i = 0; i < pManifestData->getNodeCount(); ++i ) {
		hm_css_node* pNode = pManifestData->getNode( i );
		if ( !pNode->IsTextLeaf() )
			continue;
		const TCHAR* szFace = hm_css_resolve_font_family( pNode->m_style.m_strFontFamily );
		_CreateFont( pNode->m_style, szFace );
		for ( size_t k = 0; k < pNode->m_stateStyles.size(); ++k )
			_CreateFont( pNode->m_stateStyles[ k ], szFace );
	}
	return true;
}
