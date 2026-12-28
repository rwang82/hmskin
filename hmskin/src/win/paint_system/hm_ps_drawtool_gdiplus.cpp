#include "stdafx.h"
#include "win\paint_system\hm_ps_drawtool_gdiplus.h"
#include "common\FuncPack.h"
#include "win\frame\hm_debug_utils.h"
#include "win\frame\hm_perf_stats.h"
#include "win\resource_system\hm_rs_uires_text.h"
#include "win\paint_system\hm_ps_roundrect.h"
#include "hmskin.h"   // hm_layout_scale
#include "win\wcmp\hm_emoji_raster.h"   // a colour emoji run's picture and its baseline
#include "win\wcmp\hm_css_layout.h"   // the ellipsis cut ( DirectWrite advances, as the layout measured )
#include <stdexcept>
#include <math.h>
#include <AtlConv.h>
//
hm_ps_drawtool_gdiplus::hm_ps_drawtool_gdiplus() {}

//
hm_ps_drawtool_gdiplus::~hm_ps_drawtool_gdiplus() {}

//
bool hm_ps_drawtool_gdiplus::loadRes( hm_rs_rawres_pic* pRawResPic ) {
	if ( !pRawResPic ) return false;
	pRawResPic->addResRefCnt( hm_rs_rawres_pic::REFRES_IMAGE_GP );
	return true;
}

//
bool hm_ps_drawtool_gdiplus::unloadRes( hm_rs_rawres_pic* pRawResPic ) {
	if ( !pRawResPic ) return false;
	pRawResPic->releaseResRefCnt( hm_rs_rawres_pic::REFRES_IMAGE_GP );
	return true;
}

//
void hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_pic* pRawResPic, const RECT& rcRawResPart ) {
	if ( !pRawResPic ) return;
	Gdiplus::Image* pImage = NULL;
	//HDC hMemDC;
	Gdiplus::RectF rcDraw( (Gdiplus::REAL)rcCanvas.left, (Gdiplus::REAL)rcCanvas.top, (Gdiplus::REAL)(rcCanvas.right - rcCanvas.left), (Gdiplus::REAL)(rcCanvas.bottom - rcCanvas.top) );
	
	pImage = pRawResPic->getGPImage();
	//hMemDC = ::CreateCompatibleDC( hDC );
	
	Gdiplus::Graphics graph( hDC );
	// crisp stretched bitmaps: high quality interpolation + half pixel offset
	// ( default bilinear made upscaled 9-patch edges look blurry/jagged )
	graph.SetInterpolationMode( Gdiplus::InterpolationModeHighQualityBicubic );
	graph.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );
	//graph.DrawImage( pImage, rcDraw, pUIResPic->m_uLeft, pUIResPic->m_uTop, pUIResPic->m_nWidth, pUIResPic->m_uHeight, Gdiplus::UnitPixel );
	graph.DrawImage( pImage, rcDraw, (Gdiplus::REAL)rcRawResPart.left, (Gdiplus::REAL)rcRawResPart.top,
		(Gdiplus::REAL)( rcRawResPart.right - rcRawResPart.left ),
		(Gdiplus::REAL)( rcRawResPart.bottom - rcRawResPart.top ),
		Gdiplus::UnitPixel );
	graph.ReleaseHDC( hDC );
	
	//::DeleteObject( hMemDC );
	pRawResPic->freeGPImage();
	//pRawResPic-
}

