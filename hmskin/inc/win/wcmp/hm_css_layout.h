#ifndef __HM_CSS_LAYOUT_H__
#define __HM_CSS_LAYOUT_H__
#include <windows.h>
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_wxss.h"

// CSS layout engine for the wcmp skin source ( step 1 ): a single-line
// flexbox subset with content-based sizing. everything is LOGICAL px; the
// engine scale is applied by the caller when rects reach a layout object.

struct HMLIB_API hm_css_text_size {
	double m_dW;
	double m_dH;
};

// single-line text metrics. the deterministic fake keeps the regression
// font-independent; the GDI+ implementation is the engine's.
class HMLIB_API hm_css_text_metrics_i {
public:
	virtual ~hm_css_text_metrics_i() {}
	// dblMaxW < 0 = unconstrained; the width is capped at dblMaxW
	virtual hm_css_text_size Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW ) = 0;
};

// ASCII ( and space ) 0.5 x font, everything else 1.0 x font.
class HMLIB_API hm_css_metrics_fake : public hm_css_text_metrics_i {
public:
	virtual hm_css_text_size Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW );
};

// GDI+ MeasureString on a NULL-DC graphics; fonts are cached per ( size, weight ).
class HMLIB_API hm_css_metrics_gdiplus : public hm_css_text_metrics_i {
public:
	hm_css_metrics_gdiplus();
	virtual ~hm_css_metrics_gdiplus();
	virtual hm_css_text_size Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW );
private:
	void* m_pImpl;   // font cache ( keeps gdiplus.h out of this header )
};

struct HMLIB_API hm_css_layout_ctx {
	hm_css_text_metrics_i* m_pMetrics;
	double m_dDefaultLineHeightFactor;   // line-height: normal
	hm_css_layout_ctx() : m_pMetrics( NULL ), m_dDefaultLineHeightFactor( 1.4 ) {}
};

// lays the tree out inside the viewport ( logical px ). the root gets
// ( 0, 0, viewportW, viewportH ); every node's rect is relative to its
// parent's CONTENT box ( border-box coordinates ); scroll containers also
// report their content extent. returns false without metrics.
bool HMLIB_API hm_css_layout( hm_css_node* pRoot, double dblViewportW, double dblViewportH,
                              const hm_css_layout_ctx& ctx );

#endif //__HM_CSS_LAYOUT_H__
