#ifndef __HM_WMP_LOADER_BASE_H__
#define __HM_WMP_LOADER_BASE_H__
#include <string>
#include <vector>
#include "win\loader\hm_loader_base.h"   // HM_LOADER_FAIL / HM_LOADER_SKIP
#include "win\paint_system\hm_ps_drawtool_i.h"   // hm_box_radius
#include "win\wcmp\hm_wxss.h"
//
namespace Json {
	class Value;
}
class hm_wndmsgprocessor_i;
class hm_uiroot;
//
// a text run in one face ( css font fallback ): its range in the layer's text,
// the raw font booked for that face, where it starts ( logical px ), and - a
// colour emoji - the picture drawn in its place
struct hm_wcmp_textrun {
	size_t m_nFrom, m_nLen;
	unsigned int m_uFontId;
	unsigned int m_uPicId;              // a colour emoji: its rasterized picture ( 0 = drawn as text )
	double m_dX, m_dW, m_dH;            // logical px: where the run starts, its advance, its line height
	hm_wcmp_textrun() : m_nFrom( 0 ), m_nLen( 0 ), m_uFontId( 0 ), m_uPicId( 0 ), m_dX( 0.0 ), m_dW( 0.0 ), m_dH( 0.0 ) {}
};

// one visual layer of a page-skin WMP ( no position decoder; a text layer
// may name an inset: it is laid out in the element's content box )
struct hm_wcmp_showobj {
	enum TYPE { COLOR = 0, PIC, TEXT, GRADIENT, BORDER } m_eType;
	unsigned int m_uRawId;               // COLOR / PIC
	hm_wxss_string m_strText;            // TEXT
	unsigned int m_uFontId, m_uColorId;  // TEXT
	int m_nAlignment;                    // TEXT: 0 left / 1 center / 2 right
	std::vector< hm_wcmp_textrun > m_runs;   // TEXT: the runs, one face each ( empty: one face for the whole text )
	double m_dTextW;                         // TEXT: the whole text's advance, logical px ( the runs' sum )
	hm_css_border m_border;                          // any layer's element: the css border drawn around the box ( widths in device px in m_nBorder ), the stroke over the background
	int m_nBorder[ 4 ];                              // top, right, bottom, left; device px, 0 = none
	hm_css_gradient m_gradient;                     // a linear gradient background ( css background-image ), drawn over the colour
	bool m_bGradient;
	int m_nInsetL, m_nInsetT, m_nInsetR, m_nInsetB;   // TEXT: device px, all 0 = the district is the text's box
	bool m_bClip;                                    // TEXT: the element clips its overflow ( css )
	bool m_bVCenter;                                 // TEXT: the line in the middle of the box's height ( an <input>, as a browser does )
	bool m_bEllipsis;                                // TEXT: text-overflow: ellipsis - the painter cuts the text with dots where the box ends
	hm_box_radius m_radius;                          // COLOR / PIC: the element's corner radii ( css border-radius )
	hm_bg_fit m_bgfit;                               // PIC: a background picture's placement ( css background-size / position / repeat ); an <image> stretches
	hm_wcmp_showobj() : m_eType( COLOR ), m_uRawId( 0 ), m_uFontId( 0 ), m_uColorId( 0 ), m_nAlignment( 0 ),
		m_bGradient( false ), m_nInsetL( 0 ), m_nInsetT( 0 ), m_nInsetR( 0 ), m_nInsetB( 0 ), m_bClip( false ), m_bVCenter( false ), m_bEllipsis( false ) {
		for ( int i = 0; i < 4; ++i )
			m_nBorder[ i ] = 0;
	}
};

// one district ( a button state ) holding its layers in declaration order
struct hm_wcmp_district {
	int m_nId;                                   // the WMP class's district id
	std::vector< hm_wcmp_showobj > m_showobjs;
	hm_wcmp_district() : m_nId( 0 ) {}
};

// a page-skin WMP as the wcmp loader hands it over
struct hm_wcmp_wmp {
	unsigned int m_uId;
	const TCHAR* m_szClsName;
	std::vector< hm_wcmp_district > m_districts;
	bool m_bDisabled;                            // a control that starts disabled
	unsigned int m_uPageIndex;                   // the page's slot ( the page controller's, doc/WCMP.md section 10 )
	hm_wcmp_wmp() : m_uId( 0 ), m_szClsName( NULL ), m_bDisabled( false ), m_uPageIndex( 0 ) {}
};
//
class hm_wmp_loader_base {
public:
	hm_wmp_loader_base() : m_dblScale( 1.0 ) {};
	virtual ~hm_wmp_loader_base(){};

public:
	hm_wndmsgprocessor_i* createWMP( const Json::Value& valWMP, hm_uiroot* pHMUIRoot );
	// the same entry for page skins ( doc/WCMP.md ): typed descriptions
	hm_wndmsgprocessor_i* createWMP( const hm_wcmp_wmp& wmp, hm_uiroot* pHMUIRoot );
	// an EXISTING WMP from a description again ( a page's in-place
	// re-render ): the same typed fill, a display's districts are replaced
	bool refillWMP( const hm_wcmp_wmp& wmp, hm_wndmsgprocessor_i* pWMP ) { return pWMP && _fillWMP( wmp, pWMP ); }
protected:
	virtual bool _fillWMP( const Json::Value& valWMP, hm_wndmsgprocessor_i* pWMPLoading ) { return true; };
	virtual hm_wndmsgprocessor_i* _createWMP( const hm_wcmp_wmp& wmp, hm_uiroot* pHMUIRoot ) { return NULL; };
	virtual bool _fillWMP( const hm_wcmp_wmp& wmp, hm_wndmsgprocessor_i* pWMPLoading ) { return true; };
private:
	virtual hm_wndmsgprocessor_i* _createWMP( const Json::Value& valWMP, hm_uiroot* pHMUIRoot ) = 0;

protected:
	// DPI scale snapshot taken from the uiroot at createWMP entry ( the
	// movewnd-loader precedent ): the fill chain below reaches posdecoder
	// parse sites that no longer see the root directly.
	double m_dblScale;
	bool _getWMPName( const Json::Value& valWMP, std::string& strWMPName );
	bool _getWMPId( const Json::Value& valWMP, unsigned int& uWMPId ) const;
};


#endif //__HM_WMP_LOADER_BASE_H__