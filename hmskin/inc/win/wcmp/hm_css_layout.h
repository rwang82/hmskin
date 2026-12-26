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
// font-independent; DirectWrite is the engine's ( GDI+ its fallback ).
class HMLIB_API hm_css_text_metrics_i {
public:
	virtual ~hm_css_text_metrics_i() {}
	// szFace: an installed family ( hm_css_resolve_font_family ); dblMaxW < 0 =
	// unconstrained, otherwise the width is capped at it; bItalic: measured
	// with the italic face ( synthesized where the family has none - YaHei )
	virtual hm_css_text_size Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* szFace, bool bItalic = false ) = 0;
	// has the face a glyph for the code point ( css font fallback asks this of the
	// primary face ); the fake and the GDI+ metrics answer yes: nothing is split
	virtual bool HasGlyph( double dblFontPx, int nWeight, unsigned int uCodePoint, const TCHAR* szFace ) { return true; }
};

// ASCII ( and space ) 0.5 x font, everything else 1.0 x font.
class HMLIB_API hm_css_metrics_fake : public hm_css_text_metrics_i {
public:
	virtual hm_css_text_size Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* szFace, bool bItalic = false );
};

// GDI+ character ranges on a memory-DC graphics; fonts are cached per ( face, size, weight ).
class HMLIB_API hm_css_metrics_gdiplus : public hm_css_text_metrics_i {
public:
	hm_css_metrics_gdiplus();
	virtual ~hm_css_metrics_gdiplus();
	virtual hm_css_text_size Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* szFace, bool bItalic = false );
private:
	void* m_pImpl;   // font cache ( keeps gdiplus.h out of this header )
};

// DirectWrite: the advances the system shapes the text with - what a browser
// lays out by - taken from the very font the engine draws with ( same face,
// device px, weight ); text formats are cached per ( face, size, weight ).
// without a DirectWrite factory the GDI+ metrics answer instead
class HMLIB_API hm_css_metrics_dwrite : public hm_css_text_metrics_i {
public:
	hm_css_metrics_dwrite();
	virtual ~hm_css_metrics_dwrite();
	virtual hm_css_text_size Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* szFace, bool bItalic = false );
	virtual bool HasGlyph( double dblFontPx, int nWeight, unsigned int uCodePoint, const TCHAR* szFace );
private:
	void* m_pImpl;   // the factory and the format cache ( keeps dwrite.h out of this header )
};

// a DirectWrite metrics anyone may ask ( the document splits text into runs
// with it, outside the loader chain ); never destroyed - its COM objects must
// not be released during static destruction
HMLIB_API hm_css_text_metrics_i* hm_css_shared_metrics();

// css text-overflow: ellipsis on one line: how many UTF-16 units of szText are
// drawn before the dots - the longest prefix whose advance with L"..." is
// within dblAvailW, cut at code point boundaries only; 0 when even the dots do
// not fit, the whole text's length when it fits as it is
HMLIB_API size_t hm_css_text_ellipsis_cut( hm_css_text_metrics_i* pMetrics, const TCHAR* szText, double dblFontPx, int nWeight,
                                           bool bItalic, const TCHAR* szFace, double dblAvailW );

// the face of a text whose font-family names nothing usable
HMLIB_API const TCHAR* hm_css_default_font_family();
// a css font stack ( "A, B, sans-serif" ) -> the first family installed on
// this machine ( generic keywords skipped ), else the default face
HMLIB_API const TCHAR* hm_css_resolve_font_family( const hm_wxss_string& strStack );

struct HMLIB_API hm_css_layout_ctx {
	hm_css_text_metrics_i* m_pMetrics;
	double m_dDefaultLineHeightFactor;   // line-height: normal
	double m_dViewportW;                 // the containing block of a fixed box; hm_css_layout fills
	double m_dViewportH;                 // them ( -1 = unknown: anchored like an absolute one )
	hm_css_layout_ctx() : m_pMetrics( NULL ), m_dDefaultLineHeightFactor( 1.4 ), m_dViewportW( -1.0 ), m_dViewportH( -1.0 ) {}
};

// lays the tree out inside the viewport ( logical px ). the root gets
// ( 0, 0, viewportW, viewportH ); every node's rect is relative to its
// parent's CONTENT box ( border-box coordinates ); scroll containers also
// report their content extent. returns false without metrics.
bool HMLIB_API hm_css_layout( hm_css_node* pRoot, double dblViewportW, double dblViewportH,
                              const hm_css_layout_ctx& ctx );

#endif //__HM_CSS_LAYOUT_H__
