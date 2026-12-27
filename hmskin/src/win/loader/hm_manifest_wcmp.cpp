#include "stdafx.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_loader_base.h"
#include "win\loader\hm_wcmp_program.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include <io.h>

hm_manifest_wcmp::hm_manifest_wcmp( const TCHAR* szManifestFilePath )
: m_strPagePath( szManifestFilePath ? szManifestFilePath : _T( "" ) )
, m_bAvailable( false )
, m_bProgram( false )
, m_uPageIndex( 0 )
, m_bPrepared( false )
, m_bPreparedOk( false )
, m_bBorrowed( false )
, m_pDoc( NULL ) {
	size_t p = m_strPagePath.find_last_of( _T( '.' ) );
	m_bAvailable = !m_strPagePath.empty() && p != std::basic_string< TCHAR >::npos && _taccess( m_strPagePath.c_str(), 0 ) == 0;
	if ( !m_bAvailable )
		return;
	if ( m_strPagePath.compare( p, 5, _T( ".wxml" ) ) == 0 )
		return;
	// app.json: the program. the JSON skin manifest would take the file too ( it
	// takes any JSON ), so the page manifest is probed first
	if ( m_strPagePath.compare( p, 5, _T( ".json" ) ) == 0 )
		m_bProgram = hm_wcmp_program::isAppJson( m_strPagePath.c_str() );
	if ( !m_bProgram )
		m_bAvailable = false;
}

hm_manifest_wcmp::hm_manifest_wcmp( const TCHAR* szPageFilePath, unsigned int uPageIndex )
: m_strPagePath( szPageFilePath ? szPageFilePath : _T( "" ) )
, m_bAvailable( !m_strPagePath.empty() && _taccess( m_strPagePath.c_str(), 0 ) == 0 )
, m_bProgram( false )
, m_uPageIndex( uPageIndex )
, m_bPrepared( false )
, m_bPreparedOk( false )
, m_bBorrowed( false )
, m_pDoc( NULL ) {}

// nothing to read: the page root's decoder keeps the document, this object
// only lends it to the loaders for one more visit
hm_manifest_wcmp::hm_manifest_wcmp( hm_wcmp_doc* pLoadedDoc )
: m_bAvailable( pLoadedDoc != NULL )
, m_bProgram( false )
, m_uPageIndex( pLoadedDoc ? pLoadedDoc->pageIndex() : 0 )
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
		m_bPreparedOk = _prepare( pHMUIRoot );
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
// cascade order, bound without data ), in its slot of the number space
bool hm_manifest_wcmp::_prepare( hm_uiroot* pHMUIRoot ) {
	m_pDoc = new hm_wcmp_doc();
	hm_wcmp_program& program = hm_wcmp_program::of( pHMUIRoot );
	m_pDoc->setFormatters( &program.formatters() );   // the host's wxs helpers, for every page
	if ( m_bProgram ) {
		// app.json: the program, and its entry page as page 0
		if ( !program.readApp( m_strPagePath.c_str() ) )
			return false;
		m_uPageIndex = 0;
		program.add( program.entryPage(), m_uPageIndex );
		return m_pDoc->load( program.pageFile( program.entryPage() ).c_str(), m_uPageIndex );
	}
	if ( m_uPageIndex == 0 && program.pageCount() == 0 ) {
		// a page file at the startup: a one-page program
		program.setSinglePage( m_strPagePath.c_str() );
		program.add( program.entryPage(), m_uPageIndex );
	}
	return m_pDoc->load( m_strPagePath.c_str(), m_uPageIndex );
}
