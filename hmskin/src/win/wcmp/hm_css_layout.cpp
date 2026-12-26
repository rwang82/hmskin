#include "stdafx.h"
#include "win\wcmp\hm_css_layout.h"
#include "hmskin.h"   // hm_layout_scale: texts are measured with the font the engine draws with
#include "win\resource_system\hm_rs_rawres_base.h"
#include <gdiplus.h>
#include <math.h>
#include <map>
#include <vector>
#include <algorithm>

// sizes are doubles in logical px. a node's size always means its BORDER box
// ( there are no borders yet, so border box = padding box ); the content box
// is the border box minus the padding. margins live outside and are handled
// by the parent. a definite length resolves against the available size of the
// axis it belongs to; "indefinite" ( -1 ) means the parent has not committed
// to a size on that axis ( auto-height containers, scroll containers ).

static const double kBig = 1.0e9;

struct _Size {
	double m_dW, m_dH;
	_Size() : m_dW( 0.0 ), m_dH( 0.0 ) {}
	_Size( double w, double h ) : m_dW( w ), m_dH( h ) {}
};

// main axis: only display:flex reads flex-direction; a block container
// stacks its children vertically ( the column rules with stretch )
static bool _IsRow( const hm_css_style& s ) {
	if ( s.m_eDisplay != HM_CSS_DISPLAY_FLEX )
		return false;
	return s.m_eFlexDirection == HM_CSS_FLEX_ROW || s.m_eFlexDirection == HM_CSS_FLEX_ROW_REVERSE;
}

static bool _IsReversed( const hm_css_style& s ) {
	return s.m_eFlexDirection == HM_CSS_FLEX_ROW_REVERSE || s.m_eFlexDirection == HM_CSS_FLEX_COLUMN_REVERSE;
}

static bool _IsScrollContainer( const hm_css_node* pNode ) {
	return pNode->m_bScrollY;
}

// out of the tree entirely: display none, or hidden by the data ( wx:if not
// taken, hidden )
static bool _IsNone( const hm_css_node* pNode ) {
	return pNode->m_bHidden || pNode->m_style.m_eDisplay == HM_CSS_DISPLAY_NONE;
}

static bool _InFlow( const hm_css_node* pNode ) {
	return !_IsNone( pNode ) && pNode->m_style.m_ePosition != HM_CSS_POSITION_ABSOLUTE
	       && pNode->m_style.m_ePosition != HM_CSS_POSITION_FIXED;
}

// the boxes of one element's flex line: a <block> has no box, its children
// stand in for it ( recursively )
static void _FlowKids( const hm_css_node* pNode, std::vector< hm_css_node* >& kids ) {
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
		hm_css_node* pKid = pNode->m_containerChildren[ i ];
		if ( _IsNone( pKid ) )
			continue;
		if ( pKid->m_bTransparent )
			_FlowKids( pKid, kids );
		else
			kids.push_back( pKid );
	}
}

static bool _ClipsMain( const hm_css_style& s, bool bRow ) {
	HM_CSS_OVERFLOW e = bRow ? s.m_eOverflowX : s.m_eOverflowY;
	return e != HM_CSS_OVERFLOW_VISIBLE;
}

// hm_css_len -> px against dblBase ( -1 = indefinite base ), -1 when it stays auto
static double _Resolve( const hm_css_len& len, double dblBase ) {
	if ( len.m_eUnit == HM_CSS_UNIT_PX )
		return len.m_dValue;
	if ( len.m_eUnit == HM_CSS_UNIT_PERCENT )
		return dblBase >= 0.0 ? dblBase * len.m_dValue / 100.0 : -1.0;
	return -1.0;
}

static double _Max( double a, double b ) {
	return a > b ? a : b;
}

static double _Clamp( double v, double lo, double hi ) {
	return v < lo ? lo : ( v > hi ? hi : v );
}

static double _LineHeight( const hm_css_style& s, const hm_css_layout_ctx& ctx ) {
	if ( s.m_dLineHeight > 0.0 )
		return s.m_dLineHeight;
	if ( s.m_dLineHeight < 0.0 )
		return -s.m_dLineHeight * s.m_dFontSize;
	return ctx.m_dDefaultLineHeightFactor * s.m_dFontSize;
}

// the inset from the border edge to the content edge: the padding plus the
// css border's width ( the content box lies inside both, measured in the
// devtools: a 1rpx border on a padded card takes a pixel each side )
static void _Padding( const hm_css_style& s, double dblRefW, double& l, double& t, double& r, double& b ) {
	double base = dblRefW >= 0.0 ? dblRefW : 0.0;
	l = _Max( 0.0, _Resolve( s.m_padding.m_left, base ) ) + s.m_border.Width( 3, base );
	t = _Max( 0.0, _Resolve( s.m_padding.m_top, base ) ) + s.m_border.Width( 0, base );
	r = _Max( 0.0, _Resolve( s.m_padding.m_right, base ) ) + s.m_border.Width( 1, base );
	b = _Max( 0.0, _Resolve( s.m_padding.m_bottom, base ) ) + s.m_border.Width( 2, base );
}

// margins along main ( start / end ) and cross ( start / end )
static void _Margins( const hm_css_style& s, double dblRefW, bool bRow,
                      double& mS, double& mE, double& cS, double& cE ) {
	double base = dblRefW >= 0.0 ? dblRefW : 0.0;
	double ml = _Resolve( s.m_margin.m_left, base ), mt = _Resolve( s.m_margin.m_top, base );
	double mr = _Resolve( s.m_margin.m_right, base ), mb = _Resolve( s.m_margin.m_bottom, base );
	if ( ml < 0 && s.m_margin.m_left.IsAuto() ) ml = 0.0;
	if ( mt < 0 && s.m_margin.m_top.IsAuto() ) mt = 0.0;
	if ( mr < 0 && s.m_margin.m_right.IsAuto() ) mr = 0.0;
	if ( mb < 0 && s.m_margin.m_bottom.IsAuto() ) mb = 0.0;
	if ( bRow ) {
		mS = ml; mE = mr; cS = mt; cE = mb;
	} else {
		mS = mt; mE = mb; cS = ml; cE = mr;
	}
}

