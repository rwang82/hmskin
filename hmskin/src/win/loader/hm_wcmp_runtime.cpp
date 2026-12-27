#include "stdafx.h"
#include "win\loader\hm_wcmp_runtime.h"
#include "win\loader\hm_wcmp_ids.h"
#include "win\loader\hm_wmp_loader_base.h"
#include "win\loader\hm_wmp_loader_depot.h"
#include "win\loader\hm_manifest_loader.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_wcmp_program.h"
#include "win\wmp\hm_wmp_display.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include "win\wcmp\hm_css_layout.h"
#include "win\frame\hm_uiroot.h"
#include "win\frame\hm_keel_obj.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\frame\hm_coordinate_system_hwnd.h"
#include "win\frame\hm_layout_obj.h"
#include "win\paint_system\hm_ps_drawtool_i.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "win\resource_system\hm_rs_rawres_svg.h"
#include "win\resource_system\hm_rs_rawres_emoji.h"
#include "win\resource_system\hm_rs_rawres_mask.h"
#include "win\wcmp\hm_emoji_raster.h"
#include <set>
#include <map>
#include <string>

//////////////////////////////////////////////////////////////////////////
// the page root's decoder = the document ( the program knows it, doc/WCMP.md
// section 10 ): the page in front's, or the one in the slot asked
HMLIB_API hm_layoutdecoder_css* hm_wcmp_page_decoder_at( hm_uiroot* pUIRoot, unsigned int uPageIndex ) {
	hm_wcmp_program* pProgram = pUIRoot ? hm_wcmp_program::find( pUIRoot ) : NULL;
	hm_wcmp_program::Page* pPage = pProgram ? pProgram->at( uPageIndex ) : NULL;
	return ( pPage && pPage->m_pDecoder && pPage->m_pDecoder->m_pDoc ) ? pPage->m_pDecoder : NULL;
}

HMLIB_API hm_layoutdecoder_css* hm_wcmp_page_decoder( hm_uiroot* pUIRoot ) {
	hm_wcmp_program* pProgram = pUIRoot ? hm_wcmp_program::find( pUIRoot ) : NULL;
	return pProgram ? hm_wcmp_page_decoder_at( pUIRoot, pProgram->currentIndex() ) : NULL;
}

//////////////////////////////////////////////////////////////////////////
// the hit test
// the boxes under a keelobj are asked in the reverse of css paint order (
// hm_wcmp_stacked_kids - what paints last is asked first; a fixed box is in
// the page root's list, never cut by a scroll-view ); a hidden subtree (
// wx:if not taken, loop templates ) is not there;
// only its own box is on screen: a scroll-view's viewport, or any box that
// hides its overflow ( css: what sticks out is not there to be tapped )
static bool _ClipsKids( const hm_css_node* pKid ) {
	return pKid->m_bScrollY || pKid->m_style.m_eOverflowX == HM_CSS_OVERFLOW_HIDDEN
	       || pKid->m_style.m_eOverflowY == HM_CSS_OVERFLOW_HIDDEN;
}

static hm_css_node* _HitTest( hm_css_node* pNode, const POINT& pt, const RECT* prcClip, hm_css_node** ppUnclipped,
                              std::vector< hm_css_node* >& kids ) {
	const size_t nBase = kids.size();
	if ( !hm_wcmp_stacked_kids( pNode, kids ) )
		return NULL;
	const size_t nCount = kids.size();   // the levels below append after it
	for ( size_t i = nCount; i > nBase; --i ) {
		hm_css_node* pKid = kids[ i - 1 ];
		if ( pKid->m_bHidden || pKid->m_bLoopTpl || !pKid->m_uId )
			continue;
		const RECT* prcKidClip = prcClip;
		RECT rcView;
		if ( _ClipsKids( pKid ) && pKid->m_pUser ) {   // inside such a box only its own box is on screen
			rcView = ( ( hm_layout_obj* )pKid->m_pUser )->m_rect;
			if ( prcClip )
				::IntersectRect( &rcView, prcClip, &rcView );
			prcKidClip = &rcView;
		}
		// a box that takes no taps ( css ) is still walked into: what it shows
		// may be hittable, and what lies under it gets the tap otherwise
		hm_css_node* pHit = _HitTest( pKid, pt, prcKidClip, ppUnclipped, kids );
		if ( pHit )
			return pHit;
		kids.resize( nCount );
	}
	if ( pNode->m_bTransparent || !pNode->m_pUser || pNode->m_bNoHit )
		return NULL;
	const RECT& rc = ( ( hm_layout_obj* )pNode->m_pUser )->m_rect;
	if ( !::PtInRect( &rc, pt ) )
		return NULL;
	if ( ppUnclipped && !*ppUnclipped )
		*ppUnclipped = pNode;
	return ( !prcClip || ::PtInRect( prcClip, pt ) ) ? pNode : NULL;
}

HMLIB_API hm_css_node* hm_wcmp_hit_test( hm_uiroot* pUIRoot, const POINT& ptClient, hm_css_node** ppUnclipped ) {
	hm_wcmp_program* pProgram = pUIRoot ? hm_wcmp_program::find( pUIRoot ) : NULL;
	return hm_wcmp_hit_test_at( pUIRoot, pProgram ? pProgram->currentIndex() : 0, ptClient, ppUnclipped );
}

HMLIB_API hm_css_node* hm_wcmp_hit_test_at( hm_uiroot* pUIRoot, unsigned int uPageIndex, const POINT& ptClient, hm_css_node** ppUnclipped ) {
	if ( ppUnclipped )
		*ppUnclipped = NULL;
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder_at( pUIRoot, uPageIndex );
	if ( !pDecoder || !pDecoder->m_pDoc || !pDecoder->m_pDoc->getRoot() )
		return NULL;
	// from the page root: its list holds every fixed box too ( the z-index
	// order among them and the in-flow boxes is the painted one ), unclipped
	std::vector< hm_css_node* > kids;
	return _HitTest( pDecoder->m_pDoc->getRoot(), ptClient, NULL, ppUnclipped, kids );
}

