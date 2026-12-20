#include "stdafx.h"
#include "win\wcmp\hm_emoji_raster.h"
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite.h>
#include <dwrite_2.h>   // IDWriteFontFace2::IsColorFont
#include <map>
#include <string>

namespace {

// the Direct2D / DirectWrite objects behind the rasters: created on first use,
// never destroyed ( releasing COM during static destruction crashes - the
// shared text metrics' rule ). one DIB section is reused for every picture,
// grown when a picture asks for more
struct _EmojiRaster {
	ID2D1Factory* m_pD2D;
	IDWriteFactory* m_pDW;
	ID2D1DCRenderTarget* m_pRT;   // the brush belongs to the render target: both go together
	ID2D1SolidColorBrush* m_pBrush;
	HDC m_hDC;
	HBITMAP m_hBmp;
	HGDIOBJ m_hOld;
	void* m_pBits;
	int m_cx, m_cy;
	std::map< std::basic_string< TCHAR >, bool > m_mapColorFaces;
	_EmojiRaster() : m_pD2D( NULL ), m_pDW( NULL ), m_pRT( NULL ), m_pBrush( NULL ), m_hDC( NULL ), m_hBmp( NULL ), m_hOld( NULL ),
		m_pBits( NULL ), m_cx( 0 ), m_cy( 0 ) {}

	bool ensureDW() {
		if ( !m_pDW && ( FAILED( DWriteCreateFactory( DWRITE_FACTORY_TYPE_SHARED, __uuidof( IDWriteFactory ), reinterpret_cast< IUnknown** >( &m_pDW ) ) ) || !m_pDW ) )
			return false;
		return true;
	}
	bool createRT() {
		if ( m_pBrush ) { m_pBrush->Release(); m_pBrush = NULL; }
		if ( m_pRT ) { m_pRT->Release(); m_pRT = NULL; }
		// engine px are device px: 1 DIP = 1 px ( the d2d back-end's rule )
		D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties( D2D1_RENDER_TARGET_TYPE_DEFAULT,
		    D2D1::PixelFormat( DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED ), 96.0f, 96.0f );
		if ( FAILED( m_pD2D->CreateDCRenderTarget( &props, &m_pRT ) ) || !m_pRT )
			return false;
		m_pRT->SetTextAntialiasMode( D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE );
		if ( FAILED( m_pRT->CreateSolidColorBrush( D2D1::ColorF( 0, 0, 0 ), &m_pBrush ) ) || !m_pBrush )
			return false;
		return true;
	}
	// the factories and the render target: false = no Direct2D here
	bool ensure() {
		if ( m_pRT && m_pBrush )
			return true;
		if ( !ensureDW() )
			return false;
		if ( !m_pD2D && ( FAILED( D2D1CreateFactory( D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_pD2D ) ) || !m_pD2D ) )
			return false;
		return createRT();
	}
	// a 32 bpp DIB section at least nW x nH, transparent ( GDI fills no alpha: the bytes stay 0 )
	bool ensureDib( int nW, int nH ) {
		if ( m_hBmp && m_cx >= nW && m_cy >= nH )
			return true;
		if ( m_hOld ) {   // out of the dc before the bitmap goes
			::SelectObject( m_hDC, m_hOld );
			m_hOld = NULL;
		}
		if ( m_hBmp ) {
			::DeleteObject( m_hBmp );
			m_hBmp = NULL;
		}
		m_pBits = NULL;
		m_cx = nW;
		m_cy = nH;
		if ( !m_hDC )
			m_hDC = ::CreateCompatibleDC( NULL );
		if ( !m_hDC )
			return false;
		BITMAPINFO bi = { 0 };
		bi.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
		bi.bmiHeader.biWidth = m_cx;
		bi.bmiHeader.biHeight = -m_cy;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		m_hBmp = ::CreateDIBSection( m_hDC, &bi, DIB_RGB_COLORS, &m_pBits, NULL, 0 );
		if ( !m_hBmp || !m_pBits )
			return false;
		m_hOld = ::SelectObject( m_hDC, m_hBmp );
		return true;
	}
};

_EmojiRaster& _raster() {
	static _EmojiRaster* s_p = new _EmojiRaster();   // never deleted
	return *s_p;
}

IDWriteFont* _FontOf( IDWriteFactory* pDW, const TCHAR* szFace ) {
	IDWriteFont* pFont = NULL;
	IDWriteFontCollection* pCollection = NULL;
	if ( FAILED( pDW->GetSystemFontCollection( &pCollection ) ) || !pCollection )
		return NULL;
	UINT32 uIndex = 0;
	BOOL bExists = FALSE;
	if ( SUCCEEDED( pCollection->FindFamilyName( szFace, &uIndex, &bExists ) ) && bExists ) {
		IDWriteFontFamily* pFamily = NULL;
		if ( SUCCEEDED( pCollection->GetFontFamily( uIndex, &pFamily ) ) && pFamily ) {
			pFamily->GetFirstMatchingFont( DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &pFont );
			pFamily->Release();
		}
	}
	pCollection->Release();
	return pFont;
}
}

bool hm_emoji_face_is_color( const TCHAR* szFace ) {
	if ( !szFace || !*szFace )
		return false;
	_EmojiRaster& r = _raster();
	std::map< std::basic_string< TCHAR >, bool >::iterator it = r.m_mapColorFaces.find( szFace );
	if ( it != r.m_mapColorFaces.end() )
		return it->second;
	bool bColor = false;
	if ( r.ensureDW() ) {
		IDWriteFont* pFont = _FontOf( r.m_pDW, szFace );
		if ( pFont ) {
			IDWriteFontFace* pFace = NULL;
			if ( SUCCEEDED( pFont->CreateFontFace( &pFace ) ) && pFace ) {
				IDWriteFontFace2* pFace2 = NULL;
				if ( SUCCEEDED( pFace->QueryInterface( __uuidof( IDWriteFontFace2 ), reinterpret_cast< void** >( &pFace2 ) ) ) && pFace2 ) {
					bColor = pFace2->IsColorFont() != FALSE;
					pFace2->Release();
				}
				pFace->Release();
			}
			pFont->Release();
		}
	}
	r.m_mapColorFaces[ szFace ] = bColor;
	return bColor;
}