// definite border-box width / height ( -1 = auto )
static double _DefW( const hm_css_style& s, double dblAvailW, double PL, double PR ) {
	double w = _Resolve( s.m_width, dblAvailW );
	if ( w < 0.0 )
		return -1.0;
	if ( s.m_eBoxSizing == HM_CSS_CONTENT_BOX )
		w += PL + PR;
	return _Max( 0.0, w );
}

static double _DefH( const hm_css_style& s, double dblAvailH, double PT, double PB ) {
	double h = _Resolve( s.m_height, dblAvailH );
	if ( h < 0.0 )
		return -1.0;
	if ( s.m_eBoxSizing == HM_CSS_CONTENT_BOX )
		h += PT + PB;
	return _Max( 0.0, h );
}

// content width / height a child may use inside this node's content box
static bool _IsLeaf( const hm_css_node* pNode ) {
	return pNode->m_containerChildren.empty();
}

static hm_css_text_size _MeasureText( const hm_css_node* pNode, const hm_css_layout_ctx& ctx, double dblMaxW ) {
	if ( ctx.m_pMetrics )
		return ctx.m_pMetrics->Measure( pNode->m_strText.c_str(), pNode->m_style.m_dFontSize,
		                                 pNode->m_style.m_nFontWeight, dblMaxW,
		                                 hm_css_resolve_font_family( pNode->m_style.m_strFontFamily ) );
	hm_css_text_size empty = { 0.0, 0.0 };   // no metrics ( the pure tests ): nothing measured
	return empty;
}

static double _ChildBase( const hm_css_node* pChild, const hm_css_layout_ctx& ctx, bool bRow,
                          double dblMainAvail, double dblInnerW, double dblInnerH );
static double _ChildCrossHyp( const hm_css_node* pChild, const hm_css_layout_ctx& ctx, bool bRow,
                              double dblCrossAvail, double dblMain, double dblInnerW, double dblInnerH );

// intrinsic ( content-based ) BORDER-box size of a node given the available
// outer space on each axis ( -1 = indefinite ). definite style sizes win - except
// the main-axis one under bIgnoreMain ( bMainRow: which axis is main ): the content
// size css takes for a flex item's automatic minimum
static _Size _Intrinsic( const hm_css_node* pNode, const hm_css_layout_ctx& ctx, double dblAvailW, double dblAvailH,
                         bool bIgnoreMain = false, bool bMainRow = false ) {
	const hm_css_style& s = pNode->m_style;
	if ( _IsNone( pNode ) )
		return _Size( 0.0, 0.0 );
	double PL, PT, PR, PB;
	_Padding( s, dblAvailW, PL, PT, PR, PB );
	double defW = ( bIgnoreMain && bMainRow ) ? -1.0 : _DefW( s, dblAvailW, PL, PR );
	double defH = ( bIgnoreMain && !bMainRow ) ? -1.0 : _DefH( s, dblAvailH, PT, PB );
	double innerW = defW >= 0.0 ? defW - PL - PR : ( dblAvailW >= 0.0 ? dblAvailW - PL - PR : -1.0 );
	double innerH = defH >= 0.0 ? defH - PT - PB : -1.0;
	if ( pNode->IsTextLeaf() ) {
		// the available width caps the text; an auto width is the text width
		double dMax = innerW >= 0.0 ? innerW : -1.0;
		hm_css_text_size ts = _MeasureText( pNode, ctx, dMax );
		double cw = defW >= 0.0 ? _Max( 0.0, innerW ) : ts.m_dW;
		double ch = defH >= 0.0 ? _Max( 0.0, innerH ) : _LineHeight( s, ctx );
		return _Size( cw + PL + PR, ch + PT + PB );
	}
	if ( _IsLeaf( pNode ) ) {
		// image / input / empty view without children: definite sizes or the
		// component defaults, otherwise no content ( padding only )
		double cw = defW >= 0.0 ? _Max( 0.0, defW - PL - PR ) : 0.0;
		double ch = defH >= 0.0 ? _Max( 0.0, defH - PT - PB ) : 0.0;
		// <image> widthFix / heightFix: the edge the author left open is the
		// other edge by the picture's ratio; a picture that never loads leaves
		// the component's default there ( measured in the devtools: 100 x 240 )
		if ( pNode->m_strTag == _T( "image" ) ) {
			const bool bKnown = ( pNode->m_dImgW > 0.0 && pNode->m_dImgH > 0.0 );
			if ( defH < 0.0 && pNode->m_eImgMode == HM_CSS_IMG_WIDTH_FIX && defW >= 0.0 )
				ch = bKnown ? cw * pNode->m_dImgH / pNode->m_dImgW : 240.0;
			else if ( defW < 0.0 && pNode->m_eImgMode == HM_CSS_IMG_HEIGHT_FIX && defH >= 0.0 )
				cw = bKnown ? ch * pNode->m_dImgW / pNode->m_dImgH : 320.0;
		}
		return _Size( cw + PL + PR, ch + PT + PB );
	}
	bool bRow = _IsRow( s );
	bool bScroll = _IsScrollContainer( pNode );
	double mainAvail = bRow ? innerW : ( bScroll ? -1.0 : innerH );
	double mainSum = 0.0;
	double crossMax = 0.0;
	std::vector< hm_css_node* > kids;
	_FlowKids( pNode, kids );
	for ( size_t i = 0; i < kids.size(); ++i ) {
		const hm_css_node* pChild = kids[ i ];
		if ( !_InFlow( pChild ) )
			continue;
		double base = _ChildBase( pChild, ctx, bRow, mainAvail, innerW, innerH );
		double mS, mE, cS, cE;
		_Margins( pChild->m_style, innerW, bRow, mS, mE, cS, cE );
		mainSum += base + mS + mE;
		double cross = _ChildCrossHyp( pChild, ctx, bRow, bRow ? innerH : innerW, base, innerW, innerH );
		crossMax = _Max( crossMax, cross + cS + cE );
	}
	// an auto size is the content size ( innerW / innerH are only the space
	// the children may use ); definite sizes win
	double cw = defW >= 0.0 ? _Max( 0.0, innerW ) : ( bRow ? mainSum : crossMax );
	double ch = defH >= 0.0 ? _Max( 0.0, innerH ) : ( bRow ? crossMax : mainSum );
	if ( bScroll )
		ch = defH >= 0.0 ? innerH : mainSum;
	return _Size( cw + PL + PR, ch + PT + PB );
}

