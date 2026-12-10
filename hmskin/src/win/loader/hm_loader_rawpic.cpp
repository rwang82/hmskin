#include "stdafx.h"
#include "win\loader\hm_loader_rawpic.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_wcmp_ids.h"
#include <string>
#include "tchar.h"
#include <io.h>
#include "win\hm_win_misc.h"
#include "win\resource_system\hm_rs_rawres_base.h"

static BOOL getRealPath( const std::string& strDirPathFromManifest, std::basic_string< TCHAR >& strRealPath );

hm_loader_rawpic::hm_loader_rawpic() {

}

hm_loader_rawpic::~hm_loader_rawpic() {

}

bool hm_loader_rawpic::load( hm_manifest_json* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData || !pManifestData->isAvailable() )
		return false;
	Json::Value valTmp;
	Json::Value manifestRawPicVal;
	Json::Value aryPicFilesVal;
	Json::Value valPicFile;
	std::string strTmp;
	std::basic_string< TCHAR > strImageDirPath;
	std::basic_string< TCHAR > strPicFileName;
	std::basic_string< TCHAR > strImageFilePath;
	hm_rs_rawres_pic_factory::obj_id_type RawPicId;
	unsigned int uIndex, uCount;
	
	Json::Value& rootVal = pManifestData->getRootVal();
	manifestRawPicVal = rootVal["RawPic"];
	if ( manifestRawPicVal.isNull() )
		return false;
	// get image file directory path.
	valTmp = manifestRawPicVal["DirPath"];
	if ( !valTmp.isString() )
		return false;
	strTmp = valTmp.asString();
	if ( !getRealPath( strTmp, strImageDirPath ) )
		return false;
	
	//
	aryPicFilesVal = manifestRawPicVal["PicFiles"];
	if ( !aryPicFilesVal.isArray() )
		return false;

	uCount = aryPicFilesVal.size();
	for ( uIndex = 0; uIndex!=uCount; ++uIndex ) {
		valPicFile = aryPicFilesVal[ uIndex ];

		// get RawPicId
		valTmp = valPicFile["id"];
		if ( !valTmp.isInt() )
			return false;
		RawPicId = valTmp.asInt();

		// get file name
		valTmp = valPicFile["name"];
		if ( !valTmp.isString() )
			return false;
		strTmp = valTmp.asString();
		if ( !MultiByteToTChar( strTmp, strPicFileName ) )
			return false;
		strImageFilePath = strImageDirPath;
		strImageFilePath += _T("\\");
		strImageFilePath += strPicFileName;

		//
		if ( 0 != _taccess( strImageFilePath.c_str(), 0 ) )
			return false;

		//
		if ( !RAWPICFACTORY_INSTANCE->createObj< hm_rs_rawres_pic >( (hm_rs_rawres_pic_factory::obj_id_type)RawPicId, strImageFilePath.c_str() ) )
			return false;
	}
	
	return true;
}

BOOL getRealPath( const std::string& strDirPathFromManifest, std::basic_string< TCHAR >& strRealPath ) {
	// check absolute path
	if ( strchr( strDirPathFromManifest.c_str(), ':' ) ) {
		if ( 0 == _access( strDirPathFromManifest.c_str(), 0 ) ) {
			return MultiByteToTChar( strDirPathFromManifest, strRealPath );
		} else {
			return FALSE;
		}
	}
	
	// check relative path
	std::basic_string< TCHAR > tstrRelativePath;
	std::basic_string< TCHAR > strCurModuleDirPath;
	if ( !MultiByteToTChar( strDirPathFromManifest, tstrRelativePath ) )
		return FALSE;
	if ( !GetCurModuleDirPath( strCurModuleDirPath ) )
		return FALSE;
	strRealPath = strCurModuleDirPath;
	strRealPath += _T("\\");
	strRealPath += tstrRelativePath;
	
	return ( 0 == _taccess( strRealPath.c_str(), 0 ) );
}

// the page's images: background images and <image> srcs that exist on disk
// ( data bindings and data: urls resolve to nothing )
static void _CreatePic( hm_manifest_wcmp* pManifestData, const hm_wxss_string& strSrc ) {
	if ( strSrc.empty() )
		return;
	hm_wxss_string strPath = pManifestData->resolvePath( strSrc );
	unsigned int uIdPic = hm_wcmp_pic_id( strPath.c_str() );   // 0 = not on disk
	if ( uIdPic && !RAWPICFACTORY_INSTANCE->getObj( uIdPic ) )
		RAWPICFACTORY_INSTANCE->createObj< hm_rs_rawres_pic, const TCHAR* >( uIdPic, strPath.c_str() );
}

bool hm_loader_rawpic::load( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData || !pHMUIRoot ) return false;
	for ( size_t i = 0; i < pManifestData->getNodeCount(); ++i ) {
		hm_css_node* pNode = pManifestData->getNode( i );
		if ( !pNode->m_style.m_strBackgroundImage.empty() )
			_CreatePic( pManifestData, pNode->m_style.m_strBackgroundImage );
		if ( pNode->m_strTag == _T( "image" ) )
			_CreatePic( pManifestData, pNode->m_strSrc );
	}
	return true;
}