#include "stdafx.h"
#include "win\resource_system\hm_rs_uires_pic.h"
#include "win\paint_system\hm_ps_drawtool_i.h"
#include "win\paint_system\hm_ps_roundrect.h"
#include "hmskin.h"   // hm_layout_scale
#include <math.h>
//
hm_rs_uires_pic::hm_rs_uires_pic( hm_rawres_pic_factory::obj_id_type idRawRes )
: m_idRawRes( idRawRes )
, m_pRawResPic( NULL )
, m_ufixL( 0 )
, m_ufixT( 0 )
, m_ufixR( 0 )
, m_ufixB( 0 )
{
	memset( &m_rcSelect, 0, sizeof( RECT ) );
}
//
hm_rs_uires_pic::hm_rs_uires_pic( hm_rawres_pic_factory::obj_id_type idRawRes, const RECT& rcSelect )
: m_idRawRes( idRawRes )
, m_pRawResPic( NULL )
, m_rcSelect( rcSelect )
, m_ufixL( 0 )
, m_ufixT( 0 )
, m_ufixR( 0 )
, m_ufixB( 0 )
{}
//
hm_rs_uires_pic::~hm_rs_uires_pic() {}
//

// a css background picture over the canvas ( device px ): the tile by
// background-size - the picture's own size counts as css px, an svg written
// without a size of its own has only its proportion and "auto" contains it (
// measured in the devtools ) - its origin by background-position ( a
// percentage of the room the tile leaves, or px ), repeated or not. a picture
// that can be had at the tile's size ( a rasterized svg ) is drawn 1 : 1, a
// file picture is scaled by the drawtool
void hm_rs_uires_pic::_showBackground( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool, hm_rs_rawres_pic* pRawResPic ) {
	const int nCW = rcCanvas.right - rcCanvas.left, nCH = rcCanvas.bottom - rcCanvas.top;
	if ( nCW < 1 || nCH < 1 )
		return;
	SIZE sizeOwn = { 0, 0 };
	pRawResPic->fetchSize( sizeOwn );
	if ( sizeOwn.cx < 1 || sizeOwn.cy < 1 )
		return;
	const double dScale = hm_layout_scale();
	const double dW = sizeOwn.cx * dScale, dH = sizeOwn.cy * dScale;

	double dTW = 0.0, dTH = 0.0;
	HM_BG_SIZE eSize = m_bgfit.m_eSize;
	if ( eSize == HM_BG_SIZE_AUTO && !pRawResPic->hasIntrinsicSize() )
		eSize = HM_BG_SIZE_CONTAIN;
	switch ( eSize ) {
	case HM_BG_SIZE_AUTO:
		dTW = dW;
		dTH = dH;
		break;
	case HM_BG_SIZE_CONTAIN:
	case HM_BG_SIZE_COVER:
		{
			const double dSX = nCW / dW, dSY = nCH / dH;
			const double dS = ( eSize == HM_BG_SIZE_CONTAIN ) ? ( dSX < dSY ? dSX : dSY ) : ( dSX > dSY ? dSX : dSY );
			dTW = dW * dS;
			dTH = dH * dS;
		}
		break;
	default:   // HM_BG_SIZE_LENGTHS: an axis left auto follows the picture's proportion
		{
			const bool bAutoX = m_bgfit.IsSizeAuto( 0 ), bAutoY = m_bgfit.IsSizeAuto( 1 );
			if ( bAutoX && bAutoY ) {
				dTW = dW;
				dTH = dH;
			} else {
				dTW = bAutoX ? 0.0 : ( m_bgfit.m_bSizePct[ 0 ] ? nCW * m_bgfit.m_dSize[ 0 ] / 100.0 : m_bgfit.m_dSize[ 0 ] * dScale );
				dTH = bAutoY ? 0.0 : ( m_bgfit.m_bSizePct[ 1 ] ? nCH * m_bgfit.m_dSize[ 1 ] / 100.0 : m_bgfit.m_dSize[ 1 ] * dScale );
				if ( bAutoX )
					dTW = dTH * dW / dH;
				if ( bAutoY )
					dTH = dTW * dH / dW;
			}
		}
		break;
	}
	const int nTW = (int)floor( dTW + 0.5 ), nTH = (int)floor( dTH + 0.5 );
	if ( nTW < 1 || nTH < 1 )
		return;

	int nX0, nY0;
	if ( m_bgfit.m_bPosPct[ 0 ] )
		nX0 = rcCanvas.left + (int)floor( ( nCW - nTW ) * m_bgfit.m_dPos[ 0 ] / 100.0 + 0.5 );
	else
		nX0 = rcCanvas.left + (int)floor( m_bgfit.m_dPos[ 0 ] * dScale + 0.5 );
	if ( m_bgfit.m_bPosPct[ 1 ] )
		nY0 = rcCanvas.top + (int)floor( ( nCH - nTH ) * m_bgfit.m_dPos[ 1 ] / 100.0 + 0.5 );
	else
		nY0 = rcCanvas.top + (int)floor( m_bgfit.m_dPos[ 1 ] * dScale + 0.5 );

	SIZE sizeImg = { 0, 0 };
	if ( pRawResPic->prepare( nTW, nTH ) ) {   // a picture made for this tile
		sizeImg.cx = nTW;
		sizeImg.cy = nTH;
	} else {
		sizeImg = sizeOwn;   // the file's pixels, scaled by the drawtool
	}
	const int nIW = sizeImg.cx, nIH = sizeImg.cy;

	const bool bRepX = ( m_bgfit.m_eRepeat == HM_BG_TILE || m_bgfit.m_eRepeat == HM_BG_TILE_X );
	const bool bRepY = ( m_bgfit.m_eRepeat == HM_BG_TILE || m_bgfit.m_eRepeat == HM_BG_TILE_Y );
	const int nX1 = bRepX ? nX0 + (int)floor( (double)( rcCanvas.left - nX0 ) / nTW ) * nTW : nX0;
	const int nY1 = bRepY ? nY0 + (int)floor( (double)( rcCanvas.top - nY0 ) / nTH ) * nTH : nY0;

	// the one tile lying over the whole box is rounded by the drawtool ( an
	// antialiased edge ); any other tiling is clipped to the rounded box ( a
	// GDI region: aliased ). what repeats and shows one tile is one tile - a
	// picture larger than its rounded box used to get the region's stair-steps
	// over the antialiased colour under it ( seen on rdtest )
	bool bSaved = false;
	HRGN hRgn = NULL;
	if ( m_radius.IsRound() ) {
		const bool bWhole = nX1 <= rcCanvas.left && nY1 <= rcCanvas.top
		                    && nX1 + nTW >= rcCanvas.right && nY1 + nTH >= rcCanvas.bottom;
		if ( !bWhole ) {
			hRgn = hm_ps_round_rect_rgn( hDC, rcCanvas, m_radius );
			if ( hRgn ) {
				bSaved = ( SaveDC( hDC ) != 0 );
				if ( bSaved )
					SelectClipRgn( hDC, hRgn );
			}
		}
	}

	for ( int y = nY1; y < rcCanvas.bottom; y += nTH ) {
		for ( int x = nX1; x < rcCanvas.right; x += nTW ) {
			RECT rcTile = { x, y, x + nTW, y + nTH };
			RECT rcVisible;
			if ( !IntersectRect( &rcVisible, &rcTile, &rcCanvas ) )
				continue;
			RECT rcPart;   // the piece of the picture this tile shows
			rcPart.left = MulDiv( rcVisible.left - x, nIW, nTW );
			rcPart.top = MulDiv( rcVisible.top - y, nIH, nTH );
			rcPart.right = MulDiv( rcVisible.right - x, nIW, nTW );
			rcPart.bottom = MulDiv( rcVisible.bottom - y, nIH, nTH );
			if ( rcPart.right <= rcPart.left || rcPart.bottom <= rcPart.top )
				continue;
			if ( hRgn || !m_radius.IsRound() )
				pDrawTool->draw( hDC, rcVisible, pRawResPic, rcPart );
			else
				pDrawTool->draw( hDC, rcVisible, pRawResPic, rcPart, m_radius );
			if ( !bRepX )
				break;
		}
		if ( !bRepY )
			break;
	}

	if ( bSaved )
		RestoreDC( hDC, -1 );
	if ( hRgn )
		DeleteObject( hRgn );
}
//
void hm_rs_uires_pic::show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool ) {
	if ( !pDrawTool ) return;
	RECT rcRawResPart;
	RECT rcCanvasPart;
	RECT rcRawRes;
	hm_rs_rawres_pic* pRawResPic = getRawResPic();
	if ( !pRawResPic )
		return;
	//
	if ( !m_bgfit.IsStretch() ) {   // a css background: sized, placed, tiled
		_showBackground( hDC, rcCanvas, pDrawTool, pRawResPic );
		return;
	}
	//
	if ( m_rcSelect.right || m_rcSelect.bottom ) {
		rcRawRes = m_rcSelect;
	} else if ( pRawResPic->prepare( rcCanvas.right - rcCanvas.left, rcCanvas.bottom - rcCanvas.top ) ) {
		// a picture made for exactly this canvas ( a rasterized svg ): drawn 1 : 1
		rcRawRes.left = rcRawRes.top = 0;
		rcRawRes.right = rcCanvas.right - rcCanvas.left;
		rcRawRes.bottom = rcCanvas.bottom - rcCanvas.top;
	} else {
		SIZE sizePic;

		pRawResPic->fetchSize( sizePic );
		rcRawRes.left = 0;
		rcRawRes.top = 0;
		rcRawRes.right = sizePic.cx;
		rcRawRes.bottom = sizePic.cy;
	}

	// one rounded piece: the whole picture ( no 9-patch borders ) with corner radii
	if ( m_radius.IsRound() && !m_ufixL && !m_ufixT && !m_ufixR && !m_ufixB ) {
		pDrawTool->draw( hDC, rcCanvas, m_pRawResPic, rcRawRes, m_radius );
		return;
	}

	// left-top
	calcRectLT( rcRawRes, rcRawResPart );
	calcRectLT( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// left-bottom
	calcRectLB( rcRawRes, rcRawResPart );
	calcRectLB( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// right-top
	calcRectRT( rcRawRes, rcRawResPart );
	calcRectRT( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// right-bottom
	calcRectRB( rcRawRes, rcRawResPart );
	calcRectRB( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// top
	calcRectT( rcRawRes, rcRawResPart );
	calcRectT( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// left
	calcRectL( rcRawRes, rcRawResPart );
	calcRectL( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// right
	calcRectR( rcRawRes, rcRawResPart );
	calcRectR( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// bottom
	calcRectB( rcRawRes, rcRawResPart );
	calcRectB( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	// center
	calcRectC( rcRawRes, rcRawResPart );
	calcRectC( rcCanvas, rcCanvasPart );
	pDrawTool->draw( hDC, rcCanvasPart, m_pRawResPic, rcRawResPart );
	

}
//
hm_rs_rawres_pic* hm_rs_uires_pic::getRawResPic() {
	if ( m_pRawResPic ) return m_pRawResPic;
	
	m_pRawResPic = RAWPICFACTORY_INSTANCE->getObj( m_idRawRes );
	return m_pRawResPic;
}
//
bool hm_rs_uires_pic::loadRawRes( hm_ps_drawtool_i* pDrawTool ) {
	if ( !pDrawTool ) return false;
	hm_rs_rawres_pic* pRawResPic = NULL;

	pRawResPic = getRawResPic();
	if ( !pRawResPic )
		return false;
	
	return pDrawTool->loadRes( pRawResPic );
}
//
bool hm_rs_uires_pic::unloadRawRes( hm_ps_drawtool_i* pDrawTool ) {
	if ( !pDrawTool ) return false;
	hm_rs_rawres_pic* pRawResPic = NULL;

	pRawResPic = getRawResPic();
	if ( !pRawResPic )
		return false;
	
	return pDrawTool->unloadRes( pRawResPic );
}


//
bool hm_rs_uires_pic::calcRectLT( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.left;
	rcOut.top = rcRef.top;
	rcOut.right = rcRef.left + m_ufixL;
	rcOut.bottom = rcRef.top + m_ufixT;
	return true;
}

//
bool hm_rs_uires_pic::calcRectLB( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.left;
	rcOut.right = rcRef.left + m_ufixL;
	rcOut.top = rcRef.bottom - m_ufixB;
	rcOut.bottom = rcRef.bottom;
	return true;
}

//
bool hm_rs_uires_pic::calcRectRT( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.right - m_ufixR;
	rcOut.top = rcRef.top;
	rcOut.right = rcRef.right;
	rcOut.bottom = rcRef.top + m_ufixT;
	return true;
}

//
bool hm_rs_uires_pic::calcRectRB( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.right - m_ufixR;
	rcOut.top = rcRef.bottom - m_ufixB;
	rcOut.right = rcRef.right;
	rcOut.bottom = rcRef.bottom;
	return true;
}

//
bool hm_rs_uires_pic::calcRectT( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.left + m_ufixL;
	rcOut.right = rcRef.right - m_ufixR;
	rcOut.top = rcRef.top;
	rcOut.bottom = rcRef.top + m_ufixT;
	return true;
}

//
bool hm_rs_uires_pic::calcRectL( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.left;
	rcOut.right = rcRef.left + m_ufixL;
	rcOut.top = rcRef.top + m_ufixT;
	rcOut.bottom = rcRef.bottom - m_ufixB;
	return true;
}

//
bool hm_rs_uires_pic::calcRectB( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.left + m_ufixL;
	rcOut.right = rcRef.right - m_ufixR;
	rcOut.top = rcRef.bottom - m_ufixB;
	rcOut.bottom = rcRef.bottom;
	return true;
}

//
bool hm_rs_uires_pic::calcRectR( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.right - m_ufixR;
	rcOut.top = rcRef.top + m_ufixT;
	rcOut.bottom = rcRef.bottom - m_ufixB;
	rcOut.right = rcRef.right;
	return true;
}

//
bool hm_rs_uires_pic::calcRectC( const RECT& rcRef, RECT& rcOut ) {
	rcOut.left = rcRef.left + m_ufixL;
	rcOut.right = rcRef.right - m_ufixR;
	rcOut.top = rcRef.top + m_ufixT;
	rcOut.bottom = rcRef.bottom - m_ufixB;
	return true;
}

