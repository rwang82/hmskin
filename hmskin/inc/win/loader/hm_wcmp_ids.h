#ifndef __HM_WCMP_IDS_H__
#define __HM_WCMP_IDS_H__
#include <windows.h>
#include "hmskin.h"

// id conventions of a page skin. the JSON document names every id; a page
// file carries none, so each id is DERIVED from what it names and every
// loader computes the same value - nobody books anything. a page skin is
// the only skin of its process, the ranges below never meet.

#define HM_WCMP_CSID ( 1u )                 // the page's client-area coordinate system
#define HM_WCMP_MSGSINKID ( 1u )              // the page's message sink
#define HM_WCMP_KEELOBJID_BASE ( 1000u )    // + the element's document index
#define HM_WCMP_WMPID_LAYOUTTRIGGER ( 2000u )
#define HM_WCMP_WMPID_DRAWTRIGGER ( 2001u )
#define HM_WCMP_WMPID_SURFACE_BASE ( 2010u )     // + the element's document index
#define HM_WCMP_RAWID_FONT_BASE ( 0x03000000u ) // | 24-bit hash of face|px|bold
#define HM_WCMP_RAWID_COLOR_BASE ( 0x01000000u ) // | COLORREF
#define HM_WCMP_RAWID_PIC_BASE ( 0x02000000u )   // | 24-bit hash of the path

// a css size is logical: the raw font carries device px
inline unsigned int hm_wcmp_font_px( double dblFontSize ) {
	unsigned int uPx = (unsigned int)( dblFontSize * hm_layout_scale() + 0.5 );
	return uPx ? uPx : 1;
}

unsigned int hm_wcmp_font_id( const TCHAR* szFace, unsigned int uDevicePx, bool bBold );

inline unsigned int hm_wcmp_color_id( COLORREF clr ) {
	return HM_WCMP_RAWID_COLOR_BASE | ( (unsigned int)clr & 0x00FFFFFF );
}

// 0 = there is no such file ( data bindings, data: urls )
unsigned int hm_wcmp_pic_id( const TCHAR* szPath );

#endif //__HM_WCMP_IDS_H__
