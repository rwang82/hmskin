#ifndef __HM_WXSS_H__
#define __HM_WXSS_H__
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <math.h>
#include "tchar.h"
#include "win\hm_export_defs.h"

// WeChat mini-program WXSS subset: parser + cascade. Step 1 of the wcmp skin
// source ( the engine renders mini-program pages natively ). every length is
// kept in LOGICAL px - rpx is resolved against the design width, px as-is,
// % stays relative to the parent - and the engine scale ( hm_layout_scale )
// is applied only when a rect reaches a layout object.

typedef std::basic_string< TCHAR > hm_wxss_string;

// the class the engine adds for a disabled button's look ( its default rule
// lives with the builtin component styles )
#define HM_WXSS_BTN_DISABLED_CLS "hm-button-disabled"
// the base library's .input-placeholder color
#define HM_WCMP_PLACEHOLDER_CLR RGB( 0x80, 0x80, 0x80 )
typedef std::map< hm_wxss_string, hm_wxss_string > hm_wxss_var_map;

// script stand-ins: data a component's script sets when it attaches, which
// the engine does not run - it computes the same values from the device and
// hands them to the component's bindings ( hm_wcmp_doc, step 4 ). the custom
// tab bar's script data is not computable: the host hands it over instead
enum HM_WCMP_STANDIN { HM_WCMP_STANDIN_NONE = 0, HM_WCMP_STANDIN_WEUI_NAVBAR = 1, HM_WCMP_STANDIN_TAB_BAR = 2 };


enum HM_CSS_UNIT { HM_CSS_UNIT_AUTO = 0, HM_CSS_UNIT_PX, HM_CSS_UNIT_PERCENT };

struct HMLIB_API hm_css_len {
	double m_dValue;      // px, or 0..100 for percent
	HM_CSS_UNIT m_eUnit;
	double m_dPx;         // the px terms of calc( <percent> +/- <px> ): added to the percent where it resolves
	hm_css_len() : m_dValue( 0.0 ), m_eUnit( HM_CSS_UNIT_AUTO ), m_dPx( 0.0 ) {}
	static hm_css_len Px( double dV ) { hm_css_len l; l.m_dValue = dV; l.m_eUnit = HM_CSS_UNIT_PX; return l; }
	static hm_css_len Pct( double dV ) { hm_css_len l; l.m_dValue = dV; l.m_eUnit = HM_CSS_UNIT_PERCENT; return l; }
	static hm_css_len PctPx( double dPct, double dPx ) { hm_css_len l = Pct( dPct ); l.m_dPx = dPx; return l; }
	static hm_css_len Auto() { return hm_css_len(); }
	bool IsAuto() const { return m_eUnit == HM_CSS_UNIT_AUTO; }
	bool IsDefinite() const { return m_eUnit != HM_CSS_UNIT_AUTO; }
	bool IsPx() const { return m_eUnit == HM_CSS_UNIT_PX; }
	bool IsPercent() const { return m_eUnit == HM_CSS_UNIT_PERCENT; }
	bool HasOffset() const { return m_dPx != 0.0; }
};

// four edges: left / top / right / bottom ( CSS order )
struct HMLIB_API hm_css_edges {
	hm_css_len m_left, m_top, m_right, m_bottom;
};

enum HM_CSS_DISPLAY { HM_CSS_DISPLAY_BLOCK = 0, HM_CSS_DISPLAY_FLEX, HM_CSS_DISPLAY_NONE };
enum HM_CSS_FLEX_DIR { HM_CSS_FLEX_ROW = 0, HM_CSS_FLEX_ROW_REVERSE, HM_CSS_FLEX_COLUMN, HM_CSS_FLEX_COLUMN_REVERSE };
enum HM_CSS_JUSTIFY { HM_CSS_JUSTIFY_START = 0, HM_CSS_JUSTIFY_END, HM_CSS_JUSTIFY_CENTER,
                      HM_CSS_JUSTIFY_BETWEEN, HM_CSS_JUSTIFY_AROUND };
enum HM_CSS_ALIGN { HM_CSS_ALIGN_STRETCH = 0, HM_CSS_ALIGN_START, HM_CSS_ALIGN_END, HM_CSS_ALIGN_CENTER, HM_CSS_ALIGN_BASELINE };
// flex-wrap ( roadmap step 4 ): lines are collected when the items outgrow the
// main size; wrap-reverse mirrors the cross axis ( the lines AND their start )
enum HM_CSS_FLEX_WRAP { HM_CSS_WRAP_NOWRAP = 0, HM_CSS_WRAP, HM_CSS_WRAP_REVERSE };
// how the lines of a wrapping container share the cross space left over (
// css: normal behaves as stretch - each line grows by the same share )
enum HM_CSS_ALIGN_CONTENT { HM_CSS_ALIGN_CONTENT_NORMAL = 0, HM_CSS_ALIGN_CONTENT_START, HM_CSS_ALIGN_CONTENT_END,
                            HM_CSS_ALIGN_CONTENT_CENTER, HM_CSS_ALIGN_CONTENT_BETWEEN, HM_CSS_ALIGN_CONTENT_AROUND };
