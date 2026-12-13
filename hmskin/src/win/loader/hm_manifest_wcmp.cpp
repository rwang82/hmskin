#include "stdafx.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_loader_base.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include <io.h>

hm_manifest_wcmp::hm_manifest_wcmp( const TCHAR* szManifestFilePath )
: m_strPagePath( szManifestFilePath ? szManifestFilePath : _T( "" ) )
, m_bAvailable( false )
, m_bPrepared( false )
, m_bPreparedOk( false )
, m_bBorrowed( false )
, m_pDoc( NULL ) {
	size_t p = m_strPagePath.find_last_of( _T( '.' ) );
	m_bAvailable = !m_strPagePath.empty()
	               && p != std::basic_string< TCHAR >::npos && m_strPagePath.compare( p, 5, _T( ".wxml" ) ) == 0
	               && _taccess( m_strPagePath.c_str(), 0 ) == 0;
}

// nothing to read: the page root's decoder keeps the document, this object
// only lends it to the loaders for one more visit
hm_manifest_wcmp::hm_manifest_wcmp( hm_wcmp_doc* pLoadedDoc )
: m_bAvailable( pLoadedDoc != NULL )
, m_bPrepared( true )
, m_bPreparedOk( pLoadedDoc != NULL )
, m_bBorrowed( true )
, m_pDoc( pLoadedDoc ) {}

hm_manifest_wcmp::~hm_manifest_wcmp() {
	if ( !m_bBorrowed )
		delete m_pDoc;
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

hm_wcmp_doc* hm_manifest_wcmp::detachDocument() {
	if ( m_bBorrowed )
		return NULL;
	hm_wcmp_doc* pDoc = m_pDoc;
	m_pDoc = NULL;
	return pDoc;
}

// the document: the page as hm_wcmp_doc reads it ( markup + styles in
// cascade order, bound without data )
bool hm_manifest_wcmp::_prepare() {
	m_pDoc = new hm_wcmp_doc();
	return m_pDoc->load( m_strPagePath.c_str() );
}
