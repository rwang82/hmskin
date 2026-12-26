#include "stdafx.h"
#include "win\wcmp\hm_css_layout.h"
#include "hmskin.h"   // hm_layout_scale
#include <dwrite.h>
#include <map>

namespace {
struct _DwFontKey {
	int m_nPx;
	int m_nBold;
	int m_nItalic;
	hm_wxss_string m_strFace;
	_DwFontKey() : m_nPx( 0 ), m_nBold( 0 ), m_nItalic( 0 ) {}
	bool operator<( const _DwFontKey& o ) const {
		if ( m_nPx != o.m_nPx ) return m_nPx < o.m_nPx;
		if ( m_nBold != o.m_nBold ) return m_nBold < o.m_nBold;
		if ( m_nItalic != o.m_nItalic ) return m_nItalic < o.m_nItalic;
		return m_strFace < o.m_strFace;
	}
};

struct _DwMetrics {
	IDWriteFactory* m_pFactory;
	std::map< _DwFontKey, IDWriteTextFormat* > m_mapFormats;
	hm_css_metrics_gdiplus m_gdiplus;   // the fallback
	_DwMetrics() : m_pFactory( NULL ) {}
	// released in run time: this object dies with the page's decoder at
	// shutdown, never during static destruction ( where releasing COM crashes )
	~_DwMetrics() {
		_clearFormats();
		_clearFonts();
		if ( m_pFactory )
			m_pFactory->Release();
		m_pFactory = NULL;
	}
	void _clearFonts() {
		std::map< std::pair< hm_wxss_string, bool >, IDWriteFont* >::iterator it = m_mapFonts.begin();
		for ( ; it != m_mapFonts.end(); ++it ) {
			if ( it->second )
				it->second->Release();
		}
		m_mapFonts.clear();
	}
	void _clearFormats() {
		std::map< _DwFontKey, IDWriteTextFormat* >::iterator it = m_mapFormats.begin();
		for ( ; it != m_mapFormats.end(); ++it )
			it->second->Release();
		m_mapFormats.clear();
	}
	// the font of a face and weight for HasCharacter ( kept: the collection owns nothing for us )
	IDWriteFont* font( const hm_wxss_string& strFace, bool bBold ) {
		std::map< std::pair< hm_wxss_string, bool >, IDWriteFont* >::iterator it = m_mapFonts.find( std::make_pair( strFace, bBold ) );
		if ( it != m_mapFonts.end() )
			return it->second;
		IDWriteFontCollection* pCollection = NULL;
		IDWriteFont* pFont = NULL;
		if ( SUCCEEDED( m_pFactory->GetSystemFontCollection( &pCollection ) ) && pCollection ) {
			UINT32 uIndex = 0;
			BOOL bExists = FALSE;
			if ( SUCCEEDED( pCollection->FindFamilyName( strFace.c_str(), &uIndex, &bExists ) ) && bExists ) {
				IDWriteFontFamily* pFamily = NULL;
				if ( SUCCEEDED( pCollection->GetFontFamily( uIndex, &pFamily ) ) && pFamily ) {
					pFamily->GetFirstMatchingFont( bBold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &pFont );
					pFamily->Release();
				}
			}
			pCollection->Release();
		}
		m_mapFonts[ std::make_pair( strFace, bBold ) ] = pFont;   // NULL too: not installed, do not ask again
		return pFont;
	}
	std::map< std::pair< hm_wxss_string, bool >, IDWriteFont* > m_mapFonts;
	IDWriteTextFormat* format( const _DwFontKey& key ) {
		std::map< _DwFontKey, IDWriteTextFormat* >::iterator it = m_mapFormats.find( key );
		if ( it != m_mapFormats.end() )
			return it->second;
		// a page window that keeps changing its width keeps asking for font
		// sizes it never asked before: start over instead of growing
		if ( m_mapFormats.size() >= 64 )
			_clearFormats();
		// the engine's px are DIPs here ( the layout scale is already in them )
		IDWriteTextFormat* pFormat = NULL;
		if ( FAILED( m_pFactory->CreateTextFormat( key.m_strFace.c_str(), NULL,
		           key.m_nBold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
		           key.m_nItalic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
		           (FLOAT)key.m_nPx, L"", &pFormat ) ) || !pFormat )
			return NULL;
		m_mapFormats[ key ] = pFormat;
		return pFormat;
	}
};
}