// the WMP loaders of a page skin. the page controller outlives the section
// loaders ( they die with the load ), so the depot lives here
static hm_wmp_loader_depot& _Depot() {
	static hm_wmp_loader_depot s_depot;
	return s_depot;
}

//////////////////////////////////////////////////////////////////////////
// resources
// the raw id of what a url names: an inline svg's text is decoded into
// pstrSvg ( then the id is the svg's ), a file's path is resolved against the
// document. 0 = nothing to draw: not on disk, a data binding, or a data: url
// WeChat does not draw either ( an <image> never shows an svg - measured )
static unsigned int _PicIdOf( hm_wcmp_doc& doc, const hm_wxss_string& strUrl, std::string* pstrSvg, bool bSvgAllowed ) {
	std::string strSvg;
	const HM_WCMP_DATAURI eUri = hm_wcmp_data_uri( strUrl.c_str(), &strSvg );
	if ( eUri != HM_WCMP_DATAURI_NONE ) {
		if ( eUri != HM_WCMP_DATAURI_SVG || !bSvgAllowed )
			return 0;
		if ( pstrSvg )
			*pstrSvg = strSvg;
		return hm_wcmp_svg_id( strSvg );
	}
	return hm_wcmp_pic_id( doc.resolvePath( strUrl ).c_str() );   // 0 = not on disk ( data bindings )
}

// a css mask image's picture: the svg's shape in the element's background
// colour ( hm_rs_rawres_mask ). an svg data url only - a file or another data
// url is not a mask here, the colour box is drawn as then ( hm_wcmp_mask_id )
static unsigned int _MaskIdOf( const hm_css_style& s, std::string* pstrSvg ) {
	std::string strSvg;
	if ( !s.HasMask() || hm_wcmp_data_uri( s.m_strMaskImage.c_str(), &strSvg ) != HM_WCMP_DATAURI_SVG )
		return 0;
	if ( pstrSvg )
		*pstrSvg = strSvg;
	return hm_wcmp_mask_id( strSvg, s.m_clrBackground.m_clr, s.m_clrBackground.m_a );
}

static void _CreateMask( const hm_css_style& s ) {
	std::string strSvg;
	const unsigned int uId = _MaskIdOf( s, &strSvg );
	if ( !uId || RAWPICFACTORY_INSTANCE->getObj( uId ) )
		return;
	hm_mask_param param;
	param.m_strSvgUtf8 = strSvg;
	param.m_clr = s.m_clrBackground.m_clr;
	param.m_a = s.m_clrBackground.m_a;
	RAWPICFACTORY_INSTANCE->createObj< hm_rs_rawres_mask, const hm_mask_param& >( uId, param );
}

static void _CreatePic( hm_wcmp_doc& doc, const hm_wxss_string& strSrc, bool bSvgAllowed ) {
	if ( strSrc.empty() )
		return;
	std::string strSvg;
	const unsigned int uIdPic = _PicIdOf( doc, strSrc, &strSvg, bSvgAllowed );
	if ( !uIdPic || RAWPICFACTORY_INSTANCE->getObj( uIdPic ) )
		return;
	if ( !strSvg.empty() )
		RAWPICFACTORY_INSTANCE->createObj< hm_rs_rawres_svg, const std::string& >( uIdPic, strSvg );
	else
		RAWPICFACTORY_INSTANCE->createObj< hm_rs_rawres_pic, const TCHAR* >( uIdPic, doc.resolvePath( strSrc ).c_str() );
}

// a colour emoji's picture ( hm_rs_rawres_emoji ) is booked by the text run that
// shows it, in the wmp loader's pass; the used-set is cleared here, the pass
// before, and _PruneEmojis lets the unused go at the end of a re-render ( the
// fonts' rule )
static std::set< unsigned int > s_setEmojiBooked;
// what a page's text layers use now, by the page's slot: a page that is not
// in front keeps its pictures ( doc/WCMP.md section 10 )
static std::map< unsigned int, std::set< unsigned int > > s_mapEmojiUsed;

static bool _EmojiUsed( unsigned int uId ) {
	for ( std::map< unsigned int, std::set< unsigned int > >::const_iterator it = s_mapEmojiUsed.begin(); it != s_mapEmojiUsed.end(); ++it ) {
		if ( it->second.count( uId ) )
			return true;
	}
	return false;
}

static void _CreateEmoji( unsigned int uId, const hm_wxss_string& strText, const TCHAR* szFace, unsigned int uDevicePx, const hm_css_color& clr, int nW, int nH, unsigned int uPageIndex ) {
	s_mapEmojiUsed[ uPageIndex ].insert( uId );
	if ( RAWPICFACTORY_INSTANCE->getObj( uId ) )
		return;
	hm_emoji_param param;
	param.m_strText = strText;
	param.m_strFace = szFace ? szFace : _T( "" );
	param.m_uDevicePx = uDevicePx;
	param.m_clr = clr.m_clr;
	param.m_a = clr.m_a;
	hm_rs_rawres_emoji* pEmoji = RAWPICFACTORY_INSTANCE->createObj< hm_rs_rawres_emoji, const hm_emoji_param& >( uId, param );
	if ( pEmoji )
		pEmoji->prepare( nW, nH );   // rasterized here, in the render - not left to the first paint
	s_setEmojiBooked.insert( uId );
}

static void _PruneEmojis() {
	std::set< unsigned int >::iterator it = s_setEmojiBooked.begin();
	while ( it != s_setEmojiBooked.end() ) {
		if ( _EmojiUsed( *it ) ) {
			++it;
			continue;
		}
		RAWPICFACTORY_INSTANCE->destroyObj( *it );
		it = s_setEmojiBooked.erase( it );
	}
}