//
bool hm_ps_drawtool_gdiplus::loadRes( hm_rs_rawres_font* pRawResFont ) {
	if ( !pRawResFont ) return false;
	pRawResFont->addResRefCnt( hm_rs_rawres_font::REFRES_FONT_GP );
	return true;
}
//
bool hm_ps_drawtool_gdiplus::unloadRes( hm_rs_rawres_font* pRawResFont ) {
	if ( !pRawResFont ) return false;
	pRawResFont->releaseResRefCnt( hm_rs_rawres_font::REFRES_FONT_GP );
	return true;
}
//
bool hm_ps_drawtool_gdiplus::loadRes( hm_rs_rawres_color* pRawResColor ) {
	if ( !pRawResColor ) return false;
	pRawResColor->addResRefCnt( hm_rs_rawres_color::REFRES_COLOR_GP );
	return true;
}
//
bool hm_ps_drawtool_gdiplus::unloadRes( hm_rs_rawres_color* pRawResColor ) {
	if ( !pRawResColor ) return false;
	pRawResColor->releaseResRefCnt( hm_rs_rawres_color::REFRES_COLOR_GP );
	return true;
}
//
bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_color* pRawResColor ) {
	if ( !pRawResColor ) return false;
	Gdiplus::Graphics graph( hDC );
	Gdiplus::SolidBrush brush( pRawResColor->getGPColor() );

	graph.FillRectangle( &brush, rcCanvas.left, rcCanvas.top, rcCanvas.right - rcCanvas.left, rcCanvas.bottom - rcCanvas.top );
	return true;
}
//
// a box filled with a brush, its corners following the radius: antialiased geometry
// on whole pixels ( PixelOffsetModeHalf ), like FillRectangle's edges
static void _FillRounded( Gdiplus::Graphics& graph, const RECT& rcCanvas, const hm_box_radius& radius, Gdiplus::Brush* pBrush ) {
	if ( !radius.IsRound() ) {
		graph.FillRectangle( pBrush, rcCanvas.left, rcCanvas.top, rcCanvas.right - rcCanvas.left, rcCanvas.bottom - rcCanvas.top );
		return;
	}
	graph.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
	graph.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );   // antialiased geometry lands on whole pixels, like FillRectangle's
	Gdiplus::GraphicsPath path;
	hm_ps_round_rect_path( rcCanvas, radius, path );
	graph.FillPath( pBrush, &path );
}

bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_color* pRawResColor, const hm_box_radius& radius ) {
	if ( !pRawResColor ) return false;
	if ( !radius.IsRound() )
		return draw( hDC, rcCanvas, pRawResColor );
	Gdiplus::Graphics graph( hDC );
	Gdiplus::SolidBrush brush( pRawResColor->getGPColor() );
	_FillRounded( graph, rcCanvas, radius, &brush );
	return true;
}

// a dashed / dotted stroke: a pen in Chromium's pattern - 3 on 2 off for a
// dash, dots for a dot ( measured in the devtools on a 1px dashed tile )
static void _DashPen( Gdiplus::Pen& pen, int nWidth, int nStyle ) {
	if ( nStyle == HM_PS_BORDER_DASHED ) {
		// the pattern is in pen-width units: 3 css px on, 2 off whatever the pen rounds to
		const double dUnit = hm_layout_scale() / (double)nWidth;
		Gdiplus::REAL dash[ 2 ] = { (Gdiplus::REAL)( 3.0 * dUnit ), (Gdiplus::REAL)( 2.0 * dUnit ) };
		pen.SetDashStyle( Gdiplus::DashStyleCustom );
		pen.SetDashPattern( dash, 2 );
	} else if ( nStyle == HM_PS_BORDER_DOTTED ) {
		pen.SetDashStyle( Gdiplus::DashStyleDot );
		pen.SetDashCap( Gdiplus::DashCapRound );
	}
}

// a dashed / dotted edge on a square box: a pen line along the middle of its strip
static void _DrawEdge( Gdiplus::Graphics& graph, double x1, double y1, double x2, double y2, int nWidth, int nStyle, Gdiplus::Color clr ) {
	Gdiplus::Pen pen( clr, (Gdiplus::REAL)nWidth );
	_DashPen( pen, nWidth, nStyle );
	graph.DrawLine( &pen, (Gdiplus::REAL)x1, (Gdiplus::REAL)y1, (Gdiplus::REAL)x2, (Gdiplus::REAL)y2 );
}

bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, const int nWidths[ 4 ], const int nStyles[ 4 ], hm_rs_rawres_color* pRawResColor, const hm_box_radius& radius ) {
	const int wT = nWidths[ 0 ], wR = nWidths[ 1 ], wB = nWidths[ 2 ], wL = nWidths[ 3 ];
	const bool bDash = ( wT > 0 && nStyles[ 0 ] ) || ( wR > 0 && nStyles[ 1 ] ) || ( wB > 0 && nStyles[ 2 ] ) || ( wL > 0 && nStyles[ 3 ] );
	if ( !bDash )
		return draw( hDC, rcCanvas, nWidths, pRawResColor, radius );   // as before: solid strips or the rounded stroke
	if ( !pRawResColor ) return false;
	Gdiplus::Graphics graph( hDC );
	graph.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
	graph.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );
	const Gdiplus::Color clr = pRawResColor->getGPColor();
	const double l = rcCanvas.left, t = rcCanvas.top, r = rcCanvas.right, b = rcCanvas.bottom;
	if ( radius.IsRound() && wT == wR && wT == wB && wT == wL && wT > 0 ) {
		// the stroke follows the rounded box ( the upload tiles are rounded ): the dashed pen on the inset path
		const double dInset = wT / 2.0;
		const double dW = r - l - 2.0 * dInset, dH = b - t - 2.0 * dInset;
		if ( dW <= 0.0 || dH <= 0.0 ) {
			Gdiplus::SolidBrush brush( clr );
			_FillRounded( graph, rcCanvas, radius, &brush );
			return true;
		}
		Gdiplus::GraphicsPath path;
		hm_ps_round_rect_path( rcCanvas, radius, path, dInset );
		Gdiplus::Pen pen( clr, (Gdiplus::REAL)wT );
		_DashPen( pen, wT, nStyles[ 0 ] );
		graph.DrawPath( &pen, &path );
		return true;
	}
	// square corners: the solid edges as strips, the dashed ones as lines in their place
	Gdiplus::SolidBrush brush( clr );
	if ( wT > 0 && !nStyles[ 0 ] ) graph.FillRectangle( &brush, (Gdiplus::REAL)l, (Gdiplus::REAL)t, (Gdiplus::REAL)( r - l ), (Gdiplus::REAL)wT );
	if ( wB > 0 && !nStyles[ 2 ] ) graph.FillRectangle( &brush, (Gdiplus::REAL)l, (Gdiplus::REAL)( b - wB ), (Gdiplus::REAL)( r - l ), (Gdiplus::REAL)wB );
	if ( wL > 0 && !nStyles[ 3 ] ) graph.FillRectangle( &brush, (Gdiplus::REAL)l, (Gdiplus::REAL)( t + wT ), (Gdiplus::REAL)wL, (Gdiplus::REAL)( ( b - wB ) - ( t + wT ) ) );
	if ( wR > 0 && !nStyles[ 1 ] ) graph.FillRectangle( &brush, (Gdiplus::REAL)( r - wR ), (Gdiplus::REAL)( t + wT ), (Gdiplus::REAL)wR, (Gdiplus::REAL)( ( b - wB ) - ( t + wT ) ) );
	if ( wT > 0 && nStyles[ 0 ] ) _DrawEdge( graph, l, t + wT / 2.0, r, t + wT / 2.0, wT, nStyles[ 0 ], clr );
	if ( wB > 0 && nStyles[ 2 ] ) _DrawEdge( graph, l, b - wB / 2.0, r, b - wB / 2.0, wB, nStyles[ 2 ], clr );
	if ( wL > 0 && nStyles[ 3 ] ) _DrawEdge( graph, l + wL / 2.0, t + wT, l + wL / 2.0, b - wB, wL, nStyles[ 3 ], clr );
	if ( wR > 0 && nStyles[ 1 ] ) _DrawEdge( graph, r - wR / 2.0, t + wT, r - wR / 2.0, b - wB, wR, nStyles[ 1 ], clr );
	return true;
}

bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, const int nWidths[ 4 ], hm_rs_rawres_color* pRawResColor, const hm_box_radius& radius ) {
	if ( !pRawResColor ) return false;
	const int wT = nWidths[ 0 ], wR = nWidths[ 1 ], wB = nWidths[ 2 ], wL = nWidths[ 3 ];
	if ( wT <= 0 && wR <= 0 && wB <= 0 && wL <= 0 ) return false;
	Gdiplus::Graphics graph( hDC );
	Gdiplus::SolidBrush brush( pRawResColor->getGPColor() );
	if ( radius.IsRound() && wT == wR && wT == wB && wT == wL && wT > 0 ) {
		// the stroke follows the rounded box: a pen of the width on the path inset by
		// half of it ( antialiased ). a per-edge border on a rounded box: strips below
		const double dInset = wT / 2.0;
		const double dW = ( rcCanvas.right - rcCanvas.left ) - 2.0 * dInset, dH = ( rcCanvas.bottom - rcCanvas.top ) - 2.0 * dInset;
		if ( dW <= 0.0 || dH <= 0.0 ) {
			_FillRounded( graph, rcCanvas, radius, &brush );
			return true;
		}
		graph.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
		graph.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );
		Gdiplus::GraphicsPath path;
		hm_ps_round_rect_path( rcCanvas, radius, path, dInset );
		Gdiplus::Pen pen( pRawResColor->getGPColor(), (Gdiplus::REAL)wT );
		graph.DrawPath( &pen, &path );
		return true;
	}
	// square corners: four strips, crisp ( the top and bottom ones span the corners )
	const int l = rcCanvas.left, t = rcCanvas.top, r = rcCanvas.right, b = rcCanvas.bottom;
	if ( wT > 0 ) graph.FillRectangle( &brush, l, t, r - l, wT );
	if ( wB > 0 ) graph.FillRectangle( &brush, l, b - wB, r - l, wB );
	if ( wL > 0 ) graph.FillRectangle( &brush, l, t + wT, wL, ( b - wB ) - ( t + wT ) );
	if ( wR > 0 ) graph.FillRectangle( &brush, r - wR, t + wT, wR, ( b - wB ) - ( t + wT ) );
	return true;
}

bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, const hm_ps_gradient& gradient, const hm_box_radius& radius ) {
	if ( gradient.m_stops.size() < 2 ) return false;
	// the css gradient line: through the centre along the angle, as long as the
	// box's projection on it ( |W sin| + |H cos| ), the stops measured along it
	const double dW = rcCanvas.right - rcCanvas.left, dH = rcCanvas.bottom - rcCanvas.top;
	const double dRad = gradient.m_dAngle * 3.14159265358979323846 / 180.0;
	const double dLen = fabs( dW * sin( dRad ) ) + fabs( dH * cos( dRad ) );
	const double dHalf = dLen / 2.0;
	const double dCx = rcCanvas.left + dW / 2.0, dCy = rcCanvas.top + dH / 2.0;
	Gdiplus::PointF ptFrom( (Gdiplus::REAL)( dCx - sin( dRad ) * dHalf ), (Gdiplus::REAL)( dCy + cos( dRad ) * dHalf ) );
	Gdiplus::PointF ptTo( (Gdiplus::REAL)( dCx + sin( dRad ) * dHalf ), (Gdiplus::REAL)( dCy - cos( dRad ) * dHalf ) );
	std::vector< Gdiplus::Color > colors;
	std::vector< Gdiplus::REAL > pos;
	for ( size_t i = 0; i < gradient.m_stops.size(); ++i ) {
		colors.push_back( Gdiplus::Color( gradient.m_stops[ i ].m_uArgb ) );
		pos.push_back( (Gdiplus::REAL)gradient.m_stops[ i ].m_dPos );
	}
	Gdiplus::LinearGradientBrush brush( ptFrom, ptTo, colors[ 0 ], colors[ colors.size() - 1 ] );
	if ( brush.SetInterpolationColors( &colors[ 0 ], &pos[ 0 ], (INT)colors.size() ) != Gdiplus::Ok )
		return false;
	Gdiplus::Graphics graph( hDC );
	_FillRounded( graph, rcCanvas, radius, &brush );
	return true;
}
//
void hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_pic* pRawResPic, const RECT& rcRawResPart, const hm_box_radius& radius ) {
	if ( !pRawResPic ) return;
	if ( !radius.IsRound() ) {
		draw( hDC, rcCanvas, pRawResPic, rcRawResPart );
		return;
	}
	Gdiplus::Image* pImage = pRawResPic->getGPImage();
	if ( !pImage ) return;
	const INT nSrcW = rcRawResPart.right - rcRawResPart.left, nSrcH = rcRawResPart.bottom - rcRawResPart.top;
	if ( nSrcW < 1 || nSrcH < 1 )
		return;
	Gdiplus::Graphics graph( hDC );
	graph.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
	graph.SetInterpolationMode( Gdiplus::InterpolationModeHighQualityBicubic );
	graph.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );
	// the picture as a texture stretched onto the canvas, filled through the
	// rounded path: its edge is antialiased ( a clip region's would not be )
	Gdiplus::GraphicsPath path;
	hm_ps_round_rect_path( rcCanvas, radius, path );
	Gdiplus::Rect rcSrc( rcRawResPart.left, rcRawResPart.top, nSrcW, nSrcH );
	Gdiplus::TextureBrush brush( pImage, Gdiplus::WrapModeClamp, rcSrc );
	const Gdiplus::REAL fSX = (Gdiplus::REAL)( rcCanvas.right - rcCanvas.left ) / (Gdiplus::REAL)nSrcW;
	const Gdiplus::REAL fSY = (Gdiplus::REAL)( rcCanvas.bottom - rcCanvas.top ) / (Gdiplus::REAL)nSrcH;
	Gdiplus::Matrix matrix( fSX, 0.0f, 0.0f, fSY, (Gdiplus::REAL)rcCanvas.left, (Gdiplus::REAL)rcCanvas.top );
	brush.SetTransform( &matrix );
	graph.FillPath( &brush, &path );
	pRawResPic->freeGPImage();
}
//
// a colour emoji run: the rasterized picture of its glyphs ( hm_rs_rawres_emoji )
// where the run's pen is, its glyphs on the text's baseline - the faces differ in
// their ascent ( measured: GDI+ and DirectWrite agree on one face's baseline ),
// hm_emoji_baseline_dy says by how much. false = no picture: the run is drawn
// as monochrome text instead
static bool _drawRunPic( HDC hDC, const RECT& rcCanvas, const hm_uires_text_data* pText, const hm_uires_text_data::hm_uires_text_run& run,
                         double dblX0, double dblScale, hm_rs_rawres_font* pRawResFont ) {
	hm_rs_rawres_pic* pPic = RAWPICFACTORY_INSTANCE->getObj( run.m_idRawResPic );
	const int nW = (int)( run.m_dW * dblScale + 0.5 ), nH = (int)( run.m_dH * dblScale + 0.5 );
	if ( !pPic || nW < 1 || nH < 1 )
		return false;
	if ( !pPic->prepare( nW, nH ) )
		return false;   // no Direct2D here, or the raster failed
	int nY = rcCanvas.top;
	if ( pText->m_eAlginment == hm_uires_text_data::EALGINMENT_VCENTER || ( pText->m_eTextFlag & hm_uires_text_data::TEXTFLAG_VCENTER ) )
		nY += ( ( rcCanvas.bottom - rcCanvas.top ) - nH ) / 2;   // the line in the middle of the box, as the text's is
	hm_rs_rawres_font* pRunFont = RAWFONTFACTORY_INSTANCE->getObj( run.m_idRawResFont );
	double dDy = 0.0;
	if ( pRunFont && hm_emoji_baseline_dy( pRawResFont->getFontParam().m_strFaceName.c_str(), pRunFont->getFontParam().m_strFaceName.c_str(),
	                                       pRunFont->getFontParam().m_uSize, dDy ) )
		nY += (int)floor( dDy + 0.5 );
	const int nX = (int)( dblX0 + run.m_dX * dblScale + 0.5 );
	const RECT rcPic = { nX, nY, nX + nW, nY + nH }, rcPart = { 0, 0, nW, nH };
	if ( pText->m_eTextFlag & hm_uires_text_data::TEXTFLAG_CLIP_BOX ) {
		// the element clips its overflow ( the text path's clip ): a pixel of room for the antialiased fringe
		if ( !::SaveDC( hDC ) )
			return true;
		::IntersectClipRect( hDC, rcCanvas.left - 1, rcCanvas.top, rcCanvas.right + 1, rcCanvas.bottom );
		hm_ps_drawtool_gdiplus::getInstance()->draw( hDC, rcPic, pPic, rcPart );
		::RestoreDC( hDC, -1 );
	} else {
		hm_ps_drawtool_gdiplus::getInstance()->draw( hDC, rcPic, pPic, rcPart );
	}
	return true;
}