enum HM_CSS_POSITION { HM_CSS_POSITION_STATIC = 0, HM_CSS_POSITION_RELATIVE, HM_CSS_POSITION_ABSOLUTE, HM_CSS_POSITION_FIXED };
enum HM_CSS_BOX_SIZING { HM_CSS_CONTENT_BOX = 0, HM_CSS_BORDER_BOX };
enum HM_CSS_OVERFLOW { HM_CSS_OVERFLOW_VISIBLE = 0, HM_CSS_OVERFLOW_HIDDEN, HM_CSS_OVERFLOW_SCROLL };
enum HM_CSS_WHITE_SPACE { HM_CSS_WHITE_SPACE_NORMAL = 0, HM_CSS_WHITE_SPACE_NOWRAP };
enum HM_CSS_TEXT_ALIGN { HM_CSS_TEXT_ALIGN_LEFT = 0, HM_CSS_TEXT_ALIGN_CENTER, HM_CSS_TEXT_ALIGN_RIGHT };
enum HM_CSS_BG_SIZE { HM_CSS_BG_SIZE_AUTO = 0, HM_CSS_BG_SIZE_CONTAIN, HM_CSS_BG_SIZE_COVER, HM_CSS_BG_SIZE_LENGTHS };
enum HM_CSS_BG_REPEAT { HM_CSS_BG_TILE = 0, HM_CSS_BG_TILE_NO, HM_CSS_BG_TILE_X, HM_CSS_BG_TILE_Y };
enum HM_CSS_VISIBILITY { HM_CSS_VISIBILITY_VISIBLE = 0, HM_CSS_VISIBILITY_HIDDEN };

// transform as written: translate( x [, y] ) / translateX / translateY only (
// step 4-4 ) - lengths, or percentages of the node's own border box ( resolved
// where the rect is written ); m_x / m_y auto = none. a function the engine
// cannot apply BEFORE the translate ( rotate, skew, matrix ) would turn its
// vector: m_bUnsupported = nothing of the declaration applies. one after it
// ( scale ) is ignored
struct HMLIB_API hm_css_transform {
	hm_css_len m_x, m_y;
	int m_nRotateQuarter;        // rotate( 90deg ) and its whole multiples: a leaf colour box is drawn with its sides swapped ( roadmap step 5 ); 0 = none
	bool m_bUnsupported;
	hm_css_transform() : m_nRotateQuarter( 0 ), m_bUnsupported( false ) {}
};

class hm_css_node;

// a pseudo-element ( css ): ::before / ::after - a box the stylesheet hangs
// off an element ( its rule's subject is the pseudo box, the rest of the
// compound describes the element it hangs off )
enum HM_WXSS_PSEUDO { HM_WXSS_PSEUDO_NONE = 0, HM_WXSS_PSEUDO_BEFORE, HM_WXSS_PSEUDO_AFTER };

// a box transform: rotate( <whole quarter turns> ) on a leaf the painter draws
// as one rect ( no text, no children, no border, no picture ) is exact - its
// rect comes out with the sides swapped about the centre ( hm_css_rotatable_leaf )
HMLIB_API bool hm_css_rotatable_leaf( const hm_css_node* pNode );

// a css colour with its alpha ( rgba, an 8-digit hex ): a COLORREF carries
// none, and a translucent colour must stay translucent down to the GDI+ brush.
// converts to its COLORREF implicitly, so the opaque world keeps working; the
// comparisons are free so that `color == RGB( .. )` stays unambiguous
struct HMLIB_API hm_css_color {
	COLORREF m_clr;
	unsigned char m_a;
	hm_css_color() : m_clr( 0 ), m_a( 255 ) {}
	hm_css_color( COLORREF clr, unsigned char a = 255 ) : m_clr( clr ), m_a( a ) {}
	operator COLORREF() const { return m_clr; }
	bool IsOpaque() const { return m_a == 255; }
};
inline bool operator==( const hm_css_color& a, const hm_css_color& b ) { return a.m_clr == b.m_clr && a.m_a == b.m_a; }
inline bool operator!=( const hm_css_color& a, const hm_css_color& b ) { return !( a == b ); }
inline bool operator==( const hm_css_color& a, COLORREF b ) { return a.m_clr == b; }
inline bool operator!=( const hm_css_color& a, COLORREF b ) { return a.m_clr != b; }
inline bool operator==( COLORREF a, const hm_css_color& b ) { return a == b.m_clr; }
inline bool operator!=( COLORREF a, const hm_css_color& b ) { return a != b.m_clr; }