// a child's specified main size ( border box ): its flex-basis, else its
// size property. -1 = neither is definite
static double _ChildSpecified( const hm_css_node* pChild, bool bRow, double dblMainAvail, double dblInnerW, double dblInnerH ) {
	const hm_css_style& s = pChild->m_style;
	double v = -1.0;
	if ( s.m_flexBasis.IsDefinite() ) {
		v = _Resolve( s.m_flexBasis, dblMainAvail );
		if ( v >= 0.0 && s.m_eBoxSizing == HM_CSS_CONTENT_BOX && s.m_flexBasis.m_eUnit != HM_CSS_UNIT_PERCENT ) {
			// an explicit px basis is a content size; percent bases are of the container
			double PL, PT, PR, PB;
			_Padding( s, dblInnerW, PL, PT, PR, PB );
			v += ( bRow ? PL + PR : PT + PB );
		}
	}
	if ( v < 0.0 ) {
		// the main size property
		hm_css_len mainLen = bRow ? s.m_width : s.m_height;
		if ( mainLen.IsDefinite() ) {
			double base = bRow ? dblInnerW : dblInnerH;
			v = _Resolve( mainLen, base );
			if ( v >= 0.0 && s.m_eBoxSizing == HM_CSS_CONTENT_BOX ) {
				double PL, PT, PR, PB;
				_Padding( s, dblInnerW, PL, PT, PR, PB );
				v += ( bRow ? PL + PR : PT + PB );
			}
		}
	}
	if ( v >= 0.0 ) {
		// css: the content width cannot go below 0 - a box is never smaller
		// than its own padding ( e.g. width: 0 with padding-left: 16px is 16px )
		double PL, PT, PR, PB;
		_Padding( s, dblInnerW, PL, PT, PR, PB );
		v = _Max( v, bRow ? PL + PR : PT + PB );
	}
	return v;
}

// flex base size ( border box, main axis ) of a child: the specified size, else its content
static double _ChildBase( const hm_css_node* pChild, const hm_css_layout_ctx& ctx, bool bRow,
                          double dblMainAvail, double dblInnerW, double dblInnerH ) {
	double v = _ChildSpecified( pChild, bRow, dblMainAvail, dblInnerW, dblInnerH );
	if ( v < 0.0 ) {
		_Size sz = _Intrinsic( pChild, ctx, dblInnerW, bRow ? dblInnerH : -1.0 );
		v = bRow ? sz.m_dW : sz.m_dH;
	}
	return _Max( 0.0, v );
}

// hypothetical cross size ( border box ) of a child whose main size is dblMain
static double _ChildCrossHyp( const hm_css_node* pChild, const hm_css_layout_ctx& ctx, bool bRow,
                              double dblCrossAvail, double dblMain, double dblInnerW, double dblInnerH ) {
	const hm_css_style& s = pChild->m_style;
	hm_css_len crossLen = bRow ? s.m_height : s.m_width;
	if ( crossLen.IsDefinite() ) {
		double base = bRow ? dblCrossAvail : dblInnerW;
		double v = _Resolve( crossLen, base );
		if ( v >= 0.0 ) {
			if ( s.m_eBoxSizing == HM_CSS_CONTENT_BOX ) {
				double PL, PT, PR, PB;
				_Padding( s, dblInnerW, PL, PT, PR, PB );
				v += ( bRow ? PT + PB : PL + PR );
			}
			// and never smaller than its own padding ( css )
			double PL2, PT2, PR2, PB2;
			_Padding( s, dblInnerW, PL2, PT2, PR2, PB2 );
			return _Max( v, bRow ? PT2 + PB2 : PL2 + PR2 );
		}
	}
	_Size sz = _Intrinsic( pChild, ctx, bRow ? dblMain : dblInnerW, bRow ? dblCrossAvail : -1.0 );
	return bRow ? sz.m_dH : sz.m_dW;
}

static bool _CrossDefinite( const hm_css_node* pChild, bool bRow ) {
	if ( ( bRow ? pChild->m_style.m_height : pChild->m_style.m_width ).IsDefinite() )
		return true;
	// an image whose open edge comes from its picture's ratio ( widthFix in a
	// row ) has a definite cross size: stretch leaves it alone ( measured )
	if ( pChild->m_strTag == _T( "image" ) && pChild->m_dImgW > 0.0 && pChild->m_dImgH > 0.0 )
		return bRow ? pChild->m_eImgMode == HM_CSS_IMG_WIDTH_FIX : pChild->m_eImgMode == HM_CSS_IMG_HEIGHT_FIX;
	return false;
}