// Text is drawn in grayscale antialiasing ( grid-fitted ): ClearType's colour fringes turn into
// jaggies wherever the pixels are shown scaled - a Retina screen showing a 1x screenshot, a VM
// window, a README picture on a hidpi display - and a 15px CJK glyph is mostly fringe. Measured on
// the VM ( 2026-12-28 ): GDI+ system default = ClearTypeGridFit = GDI DrawText CLEARTYPE at 15 /
// 16px, so this is the one lever. HMSKIN_TEXT_HINT=cleartype ( or =system ) asks for the fringes back,
// =aa is grayscale without grid fitting ( the unhinted outlines a browser on macOS draws )
static Gdiplus::TextRenderingHint _TextHint() {
	static Gdiplus::TextRenderingHint eHint = Gdiplus::TextRenderingHintAntiAliasGridFit;
	static bool bRead = false;
	if ( !bRead ) {
		bRead = true;
		TCHAR szVal[ 16 ] = { 0 };
		if ( ::GetEnvironmentVariable( _T( "HMSKIN_TEXT_HINT" ), szVal, 16 ) > 0 ) {
			if ( !_tcsicmp( szVal, _T( "aa" ) ) )
				eHint = Gdiplus::TextRenderingHintAntiAlias;
			else if ( !_tcsicmp( szVal, _T( "cleartype" ) ) )
				eHint = Gdiplus::TextRenderingHintClearTypeGridFit;
			else if ( !_tcsicmp( szVal, _T( "system" ) ) )
				eHint = Gdiplus::TextRenderingHintSystemDefault;
			else if ( !_tcsicmp( szVal, _T( "gray" ) ) )
				eHint = Gdiplus::TextRenderingHintAntiAliasGridFit;
		}
	}
	return eHint;
}

bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, hm_uires_text_data* pText, hm_rs_rawres_font* pRawResFont, hm_rs_rawres_color* pRawResColor, bool bMultiLine ) {
	if ( !pText || !pRawResFont || !pRawResColor ) return false;
	// css text-overflow: ellipsis - the text is wider than its box: the longest
	// stretch that fits with the dots is drawn instead ( the runs give way: the
	// cut text is one face ). the box's width is only known here ( the WMP layer
	// is filled before the layout, a resize re-lays out without refilling ), so
	// the cut is made per draw and kept for the width it was made for
	bool bEllipsized = false;
	hm_uires_text_data::tstring_type strEllipsis;
	if ( ( pText->m_eTextFlag & hm_uires_text_data::TEXTFLAG_ELLIPSIS ) && pText->m_dTextW > 0.0 ) {
		const double dblScaleE = hm_layout_scale();
		// the box is whole device pixels ( floored at both edges ): a text that
		// fills its own box may be a fraction of one past it - not a cut
		const double dblAvail = ( rcCanvas.right - rcCanvas.left + 1 ) / dblScaleE;
		if ( pText->m_dTextW > dblAvail + 0.01 && dblAvail > 0.0 ) {
			if ( pText->m_dEllipsisAvail != dblAvail ) {
				const hm_rs_font_param& fp = pRawResFont->getFontParam();
				pText->m_nEllipsisCut = hm_css_text_ellipsis_cut( hm_css_shared_metrics(), pText->m_tstrData.c_str(),
				                                                 (double)fp.m_uSize / dblScaleE,
				                                                 ( fp.m_uFlagStyle & FONTSTYLE_BOLD ) ? 700 : 400,
				                                                 ( fp.m_uFlagStyle & FONTSTYLE_ITALIC ) != 0, fp.m_strFaceName.c_str(), dblAvail );
				pText->m_dEllipsisAvail = dblAvail;
			}
			if ( pText->m_nEllipsisCut < pText->m_tstrData.size() ) {
				strEllipsis = pText->m_tstrData.substr( 0, pText->m_nEllipsisCut );
				strEllipsis += _T( "\x2026" );
				bEllipsized = true;
			}
		}
	}
	if ( !pText->m_runs.empty() && !bEllipsized ) {   // css font fallback: a run per face, each where the runs place it
		const double dblScale = hm_layout_scale();
		const double dblW = pText->m_dTextW * dblScale;
		double dblX0 = rcCanvas.left;   // the whole text aligned in the district as one
		if ( pText->m_eAlginment == hm_uires_text_data::EALGINMENT_VCENTER )
			dblX0 += ( ( rcCanvas.right - rcCanvas.left ) - dblW ) * 0.5;
		else if ( pText->m_eAlginment == hm_uires_text_data::EALGINMENT_RIGHT )
			dblX0 = rcCanvas.right - dblW;
		for ( size_t i = 0; i < pText->m_runs.size(); ++i ) {
			const hm_uires_text_data::hm_uires_text_run& run = pText->m_runs[ i ];
			if ( run.m_nFrom + run.m_nLen > pText->m_tstrData.size() )
				continue;   // a run of a text this layer no longer shows ( setText clears the runs; this is the belt )
			if ( run.m_idRawResPic && _drawRunPic( hDC, rcCanvas, pText, run, dblX0, dblScale, pRawResFont ) )
				continue;   // a colour emoji: the picture of its glyphs where the run's pen is
			hm_rs_rawres_font* pRunFont = RAWFONTFACTORY_INSTANCE->getObj( run.m_idRawResFont );
			if ( !pRunFont )
				pRunFont = pRawResFont;   // not booked: the primary face draws it ( a box ), as before
			hm_uires_text_data part( *pText );
			part.m_runs.clear();
			part.m_tstrData = pText->m_tstrData.substr( run.m_nFrom, run.m_nLen );
			part.m_idRawResFont = run.m_idRawResFont;
			part.m_nAlignment = 0;
			part.m_eAlginment = hm_uires_text_data::EALGINMENT_LEFT;
			if ( pText->m_eAlginment == hm_uires_text_data::EALGINMENT_VCENTER )
				part.m_eTextFlag = (hm_uires_text_data::ENUMTEXTFALG)( part.m_eTextFlag | hm_uires_text_data::TEXTFLAG_VCENTER );   // the line stays centred in the height
			// the run's district: from its pen to the text's end ( under CLIP_BOX the clip runs on - a glyph may overhang )
			RECT rcRun = { (LONG)( dblX0 + run.m_dX * dblScale + 0.5 ), rcCanvas.top, (LONG)( dblX0 + dblW + 0.5 ), rcCanvas.bottom };
			draw( hDC, rcRun, &part, pRunFont, pRawResColor, false );
		}
		return true;
	}
	hm_perf_text_guard perf( HM_PERF_TOOL_GP, (unsigned int)pText->m_tstrData.size(),
	                         pText->m_tstrData.c_str() );
	TCHAR* pTextData = NULL;
	int sizeTextData = 0;
	Gdiplus::Graphics graph( hDC );
	graph.SetTextRenderingHint( _TextHint() );
	Gdiplus::RectF rcDraw( (Gdiplus::REAL)rcCanvas.left, (Gdiplus::REAL)rcCanvas.top, (Gdiplus::REAL)(rcCanvas.right - rcCanvas.left), (Gdiplus::REAL)(rcCanvas.bottom - rcCanvas.top) );
	
	const TCHAR* szDraw = bEllipsized ? strEllipsis.c_str() : pText->m_tstrData.c_str();
	sizeTextData = (int)_tcslen( szDraw ) + 1;
	pTextData = new TCHAR[ sizeTextData ];
	CFuncPack fpkDelBuf( ::gfnDelBuf< TCHAR >, pTextData );
	_tcscpy_s( pTextData, sizeTextData, szDraw );
	const bool bExact = ( pText->m_eTextFlag & hm_uires_text_data::TEXTFLAG_EXACT_ADVANCE ) != 0;
	const hm_uires_text_data::ENUMALGINMENT eAlign = pText->m_eAlginment;
	// single-line labels: NoWrap ( never wrap ) and NO LineLimit - a line slightly taller
	// than a knife-edge rect must still render ( bottom-clipped a pixel );
	// LineLimit made whole lines vanish at fractional DPI scales.
	Gdiplus::StringFormat strFormat( ( bMultiLine && !bExact ) ? (Gdiplus::StringFormatFlags)0 : Gdiplus::StringFormatFlagsNoWrap, LANG_NEUTRAL );
	//
	if ( eAlign == hm_uires_text_data::EALGINMENT_RIGHT ) {
		strFormat.SetAlignment( Gdiplus::StringAlignmentFar );
	} else if ( eAlign == hm_uires_text_data::EALGINMENT_VCENTER ) {
		strFormat.SetAlignment( Gdiplus::StringAlignmentCenter );
		// vertical centering needs line alignment; SetAlignment only centers horizontally
		// ( text used to hug the top of its district in buttons etc. )
		strFormat.SetLineAlignment( Gdiplus::StringAlignmentCenter );
	} else {
		strFormat.SetAlignment( Gdiplus::StringAlignmentNear );
	}
	if ( pText->m_eTextFlag & hm_uires_text_data::TEXTFLAG_VCENTER )
		strFormat.SetLineAlignment( Gdiplus::StringAlignmentCenter );   // an <input>'s line in the middle of its box
	if ( bExact ) {
		// DrawString starts the pen this far inside its layout rect, and drops
		// a last glyph whose layout box no longer fits in it ( measured: the
		// inset is ( px + 2 ) / 6, shifting by it reproduces a driver string's
		// pixels glyph for glyph, and the box wants the same room again past
		// the text ). so the rect takes the inset out on its near side and has
		// all its room on the far one: the pen lands on the district's left
		// edge, centered and right-aligned text stay relative to the same box
		const int nPx = (int)pRawResFont->getFontParam().m_uSize;
		const Gdiplus::REAL rInset = (Gdiplus::REAL)( ( nPx + 2 ) / 6 );
		const Gdiplus::REAL rRoom = (Gdiplus::REAL)( ( (int)pText->m_tstrData.size() + 2 ) * nPx * 2 );   // two em per glyph
		if ( eAlign == hm_uires_text_data::EALGINMENT_RIGHT ) {
			// a quarter px past the edge: GDI+ truncates the pen to whole
			// pixels, a float hair under the edge would put it a pixel left
			rcDraw.X = rcDraw.GetRight() + rInset + 0.25f - rRoom;
			rcDraw.Width = rRoom;
		} else if ( eAlign == hm_uires_text_data::EALGINMENT_VCENTER ) {
			rcDraw.X -= rRoom;
			rcDraw.Width += 2.0f * rRoom;
		} else {
			rcDraw.X -= rInset;
			rcDraw.Width = rRoom;
		}
		strFormat.SetFormatFlags( Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip );
		if ( pText->m_eTextFlag & hm_uires_text_data::TEXTFLAG_CLIP_BOX ) {
			// a pixel of room left and right: a glyph's antialiased fringe may reach past the measured advance
			graph.SetClip( Gdiplus::Rect( rcCanvas.left - 1, rcCanvas.top, rcCanvas.right - rcCanvas.left + 2, rcCanvas.bottom - rcCanvas.top ) );
		}
	}
	Gdiplus::SolidBrush brushTextClr( pRawResColor->getGPColor() );
//	StringFormatFlags quick reference ( GDI+ docs have the full list ):
//	  NoWrap    0x00001000   never word-wrap inside the layout rect
//	  LineLimit 0x00002000   NOT used here - whole lines vanish at fractional
//	                        DPI scales when the rect is a hair too short
//	  NoClip    0x00004000   let glyphs overhang the layout rect

	USES_CONVERSION;
	graph.DrawString( T2W( pTextData ), (int)_tcslen( pTextData ), pRawResFont->getGPFont(), rcDraw, &strFormat, &brushTextClr );
    //

	return true;
}