bool hm_emoji_baseline_dy( const TCHAR* szPrimary, const TCHAR* szEmoji, unsigned int uDevicePx, double& dDy ) {
	dDy = 0.0;
	_EmojiRaster& r = _raster();
	if ( !szPrimary || !szEmoji || !uDevicePx || !r.ensureDW() )
		return false;
	IDWriteFont* pP = _FontOf( r.m_pDW, szPrimary );
	IDWriteFont* pE = _FontOf( r.m_pDW, szEmoji );
	if ( !pP || !pE ) {
		if ( pP ) pP->Release();
		if ( pE ) pE->Release();
		return false;
	}
	DWRITE_FONT_METRICS mp = { 0 }, me = { 0 };
	pP->GetMetrics( &mp );
	pE->GetMetrics( &me );
	pP->Release();
	pE->Release();
	if ( !mp.designUnitsPerEm || !me.designUnitsPerEm )
		return false;
	dDy = (double)mp.ascent / mp.designUnitsPerEm * uDevicePx - (double)me.ascent / me.designUnitsPerEm * uDevicePx;
	return true;
}

bool hm_emoji_rasterize( const TCHAR* szText, const TCHAR* szFace, unsigned int uDevicePx, COLORREF clr, unsigned char cAlpha,
                         std::vector< unsigned char >& aryBgra, int nW, int nH ) {
	aryBgra.clear();
	if ( !szText || !*szText || !szFace || !uDevicePx || nW < 1 || nH < 1 )
		return false;
	_EmojiRaster& r = _raster();
	if ( !r.ensure() || !r.ensureDib( nW, nH ) )
		return false;
	IDWriteTextFormat* pFmt = NULL;
	IDWriteTextLayout* pLayout = NULL;
	if ( FAILED( r.m_pDW->CreateTextFormat( szFace, NULL, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
	                                         (FLOAT)uDevicePx, L"", &pFmt ) ) || !pFmt )
		return false;
	pFmt->SetWordWrapping( DWRITE_WORD_WRAPPING_NO_WRAP );
	if ( FAILED( r.m_pDW->CreateTextLayout( szText, (UINT32)_tcslen( szText ), pFmt, (FLOAT)nW, (FLOAT)nH, &pLayout ) ) || !pLayout ) {
		pFmt->Release();
		return false;
	}
	r.m_pBrush->SetColor( D2D1::ColorF( (FLOAT)GetRValue( clr ) / 255.0f, (FLOAT)GetGValue( clr ) / 255.0f, (FLOAT)GetBValue( clr ) / 255.0f, (FLOAT)cAlpha / 255.0f ) );
	bool bOk = false;
	for ( int nTry = 0; nTry < 2 && !bOk; ++nTry ) {
		memset( r.m_pBits, 0, (size_t)nH * (size_t)r.m_cx * 4 );   // the rows the picture uses, transparent
		RECT rc = { 0, 0, nW, nH };
		if ( FAILED( r.m_pRT->BindDC( r.m_hDC, &rc ) ) )
			break;
		r.m_pRT->BeginDraw();
		r.m_pRT->Clear( D2D1::ColorF( 0, 0, 0, 0.0f ) );
		// the flag is the whole story: without it even a device context draws colour fonts monochrome
		r.m_pRT->DrawTextLayout( D2D1::Point2F( 0.0f, 0.0f ), pLayout, r.m_pBrush, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT );
		const HRESULT hr = r.m_pRT->EndDraw();
		if ( hr == D2DERR_RECREATE_TARGET && nTry == 0 && r.createRT() && r.m_pBrush ) {
			r.m_pBrush->SetColor( D2D1::ColorF( (FLOAT)GetRValue( clr ) / 255.0f, (FLOAT)GetGValue( clr ) / 255.0f, (FLOAT)GetBValue( clr ) / 255.0f, (FLOAT)cAlpha / 255.0f ) );
			continue;   // a render target that died is made anew once ( the brush went with it )
		}
		bOk = SUCCEEDED( hr );
	}
	pLayout->Release();
	pFmt->Release();
	if ( !bOk )
		return false;
	// the DIB's bytes are premultiplied BGRA; GDI+'s 32bpp ARGB is straight
	aryBgra.resize( (size_t)nW * (size_t)nH * 4 );
	const unsigned char* pSrc = (const unsigned char*)r.m_pBits;
	for ( int y = 0; y < nH; ++y )
		memcpy( &aryBgra[ (size_t)y * nW * 4 ], pSrc + (size_t)y * r.m_cx * 4, (size_t)nW * 4 );
	for ( size_t i = 0; i < aryBgra.size(); i += 4 ) {
		unsigned char* q = &aryBgra[ i ];
		const unsigned int a = q[ 3 ];
		if ( a > 0 && a < 255 ) {
			q[ 0 ] = (unsigned char)min( 255u, q[ 0 ] * 255u / a );
			q[ 1 ] = (unsigned char)min( 255u, q[ 1 ] * 255u / a );
			q[ 2 ] = (unsigned char)min( 255u, q[ 2 ] * 255u / a );
		}
	}
	return true;
}
