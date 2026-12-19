#include "stdafx.h"
#include "win\resource_system\hm_rs_rawres_svg.h"
#include "win\wcmp\hm_svg_raster.h"

// sizes kept per picture between two refills: a window being dragged asks
// for a new one every step, the pictures of a page are small
static const size_t s_nRasterMax = 4;

hm_rs_rawres_svg::hm_rs_rawres_svg( const std::string& strSvgUtf8 )
: m_strSvgUtf8( strSvgUtf8 )
, m_pSvg( NULL )
, m_bExplicitSize( true ) {
	// the reference the base class's destructor releases ( a file picture
	// takes it in its constructor through getGPImage )
	_addRefCount( REFRES_IMAGE_GP );
}

hm_rs_rawres_svg::~hm_rs_rawres_svg() {
	hm_svg_free( m_pSvg );
	m_pSvg = NULL;
	_DropRasters();
}

bool hm_rs_rawres_svg::_Parse() {
	if ( m_pSvg )
		return true;
	double dW = 0.0, dH = 0.0;
	m_pSvg = hm_svg_parse( m_strSvgUtf8.c_str() );
	if ( m_pSvg && !hm_svg_intrinsic_size( m_pSvg, dW, dH, m_bExplicitSize ) ) {
		hm_svg_free( m_pSvg );
		m_pSvg = NULL;
	}
	return m_pSvg != NULL;
}

void hm_rs_rawres_svg::_DropRasters() {
	for ( std::map< std::pair< int, int >, _Raster* >::iterator it = m_mapRasters.begin(); it != m_mapRasters.end(); ++it )
		delete it->second;
	m_mapRasters.clear();
	m_pGPImage = NULL;
}

void hm_rs_rawres_svg::doFirstRef( refres_id_type rrId ) {
	// nothing comes off a disk: prepare() rasterizes
}

void hm_rs_rawres_svg::doFinalRelase( refres_id_type rrId ) {
	// the pictures of this generation go with the reference, the parse stays
	_DropRasters();
}

void hm_rs_rawres_svg::fetchSize( SIZE& sizePic ) {
	double dW = 0.0, dH = 0.0;
	bool bExplicitSize = false;
	if ( !_Parse() || !hm_svg_intrinsic_size( m_pSvg, dW, dH, bExplicitSize ) ) {
		sizePic.cx = 0;
		sizePic.cy = 0;
		return;
	}
	sizePic.cx = (LONG)( dW + 0.5 );
	sizePic.cy = (LONG)( dH + 0.5 );
}

bool hm_rs_rawres_svg::prepare( int nW, int nH ) {
	if ( nW < 1 || nH < 1 || !_Parse() )
		return false;
	const std::pair< int, int > key( nW, nH );
	std::map< std::pair< int, int >, _Raster* >::iterator it = m_mapRasters.find( key );
	if ( it == m_mapRasters.end() ) {
		if ( m_mapRasters.size() >= s_nRasterMax )
			_DropRasters();
		_Raster* pRaster = new _Raster;
		pRaster->m_aryRgba.resize( (size_t)nW * (size_t)nH * 4 );
		if ( !hm_svg_rasterize( m_pSvg, (unsigned int)nW, (unsigned int)nH, &pRaster->m_aryRgba[ 0 ] ) ) {
			delete pRaster;
			return false;
		}
		// GDI+ reads 32bpp ARGB as B G R A bytes, the rasterizer wrote R G B A
		for ( size_t i = 0; i + 3 < pRaster->m_aryRgba.size(); i += 4 ) {
			const unsigned char b = pRaster->m_aryRgba[ i ];
			pRaster->m_aryRgba[ i ] = pRaster->m_aryRgba[ i + 2 ];
			pRaster->m_aryRgba[ i + 2 ] = b;
		}
		pRaster->m_pBmp = new Gdiplus::Bitmap( nW, nH, nW * 4, PixelFormat32bppARGB, &pRaster->m_aryRgba[ 0 ] );
		if ( !pRaster->m_pBmp || pRaster->m_pBmp->GetLastStatus() != Gdiplus::Ok ) {
			delete pRaster;
			return false;
		}
		it = m_mapRasters.insert( std::make_pair( key, pRaster ) ).first;
	}
	m_pGPImage = it->second->m_pBmp;
	return true;
}