bool HMLIB_API hm_wcmp_sync_pics( hm_wcmp_doc& doc ) {
	s_mapEmojiUsed[ doc.pageIndex() ].clear();
	for ( size_t i = 0; i < doc.getNodeCount(); ++i ) {
		hm_css_node* pNode = doc.getNode( i );
		if ( pNode->m_bLoopTpl )
			continue;   // never rendered: only its clones are
		if ( !pNode->m_style.m_strBackgroundImage.empty() )
			_CreatePic( doc, pNode->m_style.m_strBackgroundImage, true );
		if ( pNode->m_style.HasMask() )
			_CreateMask( pNode->m_style );
		pNode->m_dImgW = pNode->m_dImgH = 0.0;   // no picture / not on disk: widthFix keeps the default height ( measured )
		if ( pNode->m_strTag == _T( "image" ) && !pNode->m_strSrc.empty() ) {
			_CreatePic( doc, pNode->m_strSrc, false );
			hm_rs_rawres_pic* pPic = RAWPICFACTORY_INSTANCE->getObj( _PicIdOf( doc, pNode->m_strSrc, NULL, false ) );
			SIZE size = { 0, 0 };
			if ( pPic ) {
				pPic->fetchSize( size );   // read once per picture, cached in the raw resource
				pNode->m_dImgW = (double)size.cx;
				pNode->m_dImgH = (double)size.cy;
			}
		}
	}
	return true;
}

// how an <image mode> places its picture: the background picture's own rules
// ( hm_bg_fit ) - WeChat draws its images as a background div, measured in
// the devtools: aspectFit = contain, aspectFill = cover, both centred; the
// crop modes show the picture unscaled ( its pixels as logical px ) at the
// region the mode names; widthFix / heightFix stretch into the box the
// layout sized by the picture's ratio
HMLIB_API hm_bg_fit hm_wcmp_imgfit_of( HM_CSS_IMG_MODE eMode ) {
	hm_bg_fit fit;
	fit.m_eRepeat = HM_BG_TILE_NO;
	fit.m_dPos[ 0 ] = fit.m_dPos[ 1 ] = 50.0;   // centred, as every mode but the crop ones is
	switch ( eMode ) {
	case HM_CSS_IMG_ASPECT_FIT:  fit.m_eSize = HM_BG_SIZE_CONTAIN; break;
	case HM_CSS_IMG_ASPECT_FILL: fit.m_eSize = HM_BG_SIZE_COVER; break;
	case HM_CSS_IMG_TOP:         fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 1 ] = 0.0; break;
	case HM_CSS_IMG_BOTTOM:      fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 1 ] = 100.0; break;
	case HM_CSS_IMG_LEFT:        fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 0 ] = 0.0; break;
	case HM_CSS_IMG_RIGHT:       fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 0 ] = 100.0; break;
	case HM_CSS_IMG_TOP_LEFT:    fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 0 ] = 0.0; fit.m_dPos[ 1 ] = 0.0; break;
	case HM_CSS_IMG_TOP_RIGHT:   fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 0 ] = 100.0; fit.m_dPos[ 1 ] = 0.0; break;
	case HM_CSS_IMG_BOTTOM_LEFT: fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 0 ] = 0.0; fit.m_dPos[ 1 ] = 100.0; break;
	case HM_CSS_IMG_BOTTOM_RIGHT:fit.m_eSize = HM_BG_SIZE_AUTO; fit.m_dPos[ 0 ] = 100.0; fit.m_dPos[ 1 ] = 100.0; break;
	case HM_CSS_IMG_CENTER:      fit.m_eSize = HM_BG_SIZE_AUTO; break;
	default:                     break;   // scaleToFill, widthFix, heightFix: the box is the picture's
	}
	return fit;
}

// the font of one look under the face every text of this page resolved to.
// the page books every font it creates: its window's width decides the rpx
// font sizes, so a re-render may leave booked ones no text uses any more (
// _PruneFonts lets them go at the end of a re-render )
static std::set< unsigned int > s_setFontsBooked;
// per page's slot, like the emojis': a page behind the one in front keeps its fonts
static std::map< unsigned int, std::set< unsigned int > > s_mapFontsUsed;

static bool _FontUsed( unsigned int uId ) {
	for ( std::map< unsigned int, std::set< unsigned int > >::const_iterator it = s_mapFontsUsed.begin(); it != s_mapFontsUsed.end(); ++it ) {
		if ( it->second.count( uId ) )
			return true;
	}
	return false;
}

static void _CreateFont( const hm_css_style& s, const TCHAR* szFace, unsigned int uPageIndex ) {
	const bool bBold = ( s.m_nFontWeight >= 600 );
	const bool bItalic = s.m_bItalic;
	unsigned int uPx = hm_wcmp_font_px( s.m_dFontSize );
	unsigned int uIdFont = hm_wcmp_font_id( szFace, uPx, bBold, bItalic );
	s_mapFontsUsed[ uPageIndex ].insert( uIdFont );
	if ( RAWFONTFACTORY_INSTANCE->getObj( uIdFont ) )
		return;
	hm_rs_font_param param;
	param.m_strFaceName = szFace;
	param.m_uSize = uPx;
	param.m_uFlagSizeUnit = FONTUNIT_PIXEL;
	param.m_uFlagStyle = ( bBold ? FONTSTYLE_BOLD : FONTSTYLE_REGULAR ) | ( bItalic ? FONTSTYLE_ITALIC : 0 );
	RAWFONTFACTORY_INSTANCE->createObj< hm_rs_rawres_font, hm_rs_font_param >( uIdFont, param );
	s_setFontsBooked.insert( uIdFont );
}

