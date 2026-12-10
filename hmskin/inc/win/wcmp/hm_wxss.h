#ifndef __HM_WXSS_H__
#define __HM_WXSS_H__
#include <windows.h>
#include <string>
#include <vector>
#include <map>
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
typedef std::map< hm_wxss_string, hm_wxss_string > hm_wxss_var_map;

enum HM_CSS_UNIT { HM_CSS_UNIT_AUTO = 0, HM_CSS_UNIT_PX, HM_CSS_UNIT_PERCENT };

struct HMLIB_API hm_css_len {
	double m_dValue;      // px, or 0..100 for percent
	HM_CSS_UNIT m_eUnit;
	hm_css_len() : m_dValue( 0.0 ), m_eUnit( HM_CSS_UNIT_AUTO ) {}
	static hm_css_len Px( double dV ) { hm_css_len l; l.m_dValue = dV; l.m_eUnit = HM_CSS_UNIT_PX; return l; }
	static hm_css_len Pct( double dV ) { hm_css_len l; l.m_dValue = dV; l.m_eUnit = HM_CSS_UNIT_PERCENT; return l; }
	static hm_css_len Auto() { return hm_css_len(); }
	bool IsAuto() const { return m_eUnit == HM_CSS_UNIT_AUTO; }
	bool IsDefinite() const { return m_eUnit != HM_CSS_UNIT_AUTO; }
	bool IsPx() const { return m_eUnit == HM_CSS_UNIT_PX; }
	bool IsPercent() const { return m_eUnit == HM_CSS_UNIT_PERCENT; }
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
enum HM_CSS_POSITION { HM_CSS_POSITION_STATIC = 0, HM_CSS_POSITION_RELATIVE, HM_CSS_POSITION_ABSOLUTE };
enum HM_CSS_BOX_SIZING { HM_CSS_CONTENT_BOX = 0, HM_CSS_BORDER_BOX };
enum HM_CSS_OVERFLOW { HM_CSS_OVERFLOW_VISIBLE = 0, HM_CSS_OVERFLOW_HIDDEN, HM_CSS_OVERFLOW_SCROLL };
enum HM_CSS_WHITE_SPACE { HM_CSS_WHITE_SPACE_NORMAL = 0, HM_CSS_WHITE_SPACE_NOWRAP };
enum HM_CSS_TEXT_ALIGN { HM_CSS_TEXT_ALIGN_LEFT = 0, HM_CSS_TEXT_ALIGN_CENTER, HM_CSS_TEXT_ALIGN_RIGHT };

// computed style. text properties inherit; everything else resets to the
// defaults below. visual-only values ( radius / shadow / opacity ) are kept
// for the renderer of step 2, the layout engine ignores them.
struct HMLIB_API hm_css_style {
	HM_CSS_DISPLAY m_eDisplay;
	HM_CSS_FLEX_DIR m_eFlexDirection;
	HM_CSS_JUSTIFY m_eJustifyContent;
	HM_CSS_ALIGN m_eAlignItems;
	HM_CSS_POSITION m_ePosition;
	HM_CSS_BOX_SIZING m_eBoxSizing;
	HM_CSS_OVERFLOW m_eOverflowX, m_eOverflowY;
	HM_CSS_WHITE_SPACE m_eWhiteSpace;
	HM_CSS_TEXT_ALIGN m_eTextAlign;
	bool m_bTextEllipsis;
	hm_css_len m_left, m_top, m_right, m_bottom;       // relative offsets / absolute anchors
	hm_css_len m_width, m_height;
	hm_css_len m_minWidth, m_maxWidth, m_minHeight, m_maxHeight;
	hm_css_edges m_margin, m_padding;
	double m_dFlexGrow, m_dFlexShrink;
	hm_css_len m_flexBasis;
	double m_dFontSize;        // logical px
	int m_nFontWeight;         // 400 / 500 / 700
	hm_wxss_string m_strFontFamily;    // the css font stack as written, "" = the default face ( hm_css_resolve_font_family )
	double m_dLineHeight;      // logical px, 0 = normal
	COLORREF m_clrText;
	COLORREF m_clrBackground;
	bool m_bBackground;
	hm_wxss_string m_strBackgroundImage;   // url( ... ) payload, empty = none
	double m_dBorderRadius;
	double m_dOpacity;
	hm_wxss_string m_strBoxShadow;
	hm_wxss_var_map m_mapVars;            // custom properties visible at this node ( own + inherited )