// distance from the node's border-box top to its first text baseline
static double _Baseline( const hm_css_node* pNode, const hm_css_layout_ctx& ctx ) {
	const hm_css_style& s = pNode->m_style;
	double PL, PT, PR, PB;
	_Padding( s, -1.0, PL, PT, PR, PB );
	if ( pNode->IsTextLeaf() )
		return PT + ( _LineHeight( s, ctx ) - s.m_dFontSize ) * 0.5 + s.m_dFontSize * 0.8;
	std::vector< hm_css_node* > kids;
	_FlowKids( pNode, kids );
	for ( size_t i = 0; i < kids.size(); ++i ) {
		const hm_css_node* pChild = kids[ i ];
		if ( !_InFlow( pChild ) )
			continue;
		double mS, mE, cS, cE;
		_Margins( pChild->m_style, -1.0, _IsRow( s ), mS, mE, cS, cE );
		if ( _IsRow( s ) ) {
			// cross axis is vertical: the first child sits at its margin unless centered
			return PT + cS + _Baseline( pChild, ctx );
		}
		return PT + cS + _Baseline( pChild, ctx );
	}
	return pNode->m_dH;
}

struct _Item {
	hm_css_node* m_pNode;
	double m_dBase, m_dMin, m_dMax, m_dMain;
	double m_dCrossHyp, m_dCross;
	bool m_bCrossDef;
	double m_dMS, m_dME, m_dCS, m_dCE;
	double m_dPosMain, m_dPosCross;
	_Item() : m_pNode( NULL ), m_dBase( 0.0 ), m_dMin( 0.0 ), m_dMax( kBig ), m_dMain( 0.0 ),
	          m_dCrossHyp( 0.0 ), m_dCross( 0.0 ), m_bCrossDef( false ),
	          m_dMS( 0.0 ), m_dME( 0.0 ), m_dCS( 0.0 ), m_dCE( 0.0 ), m_dPosMain( 0.0 ), m_dPosCross( 0.0 ) {}
};

// lays pNode out with a definite border-box size; children get their rects
// relative to pNode's content box
static void _Layout( hm_css_node* pNode, double dblW, double dblH, const hm_css_layout_ctx& ctx );

// an out-of-flow box against its containing block ( an absolute one: the
// parent's content box; a fixed one: the viewport ): sized by its own rules,
// anchored to the block's edges. a fixed box with both edges named and an
// auto size fills what the edges leave ( css ); its position is in VIEWPORT
// coordinates - hm_layoutdecoder_css writes it as it is
static void _LayoutPositioned( hm_css_node* pChild, const hm_css_layout_ctx& ctx,
                               double dblCBW, double dblCBH, bool bFixed ) {
	const hm_css_style& s = pChild->m_style;
	_Size sz = _Intrinsic( pChild, ctx, dblCBW, dblCBH );
	double w = sz.m_dW, h = sz.m_dH;
	double dX = _Resolve( s.m_left, dblCBW ), dY = _Resolve( s.m_top, dblCBH );
	const double dR = _Resolve( s.m_right, dblCBW ), dB = _Resolve( s.m_bottom, dblCBH );
	if ( bFixed ) {
		if ( !s.m_width.IsDefinite() && dX >= 0.0 && dR >= 0.0 )
			w = _Max( 0.0, dblCBW - dX - dR );
		if ( !s.m_height.IsDefinite() && dY >= 0.0 && dB >= 0.0 )
			h = _Max( 0.0, dblCBH - dY - dB );
	}
	if ( dX < 0.0 && dR >= 0.0 )
		dX = dblCBW - w - dR;
	if ( dY < 0.0 && dB >= 0.0 )
		dY = dblCBH - h - dB;
	pChild->m_dX = dX < 0.0 ? 0.0 : dX;
	pChild->m_dY = dY < 0.0 ? 0.0 : dY;
	_Layout( pChild, w, h, ctx );
}