static void _PruneFonts() {
	std::set< unsigned int >::iterator it = s_setFontsBooked.begin();
	while ( it != s_setFontsBooked.end() ) {
		if ( _FontUsed( *it ) ) {
			++it;
			continue;
		}
		RAWFONTFACTORY_INSTANCE->destroyObj( *it );
		it = s_setFontsBooked.erase( it );
	}
}

// does the element ever paint text: it was written with text ( then it
// keeps its font while its data is empty - the surface is refilled in place ),
// it shows some now, or it is an <input> ( its layer stays for the host's text )
static bool _HasText( const hm_css_node* pNode ) {
	return !pNode->m_strTextTpl.empty() || pNode->IsTextLeaf() || pNode->m_strTag == _T( "input" );
}

// WeChat's placeholder look ( the base library's .input-placeholder )
static const hm_css_color s_clrPlaceholder( HM_WCMP_PLACEHOLDER_CLR );

bool HMLIB_API hm_wcmp_sync_fonts( hm_wcmp_doc& doc ) {
	const unsigned int uPage = doc.pageIndex();
	s_mapFontsUsed[ uPage ].clear();
	for ( size_t i = 0; i < doc.getNodeCount(); ++i ) {
		hm_css_node* pNode = doc.getNode( i );
		if ( pNode->m_bLoopTpl )
			continue;   // never rendered: only its clones are
		if ( !_HasText( pNode ) )
			continue;
		const TCHAR* szFace = hm_css_resolve_font_family( pNode->m_style.m_strFontFamily );
		_CreateFont( pNode->m_style, szFace, uPage );
		for ( size_t k = 0; k < pNode->m_stateStyles.size(); ++k )
			_CreateFont( pNode->m_stateStyles[ k ], szFace, uPage );
		for ( size_t r = 0; r < pNode->m_textruns.size(); ++r ) {   // the runs' faces ( the primary one is already booked )
			_CreateFont( pNode->m_style, pNode->m_textruns[ r ].m_strFace.c_str(), uPage );
			for ( size_t k = 0; k < pNode->m_stateStyles.size(); ++k )
				_CreateFont( pNode->m_stateStyles[ k ], pNode->m_textruns[ r ].m_strFace.c_str(), uPage );
		}
	}
	return true;
}

// the page books its colours by id: an opaque one is the colorref, a translucent
// one ( css rgba ) a hash - the raw colour then carries the alpha for GDI+ only
// a colour under css opacity d ( 1 = as it is ): the alpha scaled - what a
// leaf's paint comes to
static hm_css_color _Faded( const hm_css_color& clr, double dOpacity ) {
	if ( dOpacity >= 1.0 || clr.m_a == 0 )
		return clr;
	hm_css_color c = clr;
	c.m_a = (unsigned char)( (double)clr.m_a * dOpacity + 0.5 );
	return c;
}

// css opacity on a leaf ( about's grey hints, 0.7 / 0.85 ): its colours are drawn with the
// alpha scaled - exact for a text leaf or a plain box, not done for a box with children or a
// picture ( a subtree would be composited ), nor under a mask. 1 = no fade. the colour
// sync books the faded colours, the surface draws them
static double _LeafOpacity( hm_wcmp_doc& doc, hm_css_node* pNode, const hm_css_style& s ) {
	if ( pNode->m_containerChildren.empty() && s.m_dOpacity > 0.0 && s.m_dOpacity < 1.0 ) {
		unsigned int uPicBg = 0, uPic = 0;
		if ( !s.m_strBackgroundImage.empty() )
			uPicBg = _PicIdOf( doc, s.m_strBackgroundImage, NULL, true );
		if ( pNode->m_strTag == _T( "image" ) && !pNode->m_strSrc.empty() )
			uPic = _PicIdOf( doc, pNode->m_strSrc, NULL, false );
		const unsigned int uMask = ( pNode->IsTextLeaf() || pNode->m_strTag == _T( "input" ) ) ? 0 : _MaskIdOf( s, NULL );
		if ( !uPicBg && !uPic && !uMask )
			return s.m_dOpacity;
	}
	return 1.0;
}

static void _CreateColor( const hm_css_color& clr ) {
	const unsigned int uIdColor = hm_wcmp_color_id( clr );
	if ( RAWCOLORFACTORY_INSTANCE->getObj( uIdColor ) )
		return;
	RAWCOLORFACTORY_INSTANCE->createObj< hm_rs_rawres_color, COLORREF >( uIdColor, clr.m_clr );
	if ( !clr.IsOpaque() ) {
		hm_rs_rawres_color* pColor = RAWCOLORFACTORY_INSTANCE->getObj( uIdColor );
		if ( pColor )
			pColor->setAlpha( clr.m_a );
	}
}

