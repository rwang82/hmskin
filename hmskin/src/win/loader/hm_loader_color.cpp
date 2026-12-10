#include "stdafx.h"
#include "win\loader\hm_loader_color.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_wcmp_ids.h"
#include "win\resource_system\hm_rs_rawres_base.h"

hm_loader_color::hm_loader_color() {}
hm_loader_color::~hm_loader_color() {}

bool hm_loader_color::load( hm_manifest_json* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData ) return false;
	Json::Value& rootVal = pManifestData->getRootVal();
	Json::Value aryColorVal;
	Json::Value colorVal;
	Json::Value valTmp;
	unsigned int uIndex, uCount;
	int RVal, GVal, BVal; // , AVal;
	hm_rawres_color_factory::obj_id_type idResColor;

	aryColorVal = rootVal["Color"];
	if ( aryColorVal.isNull() )
		return false;
	if ( !aryColorVal.isArray() )
		return false;

	uCount = aryColorVal.size();
	for ( uIndex = 0; uIndex < uCount; ++uIndex ) {
		colorVal = aryColorVal[ uIndex ];
		if ( !colorVal.isObject() )
			return false;

		// id 
		valTmp = colorVal["id"];
		if ( !valTmp.isInt() )
			return false;
		idResColor = valTmp.asInt();

		// R Value
		valTmp = colorVal["R"];
		if ( !valTmp.isInt() )
			return false;
		RVal = valTmp.asInt();

		// G Value
		valTmp = colorVal["G"];
		if ( !valTmp.isInt() )
			return false;
		GVal = valTmp.asInt();

		// B Value
		valTmp = colorVal["B"];
		if ( !valTmp.isInt() )
			return false;
		BVal = valTmp.asInt();

		RAWCOLORFACTORY_INSTANCE->createObj< hm_rs_rawres_color, COLORREF >( idResColor, RGB( RVal, GVal, BVal ) );
	}
	
	
	return true;
}

// the page's colors: every background and every text color
bool hm_loader_color::load( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData || !pHMUIRoot ) return false;
	for ( size_t i = 0; i < pManifestData->getNodeCount(); ++i ) {
		hm_css_node* pNode = pManifestData->getNode( i );
		COLORREF aryClr[ 8 ];
		int nClr = 0;
		if ( pNode->m_style.m_bBackground )
			aryClr[ nClr++ ] = pNode->m_style.m_clrBackground;
		if ( pNode->IsTextLeaf() )
			aryClr[ nClr++ ] = pNode->m_style.m_clrText;
		for ( size_t k = 0; k < pNode->m_stateStyles.size() && nClr < 7; ++k ) {   // a button's pressed / disabled looks
			if ( pNode->m_stateStyles[ k ].m_bBackground )
				aryClr[ nClr++ ] = pNode->m_stateStyles[ k ].m_clrBackground;
			aryClr[ nClr++ ] = pNode->m_stateStyles[ k ].m_clrText;
		}
		for ( int c = 0; c < nClr; ++c ) {
			unsigned int uIdColor = hm_wcmp_color_id( aryClr[ c ] );
			if ( !RAWCOLORFACTORY_INSTANCE->getObj( uIdColor ) )
				RAWCOLORFACTORY_INSTANCE->createObj< hm_rs_rawres_color, COLORREF >( uIdColor, aryClr[ c ] );
		}
	}
	return true;
}