hm_css_metrics_dwrite::hm_css_metrics_dwrite()
: m_pImpl( new _DwMetrics() ) {
}

hm_css_metrics_dwrite::~hm_css_metrics_dwrite() {
	delete ( _DwMetrics* )m_pImpl;
	m_pImpl = NULL;
}

bool hm_css_metrics_dwrite::HasGlyph( double dblFontPx, int nWeight, unsigned int uCodePoint, const TCHAR* szFace ) {
	if ( !m_pImpl )
		return true;
	_DwMetrics* pImpl = ( _DwMetrics* )m_pImpl;
	if ( !pImpl->m_pFactory ) {
		if ( FAILED( DWriteCreateFactory( DWRITE_FACTORY_TYPE_SHARED, __uuidof( IDWriteFactory ),
		           reinterpret_cast< IUnknown** >( &pImpl->m_pFactory ) ) ) || !pImpl->m_pFactory )
			return true;   // no DirectWrite: nothing is split
	}
	IDWriteFont* pFont = pImpl->font( szFace ? szFace : hm_css_default_font_family(), nWeight >= 600 );
	if ( !pFont )
		return true;
	BOOL bHas = FALSE;
	if ( FAILED( pFont->HasCharacter( uCodePoint, &bHas ) ) )
		return true;
	return bHas != FALSE;
}

hm_css_text_metrics_i* hm_css_shared_metrics() {
	static hm_css_metrics_dwrite* s_p = new hm_css_metrics_dwrite();   // never deleted ( see the header )
	return s_p;
}

hm_css_text_size hm_css_metrics_dwrite::Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* szFace, bool bItalic ) {
	hm_css_text_size r = { 0.0, 0.0 };
	if ( !szText || !m_pImpl )
		return r;
	_DwMetrics* pImpl = ( _DwMetrics* )m_pImpl;
	if ( !pImpl->m_pFactory ) {
		if ( FAILED( DWriteCreateFactory( DWRITE_FACTORY_TYPE_SHARED, __uuidof( IDWriteFactory ),
		           reinterpret_cast< IUnknown** >( &pImpl->m_pFactory ) ) ) || !pImpl->m_pFactory )
			return pImpl->m_gdiplus.Measure( szText, dblFontPx, nWeight, dblMaxW, szFace, bItalic );
	}
	// the key of the font the engine draws with: device px, bold from 600, italic
	const double dblScale = hm_layout_scale();
	_DwFontKey key;
	key.m_nPx = (int)( dblFontPx * dblScale + 0.5 );
	if ( key.m_nPx < 1 )
		key.m_nPx = 1;
	key.m_nBold = ( nWeight >= 600 ) ? 1 : 0;
	key.m_nItalic = bItalic ? 1 : 0;
	key.m_strFace = szFace ? szFace : hm_css_default_font_family();
	IDWriteTextFormat* pFormat = pImpl->format( key );
	const UINT nLen = (UINT)_tcslen( szText );
	IDWriteTextLayout* pLayout = NULL;
	DWRITE_TEXT_METRICS m;
	if ( !pFormat || !nLen
	     || FAILED( pImpl->m_pFactory->CreateTextLayout( szText, nLen, pFormat, 1.0e7f, 1.0e7f, &pLayout ) ) || !pLayout )
		return pImpl->m_gdiplus.Measure( szText, dblFontPx, nWeight, dblMaxW, szFace, bItalic );
	HRESULT hr = pLayout->SetWordWrapping( DWRITE_WORD_WRAPPING_NO_WRAP );
	if ( SUCCEEDED( hr ) )
		hr = pLayout->GetMetrics( &m );
	pLayout->Release();
	if ( FAILED( hr ) )
		return pImpl->m_gdiplus.Measure( szText, dblFontPx, nWeight, dblMaxW, szFace, bItalic );
	// a trailing space does not widen the text's box ( css: white-space: normal hangs it )
	r.m_dW = (double)m.width / dblScale;
	r.m_dH = (double)m.height / dblScale;
	if ( dblMaxW >= 0.0 && r.m_dW > dblMaxW )
		r.m_dW = dblMaxW;   // the available width caps the text
	return r;
}