enum HM_CSS_BORDER_STYLE { HM_CSS_BORDER_NONE = 0, HM_CSS_BORDER_SOLID, HM_CSS_BORDER_DASHED, HM_CSS_BORDER_DOTTED,
                          HM_CSS_BORDER_DOUBLE, HM_CSS_BORDER_GROOVE, HM_CSS_BORDER_RIDGE, HM_CSS_BORDER_INSET, HM_CSS_BORDER_OUTSET };

// the css border: an edge's width, style and colour ( top, right, bottom, left
// - css order ). a width counts only where the style is not none; the layout
// folds it into the padding ( the content box is inside the border )
struct HMLIB_API hm_css_border {
	hm_css_len m_widths[ 4 ];
	hm_css_color m_colors[ 4 ];
	HM_CSS_BORDER_STYLE m_styles[ 4 ];
	hm_css_border() {
		for ( int i = 0; i < 4; ++i ) {
			m_widths[ i ] = hm_css_len::Px( 0.0 );
			m_styles[ i ] = HM_CSS_BORDER_NONE;
		}
	}
	// the edge's width in logical px ( 0 when the style is none )
	double Width( int nEdge, double dblRefW ) const {
		return ( m_styles[ nEdge ] == HM_CSS_BORDER_NONE ) ? 0.0 : ( m_widths[ nEdge ].m_dValue > 0.0 ? m_widths[ nEdge ].m_dValue : 0.0 );
	}
	bool HasAny() const {
		for ( int i = 0; i < 4; ++i ) {
			if ( m_styles[ i ] != HM_CSS_BORDER_NONE && m_widths[ i ].m_dValue > 0.0 )
				return true;
		}
		return false;
	}
};

// a css linear gradient: the angle in degrees ( 0 = to top, clockwise ) and
// its stops with their positions in percent ( a negative position = not
// written: spread evenly )
struct HMLIB_API hm_css_gradient_stop {
	hm_css_color m_clr;
	double m_dPos;
	hm_css_gradient_stop() : m_dPos( -1.0 ) {}
};
struct HMLIB_API hm_css_gradient {
	double m_dAngle;
#pragma warning(push)
#pragma warning(disable:4251)
	std::vector< hm_css_gradient_stop > m_stops;
#pragma warning(pop)
	hm_css_gradient() : m_dAngle( 180.0 ) {}   // to bottom, the css default
};