	hm_css_style();
	void Reset();
};

// one element of the mini-program tree. the wxml loader ( step 2 ) fills the
// inputs, hm_wxss_compute fills m_style, hm_css_layout fills the results.
class HMLIB_API hm_css_node {
public:
	typedef std::vector< hm_css_node* > container_type;
public:
	hm_css_node();
	~hm_css_node();                       // owns the children
	hm_css_node* AddChild();              // creates, owns and returns
	bool HasClass( const hm_wxss_string& strCls ) const;
	bool IsTextLeaf() const { return m_containerChildren.empty() && !m_strText.empty(); }
public:
	// inputs
	hm_wxss_string m_strTag;              // view / text / image / input / scroll-view / page ...
	std::vector< hm_wxss_string > m_containerCls;
	hm_wxss_string m_strStyle;            // inline style text
	hm_wxss_string m_strText;             // text content ( text nodes, views with raw text )
	hm_wxss_string m_strSrc;              // image src
	std::map< hm_wxss_string, hm_wxss_string > m_mapAttrs;   // every attribute as written ( bindings unresolved ): id / data-* / bind* / hover-class ...
	bool m_bScrollY;                      // scroll-view scroll-y
	bool m_bHost;                         // a custom component's host: the usage tag itself
	hm_css_node* m_pParent;
	container_type m_containerChildren;
	// computed
	hm_css_style m_style;
	// a control's other looks ( hm_wxss_compute_states ): a button's
	// [ pressed, disabled ]; empty for everything else
	std::vector< hm_css_style > m_stateStyles;
	// layout results: logical px, relative to the parent's CONTENT box
	double m_dX, m_dY, m_dW, m_dH;
	double m_dContentW, m_dContentH;      // scroll containers: extent of the laid-out content
	// adapter mapping: the hm_layout_obj* receiving this node's rect
	// ( hm_layoutdecoder_css ); NULL = no layout object behind the node
	void* m_pUser;
};

struct HMLIB_API hm_wxss_compound {
	hm_wxss_string m_strTag;                        // empty = any tag
	std::vector< hm_wxss_string > m_containerCls;   // every class must be present
	bool m_bHost;                                  // ":host" - the component's host node
	hm_wxss_compound() : m_bHost( false ) {}
};

struct HMLIB_API hm_wxss_selector {
	std::vector< hm_wxss_compound > m_containerParts;   // descendant chain, last = the subject
	int m_nSpecificity;
};

struct HMLIB_API hm_wxss_declaration {
	hm_wxss_string m_strName;
	hm_wxss_string m_strValue;
};

struct HMLIB_API hm_wxss_rule {
	std::vector< hm_wxss_selector > m_containerSelectors;   // selector list ( ',' )
	std::vector< hm_wxss_declaration > m_containerDecls;
	int m_nOrder;
};

class HMLIB_API hm_wxss_sheet {
public:
	std::vector< hm_wxss_rule > m_containerRules;
	std::vector< std::string > m_containerDiagnostics;
	std::map< hm_wxss_string, hm_wxss_string > m_mapKeyframes;
	int m_nMaxOrder;
	hm_wxss_sheet() : m_nMaxOrder( 0 ) {}
};

// parse a WXSS document ( several files may be appended into one sheet ).
// unsupported constructs are skipped and reported, parsing never fails on
// them; returns false only for an unbalanced block.
bool HMLIB_API hm_wxss_parse( const TCHAR* szText, hm_wxss_sheet& sheet );

// cascade + inheritance over the tree. dblDesignWidth maps rpx, dblViewportH
// maps vh ( both logical px ).
bool HMLIB_API hm_wxss_compute( const hm_wxss_sheet& sheet, hm_css_node* pRoot,
                                double dblDesignWidth, double dblViewportH );

// one node's style again with one more class ( a button's pressed look =
// its hover-class, the disabled look ): the same cascade, inherited from
// the node's parent; the tree itself is left untouched
bool HMLIB_API hm_wxss_compute_with( const hm_wxss_sheet& sheet, hm_css_node* pNode,
                                     const hm_wxss_string& strExtraClass,
                                     double dblDesignWidth, double dblViewportH, hm_css_style& styleOut );

// the other looks of the controls in the tree, by WeChat's rules: a button's
// pressed look = its style with the hover-class ( default "button-hover";
// nobody styled it -> the base library's darkening ), its disabled look =
// the style with HM_WXSS_BTN_DISABLED_CLS. the resource loaders book what
// these use, the wmp loader only references them.
bool HMLIB_API hm_wxss_compute_states( const hm_wxss_sheet& sheet, hm_css_node* pRoot,
                                       double dblDesignWidth, double dblViewportH );

// value parsing context: rpx maps through the design width, vh through the
// viewport height, var() through the custom properties visible at the node.
struct HMLIB_API hm_wxss_ctx {
	double m_dDesignWidth;
	double m_dViewportH;
	const hm_wxss_var_map* m_pVars;
	hm_wxss_ctx() : m_dDesignWidth( 375.0 ), m_dViewportH( 667.0 ), m_pVars( NULL ) {}
};

// helpers shared with the wxml loader ( inline styles )
bool HMLIB_API hm_wxss_parse_len( const hm_wxss_string& strValue, const hm_wxss_ctx& ctx, hm_css_len& len );
bool HMLIB_API hm_wxss_parse_color( const hm_wxss_string& strValue, COLORREF& clr );
// one "name: value" pair applied onto a style ( unknown names are reported )
bool HMLIB_API hm_wxss_apply_declaration( const hm_wxss_string& strName, const hm_wxss_string& strValue,
                                           const hm_wxss_ctx& ctx, hm_css_style& style,
                                           std::vector< std::string>* pDiagnostics );
#endif //__HM_WXSS_H__
