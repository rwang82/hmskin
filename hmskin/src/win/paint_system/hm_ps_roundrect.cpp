#include "stdafx.h"
#include "win\paint_system\hm_ps_roundrect.h"
#include "hmskin.h"   // hm_layout_scale

static double _Min( double a, double b ) {
	return a < b ? a : b;
}

void HMLIB_API hm_ps_round_rect_resolve( const RECT& rc, const hm_box_radius& radius, double dRH[ 4 ], double dRV[ 4 ] ) {
	const double dW = (double)( rc.right - rc.left ), dH = (double)( rc.bottom - rc.top ), dS = hm_layout_scale();
	for ( int i = 0; i < 4; ++i ) {
		const double d = radius.m_dRadius[ i ] > 0.0 ? radius.m_dRadius[ i ] : 0.0;
		dRH[ i ] = radius.m_bPercent[ i ] ? dW * d / 100.0 : d * dS;
		dRV[ i ] = radius.m_bPercent[ i ] ? dH * d / 100.0 : d * dS;
	}
	// corners: 0 top-left, 1 top-right, 2 bottom-right, 3 bottom-left
	double f = 1.0;
	if ( dRH[ 0 ] + dRH[ 1 ] > 0.0 ) f = _Min( f, dW / ( dRH[ 0 ] + dRH[ 1 ] ) );
	if ( dRH[ 3 ] + dRH[ 2 ] > 0.0 ) f = _Min( f, dW / ( dRH[ 3 ] + dRH[ 2 ] ) );
	if ( dRV[ 0 ] + dRV[ 3 ] > 0.0 ) f = _Min( f, dH / ( dRV[ 0 ] + dRV[ 3 ] ) );
	if ( dRV[ 1 ] + dRV[ 2 ] > 0.0 ) f = _Min( f, dH / ( dRV[ 1 ] + dRV[ 2 ] ) );
	if ( f < 1.0 ) {
		for ( int i = 0; i < 4; ++i ) {
			dRH[ i ] *= f;
			dRV[ i ] *= f;
		}
	}
}

void HMLIB_API hm_ps_round_rect_path( const RECT& rc, const hm_box_radius& radius, Gdiplus::GraphicsPath& path, double dInset ) {
	double dRH[ 4 ], dRV[ 4 ];
	hm_ps_round_rect_resolve( rc, radius, dRH, dRV );
	for ( int i = 0; i < 4; ++i ) {   // the inset box's corners: the same arcs shrunk by the inset
		dRH[ i ] -= dInset;
		dRV[ i ] -= dInset;
		if ( dRH[ i ] < 0.0 ) dRH[ i ] = 0.0;
		if ( dRV[ i ] < 0.0 ) dRV[ i ] = 0.0;
	}
	const Gdiplus::REAL l = (Gdiplus::REAL)( rc.left + dInset ), t = (Gdiplus::REAL)( rc.top + dInset ), r = (Gdiplus::REAL)( rc.right - dInset ), b = (Gdiplus::REAL)( rc.bottom - dInset );
	path.Reset();
	path.StartFigure();
	// each corner: a quarter arc where it has a radius, the corner point where it has none
	if ( dRH[ 0 ] > 0.0 && dRV[ 0 ] > 0.0 )
		path.AddArc( l, t, (Gdiplus::REAL)( 2.0 * dRH[ 0 ] ), (Gdiplus::REAL)( 2.0 * dRV[ 0 ] ), 180.0f, 90.0f );
	else
		path.AddLine( l, t, l, t );
	if ( dRH[ 1 ] > 0.0 && dRV[ 1 ] > 0.0 )
		path.AddArc( r - (Gdiplus::REAL)( 2.0 * dRH[ 1 ] ), t, (Gdiplus::REAL)( 2.0 * dRH[ 1 ] ), (Gdiplus::REAL)( 2.0 * dRV[ 1 ] ), 270.0f, 90.0f );
	else
		path.AddLine( r, t, r, t );
	if ( dRH[ 2 ] > 0.0 && dRV[ 2 ] > 0.0 )
		path.AddArc( r - (Gdiplus::REAL)( 2.0 * dRH[ 2 ] ), b - (Gdiplus::REAL)( 2.0 * dRV[ 2 ] ), (Gdiplus::REAL)( 2.0 * dRH[ 2 ] ), (Gdiplus::REAL)( 2.0 * dRV[ 2 ] ), 0.0f, 90.0f );
	else
		path.AddLine( r, b, r, b );
	if ( dRH[ 3 ] > 0.0 && dRV[ 3 ] > 0.0 )
		path.AddArc( l, b - (Gdiplus::REAL)( 2.0 * dRV[ 3 ] ), (Gdiplus::REAL)( 2.0 * dRH[ 3 ] ), (Gdiplus::REAL)( 2.0 * dRV[ 3 ] ), 90.0f, 90.0f );
	else
		path.AddLine( l, b, l, b );
	path.CloseFigure();
}

HRGN HMLIB_API hm_ps_round_rect_rgn( HDC hDC, const RECT& rc, const hm_box_radius& radius ) {
	if ( !hDC )
		return NULL;
	try {
		Gdiplus::Graphics graph( hDC );
		Gdiplus::GraphicsPath path;
		hm_ps_round_rect_path( rc, radius, path );
		Gdiplus::Region region( &path );
		return region.GetHRGN( &graph );
	} catch ( ... ) {
		return NULL;
	}
}