// computed style. text properties inherit; everything else resets to the
// defaults below. visual-only values ( radius / the background's placement /
// opacity / transform / visibility / pointer-events ) are kept for the
// renderer, the layout engine ignores them.
struct HMLIB_API hm_css_style {
	HM_CSS_DISPLAY m_eDisplay;
	bool m_bInlineBlock;    // display: inline-block: a block box that keeps its content width instead of stretching ( the mini button )
	HM_CSS_FLEX_DIR m_eFlexDirection;
	HM_CSS_JUSTIFY m_eJustifyContent;
	HM_CSS_ALIGN m_eAlignItems;
	HM_CSS_POSITION m_ePosition;
	int m_nZIndex;          // z-index of a positioned box: the order css paints in ( hm_wcmp_stacked_kids ); m_bZAuto = not written / auto
	bool m_bZAuto;
	HM_CSS_BOX_SIZING m_eBoxSizing;
	HM_CSS_OVERFLOW m_eOverflowX, m_eOverflowY;
	HM_CSS_WHITE_SPACE m_eWhiteSpace;
	HM_CSS_TEXT_ALIGN m_eTextAlign;
	bool m_bTextEllipsis;
	hm_css_len m_left, m_top, m_right, m_bottom;       // relative offsets; the anchors of an absolute box ( its parent's content box ) or a fixed one ( the viewport )
	hm_css_len m_width, m_height;
	hm_css_len m_minWidth, m_maxWidth, m_minHeight, m_maxHeight;
	hm_css_edges m_margin, m_padding;
	double m_dFlexGrow, m_dFlexShrink;
	hm_css_len m_flexBasis;
	HM_CSS_FLEX_WRAP m_eFlexWrap;
	HM_CSS_ALIGN_CONTENT m_eAlignContent;
	hm_css_len m_rowGap, m_columnGap;    // auto = normal = 0; row-gap lies between lines, column-gap between items ( physical names )
	double m_dFontSize;        // logical px
	int m_nFontWeight;         // 400 / 500 / 700
	bool m_bItalic;           // font-style: italic / oblique ( inherited )
	// content ( css, for a ::before / ::after box ): none / normal = no box; a
	// string or a url makes the box ( its text / picture is not drawn: the
	// north-star app's pseudo boxes are bare - the FAB's second stroke )
	hm_wxss_string m_strContent;
	bool m_bContentSet;
	bool m_bContentNone;
	hm_wxss_string m_strFontFamily;    // the css font stack as written, "" = the default face ( hm_css_resolve_font_family )
	double m_dLineHeight;      // logical px, 0 = normal
	hm_css_color m_clrText;
	hm_css_color m_clrBackground;
	// a css mask image over the background colour ( the weui navigation bar's back
	// chevron ): an svg data url, placed like a background picture ( mask-size /
	// position / repeat ); the colour is drawn through the mask, not as a box
	hm_wxss_string m_strMaskImage;
	HM_CSS_BG_SIZE m_eMaskSize;
	hm_css_len m_maskSize[ 2 ];
	hm_css_len m_maskPos[ 2 ];
	HM_CSS_BG_REPEAT m_eMaskRepeat;
	bool HasMask() const { return !m_strMaskImage.empty(); }
	bool m_bTextColorSet;                   // the page's own rules declared color on this element ( not the builtin styles, not inheritance )
	bool m_bBgColorSet;                     // ... background(-color): WeChat's default pressed look gives way to what the author declared
	bool m_bBackground;
	hm_wxss_string m_strBackgroundImage;   // url( ... ) payload, empty = none
	// how the background picture is placed ( the renderer resolves it against the box ):
	// size auto / contain / cover / lengths ( the second defaults to auto = by proportion );
	// position x / y as a percentage of the free room or logical px ( keywords are folded );
	// repeat
	HM_CSS_BG_SIZE m_eBgSize;
	hm_css_len m_bgSize[ 2 ];
	hm_css_len m_bgPos[ 2 ];
	HM_CSS_BG_REPEAT m_eBgRepeat;
	hm_css_len m_radius[ 4];               // border-radius: top-left, top-right, bottom-right, bottom-left ( px, or % of the box )
	hm_css_border m_border;                 // border: the widths fold into the layout's padding, the stroke is drawn over the background
	bool m_bGradient;                       // background(-image) is a linear gradient
	hm_css_gradient m_gradient;
	bool HasRadius() const {
		for ( int i = 0; i < 4; ++i ) {
			if ( m_radius[ i ].IsDefinite() && m_radius[ i ].m_dValue > 0.0 )
				return true;
		}
		return false;
	}
	double m_dOpacity;
	hm_css_transform m_transform;
	HM_CSS_VISIBILITY m_eVisibility;
	bool m_bNoPointerEvents;               // pointer-events: none
	hm_wxss_string m_strBoxShadow;
	hm_wxss_var_map m_mapVars;            // custom properties visible at this node ( own + inherited )

	hm_css_style();
	void Reset();
};

class hm_js_value;

// <image mode> ( WeChat's component table ): how the picture sits in its box.
// scaleToFill stretches; aspectFit / aspectFill keep the ratio ( the long /
// the short side shows whole ); widthFix / heightFix size the box by the
// picture's ratio; the rest show a region of the picture unscaled
enum HM_CSS_IMG_MODE {
	HM_CSS_IMG_SCALE_TO_FILL = 0,
	HM_CSS_IMG_ASPECT_FIT,
	HM_CSS_IMG_ASPECT_FILL,
	HM_CSS_IMG_WIDTH_FIX,
	HM_CSS_IMG_HEIGHT_FIX,
	HM_CSS_IMG_TOP,
	HM_CSS_IMG_BOTTOM,
	HM_CSS_IMG_CENTER,
	HM_CSS_IMG_LEFT,
	HM_CSS_IMG_RIGHT,
	HM_CSS_IMG_TOP_LEFT,
	HM_CSS_IMG_TOP_RIGHT,
	HM_CSS_IMG_BOTTOM_LEFT,
	HM_CSS_IMG_BOTTOM_RIGHT
};
// the mode's name as written ( scaleToFill .. bottom right ); NULL = no such mode
HMLIB_API HM_CSS_IMG_MODE hm_css_img_mode_of( const TCHAR* szMode );

