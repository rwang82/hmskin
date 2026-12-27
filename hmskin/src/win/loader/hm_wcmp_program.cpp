#include "stdafx.h"
#include "win\loader\hm_wcmp_program.h"
#include "win\loader\hm_wcmp_ids.h"
#include "win\frame\hm_uiroot.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\hm_win_misc.h"
#include "json.h"
#include <io.h>
#include <map>

typedef std::basic_string< TCHAR > _str;

static bool _ReadFile( const TCHAR* szPath, std::string& strOut ) {
	FILE* fp = _tfopen( szPath, _T( "rb" ) );
	if ( !fp )
		return false;
	char szBuf[ 4096 ];
	size_t n;
	while ( ( n = fread( szBuf, 1, sizeof( szBuf ), fp ) ) > 0 )
		strOut.append( szBuf, n );
	fclose( fp );
	if ( strOut.compare( 0, 3, "\xef\xbb\xbf" ) == 0 )
		strOut.erase( 0, 3 );
	return true;
}

// the directory part of a path, trailing separator included
static _str _DirOf( const _str& strPath ) {
	size_t p = strPath.find_last_of( _T( "\\/" ) );
	return ( p == _str::npos ) ? _str() : strPath.substr( 0, p + 1 );
}

static _str _ParentDir( const _str& strDir ) {
	return _DirOf( strDir.substr( 0, strDir.size() - 1 ) );
}

// the nearest ancestor directory holding app.json, else the directory itself
// ( the page loader's rule )
static _str _FindRoot( const _str& strDir ) {
	_str strCur = strDir;
	while ( !strCur.empty() ) {
		if ( _taccess( ( strCur + _T( "app.json" ) ).c_str(), 0 ) == 0 )
			return strCur;
		strCur = _ParentDir( strCur );
	}
	return strDir;
}

// the programs of the sessions, by uiroot: a static table ( the page
// controller outlives the section loaders, so the program cannot live in a
// loader ), released by hm_lib_shutdown. new'd, never destroyed otherwise
static std::map< hm_uiroot*, hm_wcmp_program* >& _Programs() {
	static std::map< hm_uiroot*, hm_wcmp_program* > s_map;
	return s_map;
}

//////////////////////////////////////////////////////////////////////////
// hm_wcmp_program
hm_wcmp_program::hm_wcmp_program()
: m_uCurrent( 0 )
, m_bCustomTabBar( false ) {}

void hm_wcmp_program::reset() {
	m_pages.clear();
	m_formatters.clear();
	m_uCurrent = 0;
	m_strRoot.clear();
	m_strEntry.clear();
	m_bCustomTabBar = false;
}

hm_wcmp_program* hm_wcmp_program::find( hm_uiroot* pUIRoot ) {
	std::map< hm_uiroot*, hm_wcmp_program* >::iterator it = _Programs().find( pUIRoot );
	return ( it == _Programs().end() ) ? NULL : it->second;
}

hm_wcmp_program& hm_wcmp_program::of( hm_uiroot* pUIRoot ) {
	hm_wcmp_program*& pProgram = _Programs()[ pUIRoot ];
	if ( !pProgram )
		pProgram = new hm_wcmp_program();
	return *pProgram;
}

void hm_wcmp_program::release( hm_uiroot* pUIRoot ) {
	std::map< hm_uiroot*, hm_wcmp_program* >::iterator it = _Programs().find( pUIRoot );
	if ( it == _Programs().end() )
		return;
	delete it->second;
	_Programs().erase( it );
}

// "pages/mine/mine": no leading separator, forward slashes, no extension
hm_wxss_string hm_wcmp_program::normalize( const TCHAR* szPagePath ) {
	hm_wxss_string str( szPagePath ? szPagePath : _T( "" ) );
	while ( !str.empty() && ( str[ 0 ] == _T( '/' ) || str[ 0 ] == _T( '\\' ) ) )
		str.erase( 0, 1 );
	for ( size_t i = 0; i < str.size(); ++i ) {
		if ( str[ i ] == _T( '\\' ) )
			str[ i ] = _T( '/' );
	}
	if ( str.size() >= 5 && _tcsicmp( str.c_str() + str.size() - 5, _T( ".wxml" ) ) == 0 )
		str.erase( str.size() - 5 );
	return str;
}

