#include "stdafx.h"
#include "win\paint_system\hm_ps_drawtool_gdiplus.h"
#include "common\FuncPack.h"
#include "win\frame\hm_debug_utils.h"
#include "win\frame\hm_perf_stats.h"
#include "win\resource_system\hm_rs_uires_text.h"
#include "win\paint_system\hm_ps_roundrect.h"
#include <stdexcept>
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
bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, hm_rs_rawres_color* pRawResColor, const hm_box_radius& radius ) {
	if ( !pRawResColor ) return false;
	if ( !radius.IsRound() )
		return draw( hDC, rcCanvas, pRawResColor );
	Gdiplus::Graphics graph( hDC );
	graph.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
	graph.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );   // antialiased geometry lands on whole pixels, like FillRectangle's
	Gdiplus::GraphicsPath path;
	hm_ps_round_rect_path( rcCanvas, radius, path );
	Gdiplus::SolidBrush brush( pRawResColor->getGPColor() );
	graph.FillPath( &brush, &path );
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
bool hm_ps_drawtool_gdiplus::draw( HDC hDC, const RECT& rcCanvas, hm_uires_text_data* pText, hm_rs_rawres_font* pRawResFont, hm_rs_rawres_color* pRawResColor, bool bMultiLine ) {
	if ( !pText || !pRawResFont || !pRawResColor ) return false;
	hm_perf_text_guard perf( HM_PERF_TOOL_GP, (unsigned int)pText->m_tstrData.size(),
	                         pText->m_tstrData.c_str() );
	TCHAR* pTextData = NULL;
	int sizeTextData = 0;
	Gdiplus::Graphics graph( hDC );
	Gdiplus::RectF rcDraw( (Gdiplus::REAL)rcCanvas.left, (Gdiplus::REAL)rcCanvas.top, (Gdiplus::REAL)(rcCanvas.right - rcCanvas.left), (Gdiplus::REAL)(rcCanvas.bottom - rcCanvas.top) );
	
	sizeTextData = (int)_tcslen( pText->m_tstrData.c_str() ) + 1;
	pTextData = new TCHAR[ sizeTextData ];
	CFuncPack fpkDelBuf( ::gfnDelBuf< TCHAR >, pTextData );
	_tcscpy_s( pTextData, sizeTextData, pText->m_tstrData.c_str() );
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