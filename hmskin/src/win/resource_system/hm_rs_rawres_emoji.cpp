#include "stdafx.h"
#include "win\resource_system\hm_rs_rawres_emoji.h"
#include "win\wcmp\hm_emoji_raster.h"
#include "win\wcmp\hm_css_layout.h"
#include "hmskin.h"   // hm_layout_scale

hm_rs_rawres_emoji::hm_rs_rawres_emoji( const hm_emoji_param& param )
: m_param( param )
, m_pRaster( NULL ) {
	// the reference the base class's destructor releases ( a file picture
	// takes it in its constructor through getGPImage ): the raster lives as
	// long as the raw resource, every draw's getGPImage / freeGPImage pair
	// rides on top of it
	_addRefCount( REFRES_IMAGE_GP );
}

hm_rs_rawres_emoji::~hm_rs_rawres_emoji() {
	// the base destructor's doFinalRelase is the base's own ( no virtual
	// dispatch from a destructor ): ours runs here
	_DropRaster();
}

void hm_rs_rawres_emoji::_DropRaster() {
	delete m_pRaster;
	m_pRaster = NULL;
	m_pGPImage = NULL;
}

void hm_rs_rawres_emoji::doFirstRef( refres_id_type rrId ) {
	// nothing comes off a disk: prepare() rasterizes
}

void hm_rs_rawres_emoji::doFinalRelase( refres_id_type rrId ) {
	_DropRaster();
}

void hm_rs_rawres_emoji::fetchSize( SIZE& sizePic ) {
	// the layout's box of this text in this face, the way the document
	// measured the run ( logical px -> device px )
	hm_css_text_metrics_i* pMetrics = hm_css_shared_metrics();
	hm_css_text_size size = { 0.0, 0.0 };
	if ( pMetrics && !m_param.m_strText.empty() ) {
		const double dblScale = hm_layout_scale();
		const double dblLogicalPx = ( dblScale > 0.0 ) ? (double)m_param.m_uDevicePx / dblScale : (double)m_param.m_uDevicePx;
		size = pMetrics->Measure( m_param.m_strText.c_str(), dblLogicalPx, 400, -1.0, m_param.m_strFace.c_str() );
		size.m_dW *= dblScale;
		size.m_dH *= dblScale;
	}
	sizePic.cx = (LONG)( size.m_dW + 0.5 );
	sizePic.cy = (LONG)( size.m_dH + 0.5 );
}

bool hm_rs_rawres_emoji::prepare( int nW, int nH ) {
	if ( nW < 1 || nH < 1 )
		return false;
	if ( !m_pRaster || m_pRaster->m_pBmp->GetWidth() != (UINT)nW || m_pRaster->m_pBmp->GetHeight() != (UINT)nH ) {
		// the new raster complete before the old one goes: its bitmap wraps its own buffer
		_Raster* pRaster = new _Raster;
		if ( !hm_emoji_rasterize( m_param.m_strText.c_str(), m_param.m_strFace.c_str(), m_param.m_uDevicePx, m_param.m_clr, m_param.m_a,
		                          pRaster->m_aryBgra, nW, nH ) ) {
			delete pRaster;
			return false;
		}
		// the raster is BGRA with straight alpha: what a GDI+ 32bpp ARGB bitmap reads
		pRaster->m_pBmp = new Gdiplus::Bitmap( nW, nH, nW * 4, PixelFormat32bppARGB, &pRaster->m_aryBgra[ 0 ] );
		if ( !pRaster->m_pBmp || pRaster->m_pBmp->GetLastStatus() != Gdiplus::Ok ) {
			delete pRaster;
			return false;
		}
		delete m_pRaster;
		m_pRaster = pRaster;
	}
	m_pGPImage = m_pRaster->m_pBmp;
	return true;
}
