#include "stdafx.h"
#include "win\resource_system\hm_rs_rawres_mask.h"
#include "win\wcmp\hm_svg_raster.h"

static const size_t s_nRasterMax = 4;

hm_rs_rawres_mask::hm_rs_rawres_mask( const hm_mask_param& param )
: m_param( param )
, m_pSvg( NULL ) {
	_addRefCount( REFRES_IMAGE_GP );   // the reference the base class's destructor releases
}

hm_rs_rawres_mask::~hm_rs_rawres_mask() {
	hm_svg_free( m_pSvg );
	m_pSvg = NULL;
	_DropRasters();
}

bool hm_rs_rawres_mask::_Parse() {
	if ( !m_pSvg )
		m_pSvg = hm_svg_parse( m_param.m_strSvgUtf8.c_str() );
	return m_pSvg != NULL;
}

void hm_rs_rawres_mask::_DropRasters() {
	for ( std::map< std::pair< int, int >, _Raster* >::iterator it = m_mapRasters.begin(); it != m_mapRasters.end(); ++it )
		delete it->second;
	m_mapRasters.clear();
	m_pGPImage = NULL;
}

void hm_rs_rawres_mask::doFirstRef( refres_id_type rrId ) {
	// nothing comes off a disk: prepare() rasterizes
}

void hm_rs_rawres_mask::doFinalRelase( refres_id_type rrId ) {
	_DropRasters();
}

void hm_rs_rawres_mask::fetchSize( SIZE& sizePic ) {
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

bool hm_rs_rawres_mask::prepare( int nW, int nH ) {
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
		// the shape's alpha in the colour: premultiplied, B G R A for GDI+
		const unsigned int r = GetRValue( m_param.m_clr ), g = GetGValue( m_param.m_clr ), b = GetBValue( m_param.m_clr );
		const unsigned int nA = m_param.m_a;
		for ( size_t i = 0; i + 3 < pRaster->m_aryRgba.size(); i += 4 ) {
			const unsigned int a = ( pRaster->m_aryRgba[ i + 3 ] * nA + 127 ) / 255;
			pRaster->m_aryRgba[ i ] = (unsigned char)( b * a / 255 );
			pRaster->m_aryRgba[ i + 1 ] = (unsigned char)( g * a / 255 );
			pRaster->m_aryRgba[ i + 2 ] = (unsigned char)( r * a / 255 );
			pRaster->m_aryRgba[ i + 3 ] = (unsigned char)a;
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