bool HMLIB_API hm_wcmp_sync_colors( hm_wcmp_doc& doc ) {
	for ( size_t i = 0; i < doc.getNodeCount(); ++i ) {
		hm_css_node* pNode = doc.getNode( i );
		if ( pNode->m_bLoopTpl )
			continue;   // never rendered: only its clones are
		const double dOpacity = _LeafOpacity( doc, pNode, pNode->m_style );   // a faded leaf's colours are booked as well as the style's
		if ( pNode->m_style.m_bBackground ) {
			_CreateColor( pNode->m_style.m_clrBackground );
			if ( dOpacity < 1.0 )
				_CreateColor( _Faded( pNode->m_style.m_clrBackground, dOpacity ) );
		}
		for ( int k = 0; k < 4; ++k ) {
			if ( pNode->m_style.m_border.m_styles[ k ] != HM_CSS_BORDER_NONE ) {
				_CreateColor( pNode->m_style.m_border.m_colors[ k ] );
				if ( dOpacity < 1.0 )
					_CreateColor( _Faded( pNode->m_style.m_border.m_colors[ k ], dOpacity ) );
			}
		}
		if ( pNode->m_style.m_bGradient ) {
			for ( size_t k = 0; k < pNode->m_style.m_gradient.m_stops.size(); ++k ) {
				_CreateColor( pNode->m_style.m_gradient.m_stops[ k ].m_clr );
				if ( dOpacity < 1.0 )
					_CreateColor( _Faded( pNode->m_style.m_gradient.m_stops[ k ].m_clr, dOpacity ) );
			}
		}
		if ( _HasText( pNode ) ) {
			_CreateColor( pNode->m_style.m_clrText );
			if ( dOpacity < 1.0 )
				_CreateColor( _Faded( pNode->m_style.m_clrText, dOpacity ) );
			if ( dOpacity < 1.0 && !pNode->m_strPlaceholder.empty() )
				_CreateColor( _Faded( s_clrPlaceholder, dOpacity ) );
			if ( !pNode->m_strPlaceholder.empty() )
				_CreateColor( s_clrPlaceholder );   // booked whenever the placeholder may show
		}
		for ( size_t k = 0; k < pNode->m_stateStyles.size(); ++k ) {   // a button's pressed / disabled looks
			const double dStateOpacity = _LeafOpacity( doc, pNode, pNode->m_stateStyles[ k ] );
			if ( pNode->m_stateStyles[ k ].m_bBackground ) {
				_CreateColor( pNode->m_stateStyles[ k ].m_clrBackground );
				if ( dStateOpacity < 1.0 )
					_CreateColor( _Faded( pNode->m_stateStyles[ k ].m_clrBackground, dStateOpacity ) );
			}
			_CreateColor( pNode->m_stateStyles[ k ].m_clrText );
			if ( dStateOpacity < 1.0 )
				_CreateColor( _Faded( pNode->m_stateStyles[ k ].m_clrText, dStateOpacity ) );
		}
	}
	return true;
}

//////////////////////////////////////////////////////////////////////////
// the WMPs
// the element's corner radii ( logical px, or a percentage of its box )
HMLIB_API hm_box_radius hm_wcmp_radius_of( const hm_css_style& s ) {
	hm_box_radius r;
	for ( int i = 0; i < 4; ++i ) {
		if ( !s.m_radius[ i ].IsDefinite() || s.m_radius[ i ].m_dValue <= 0.0 )
			continue;
		r.m_dRadius[ i ] = s.m_radius[ i ].m_dValue;
		r.m_bPercent[ i ] = s.m_radius[ i ].IsPercent();
	}
	return r;
}

// how the style places its background picture ( hm_rs_uires_pic::setBgFit )
static hm_bg_fit _FitOf( HM_CSS_BG_SIZE eSize, const hm_css_len* size, const hm_css_len* pos, HM_CSS_BG_REPEAT eRepeat ) {
	hm_bg_fit fit;
	switch ( eSize ) {
	case HM_CSS_BG_SIZE_AUTO:     fit.m_eSize = HM_BG_SIZE_AUTO; break;
	case HM_CSS_BG_SIZE_CONTAIN:  fit.m_eSize = HM_BG_SIZE_CONTAIN; break;
	case HM_CSS_BG_SIZE_COVER:    fit.m_eSize = HM_BG_SIZE_COVER; break;
	default:                      fit.m_eSize = HM_BG_SIZE_LENGTHS; break;
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( !size[ i ].IsAuto() ) {
			fit.m_bSizePct[ i ] = size[ i ].IsPercent();
			fit.m_dSize[ i ] = size[ i ].m_dValue;
		}
		if ( !pos[ i ].IsAuto() ) {
			fit.m_bPosPct[ i ] = pos[ i ].IsPercent();
			fit.m_dPos[ i ] = pos[ i ].m_dValue;
		}
	}
	fit.m_eRepeat = (HM_BG_REPEAT)eRepeat;   // the same order
	return fit;
}

HMLIB_API hm_bg_fit hm_wcmp_bgfit_of( const hm_css_style& s ) {
	return _FitOf( s.m_eBgSize, s.m_bgSize, s.m_bgPos, s.m_eBgRepeat );
}

HMLIB_API hm_bg_fit hm_wcmp_maskfit_of( const hm_css_style& s ) {
	return _FitOf( s.m_eMaskSize, s.m_maskSize, s.m_maskPos, s.m_eMaskRepeat );
}

static void _PushShowObj( std::vector< hm_wcmp_showobj >& showobjs, hm_wcmp_showobj::TYPE eType, unsigned int uRawId ) {
	hm_wcmp_showobj so;
	so.m_eType = eType;
	so.m_uRawId = uRawId;
	showobjs.push_back( so );
}

static int _PadPx( const hm_css_len& len ) {
	return ( len.IsPx() && len.m_dValue > 0.0 ) ? (int)( len.m_dValue * hm_layout_scale() + 0.5 ) : 0;
}

// the css border's widths in device px on the showobj ( the stroke of the box )
static void _BorderOf( const hm_css_style& s, hm_wcmp_showobj& so, double dOpacity = 1.0 ) {
	so.m_border = s.m_border;
	if ( dOpacity < 1.0 ) {
		for ( int k = 0; k < 4; ++k )
			so.m_border.m_colors[ k ] = _Faded( s.m_border.m_colors[ k ], dOpacity );
	}
	for ( int k = 0; k < 4; ++k ) {
		so.m_nBorder[ k ] = ( s.m_border.m_styles[ k ] != HM_CSS_BORDER_NONE ) ? _PadPx( s.m_border.m_widths[ k ] ) : 0;
		// a border under 1 device px still shows ( css: 1rpx is a hairline ): one pixel
		if ( so.m_nBorder[ k ] == 0 && s.m_border.m_styles[ k ] != HM_CSS_BORDER_NONE && s.m_border.m_widths[ k ].IsPx() && s.m_border.m_widths[ k ].m_dValue > 0.0 )
			so.m_nBorder[ k ] = 1;
	}
}