static void _Layout( hm_css_node* pNode, double dblW, double dblH, const hm_css_layout_ctx& ctx ) {
	const hm_css_style& s = pNode->m_style;
	pNode->m_dW = dblW;
	pNode->m_dH = dblH;
	double PL, PT, PR, PB;
	_Padding( s, dblW, PL, PT, PR, PB );
	double cw = _Max( 0.0, dblW - PL - PR );
	double ch = _Max( 0.0, dblH - PT - PB );
	pNode->m_dContentW = cw;
	pNode->m_dContentH = ch;
	if ( _IsScrollContainer( pNode ) )
		pNode->m_dViewportH = ch;   // what is visible of a scroll container ( m_dContentH becomes the extent below )
	if ( _IsLeaf( pNode ) )
		return;

	bool bRow = _IsRow( s );
	bool bScroll = _IsScrollContainer( pNode );
	double mainSize = bRow ? cw : ( bScroll ? -1.0 : ch );
	std::vector< hm_css_node* > kids;
	_FlowKids( pNode, kids );
	std::vector< _Item > items;
	for ( size_t i = 0; i < kids.size(); ++i ) {
		hm_css_node* pChild = kids[ i ];
		if ( !_InFlow( pChild ) )
			continue;
		_Item it;
		it.m_pNode = pChild;
		it.m_dBase = _ChildBase( pChild, ctx, bRow, mainSize, cw, ch );
		// automatic minimum: a clipping item may shrink to 0; one with a
		// definite size is not pushed past it by its content ( the content
		// size, at most that size ); otherwise its content size. in a flex
		// container that content size is the css one - an item's own main size
		// does not count ( measured: a tab bar's 27px icons and its 48px button
		// squeeze into their 50px items ); an image / input keeps its size ( its
		// content is the host's ). a block container's children never shrink:
		// there the specified size is the minimum, as before
		double dMin = 0.0;
		if ( !_ClipsMain( pChild->m_style, bRow ) ) {
			const bool bFlex = ( s.m_eDisplay == HM_CSS_DISPLAY_FLEX );
			const bool bOwnSize = ( pChild->m_strTag == _T( "image" ) || pChild->m_strTag == _T( "input" ) || pChild->m_strTag == _T( "textarea" ) );
			if ( bFlex && !bOwnSize )
				dMin = bRow ? _Intrinsic( pChild, ctx, cw, -1.0, true, true ).m_dW : _Intrinsic( pChild, ctx, cw, -1.0, true, false ).m_dH;
			else
				dMin = bRow ? _Intrinsic( pChild, ctx, cw, -1.0 ).m_dW : _Intrinsic( pChild, ctx, cw, -1.0 ).m_dH;
			const double dblSpecified = _ChildSpecified( pChild, bRow, mainSize, cw, ch );
			if ( dblSpecified >= 0.0 && dblSpecified < dMin )
				dMin = dblSpecified;
		}
		hm_css_len minLen = bRow ? pChild->m_style.m_minWidth : pChild->m_style.m_minHeight;
		if ( minLen.IsDefinite() ) {
			double v = _Resolve( minLen, bRow ? cw : ch );
			if ( v >= 0.0 )
				dMin = v;
		}
		hm_css_len maxLen = bRow ? pChild->m_style.m_maxWidth : pChild->m_style.m_maxHeight;
		if ( maxLen.IsDefinite() ) {
			double v = _Resolve( maxLen, bRow ? cw : ch );
			if ( v >= 0.0 )
				it.m_dMax = v;
		}
		it.m_dMin = dMin;
		it.m_dBase = _Clamp( it.m_dBase, dMin, it.m_dMax );
		_Margins( pChild->m_style, cw, bRow, it.m_dMS, it.m_dME, it.m_dCS, it.m_dCE );
		items.push_back( it );
	}

	// resolve flexible lengths
	double dSum = 0.0;
	for ( size_t i = 0; i < items.size(); ++i )
		dSum += items[ i ].m_dBase + items[ i ].m_dMS + items[ i ].m_dME;
	double dFree = mainSize < 0.0 ? 0.0 : mainSize - dSum;
	for ( size_t i = 0; i < items.size(); ++i )
		items[ i ].m_dMain = items[ i ].m_dBase;
	if ( dFree > 0.0 ) {
		double dGrow = 0.0;
		for ( size_t i = 0; i < items.size(); ++i )
			dGrow += items[ i ].m_pNode->m_style.m_dFlexGrow;
		if ( dGrow > 0.0 ) {
			for ( size_t i = 0; i < items.size(); ++i ) {
				double g = items[ i ].m_pNode->m_style.m_dFlexGrow;
				if ( g > 0.0 )
					items[ i ].m_dMain = _Clamp( items[ i ].m_dBase + dFree * g / dGrow, items[ i ].m_dMin, items[ i ].m_dMax );
			}
		}
	} else if ( dFree < 0.0 ) {
		// shrinking resolves in a loop ( css flexbox ): an item that hits
		// its min / max is FROZEN there and the rest of the deficit is
		// redistributed over the items still free. one pass overflowed
		// the container by whatever the clamped items could not give.
		std::vector< bool > frozen( items.size(), false );
		for ( size_t i = 0; i < items.size(); ++i ) {
			items[ i ].m_dMain = items[ i ].m_dBase;
			if ( items[ i ].m_pNode->m_style.m_dFlexShrink <= 0.0 )
				frozen[ i ] = true;
		}
		for ( ;; ) {
			double dSum = 0.0, dScaled = 0.0;   // outer sizes, as the first sum
			for ( size_t i = 0; i < items.size(); ++i ) {
				if ( frozen[ i ] ) {
					dSum += items[ i ].m_dMain + items[ i ].m_dMS + items[ i ].m_dME;
				} else {
					dSum += items[ i ].m_dBase + items[ i ].m_dMS + items[ i ].m_dME;
					dScaled += items[ i ].m_pNode->m_style.m_dFlexShrink * items[ i ].m_dBase;
				}
			}
			double dRemain = mainSize - dSum;
			if ( dRemain >= 0.0 || dScaled <= 0.0 )
				break;
			bool bFrozenAny = false;
			for ( size_t i = 0; i < items.size(); ++i ) {
				if ( frozen[ i ] )
					continue;
				double sh = items[ i ].m_pNode->m_style.m_dFlexShrink;
				double dWant = items[ i ].m_dBase - ( -dRemain ) * sh * items[ i ].m_dBase / dScaled;
				items[ i ].m_dMain = _Clamp( dWant, items[ i ].m_dMin, items[ i ].m_dMax );
				if ( items[ i ].m_dMain != dWant ) {   // a min / max violation: frozen at the clamped size
					frozen[ i ] = true;
					bFrozenAny = true;
				}
			}
			if ( !bFrozenAny )
				break;
		}
	}

	// cross sizes: a single line fills the container's definite cross size - which
	// no item's content outgrows ( css: the automatic minimum size is a main-axis
	// matter; measured: a 50px tab bar holds items whose content is taller ). an
	// auto cross size is the content: the tallest item's
	const bool bCrossDef = bRow ? ( _DefH( s, -1.0, PT, PB ) >= 0.0 ) : ( _DefW( s, -1.0, PL, PR ) >= 0.0 );
	double dCrossAvail = bRow ? ch : cw;
	double dLineCross = dCrossAvail;
	for ( size_t i = 0; i < items.size(); ++i ) {
		_Item& it = items[ i ];
		it.m_bCrossDef = _CrossDefinite( it.m_pNode, bRow );
		it.m_dCrossHyp = _ChildCrossHyp( it.m_pNode, ctx, bRow, dCrossAvail, it.m_dMain, cw, ch );
		if ( !bCrossDef )
			dLineCross = _Max( dLineCross, it.m_dCrossHyp + it.m_dCS + it.m_dCE );
	}
	HM_CSS_ALIGN eAlign = s.m_eAlignItems;
	for ( size_t i = 0; i < items.size(); ++i ) {
		_Item& it = items[ i ];
		it.m_dCross = it.m_dCrossHyp;
		if ( !it.m_bCrossDef && eAlign == HM_CSS_ALIGN_STRETCH )
			it.m_dCross = _Max( 0.0, dLineCross - it.m_dCS - it.m_dCE );
	}

	// main positions
	double dUsed = 0.0;
	for ( size_t i = 0; i < items.size(); ++i )
		dUsed += items[ i ].m_dMain + items[ i ].m_dMS + items[ i ].m_dME;
	double dRemain = mainSize < 0.0 ? 0.0 : mainSize - dUsed;
	size_t n = items.size();
	double dCursor = 0.0;
	double dGap = 0.0;
	HM_CSS_JUSTIFY eJust = s.m_eJustifyContent;
	if ( n > 0 ) {
		if ( eJust == HM_CSS_JUSTIFY_CENTER )
			dCursor = dRemain / 2.0;
		else if ( eJust == HM_CSS_JUSTIFY_END )
			dCursor = dRemain;
		else if ( eJust == HM_CSS_JUSTIFY_BETWEEN && n > 1 )
			dGap = dRemain / (double)( n - 1 );
		else if ( eJust == HM_CSS_JUSTIFY_AROUND ) {
			dGap = dRemain / (double)n;
			dCursor = dGap / 2.0;
		}
	}
	double dContentExtent = 0.0;
	for ( size_t i = 0; i < n; ++i ) {
		_Item& it = items[ i ];
		double dPos = dCursor + it.m_dMS;
		if ( mainSize >= 0.0 && _IsReversed( s ) )
			dPos = mainSize - dPos - it.m_dMain;
		it.m_dPosMain = dPos;
		dCursor += it.m_dMain + it.m_dMS + it.m_dME + dGap;
		dContentExtent = _Max( dContentExtent, it.m_dPosMain + it.m_dMain + it.m_dME );
	}

	// cross positions
	double dMaxBaseline = 0.0;
	if ( eAlign == HM_CSS_ALIGN_BASELINE ) {
		for ( size_t i = 0; i < n; ++i ) {
			_Item& it = items[ i ];
			it.m_dPosCross = it.m_dCS + _Baseline( it.m_pNode, ctx );   // baseline offset when parked at the margin
			dMaxBaseline = _Max( dMaxBaseline, it.m_dPosCross );
		}
	}
	for ( size_t i = 0; i < n; ++i ) {
		_Item& it = items[ i ];
		double dOuter = it.m_dCross + it.m_dCS + it.m_dCE;
		if ( eAlign == HM_CSS_ALIGN_BASELINE )
			it.m_dPosCross = dMaxBaseline - ( it.m_dPosCross - it.m_dCS );
		else if ( eAlign == HM_CSS_ALIGN_CENTER )
			it.m_dPosCross = it.m_dCS + ( dLineCross - dOuter ) / 2.0;
		else if ( eAlign == HM_CSS_ALIGN_END )
			it.m_dPosCross = dLineCross - dOuter + it.m_dCS;
		else
			it.m_dPosCross = it.m_dCS;   // stretch / start
	}

	// recurse
	for ( size_t i = 0; i < n; ++i ) {
		_Item& it = items[ i ];
		hm_css_node* pChild = it.m_pNode;
		double dX = bRow ? it.m_dPosMain : it.m_dPosCross;
		double dY = bRow ? it.m_dPosCross : it.m_dPosMain;
		if ( pChild->m_style.m_ePosition == HM_CSS_POSITION_RELATIVE ) {
			double l = _Resolve( pChild->m_style.m_left, cw ), r = _Resolve( pChild->m_style.m_right, cw );
			double t = _Resolve( pChild->m_style.m_top, ch ), b = _Resolve( pChild->m_style.m_bottom, ch );
			if ( l >= 0.0 ) dX += l;
			else if ( r >= 0.0 ) dX -= r;
			if ( t >= 0.0 ) dY += t;
			else if ( b >= 0.0 ) dY -= b;
		}
		pChild->m_dX = dX;
		pChild->m_dY = dY;
		_Layout( pChild, bRow ? it.m_dMain : it.m_dCross, bRow ? it.m_dCross : it.m_dMain, ctx );
	}
	// absolute children: anchored to the content box; fixed ones to the
	// viewport the context carries ( without it: anchored like absolute ones )
	for ( size_t i = 0; i < kids.size(); ++i ) {
		hm_css_node* pChild = kids[ i ];
		const HM_CSS_POSITION ePos = pChild->m_style.m_ePosition;
		if ( ePos == HM_CSS_POSITION_ABSOLUTE ) {
			_LayoutPositioned( pChild, ctx, cw, ch, false );
		} else if ( ePos == HM_CSS_POSITION_FIXED ) {
			const bool bViewport = ctx.m_dViewportW >= 0.0 && ctx.m_dViewportH >= 0.0;
			_LayoutPositioned( pChild, ctx, bViewport ? ctx.m_dViewportW : cw, bViewport ? ctx.m_dViewportH : ch, bViewport );
		}
	}
	if ( bScroll )
		pNode->m_dContentH = dContentExtent;   // laid-out content, not the visible box
}