bool hm_ps_drawtool_gdiplus::calcRect( HDC hDC, RECT& rcCanvas, const TCHAR* szText, hm_rs_rawres_font* pRawResFont, hm_rs_rawres_color* pRawResColor, bool bMultiLine ) {
	TCHAR* pTextData = NULL;
	int sizeTextData = 0;
	Gdiplus::Graphics graphic( hDC );
	//Gdiplus::StringFormat strFormat( bMultiLine ? 0 : Gdiplus::StringFormatFlagsLineLimit, LANG_NEUTRAL );
	Gdiplus::StringFormat strFormat;
	Gdiplus::RectF rcDraw( (Gdiplus::REAL)rcCanvas.left, (Gdiplus::REAL)rcCanvas.top, (Gdiplus::REAL)(rcCanvas.right - rcCanvas.left), (Gdiplus::REAL)(rcCanvas.bottom - rcCanvas.top) );
	Gdiplus::RectF boundingBox;
	Gdiplus::Status status;
	int codepointsFitted;
	int linesFilled;
	
	strFormat.SetAlignment( Gdiplus::StringAlignmentFar );
	sizeTextData = (int)_tcslen( szText ) + 1;
	pTextData = new TCHAR[ sizeTextData ];
	CFuncPack fpkDelBuf( ::gfnDelBuf< TCHAR >, pTextData );
	_tcscpy_s( pTextData, sizeTextData, szText );
	
	if ( bMultiLine ) {
		codepointsFitted = 0;
		while( 1 ) {
			USES_CONVERSION;
			graphic.MeasureString( T2W( pTextData ), (int)_tcslen( pTextData ), pRawResFont->getGPFont(), rcDraw, &strFormat, &boundingBox, &codepointsFitted, &linesFilled );
			if ( codepointsFitted != _tcslen( pTextData ) ) {
				rcDraw.Height += 1;
				continue;
			}
			break;
		}
	} else {
		codepointsFitted = 0;
		linesFilled = 0;
		while ( 1 ) {
			USES_CONVERSION;
			status = graphic.MeasureString( T2W( pTextData ), (int)_tcslen( pTextData ), pRawResFont->getGPFont(), rcDraw, &strFormat, &boundingBox, &codepointsFitted, &linesFilled );
			if ( linesFilled != 1 
			|| codepointsFitted != _tcslen( pTextData ) ) {
				rcDraw.Width += 1;
				continue;
			}
			break;
		}
	}
	
	rcCanvas.left = ( long )rcDraw.GetLeft();
	rcCanvas.right = ( long )rcDraw.GetRight();
	rcCanvas.top = ( long )rcDraw.GetTop();
	rcCanvas.bottom = ( long )rcDraw.GetBottom();

	// not the right way.
	//rcCanvas.left = boundingBox.GetLeft();
	//rcCanvas.right = boundingBox.GetRight();
	//rcCanvas.top = boundingBox.GetTop();
	//rcCanvas.bottom = boundingBox.GetBottom();
	
	return true;
}

hm_ps_drawtool_gdiplus* hm_ps_drawtool_gdiplus::getInstance() {
	static hm_ps_drawtool_gdiplus s_instance;
	return &s_instance;
}