// the layers of one look, in this order: background ( color, image ), an
// <image> src, the text
static void _PushSurface( hm_wcmp_doc& doc, hm_css_node* pNode, const hm_css_style& s,
                          std::vector< hm_wcmp_showobj >& showobjs ) {
	const hm_box_radius radius = hm_wcmp_radius_of( s );   // the background's and the picture's corners
	unsigned int uPicBg = 0, uPic = 0;
	if ( !s.m_strBackgroundImage.empty() )   // "background: url(..)" alone sets no color flag
		uPicBg = _PicIdOf( doc, s.m_strBackgroundImage, NULL, true );   // 0 = not on disk
	if ( pNode->m_strTag == _T( "image" ) && !pNode->m_strSrc.empty() )
		uPic = _PicIdOf( doc, pNode->m_strSrc, NULL, false );
	// a mask image carries the background colour itself ( the svg's shape in
		// the colour ); an svg data url only, and only over a colour the element
	// has - a mask over text or children is not masked here ( the weui bar's
		// chevron is a bare box: the one use in the north-star app )
	const unsigned int uMask = ( pNode->IsTextLeaf() || pNode->m_strTag == _T( "input" ) ) ? 0 : _MaskIdOf( s, NULL );
	const double dOpacity = _LeafOpacity( doc, pNode, s );
	if ( s.m_bBackground && !uMask ) {   // css: the colour lies under the picture
		_PushShowObj( showobjs, hm_wcmp_showobj::COLOR, hm_wcmp_color_id( _Faded( s.m_clrBackground, dOpacity ) ) );
		showobjs.back().m_radius = radius;
	}
	if ( uMask ) {
		_PushShowObj( showobjs, hm_wcmp_showobj::PIC, uMask );
		showobjs.back().m_bgfit = hm_wcmp_maskfit_of( s );   // no radius: the mask's shape is the element's
	}
	if ( s.m_bGradient && s.m_gradient.m_stops.size() >= 2 ) {   // and a gradient is a background picture: over the colour
		hm_wcmp_showobj so;
		so.m_eType = hm_wcmp_showobj::GRADIENT;
		so.m_gradient = s.m_gradient;
		for ( size_t k = 0; dOpacity < 1.0 && k < so.m_gradient.m_stops.size(); ++k )
			so.m_gradient.m_stops[ k ].m_clr = _Faded( so.m_gradient.m_stops[ k ].m_clr, dOpacity );
		so.m_bGradient = true;
		so.m_radius = radius;
		showobjs.push_back( so );
	}
	if ( uPicBg ) {
		_PushShowObj( showobjs, hm_wcmp_showobj::PIC, uPicBg );
		showobjs.back().m_radius = radius;
		showobjs.back().m_bgfit = hm_wcmp_bgfit_of( s );
	}
	if ( uPic ) {
		_PushShowObj( showobjs, hm_wcmp_showobj::PIC, uPic );
		showobjs.back().m_radius = radius;
		showobjs.back().m_bgfit = hm_wcmp_imgfit_of( pNode->m_eImgMode );
	}
	if ( s.m_border.HasAny() ) {   // the css border: over the background and the pictures, under the text
		hm_wcmp_showobj so;
		so.m_eType = hm_wcmp_showobj::BORDER;
		_BorderOf( s, so, dOpacity );
		so.m_radius = radius;
		showobjs.push_back( so );
	}
	if ( pNode->IsTextLeaf() || pNode->m_strTag == _T( "input" ) ) {   // an input keeps its layer for the host's text
		hm_wcmp_showobj so;
		so.m_eType = hm_wcmp_showobj::TEXT;
		_BorderOf( s, so, dOpacity );
		so.m_strText = pNode->m_strText;
		so.m_uFontId = hm_wcmp_font_id( hm_css_resolve_font_family( s.m_strFontFamily ), hm_wcmp_font_px( s.m_dFontSize ), s.m_nFontWeight >= 600, s.m_bItalic );
		so.m_uColorId = hm_wcmp_color_id( _Faded( pNode->m_bPlaceholder ? s_clrPlaceholder : s.m_clrText, dOpacity ) );
		// a flex box's own text is an anonymous item of its own ( css ): justify-content / align-items
		// place it - the weui close button's x sits centred in its 24px circle
		const bool bFlexText = ( s.m_eDisplay == HM_CSS_DISPLAY_FLEX );
		const bool bCenterH = ( s.m_eTextAlign == HM_CSS_TEXT_ALIGN_CENTER ) || ( bFlexText && s.m_eJustifyContent == HM_CSS_JUSTIFY_CENTER );
		const bool bRightH = ( s.m_eTextAlign == HM_CSS_TEXT_ALIGN_RIGHT ) || ( bFlexText && s.m_eJustifyContent == HM_CSS_JUSTIFY_END );
		so.m_nAlignment = bCenterH ? 1 : ( bRightH ? 2 : 0 );
		// the text sits in the content box: the padding and the border, as the layout applies them
		so.m_nInsetL = _PadPx( s.m_padding.m_left ) + so.m_nBorder[ 3 ];
		so.m_nInsetT = _PadPx( s.m_padding.m_top ) + so.m_nBorder[ 0 ];
		so.m_nInsetR = _PadPx( s.m_padding.m_right ) + so.m_nBorder[ 1 ];
		so.m_nInsetB = _PadPx( s.m_padding.m_bottom ) + so.m_nBorder[ 2 ];
		so.m_bClip = ( s.m_eOverflowX == HM_CSS_OVERFLOW_HIDDEN );
		so.m_bVCenter = ( pNode->m_strTag == _T( "input" ) ) || ( bFlexText && s.m_eAlignItems == HM_CSS_ALIGN_CENTER );   // a browser's input centers its line ( measured in the devtools ); so does a flex box centring its items
		// css: text-overflow applies to a box that clips its overflow; the cut is the painter's - the box's width is only known there
		so.m_bEllipsis = ( s.m_bTextEllipsis && so.m_bClip && !so.m_bVCenter );
		// a css line-height taller than the font's own line: the half leading sits
		// above the glyphs ( measured in the devtools: a v2 button's text lies a
		// pixel under its padding, not at the line box's centre )
		if ( s.m_dLineHeight != 0.0 && !so.m_bVCenter ) {
			const double dblLineH = ( s.m_dLineHeight > 0.0 ) ? s.m_dLineHeight : -s.m_dLineHeight * s.m_dFontSize;
			const double dblFontH = hm_css_shared_metrics()->Measure( _T( "Wg" ), s.m_dFontSize, s.m_nFontWeight, -1.0,
			                                 hm_css_resolve_font_family( s.m_strFontFamily ) ).m_dH;
			if ( dblLineH > dblFontH ) {
				const int nHalf = (int)( ( dblLineH - dblFontH ) * 0.5 * hm_layout_scale() + 0.5 );
				so.m_nInsetT += nHalf;
				so.m_nInsetB += nHalf;
			}
		}
		so.m_dTextW = pNode->m_dTextW;
		const hm_css_color clrText = _Faded( pNode->m_bPlaceholder ? s_clrPlaceholder : s.m_clrText, dOpacity );
		const double dblScale = hm_layout_scale();
		for ( size_t r = 0; r < pNode->m_textruns.size(); ++r ) {   // the runs, each drawn in its own face's font
			const hm_css_textrun& nodeRun = pNode->m_textruns[ r ];
			hm_wcmp_textrun run;
			run.m_nFrom = nodeRun.m_nFrom;
			run.m_nLen = nodeRun.m_nLen;
			run.m_uFontId = hm_wcmp_font_id( nodeRun.m_strFace.c_str(), hm_wcmp_font_px( s.m_dFontSize ), s.m_nFontWeight >= 600, s.m_bItalic );
			run.m_dX = nodeRun.m_dX;
			run.m_dW = nodeRun.m_dW;
			run.m_dH = nodeRun.m_dH;
			// a colour font's run ( an emoji ) is drawn as the picture of its glyphs, in this layer's colour
			if ( hm_emoji_face_is_color( nodeRun.m_strFace.c_str() ) ) {
				const unsigned int uPx = hm_wcmp_font_px( s.m_dFontSize );
				const hm_wxss_string strRun = pNode->m_strText.substr( nodeRun.m_nFrom, nodeRun.m_nLen );
				run.m_uPicId = hm_wcmp_emoji_id( strRun.c_str(), nodeRun.m_strFace.c_str(), uPx, clrText.m_clr, clrText.m_a );
				_CreateEmoji( run.m_uPicId, strRun, nodeRun.m_strFace.c_str(), uPx, clrText,
				              (int)( nodeRun.m_dW * dblScale + 0.5 ), (int)( nodeRun.m_dH * dblScale + 0.5 ), doc.pageIndex() );
			}
			so.m_runs.push_back( run );
		}
		showobjs.push_back( so );
	}
}