// a stretch of a text in one face. the primary face lacks a character ( an
// emoji ), a fallback face has it: the text is split where the face changes
// and every run is measured and drawn with its own face ( css font fallback,
// as a browser does ); the text's advance is the sum of its runs
struct HMLIB_API hm_css_textrun {
	size_t m_nFrom, m_nLen;       // the run's range in the node's text ( UTF-16 units )
	hm_wxss_string m_strFace;      // the face that has the glyphs
	double m_dX, m_dW;             // logical px: where the run starts from the text's left, and its own advance
	double m_dH;                   // logical px: the run's line height in its face ( a colour emoji is rasterized in this box )
	hm_css_textrun() : m_nFrom( 0 ), m_nLen( 0 ), m_dX( 0.0 ), m_dW( 0.0 ), m_dH( 0.0 ) {}
};

// an event listener written on an element: bind / catch / mut-bind /
// capture-bind / capture-catch. one per event and phase, as WeChat keeps them
// ( hm_wcmp_doc evaluates the name on every bind )
struct HMLIB_API hm_css_handler {
	hm_wxss_string m_strEvent;    // tap ...
	hm_wxss_string m_strHandler;  // the handler's name as bound; empty = nothing to call
	bool m_bCatch;                // catch: the event goes no further than this element
	bool m_bMut;                  // mut-bind: one of them fires per event
	bool m_bCapture;              // the capture phase: outermost first, before the bubbling
	hm_css_handler() : m_bCatch( false ), m_bMut( false ), m_bCapture( false ) {}
};