//////////////////////////////////////////////////////////////////////////
// metrics
hm_css_text_size hm_css_metrics_fake::Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* /*szFace*/ ) {
	hm_css_text_size r;
	double dEm = 0.0;
	for ( ; szText && *szText; ++szText ) {
		unsigned short c = *szText;
		dEm += ( c >= 0x20 && c < 0x80 ) ? 0.5 : 1.0;
	}
	r.m_dW = dEm * dblFontPx;
	if ( dblMaxW >= 0.0 && r.m_dW > dblMaxW )
		r.m_dW = dblMaxW;
	r.m_dH = dblFontPx * 1.4;
	return r;
}

// engine metrics: fonts are cached per ( px size, weight ), measured with
// GDI+ on a memory-DC graphics, GDI as the fallback ( see Measure ).
namespace {
struct _GdiFontKey {
	int m_nPx;
	int m_nBold;
	hm_wxss_string m_strFace;
	_GdiFontKey() : m_nPx( 0 ), m_nBold( 0 ) {}
	bool operator<( const _GdiFontKey& o ) const {
		if ( m_nPx != o.m_nPx ) return m_nPx < o.m_nPx;
		if ( m_nBold != o.m_nBold ) return m_nBold < o.m_nBold;
		return m_strFace < o.m_strFace;
	}
};
struct _GdiMetrics {
	std::map< _GdiFontKey, hm_rs_rawres_font* > m_mapFonts;
	~_GdiMetrics() {
		std::map< _GdiFontKey, hm_rs_rawres_font* >::iterator it = m_mapFonts.begin();
		for ( ; it != m_mapFonts.end(); ++it )
			delete it->second;
		m_mapFonts.clear();
	}
};
}

