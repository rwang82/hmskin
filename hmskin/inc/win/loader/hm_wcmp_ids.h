#ifndef __HM_WCMP_IDS_H__
#define __HM_WCMP_IDS_H__
#include <windows.h>
#include <string>
#include "hmskin.h"
#include "win\wcmp\hm_wxss.h"

// id conventions of a page skin. the JSON document names every id; a page
// file carries none, so each id is DERIVED from what it names and every
// loader computes the same value - nobody books anything. a program's pages
// ( doc/WCMP.md section 10 ) each own a SLOT of the number space, so several
// pages are alive at once without meeting; page 0 - the entry page, or the
// one page of a .wxml startup - keeps the plain bases
#define HM_WCMP_CSID ( 1u )                 // the program's client-area coordinate system
#define HM_WCMP_MSGSINKID ( 1u )              // the program's message sink
#define HM_WCMP_KEELOBJID_BASE ( 1000u )    // + the page's slot + the static element's number at the load
#define HM_WCMP_WMPID_LAYOUTTRIGGER ( 2000u )  // page 0's three WMPs: re-layout on size,
#define HM_WCMP_WMPID_DRAWTRIGGER ( 2001u )    // paint, the page controller ( the re-render )
#define HM_WCMP_WMPID_PAGE ( 2002u )
#define HM_WCMP_WMPID_SURFACE_BASE ( 2010u )     // + the element's document index
// a wx:for instance's elements are numbered as they are cloned, never reused
#define HM_WCMP_ID_LOOP_BASE ( 0x40000000u )
#define HM_WCMP_PAGE_SLOT ( 1u << 24 )       // numbers per page: a page's statics and loop instances each
#define HM_WCMP_MAX_PAGES ( 16u )            // at most: the loop slots end at 0x50000000
#define HM_WCMP_WMPID_PAGE_BASE ( 0x0F000000u )  // the three WMPs of pages 1..: + 16 x ( page - 1 ) + kind
enum HM_WCMP_PAGE_WMP { HM_WCMP_PAGE_WMP_LAYOUTTRIGGER = 0, HM_WCMP_PAGE_WMP_DRAWTRIGGER, HM_WCMP_PAGE_WMP_CONTROLLER };
#define HM_WCMP_RAWID_FONT_BASE ( 0x03000000u ) // | 24-bit hash of face|px|bold
#define HM_WCMP_RAWID_COLOR_BASE ( 0x01000000u ) // | COLORREF
#define HM_WCMP_RAWID_PIC_BASE ( 0x02000000u )   // | 24-bit hash of the path
#define HM_WCMP_RAWID_SVG_BASE ( 0x04000000u )   // | 24-bit hash of the svg text
#define HM_WCMP_RAWID_EMOJI_BASE ( 0x05000000u )  // | 24-bit hash of face|px|colour|text ( a colour emoji picture )
#define HM_WCMP_RAWID_MASK_BASE ( 0x07000000u )  // | 24-bit hash of svg|colour ( a css mask image in a colour )
#define HM_WCMP_RAWID_COLORA_BASE ( 0x06000000u ) // | 24-bit hash of rgb|alpha ( a translucent colour )

// what a url() names: a file ( or a data binding ), or the picture itself -
// an inline svg, the way a mini-program carries its icons
enum HM_WCMP_DATAURI {
	HM_WCMP_DATAURI_NONE = 0,
	HM_WCMP_DATAURI_SVG,
	HM_WCMP_DATAURI_UNSUPPORTED    // another data: url ( base64, another media type )
};
// decodes an svg data url to utf-8 text ( pstrUtf8 may be NULL: then only
// the kind is asked ); quotes around the url are tolerated
HMLIB_API HM_WCMP_DATAURI hm_wcmp_data_uri( const TCHAR* szUrl, std::string* pstrUtf8 );
HMLIB_API unsigned int hm_wcmp_svg_id( const std::string& strSvgUtf8 );
// a css mask picture: the svg's shape in a colour with its transparency
HMLIB_API unsigned int hm_wcmp_mask_id( const std::string& strSvgUtf8, COLORREF clr, unsigned char a );

// a colour emoji's picture: the run's text in a colour face at a device px,
// its monochrome glyphs in clr ( a COLR glyph takes the font's own colour )
HMLIB_API unsigned int hm_wcmp_emoji_id( const TCHAR* szText, const TCHAR* szFace, unsigned int uDevicePx, COLORREF clr, unsigned char a = 255 );

// an element's keelobj and its surface WMP share the number ( hm_css_node::m_uId )
inline unsigned int hm_wcmp_surface_id( unsigned int uNodeId ) {
	return uNodeId + ( HM_WCMP_WMPID_SURFACE_BASE - HM_WCMP_KEELOBJID_BASE );
}

// where a page's numbers start: its static elements' ( the page root is the
// base itself ) and its loop instances'
inline unsigned int hm_wcmp_page_id_base( unsigned int uPageIndex ) {
	return HM_WCMP_KEELOBJID_BASE + ( uPageIndex * HM_WCMP_PAGE_SLOT );
}
inline unsigned int hm_wcmp_page_loop_base( unsigned int uPageIndex ) {
	return HM_WCMP_ID_LOOP_BASE + ( uPageIndex * HM_WCMP_PAGE_SLOT );
}
// does a number lie in a page's slot ( its statics' or its loop instances' )?
inline bool hm_wcmp_page_owns_id( unsigned int uPageIndex, unsigned int uId ) {
	const unsigned int uStatic = uId - hm_wcmp_page_id_base( uPageIndex );
	const unsigned int uLoop = uId - hm_wcmp_page_loop_base( uPageIndex );
	return uStatic < HM_WCMP_PAGE_SLOT || uLoop < HM_WCMP_PAGE_SLOT;
}
// the page's own three WMPs, by HM_WCMP_PAGE_WMP kind. page 0 keeps the plain ids
inline unsigned int hm_wcmp_page_wmp_id( unsigned int uPageIndex, int nKind ) {
	if ( uPageIndex == 0 )
		return HM_WCMP_WMPID_LAYOUTTRIGGER + (unsigned int)nKind;
	return HM_WCMP_WMPID_PAGE_BASE + 16u * ( uPageIndex - 1 ) + (unsigned int)nKind;
}

// a css size is logical: the raw font carries device px
inline unsigned int hm_wcmp_font_px( double dblFontSize ) {
	unsigned int uPx = (unsigned int)( dblFontSize * hm_layout_scale() + 0.5 );
	return uPx ? uPx : 1;
}

HMLIB_API unsigned int hm_wcmp_font_id( const TCHAR* szFace, unsigned int uDevicePx, bool bBold, bool bItalic = false );

// an opaque colour: the colorref itself; a translucent one ( rgba ): a hash of
// rgb and alpha under another base - a COLORREF has no room for the alpha
HMLIB_API unsigned int hm_wcmp_color_id( COLORREF clr, unsigned char a = 255 );
HMLIB_API unsigned int hm_wcmp_color_id( const hm_css_color& clr );

// 0 = there is no such file ( data bindings, data: urls )
unsigned int hm_wcmp_pic_id( const TCHAR* szPath );

#endif //__HM_WCMP_IDS_H__