// one element of the mini-program tree. the wxml parser ( step 2 ) builds
// the structure, hm_wcmp_doc::bind ( step 3 ) evaluates the data bindings
// into it, hm_wxss_compute fills m_style, hm_css_layout fills the results.
class HMLIB_API hm_css_node {
public:
	typedef std::vector< hm_css_node* > container_type;
public:
	hm_css_node();
	~hm_css_node();                       // owns the children and the scope frames
	hm_css_node* AddChild();              // creates, owns and returns
	hm_css_node* Clone() const;           // a wx:for instance: the same markup, unbound
	bool HasClass( const hm_wxss_string& strCls ) const;
	bool IsTextLeaf() const { return m_containerChildren.empty() && !m_strText.empty(); }
	double MaxScrollTop() const { const double d = m_dContentH - m_dViewportH; return d > 0.0 ? d : 0.0; }   // scroll containers
public:
	// inputs
	hm_wxss_string m_strTag;              // view / text / image / input / scroll-view / page ...
	std::map< hm_wxss_string, hm_wxss_string > m_mapAttrs;   // every attribute as written ( "{{...}}" kept ): wx:if / data-* / bind* / hover-class ...
	std::map< hm_wxss_string, hm_wxss_string > m_mapBoundAttrs;   // what the attribute selectors see: a name = its value after the data was bound, present only when written and truthy ( WeChat's dom drops a false binding, measured ); wx:* / events left out
	hm_wxss_string m_strTextTpl;          // text content as written ( "{{...}}" kept )
	bool m_bScrollY;                      // scroll-view scroll-y
	bool m_bHost;                         // a custom component's host: the usage tag itself
	unsigned int m_uScope;                // style scope ( WeChat's styleIsolation ): 0 = the page, n = the component whose markup wrote the node
	bool m_bAcceptShared;                 // shared class styles ( app.wxss, the page's, shared components' ) reach it
	unsigned int m_uHostOf;               // a host node: the scope of the component it hosts
	unsigned int m_uStandIn;              // a host node: the script stand-in its component needs ( HM_WCMP_STANDIN_* )
	bool m_bTransparent;                  // a <block>: no box of its own, its children join the parent's flow
	bool m_bFromSlot;                     // slot content: bound in the PAGE's scope, not the component's
	bool m_bLoopTpl;                      // wx:for: never rendered itself, one clone per item sits before it
	bool m_bLoopIns;                      // such a clone's root: bound with the item / index frame
	HM_WXSS_PSEUDO m_ePseudo;             // a ::before / ::after box the bind hung off its parent ( css ); NONE for every element of the markup
	bool m_bPseudoChild;                  // ... and so: never cloned with a loop, never counted by :nth-child, styled by the pseudo rules only
	std::vector< hm_css_node* > m_containerInstances;   // a template's clones ( the parent's children list owns them )
	hm_css_node* m_pParent;
	container_type m_containerChildren;
	unsigned int m_uId;                   // the element's number in the engine: its keelobj and its surface WMP ( 0 = none )
	// bound ( one bind pass over the data )
	hm_wxss_string m_strText;             // text content ( text nodes, views with raw text )
	std::vector< hm_wxss_string > m_containerCls;
	hm_wxss_string m_strStyle;            // inline style text
	hm_wxss_string m_strSrc;              // image src
	HM_CSS_IMG_MODE m_eImgMode;           // <image mode>: how the picture sits in its box
	double m_dImgW, m_dImgH;              // the picture's own size in px ( 0 = no picture / not loaded ): widthFix and heightFix size the box by it
	hm_wxss_string m_strPlaceholder;      // input placeholder
	hm_wxss_string m_strDataset;          // the data-* attributes evaluated, as JSON ( what an event carries )
	std::vector< hm_css_handler > m_containerHandlers;   // the event listeners, their names bound
	std::vector< hm_css_textrun > m_textruns;         // the text's runs, one face each ( empty: the primary face has every glyph - the one-font path ), rebuilt by every bind
	double m_dTextW;                                 // the text's advance in logical px ( the runs' sum; 0 when it has none )
	bool m_bHidden;                       // wx:if not taken / hidden
	bool m_bDisabled;                     // a control's disabled attribute
	bool m_bNoTap;                        // a disabled button / checkbox / radio / switch: the tap ends on it
	bool m_bNoPaint;                      // css opacity 0 / visibility hidden ( or under such an ancestor ): not painted, the layout kept
	bool m_bNoHit;                        // css visibility hidden / pointer-events none: no tap lands on it ( what is under it gets it )
	double m_dLowerThreshold;             // scroll-view: this close to the bottom "scrolltolower" fires ( WeChat: 50 )
	double m_dUpperThreshold;             // ... to the top "scrolltoupper"
	hm_wxss_string m_strTypedValue;       // an <input>: what the user typed - it wins over the bound value until that value changes
	bool m_bTyped;                        // ... the host brought text ( even empty ): WeChat's input keeps it across re-renders
	hm_wxss_string m_strBoundValue;       // ... the bound value as it was the pass before
	bool m_bPlaceholder;                  // ... it shows its placeholder now
	int m_nMaxLength;                     // ... WeChat: 140 by default, -1 = unlimited
	hm_wxss_string m_strInputType;        // ... L"text" by default
	hm_wxss_string m_strConfirmType;      // ... L"done" by default
	hm_js_value* m_pFrame;                // the frame this node pushes for its SUBTREE: a host's props ( owned )
	hm_js_value* m_pLoopFrame;            // a loop instance's item / index: what its own attributes see ( owned )
	// computed
	hm_css_style m_style;
	// a control's other looks ( hm_wxss_compute_states ): a button's
	// [ pressed, disabled ]; empty for everything else. rebuilt by every
	// bind pass
	std::vector< hm_css_style > m_stateStyles;
	// layout results: logical px, relative to the parent's CONTENT box
	double m_dX, m_dY, m_dW, m_dH;
	double m_dContentW, m_dContentH;      // scroll containers: extent of the laid-out content
	double m_dViewportH;                  // scroll containers: their content box - what is visible of it
	double m_dScrollTop;                  // scroll containers: the runtime scroll position ( logical px, kept over re-renders )
	// adapter mapping: the hm_layout_obj* receiving this node's rect
	// ( hm_layoutdecoder_css ); NULL = no layout object behind the node
	void* m_pUser;
};

// an attribute selector ( css ): [a] = present, [a=v], [a~=v] a whole word of a
// space separated list, [a|=v] v or v-..., [a^=v] / [a$=v] / [a*=v] prefix /
// suffix / substring - asked of the value after the data was bound (
// hm_css_node::m_mapBoundAttrs )
enum HM_WXSS_ATTR_OP { HM_WXSS_ATTR_PRESENT = 0, HM_WXSS_ATTR_EQ, HM_WXSS_ATTR_WORD, HM_WXSS_ATTR_DASH,
                       HM_WXSS_ATTR_PREFIX, HM_WXSS_ATTR_SUFFIX, HM_WXSS_ATTR_SUBSTR };

struct HMLIB_API hm_wxss_attr_sel {
	hm_wxss_string m_strName, m_strValue;
	HM_WXSS_ATTR_OP m_eOp;
	hm_wxss_attr_sel() : m_eOp( HM_WXSS_ATTR_PRESENT ) {}
};