hm_css_metrics_gdiplus::hm_css_metrics_gdiplus()
: m_pImpl( new _GdiMetrics() ) {
}

hm_css_metrics_gdiplus::~hm_css_metrics_gdiplus() {
	delete ( _GdiMetrics* )m_pImpl;
	m_pImpl = NULL;
}

hm_css_text_size hm_css_metrics_gdiplus::Measure( const TCHAR* szText, double dblFontPx, int nWeight, double dblMaxW, const TCHAR* szFace ) {
	hm_css_text_size r = { 0.0, 0.0 };
	if ( !szText || !m_pImpl )
		return r;
	_GdiMetrics* pImpl = ( _GdiMetrics* )m_pImpl;
	// measured with the very font the engine draws with ( the device px one ),
	// so what fits here fits on the screen; the result is logical px again
	const double dblScale = hm_layout_scale();
	const double dMaxDev = ( dblMaxW >= 0.0 ) ? dblMaxW * dblScale : -1.0;
	_GdiFontKey key;
	key.m_nPx = (int)_Max( 1.0, dblFontPx * dblScale + 0.5 );
	key.m_nBold = nWeight >= 600 ? 1 : 0;
	key.m_strFace = szFace ? szFace : hm_css_default_font_family();
	hm_rs_rawres_font* pFont = NULL;
	std::map< _GdiFontKey, hm_rs_rawres_font* >::iterator it = pImpl->m_mapFonts.find( key );
	if ( it == pImpl->m_mapFonts.end() ) {
		hm_rs_font_param param;
		param.m_strFaceName = key.m_strFace;
		param.m_uSize = (unsigned int)key.m_nPx;
		param.m_uFlagSizeUnit = FONTUNIT_PIXEL;
		param.m_uFlagStyle = key.m_nBold ? FONTSTYLE_BOLD : FONTSTYLE_REGULAR;
		pFont = new hm_rs_rawres_font( param );
		pImpl->m_mapFonts[ key ] = pFont;
	} else {
		pFont = it->second;
	}
	Gdiplus::Font* pGPFont = pFont->getGPFont();
	if ( !pGPFont )
		return r;
	// measured on a memory DC: the NULL ( screen ) graphics cannot measure
	// text in a session without a desktop ( the headless gate over ssh
	// returns InvalidParameter ). should GDI+ fail here too, the
	// deterministic estimate of the fake metrics is the last resort
	HDC hDC = ::CreateCompatibleDC( NULL );
	Gdiplus::Status st = Gdiplus::GenericError;
	{
		Gdiplus::Graphics graphics( hDC );
		// character ranges give the advance width ( MeasureString pads
		// every string by ~1/6 em per side: a 2-char CJK label at 14px
		// measured 34 instead of 28 )
		const int nLen = (int)_tcslen( szText );
		if ( nLen > 0 ) {
			Gdiplus::StringFormat sf( (Gdiplus::StringFormatFlags)( Gdiplus::StringFormatFlagsNoClip
				| Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsMeasureTrailingSpaces ), LANG_NEUTRAL );
			sf.SetAlignment( Gdiplus::StringAlignmentNear );
			sf.SetLineAlignment( Gdiplus::StringAlignmentNear );
			Gdiplus::CharacterRange range( 0, nLen );
			sf.SetMeasurableCharacterRanges( 1, &range );
			Gdiplus::RectF rcLayout( 0.0f, 0.0f, (Gdiplus::REAL)( dMaxDev >= 0.0 ? dMaxDev : 1.0e6f ), 1.0e6f );
			Gdiplus::Region region;
			st = graphics.MeasureCharacterRanges( szText, nLen, pGPFont, rcLayout, &sf, 1, &region );
			if ( st == Gdiplus::Ok ) {
				Gdiplus::RectF rcBounds;
				st = region.GetBounds( &rcBounds, &graphics );
				if ( st == Gdiplus::Ok ) {
					double dW = ceil( rcBounds.GetRight() );
					// the box must also let DrawString ( NoWrap, the engine's single-line
					// draw ) fit EVERY glyph on the line: GDI+ keeps a little room around a
					// line, so a box of the bare advance silently drops the last glyph.
					// widened until all the codepoints fit ( the drawtool's calcRect asks so )
					if ( dMaxDev < 0.0 || dW < dMaxDev ) {
						Gdiplus::StringFormat sfFit( Gdiplus::StringFormatFlagsNoWrap, LANG_NEUTRAL );
						Gdiplus::RectF rcFit( 0.0f, 0.0f, (Gdiplus::REAL)dW, 1.0e6f ), rcBox;
						INT nFitted = 0, nLines = 0;
						for ( ;; ) {
							graphics.MeasureString( szText, nLen, pGPFont, rcFit, &sfFit, &rcBox, &nFitted, &nLines );
							if ( nFitted >= nLen || rcFit.Width >= 1.0e5f || ( dMaxDev >= 0.0 && rcFit.Width >= dMaxDev ) )
								break;
							rcFit.Width += 1.0f;
						}
						dW = (double)rcFit.Width + 1.0;   // one device px of slack: the box is scaled per edge
					}
					if ( dMaxDev >= 0.0 && dW > dMaxDev )
						dW = dMaxDev;   // the available width caps the text ( like the fake )
					r.m_dW = dW / dblScale;
				}
			}
		} else {
			r.m_dW = 0.0;
			st = Gdiplus::Ok;
		}
		r.m_dH = pGPFont->GetHeight( &graphics ) / dblScale;
	}
	pFont->freeGPFont();
	if ( st != Gdiplus::Ok ) {
		double dEm = 0.0;
		for ( const TCHAR* p = szText; *p; ++p )
			dEm += ( *p >= 0x20 && *p < 0x80 ) ? 0.5 : 1.0;
		r.m_dW = dEm * dblFontPx;
		if ( dblMaxW >= 0.0 && r.m_dW > dblMaxW )
			r.m_dW = dblMaxW;
	}
	if ( hDC )
		::DeleteDC( hDC );
	return r;
}