// the root object of a JSON file, if it is one
static bool _ReadJson( const TCHAR* szPath, Json::Value& valRoot ) {
	std::string strJson;
	if ( !szPath || !_ReadFile( szPath, strJson ) )
		return false;
	Json::Reader reader;
	return reader.parse( strJson, valRoot ) && valRoot.isObject();
}

bool hm_wcmp_program::isAppJson( const TCHAR* szAppJson ) {
	Json::Value valRoot;
	if ( !_ReadJson( szAppJson, valRoot ) )
		return false;
	const Json::Value& valPages = valRoot[ "pages" ];
	return valPages.isArray() && valPages.size() > 0 && valPages[ 0 ].isString();
}

bool hm_wcmp_program::readApp( const TCHAR* szAppJson ) {
	Json::Value valRoot;
	if ( !_ReadJson( szAppJson, valRoot ) )
		return false;
	const Json::Value& valPages = valRoot[ "pages" ];
	if ( !valPages.isArray() || valPages.size() == 0 || !valPages[ 0 ].isString() )
		return false;   // not a mini program's app.json
	hm_wxss_string strFirst;
	MultiByteToTChar( valPages[ 0 ].asString(), strFirst );
	m_strEntry = normalize( strFirst.c_str() );
	if ( m_strEntry.empty() )
		return false;
	m_strRoot = _DirOf( szAppJson );
	const Json::Value& valBar = valRoot[ "tabBar" ];
	m_bCustomTabBar = valBar.isObject() && valBar[ "custom" ].asBool();
	return true;
}

void hm_wcmp_program::setSinglePage( const TCHAR* szPagePath ) {
	hm_wxss_string strPage( szPagePath ? szPagePath : _T( "" ) );
	m_strRoot = _FindRoot( _DirOf( strPage ) );
	// the page's path as the program names it: relative to the root when it
	// is inside it, else its file name
	hm_wxss_string strRel;
	if ( m_strRoot.size() < strPage.size() && _tcsnicmp( strPage.c_str(), m_strRoot.c_str(), m_strRoot.size() ) == 0 )
		strRel = strPage.substr( m_strRoot.size() );
	else
		strRel = strPage.substr( _DirOf( strPage ).size() );
	m_strEntry = normalize( strRel.c_str() );
}

hm_wxss_string hm_wcmp_program::pageFile( const hm_wxss_string& strPath ) const {
	return m_strRoot + strPath + _T( ".wxml" );
}

hm_wcmp_program::Page* hm_wcmp_program::at( unsigned int uIndex ) {
	return ( uIndex < m_pages.size() ) ? &m_pages[ uIndex ] : NULL;
}

hm_wcmp_program::Page* hm_wcmp_program::find( const hm_wxss_string& strPath ) {
	for ( size_t i = 0; i < m_pages.size(); ++i ) {
		if ( m_pages[ i ].m_strPath == strPath )
			return &m_pages[ i ];
	}
	return NULL;
}

void hm_wcmp_program::setCurrent( unsigned int uIndex ) {
	if ( uIndex < m_pages.size() )
		m_uCurrent = uIndex;
}

bool hm_wcmp_program::add( const hm_wxss_string& strPath, unsigned int& uIndex ) {
	if ( m_pages.size() >= HM_WCMP_MAX_PAGES )
		return false;
	if ( find( strPath ) )
		return false;   // alive already
	Page page;
	page.m_strPath = strPath;
	page.m_uIndex = (unsigned int)m_pages.size();
	uIndex = page.m_uIndex;
	m_pages.push_back( page );
	if ( m_pages.size() == 1 )
		m_uCurrent = 0;   // the entry page is the one in front
	return true;
}

void hm_wcmp_program::removeLast() {
	if ( !m_pages.empty() && m_pages.size() - 1 != m_uCurrent )
		m_pages.pop_back();   // never the page in front
}