struct HMLIB_API hm_wxss_compound {
	hm_wxss_string m_strTag;                        // empty = any tag
	std::vector< hm_wxss_string > m_containerCls;   // every class must be present
	bool m_bHost;                                  // ":host" - the component's host node
	// the structural pseudo-class: :first-child = nth( a 0, b 1 ), :last-child =
	// the same counted from the end, :nth-child( an+b ) as written. the index is
	// the node's place among its parent's rendered children ( 1 based )
	bool m_bNth, m_bNthLast;
	int m_nNthA, m_nNthB;
	std::vector< hm_wxss_attr_sel > m_containerAttrs;   // every attribute condition must hold
	std::vector< hm_wxss_compound > m_containerNot;     // :not( a, b ): none of them may match ( the specificity of the most specific one )
	bool m_bChild;                                     // "a > this": the part to the left is the parent element itself ( a <block> in between is none )
	HM_WXSS_PSEUDO m_ePseudo;                          // "::after" at the end of the compound: a pseudo box's rule
	hm_wxss_compound() : m_bHost( false ), m_bNth( false ), m_bNthLast( false ), m_nNthA( 0 ), m_nNthB( 0 ), m_bChild( false ), m_ePseudo( HM_WXSS_PSEUDO_NONE ) {}
};

// how far a selector reaches ( WeChat's style isolation, measured in its
// devtools ): tag-name selectors are not subject to it, neither is the
// engine's builtin sheet; a class selector written under `isolated` reaches
// its own component's nodes only; one written by the page, app.wxss or a
// `shared` component reaches every node that accepts shared styles. the
// specificity is the written one - a scope adds nothing
enum HM_WXSS_REACH { HM_WXSS_REACH_ALWAYS = 0, HM_WXSS_REACH_SCOPED, HM_WXSS_REACH_SHARED };

struct HMLIB_API hm_wxss_selector {
	std::vector< hm_wxss_compound > m_containerParts;   // descendant chain, last = the subject
	int m_nSpecificity;
	unsigned int m_uScope;               // the stylesheet's scope: 0 = the page, n = a component ( ":host" = that component's host )
	HM_WXSS_REACH m_eReach;
	hm_wxss_selector() : m_nSpecificity( 0 ), m_uScope( 0 ), m_eReach( HM_WXSS_REACH_ALWAYS ) {}
};

// who wrote a stylesheet: its scope ( 0 = the page, n = a component ),
// whether its class rules are shared, and whether nothing of it is gated (
// the builtin component styles )
struct HMLIB_API hm_wxss_origin {
	unsigned int m_uScope;
	bool m_bShared;
	bool m_bAlways;
	hm_wxss_origin() : m_uScope( 0 ), m_bShared( true ), m_bAlways( false ) {}
	hm_wxss_origin( unsigned int uScope, bool bShared, bool bAlways = false )
	: m_uScope( uScope ), m_bShared( bShared ), m_bAlways( bAlways ) {}
};

struct HMLIB_API hm_wxss_declaration {
	hm_wxss_string m_strName;
	hm_wxss_string m_strValue;
};

struct HMLIB_API hm_wxss_rule {
	std::vector< hm_wxss_selector > m_containerSelectors;   // selector list ( ',' )
	std::vector< hm_wxss_declaration > m_containerDecls;
	int m_nOrder;
	bool m_bBuiltin;        // from the builtin component styles ( never gated ): not the author's word
	hm_wxss_rule() : m_nOrder( 0 ), m_bBuiltin( false ) {}
};

class HMLIB_API hm_wxss_sheet {
public:
	std::vector< hm_wxss_rule > m_containerRules;
	std::vector< std::string > m_containerDiagnostics;
	std::map< hm_wxss_string, hm_wxss_string > m_mapKeyframes;
	int m_nMaxOrder;
	hm_wxss_sheet() : m_nMaxOrder( 0 ) {}
};

// a compound against a node: the whole thing ( a pseudo-element's compound
// matches only its pseudo box, the rest of it the element the box hangs off );
// the element part alone - what the bind asks an element about its pseudo boxes
HMLIB_API bool hm_wxss_compound_matches( const hm_css_node* pNode, const hm_wxss_compound& part, unsigned int uScope );
HMLIB_API bool hm_wxss_element_part_matches( const hm_css_node* pNode, const hm_wxss_compound& part, unsigned int uScope );

// parse a WXSS document ( several files may be appended into one sheet;
// the cascade order is the parse order ). origin says who wrote it, which
// decides how far its class selectors reach ( HM_WXSS_REACH ). unsupported
// constructs are skipped and reported, parsing never fails on them; returns
// false only for an unbalanced block.
bool HMLIB_API hm_wxss_parse( const TCHAR* szText, hm_wxss_sheet& sheet, const hm_wxss_origin& origin = hm_wxss_origin() );