// a page element as a WMP: <button> -> hm_wmp_button with its four states;
// every other element one district ( a bare container's is empty ). the
// class follows the MARKUP, not the bound text - an element written with
// text ( or an <input> ) stays a static while its data is empty, so a
// re-render refills the same WMP
static void _DescribeWMP( hm_wcmp_doc& doc, hm_css_node* pNode, hm_wcmp_wmp& wmp ) {
	const hm_css_style& s = pNode->m_style;
	if ( pNode->m_strTag == _T( "button" ) && pNode->m_stateStyles.size() >= 2 ) {
		// four states: the look, the pressed look ( hm_wxss_compute_states
		// resolved hover-class / the default darkening ), the disabled look
		wmp.m_districts.resize( 4 );
		for ( int k = 0; k < 4; ++k )
			wmp.m_districts[ k ].m_nId = k;
		_PushSurface( doc, pNode, s, wmp.m_districts[ 0 ].m_showobjs );
		_PushSurface( doc, pNode, pNode->m_stateStyles[ 0 ], wmp.m_districts[ 1 ].m_showobjs );
		wmp.m_districts[ 2 ].m_showobjs = wmp.m_districts[ 1 ].m_showobjs;
		_PushSurface( doc, pNode, pNode->m_stateStyles[ 1 ], wmp.m_districts[ 3 ].m_showobjs );
		wmp.m_bDisabled = pNode->m_bDisabled;
		wmp.m_szClsName = _T( "hm_wmp_button" );
		return;
	}
	wmp.m_districts.resize( 1 );
	_PushSurface( doc, pNode, s, wmp.m_districts[ 0 ].m_showobjs );
	wmp.m_szClsName = _HasText( pNode ) ? _T( "hm_wmp_static" ) : _T( "hm_wmp_bkgnd" );
}

