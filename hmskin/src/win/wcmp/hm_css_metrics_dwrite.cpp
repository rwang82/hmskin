#include "stdafx.h"
#include "win\wcmp\hm_css_layout.h"
#include "hmskin.h"   // hm_layout_scale
#include <dwrite.h>
#include <map>

namespace {
struct _DwFontKey {
	int m_nPx;
	int m_nBold;
	hm_wxss_string m_strFace;
	_DwFontKey() : m_nPx( 0 ), m_nBold( 0 ) {}
	bool operator<( const _DwFontKey& o ) const {
		if ( m_nPx != o.m_nPx ) return m_nPx < o.m_nPx;
		if ( m_nBold != o.m_nBold ) return m_nBold < o.m_nBold;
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
		if ( m_pFactory )
			m_pFactory->Release();
		m_pFactory = NULL;
	}
	void _clearFormats() {
		std::map< _DwFontKey, IDWriteTextFormat* >::iterator it = m_mapFormats.begin();
		for ( ; it != m_mapFormats.end(); ++it )
			it->second->Release();
		m_mapFormats.clear();
	}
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
		           key.m_nBold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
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

hm_css_text_size hm_css_metrics_dwrite::Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* szFace ) {
	hm_css_text_size r = { 0.0, 0.0 };
	if ( !szText || !m_pImpl )
		return r;
	_DwMetrics* pImpl = ( _DwMetrics* )m_pImpl;
	if ( !pImpl->m_pFactory ) {
		if ( FAILED( DWriteCreateFactory( DWRITE_FACTORY_TYPE_SHARED, __uuidof( IDWriteFactory ),
		           reinterpret_cast< IUnknown** >( &pImpl->m_pFactory ) ) ) || !pImpl->m_pFactory )
			return pImpl->m_gdiplus.Measure( szText, dblFontPx, nWeight, dblMaxW, szFace );
	}
	// the key of the font the engine draws with: device px, bold from 600
	const double dblScale = hm_layout_scale();
	_DwFontKey key;
	key.m_nPx = (int)( dblFontPx * dblScale + 0.5 );
	if ( key.m_nPx < 1 )
		key.m_nPx = 1;
	key.m_nBold = ( nWeight >= 600 ) ? 1 : 0;
	key.m_strFace = szFace ? szFace : hm_css_default_font_family();
	IDWriteTextFormat* pFormat = pImpl->format( key );
	const UINT nLen = (UINT)_tcslen( szText );
	IDWriteTextLayout* pLayout = NULL;
	DWRITE_TEXT_METRICS m;
	if ( !pFormat || !nLen
	     || FAILED( pImpl->m_pFactory->CreateTextLayout( szText, nLen, pFormat, 1.0e7f, 1.0e7f, &pLayout ) ) || !pLayout )
		return pImpl->m_gdiplus.Measure( szText, dblFontPx, nWeight, dblMaxW, szFace );
	HRESULT hr = pLayout->SetWordWrapping( DWRITE_WORD_WRAPPING_NO_WRAP );
	if ( SUCCEEDED( hr ) )
		hr = pLayout->GetMetrics( &m );
	pLayout->Release();
	if ( FAILED( hr ) )
		return pImpl->m_gdiplus.Measure( szText, dblFontPx, nWeight, dblMaxW, szFace );
	// a trailing space does not widen the text's box ( css: white-space: normal hangs it )
	r.m_dW = (double)m.width / dblScale;
	r.m_dH = (double)m.height / dblScale;
	if ( dblMaxW >= 0.0 && r.m_dW > dblMaxW )
		r.m_dW = dblMaxW;   // the available width caps the text
	return r;
}