// value parsing context: rpx and vw map through the viewport width ( the first
// member keeps its older name ), vh through the viewport height, var() through
// the custom properties visible at the node,
// env( safe-area-inset-* ) through the four insets ( logical px, 0 = none ).
struct HMLIB_API hm_wxss_ctx {
	double m_dDesignWidth;
	double m_dViewportH;
	double m_dInsetTop;
	double m_dInsetRight;
	double m_dInsetBottom;
	double m_dInsetLeft;
	const hm_wxss_var_map* m_pVars;
	double m_dRpxMin;                  // what an rpx length below 1px becomes: 1, or 0.5 on an iPhone
	double m_dFontPx;                 // the element's own font size: what an em length resolves against ( the cascade sets it )
	double m_dFontPxParent;           // the inherited font size: what an em in font-size itself resolves against ( css )
	hm_wxss_ctx() : m_dDesignWidth( 375.0 ), m_dViewportH( 667.0 ),
		m_dInsetTop( 0.0 ), m_dInsetRight( 0.0 ), m_dInsetBottom( 0.0 ), m_dInsetLeft( 0.0 ), m_pVars( NULL ),
		m_dRpxMin( 1.0 ), m_dFontPx( 16.0 ), m_dFontPxParent( 16.0 ) {}
	// WeChat's rpx conversion ( measured in its devtools ): whole px, rounded
	// down, term by term - also inside calc(); a non-zero length that rounds
	// to nothing becomes m_dRpxMin, 0rpx stays 0, the sign is kept
	double Rpx( double dblValue ) const {
		double d = dblValue < 0.0 ? -dblValue : dblValue;
		d = floor( d * m_dDesignWidth / 750.0 + 1e-4 );
		if ( d == 0.0 )
			d = ( dblValue == 0.0 ) ? 0.0 : m_dRpxMin;
		return dblValue < 0.0 ? -d : d;
	}
};

// cascade + inheritance over the tree. dblDesignWidth maps rpx, dblViewportH
// maps vh ( both logical px ); the ctx overload also carries the safe-area
// insets env() reads.
bool HMLIB_API hm_wxss_compute( const hm_wxss_sheet& sheet, hm_css_node* pRoot,
                                double dblDesignWidth, double dblViewportH );
bool HMLIB_API hm_wxss_compute( const hm_wxss_sheet& sheet, hm_css_node* pRoot, const hm_wxss_ctx& ctx );

// one node's style again with one more class ( a button's pressed look =
// its hover-class, the disabled look ): the same cascade, inherited from
// the node's parent; the tree itself is left untouched
bool HMLIB_API hm_wxss_compute_with( const hm_wxss_sheet& sheet, hm_css_node* pNode,
                                     const hm_wxss_string& strExtraClass,
                                     double dblDesignWidth, double dblViewportH, hm_css_style& styleOut );
bool HMLIB_API hm_wxss_compute_with( const hm_wxss_sheet& sheet, hm_css_node* pNode,
                                     const hm_wxss_string& strExtraClass, const hm_wxss_ctx& ctx, hm_css_style& styleOut );

// the other looks of the controls in the tree, by WeChat's rules: a button's
// pressed look = its style with the hover-class ( default "button-hover";
// nobody styled it -> the base library's darkening ), its disabled look =
// its style with HM_WXSS_BTN_DISABLED_CLS. the resource loaders book what
// these use, the wmp loader only references them.
bool HMLIB_API hm_wxss_compute_states( const hm_wxss_sheet& sheet, hm_css_node* pRoot,
                                       double dblDesignWidth, double dblViewportH );
bool HMLIB_API hm_wxss_compute_states( const hm_wxss_sheet& sheet, hm_css_node* pRoot, const hm_wxss_ctx& ctx );

// helpers shared with the wxml loader ( inline styles )
bool HMLIB_API hm_wxss_parse_len( const hm_wxss_string& strValue, const hm_wxss_ctx& ctx, hm_css_len& len );
// pAlpha: the colour's transparency ( 255 = opaque ) when the value names one - rgba( .., a ),
// an 8- or 4-digit hex, transparent -; NULL = the rgb only
bool HMLIB_API hm_wxss_parse_color( const hm_wxss_string& strValue, COLORREF& clr, unsigned char* pAlpha = NULL );
// one "name: value" pair applied onto a style ( unknown names are reported )
bool HMLIB_API hm_wxss_apply_declaration( const hm_wxss_string& strName, const hm_wxss_string& strValue,
                                           const hm_wxss_ctx& ctx, hm_css_style& style,
                                           std::vector< std::string>* pDiagnostics );
#endif //__HM_WXSS_H__