bool HMLIB_API hm_wcmp_sync_wmps( hm_wcmp_doc& doc, hm_uiroot* pUIRoot ) {
	if ( !pUIRoot )
		return false;
	hm_wmp_loader_depot& depot = _Depot();
	for ( size_t i = 0; i < doc.getNodeCount(); ++i ) {
		hm_css_node* pNode = doc.getNode( i );
		if ( !pNode->m_uId )
			continue;   // a <block> or a loop template: no box
		hm_wcmp_wmp wmp;
		_DescribeWMP( doc, pNode, wmp );
		wmp.m_uId = hm_wcmp_surface_id( pNode->m_uId );
		hm_wmp_loader_base* pWMPLoader = depot.getWMPLoader( wmp.m_szClsName );
		if ( pUIRoot->m_pWMPFactory->getObj( wmp.m_uId ) ) {
			pWMPLoader->refillWMP( wmp, pUIRoot->m_pWMPFactory->getObj( wmp.m_uId ) );   // in place
			continue;
		}
		if ( !pWMPLoader || !pWMPLoader->createWMP( wmp, pUIRoot ) )
			HM_LOADER_SKIP();
	}
	// the page root: the controller, the layout trigger, the paint trigger ( once
	// per page, each page's in its own slot of the number space )
	static const TCHAR* s_aryCls[] = { _T( "hm_wmp_page" ), _T( "hm_wmp_layouttrigger" ), _T( "hm_wmp_drawtrigger" ) };
	static const int s_aryKind[] = { HM_WCMP_PAGE_WMP_CONTROLLER, HM_WCMP_PAGE_WMP_LAYOUTTRIGGER, HM_WCMP_PAGE_WMP_DRAWTRIGGER };
	for ( int t = 0; t < 3; ++t ) {
		const unsigned int uId = hm_wcmp_page_wmp_id( doc.pageIndex(), s_aryKind[ t ] );
		if ( pUIRoot->m_pWMPFactory->getObj( uId ) )
			continue;
		hm_wcmp_wmp wmp;
		wmp.m_uId = uId;
		wmp.m_uPageIndex = doc.pageIndex();
		wmp.m_szClsName = s_aryCls[ t ];
		hm_wmp_loader_base* pWMPLoader = depot.getWMPLoader( wmp.m_szClsName );
		if ( !pWMPLoader || !pWMPLoader->createWMP( wmp, pUIRoot ) )
			HM_LOADER_SKIP();
	}
	return true;
}

//////////////////////////////////////////////////////////////////////////
// an element's surface WMP joins the keelobj that was just built for it
bool HMLIB_API hm_wcmp_attach_surface( hm_uiroot* pUIRoot, hm_keel_obj* pKeelObj, unsigned int uNodeId ) {
	hm_wndmsgprocessor_i* pWMP = ( pUIRoot && pKeelObj ) ? pUIRoot->m_pWMPFactory->getObj( hm_wcmp_surface_id( uNodeId ) ) : NULL;
	if ( !pWMP )
		return false;
	pKeelObj->pushbackWMP( pWMP );
	if ( dynamic_cast< hm_wmp_display* >( pWMP ) )
		pKeelObj->Register( pWMP, HM_EVENT_DRAWSELF );   // = RegEvts [ 6 ]
	return true;
}

//////////////////////////////////////////////////////////////////////////
// the re-render
bool HMLIB_API hm_wcmp_sync_viewport( hm_uiroot* pUIRoot ) {
	if ( !pUIRoot || !pUIRoot->m_pCoordSysFactory )
		return false;
	coordinate_system_hwnd* pCoordSys = pUIRoot->m_pCoordSysFactory->getObj( HM_WCMP_CSID );
	hm_wcmp_program* pProgram = hm_wcmp_program::find( pUIRoot );
	if ( !pCoordSys || !pCoordSys->getHWnd() || !pProgram )
		return false;
	HWND hWnd = pCoordSys->getHWnd();
	RECT rc;
	if ( ::IsIconic( hWnd ) || !::GetClientRect( hWnd, &rc ) )
		return false;
	const double dblScale = hm_layout_scale();
	if ( dblScale <= 0.0 )
		return false;
	const double dblW = ( rc.right - rc.left ) / dblScale, dblH = ( rc.bottom - rc.top ) / dblScale;
	bool bChanged = false;   // the page in front's change is the answer
	for ( size_t i = 0; i < pProgram->pageCount(); ++i ) {
		hm_wcmp_program::Page* pPage = pProgram->at( (unsigned int)i );
		if ( !pPage || !pPage->m_pDecoder || !pPage->m_pDecoder->m_pDoc )
			continue;
		const bool bPageChanged = pPage->m_pDecoder->m_pDoc->setViewport( dblW, dblH, true );
		if ( pPage->m_uIndex == pProgram->currentIndex() )
			bChanged = bPageChanged;
	}
	return bChanged;
}

bool HMLIB_API hm_wcmp_render( hm_uiroot* pUIRoot ) {
	hm_wcmp_program* pProgram = pUIRoot ? hm_wcmp_program::find( pUIRoot ) : NULL;
	return pProgram ? hm_wcmp_render_at( pUIRoot, pProgram->currentIndex() ) : false;
}

bool HMLIB_API hm_wcmp_render_at( hm_uiroot* pUIRoot, unsigned int uPageIndex ) {
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder_at( pUIRoot, uPageIndex );
	if ( !pDecoder || !pDecoder->m_pDoc || !pUIRoot )
		return false;
	hm_wcmp_sync_viewport( pUIRoot );   // whatever asked for it: laid out for the window the page has now
	pDecoder->m_pDoc->bind();
	// the same registered chain as while the page loaded, over the document
	// again ( the manifest borrows it from the decoder ): every loader's
	// load() brings its own section up to date
	hm_manifest_wcmp page( pDecoder->m_pDoc );
	hm_manifest_loader loaders( NULL );
	if ( !loaders.load( &page, pUIRoot ) )
		return false;
	// the root's decoder lays the tree out again and writes every rect ( only
	// what moved notifies )
	hm_keel_obj* pRootKeelObj = pUIRoot->m_pKeelObjFactory->getObj( pDecoder->m_pDoc->rootId() );
	if ( pRootKeelObj && pRootKeelObj->getLayoutObj() )
		pRootKeelObj->getLayoutObj()->calcPosition();
	// something may have appeared, moved or vanished: the whole page again
	coordinate_system_hwnd* pCoordSys = pUIRoot->m_pCoordSysFactory ? pUIRoot->m_pCoordSysFactory->getObj( HM_WCMP_CSID ) : NULL;
	if ( pCoordSys && pCoordSys->getHWnd() )
		::InvalidateRect( pCoordSys->getHWnd(), NULL, FALSE );
	// last: by now the text layers have let the fonts and the emoji pictures of the previous sizes go
	_PruneFonts();
	_PruneEmojis();
	return true;
}