//////////////////////////////////////////////////////////////////////////
bool HMLIB_API hm_css_layout( hm_css_node* pRoot, double dblViewportW, double dblViewportH,
                              const hm_css_layout_ctx& ctx ) {
	if ( !pRoot || !ctx.m_pMetrics )
		return false;
	pRoot->m_dX = 0.0;
	pRoot->m_dY = 0.0;
	if ( _IsNone( pRoot ) ) {
		pRoot->m_dW = pRoot->m_dH = 0.0;
		return true;
	}
	hm_css_layout_ctx ctxLayout( ctx );
	ctxLayout.m_dViewportW = dblViewportW;   // what a fixed box is placed against
	ctxLayout.m_dViewportH = dblViewportH;
	_Layout( pRoot, dblViewportW, dblViewportH, ctxLayout );
	return true;
}

//////////////////////////////////////////////////////////////////////////
// font stack
static bool _FontInstalled( const hm_wxss_string& strFace ) {
	Gdiplus::FontFamily family( strFace.c_str() );
	return family.GetLastStatus() == Gdiplus::Ok;
}

static hm_wxss_string _Lower( hm_wxss_string str ) {
	for ( size_t i = 0; i < str.size(); ++i ) {
		if ( str[ i ] >= _T( 'A' ) && str[ i ] <= _T( 'Z' ) )
			str[ i ] = (TCHAR)( str[ i ] - _T( 'A' ) + _T( 'a' ) );
	}
	return str;
}

const TCHAR* hm_css_default_font_family() {
	static const TCHAR* s_szDefault = _T( "Microsoft YaHei UI" );   // the one place a face is chosen
	return s_szDefault;
}

// css keywords and system-ui aliases name no installable family
static bool _IsGenericFamily( const hm_wxss_string& str ) {
	static const TCHAR* s_ary[] = { _T( "inherit" ), _T( "initial" ), _T( "unset" ), _T( "sans-serif" ), _T( "serif" ),
	                                _T( "monospace" ), _T( "cursive" ), _T( "fantasy" ), _T( "system-ui" ), _T( "ui-sans-serif" ),
	                                _T( "-apple-system" ), _T( "blinkmacsystemfont" ) };
	hm_wxss_string strLow = _Lower( str );
	for ( int i = 0; i < 12; ++i ) {
		if ( strLow == s_ary[ i ] )
			return true;
	}
	return false;
}

const TCHAR* hm_css_resolve_font_family( const hm_wxss_string& strStack ) {
	// resolved once per stack for the life of the session ( map nodes are stable )
	static std::map< hm_wxss_string, hm_wxss_string > s_mapResolved;
	std::map< hm_wxss_string, hm_wxss_string >::iterator it = s_mapResolved.find( strStack );
	if ( it != s_mapResolved.end() )
		return it->second.c_str();
	hm_wxss_string strFace;
	size_t a = 0;
	while ( a < strStack.size() && strFace.empty() ) {
		size_t b = strStack.find( _T( ',' ), a );
		if ( b == hm_wxss_string::npos )
			b = strStack.size();
		hm_wxss_string strOne = strStack.substr( a, b - a );
		a = b + 1;
		size_t l = strOne.find_first_not_of( _T( " \t\"'" ) );
		size_t r = strOne.find_last_not_of( _T( " \t\"'" ) );
		if ( l == hm_wxss_string::npos )
			continue;
		strOne = strOne.substr( l, r - l + 1 );
		if ( !_IsGenericFamily( strOne ) && _FontInstalled( strOne ) )
			strFace = strOne;
	}
	if ( strFace.empty() )
		strFace = hm_css_default_font_family();
	s_mapResolved[ strStack ] = strFace;
	return s_mapResolved[ strStack ].c_str();
}
