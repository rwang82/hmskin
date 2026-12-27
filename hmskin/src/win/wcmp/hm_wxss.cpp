#include "stdafx.h"
#include "win\wcmp\hm_wxss.h"
#include "win\wcmp\hm_wxss_expr.h"   // hm_css_node owns its scope frame
#include <math.h>
#include <assert.h>
#include <algorithm>

//////////////////////////////////////////////////////////////////////////
// hm_css_style
hm_css_style::hm_css_style() {
	Reset();
}

void hm_css_style::Reset() {
	m_eDisplay = HM_CSS_DISPLAY_BLOCK;
	m_eFlexDirection = HM_CSS_FLEX_ROW;
	m_eJustifyContent = HM_CSS_JUSTIFY_START;
	m_eAlignItems = HM_CSS_ALIGN_STRETCH;
	m_ePosition = HM_CSS_POSITION_STATIC;
	m_nZIndex = 0;
	m_bZAuto = true;
	m_eBoxSizing = HM_CSS_CONTENT_BOX;   // a browser's default, and WeChat's too ( measured in the devtools: view / text / image are content-box; the base library makes its button border-box )
	m_eOverflowX = HM_CSS_OVERFLOW_VISIBLE;
	m_eOverflowY = HM_CSS_OVERFLOW_VISIBLE;
	m_eWhiteSpace = HM_CSS_WHITE_SPACE_NORMAL;
	m_eTextAlign = HM_CSS_TEXT_ALIGN_LEFT;
	m_bTextEllipsis = false;
	m_border = hm_css_border();
	m_bGradient = false;
	m_gradient = hm_css_gradient();
	m_left = hm_css_len::Auto();
	m_top = hm_css_len::Auto();
	m_right = hm_css_len::Auto();
	m_bottom = hm_css_len::Auto();
	m_width = hm_css_len::Auto();
	m_height = hm_css_len::Auto();
	m_minWidth = hm_css_len::Auto();
	m_maxWidth = hm_css_len::Auto();
	m_minHeight = hm_css_len::Auto();
	m_maxHeight = hm_css_len::Auto();
	m_margin.m_left = m_margin.m_top = m_margin.m_right = m_margin.m_bottom = hm_css_len::Px( 0 );
	m_padding.m_left = m_padding.m_top = m_padding.m_right = m_padding.m_bottom = hm_css_len::Px( 0 );
	m_dFlexGrow = 0.0;
	m_dFlexShrink = 1.0;
	m_flexBasis = hm_css_len::Auto();
	m_eFlexWrap = HM_CSS_WRAP_NOWRAP;
	m_eAlignContent = HM_CSS_ALIGN_CONTENT_NORMAL;
	m_bInlineBlock = false;
	m_rowGap = m_columnGap = hm_css_len::Auto();
	m_dFontSize = 16.0;
	m_nFontWeight = 400;
	m_bItalic = false;
	m_strContent.clear();
	m_bContentSet = false;
	m_bContentNone = false;
	m_strFontFamily.clear();
	m_dLineHeight = 0.0;
	m_clrText = hm_css_color( RGB( 0, 0, 0 ) );
	m_clrBackground = hm_css_color( RGB( 0, 0, 0 ) );
	m_strMaskImage.clear();
	m_eMaskSize = HM_CSS_BG_SIZE_AUTO;
	m_maskSize[ 0 ] = m_maskSize[ 1 ] = hm_css_len::Auto();
	m_maskPos[ 0 ] = m_maskPos[ 1 ] = hm_css_len::Pct( 0 );
	m_eMaskRepeat = HM_CSS_BG_TILE;
	m_bTextColorSet = false;
	m_bBgColorSet = false;
	m_bBackground = false;
	m_eBgSize = HM_CSS_BG_SIZE_AUTO;
	m_bgSize[ 0 ] = m_bgSize[ 1 ] = hm_css_len::Auto();
	m_bgPos[ 0 ] = m_bgPos[ 1 ] = hm_css_len::Pct( 0 );
	m_eBgRepeat = HM_CSS_BG_TILE;
	m_dOpacity = 1.0;
	m_transform = hm_css_transform();
	m_eVisibility = HM_CSS_VISIBILITY_VISIBLE;
	m_bNoPointerEvents = false;
	m_mapVars.clear();
}

//////////////////////////////////////////////////////////////////////////
// hm_css_node
hm_css_node::hm_css_node()
: m_bScrollY( false )
, m_bHost( false )
, m_uScope( 0 ), m_bAcceptShared( true ), m_uHostOf( 0 ), m_uStandIn( 0 )
, m_bTransparent( false )
, m_bFromSlot( false )
, m_bLoopTpl( false )
, m_bLoopIns( false )
, m_ePseudo( HM_WXSS_PSEUDO_NONE ), m_bPseudoChild( false )
, m_pParent( NULL )
, m_uId( 0 )
, m_bHidden( false )
, m_bDisabled( false )
, m_bNoTap( false )
, m_bNoPaint( false ), m_bNoHit( false )
, m_dLowerThreshold( 0.0 ), m_dUpperThreshold( 0.0 )
, m_bTyped( false ), m_bPlaceholder( false ), m_nMaxLength( 140 )
, m_pFrame( NULL )
, m_pLoopFrame( NULL )
, m_dX( 0.0 ), m_dY( 0.0 ), m_dW( 0.0 ), m_dH( 0.0 )
, m_dContentW( 0.0 ), m_dContentH( 0.0 )
, m_dViewportH( 0.0 ), m_dScrollTop( 0.0 )
, m_pUser( NULL ), m_dTextW( 0.0 ), m_eImgMode( HM_CSS_IMG_SCALE_TO_FILL ), m_dImgW( 0.0 ), m_dImgH( 0.0 ) {
}

hm_css_node::~hm_css_node() {
	for ( size_t i = 0; i < m_containerChildren.size(); ++i )
		delete m_containerChildren[ i ];
	m_containerChildren.clear();
	delete m_pFrame;
	delete m_pLoopFrame;
}

// a wx:for instance: the same markup again - attributes and text templates
// as written, no bound state, no frames, no engine number. loop instances
// below are not copied: their templates expand anew
hm_css_node* hm_css_node::Clone() const {
	hm_css_node* pCopy = new hm_css_node();
	pCopy->m_strTag = m_strTag;
	pCopy->m_mapAttrs = m_mapAttrs;
	pCopy->m_strTextTpl = m_strTextTpl;
	pCopy->m_bHost = m_bHost;
	pCopy->m_uScope = m_uScope;
	pCopy->m_bAcceptShared = m_bAcceptShared;
	pCopy->m_uHostOf = m_uHostOf;
	pCopy->m_uStandIn = m_uStandIn;
	pCopy->m_bTransparent = m_bTransparent;
	pCopy->m_bFromSlot = m_bFromSlot;
	pCopy->m_bLoopTpl = m_bLoopTpl;
	for ( size_t i = 0; i < m_containerChildren.size(); ++i ) {
		if ( m_containerChildren[ i ]->m_bLoopIns || m_containerChildren[ i ]->m_bPseudoChild )
			continue;   // a loop's instances and a ::before / ::after box are not markup: the bind makes them
		hm_css_node* pKid = m_containerChildren[ i ]->Clone();
		pKid->m_pParent = pCopy;
		pCopy->m_containerChildren.push_back( pKid );
	}
	return pCopy;
}

hm_css_node* hm_css_node::AddChild() {
	hm_css_node* pChild = new hm_css_node();
	pChild->m_pParent = this;
	m_containerChildren.push_back( pChild );
	return pChild;
}

bool hm_css_node::HasClass( const hm_wxss_string& strCls ) const {
	for ( size_t i = 0; i < m_containerCls.size(); ++i ) {
		if ( m_containerCls[ i ] == strCls )
			return true;
	}
	return false;
}

//////////////////////////////////////////////////////////////////////////
// text helpers
static void _Trim( hm_wxss_string& str ) {
	size_t s = str.find_first_not_of( _T(" \t\r\n\f") );
	if ( s == hm_wxss_string::npos ) {
		str.clear();
		return;
	}
	size_t e = str.find_last_not_of( _T(" \t\r\n\f") );
	str = str.substr( s, e - s + 1 );
}

static bool _IsSpace( TCHAR c ) {
	return c == _T(' ') || c == _T('\t') || c == _T('\r') || c == _T('\n') || c == _T('\f');
}

static std::string _Narrow( const hm_wxss_string& str ) {
	std::string s;
	for ( size_t i = 0; i < str.size(); ++i )
		s += (char)( (unsigned short)str[ i ] & 0xFF );
	return s;
}

// split by a separator that is not inside quotes / parentheses
static void _SplitTopLevel( const hm_wxss_string& str, TCHAR sep, std::vector< hm_wxss_string >& out ) {
	int depth = 0;
	TCHAR quote = 0;
	hm_wxss_string cur;
	for ( size_t i = 0; i < str.size(); ++i ) {
		TCHAR c = str[ i ];
		if ( quote ) {
			if ( c == _T('\\') && i + 1 < str.size() ) {
				cur += c;
				cur += str[ ++i ];
				continue;
			}
			if ( c == quote )
				quote = 0;
			cur += c;
			continue;
		}
		if ( c == _T('"') || c == _T('\'') )
			quote = c;
		else if ( c == _T('(' ) )
			++depth;
		else if ( c == _T(')') )
			--depth;
		if ( c == sep && depth == 0 ) {
			_Trim( cur );
			if ( !cur.empty() )
				out.push_back( cur );
			cur.clear();
			continue;
		}
		cur += c;
	}
	_Trim( cur );
	if ( !cur.empty() )
		out.push_back( cur );
}

static void _StripComments( const hm_wxss_string& src, hm_wxss_string& dst ) {
	dst.clear();
	for ( size_t i = 0; i < src.size(); ++i ) {
		if ( src[ i ] == _T('/') && i + 1 < src.size() && src[ i + 1 ] == _T('*') ) {
			size_t e = src.find( _T("*/"), i + 2 );
			if ( e == hm_wxss_string::npos )
				return;
			dst += _T(' ');
			i = e + 1;
			continue;
		}
		dst += src[ i ];
	}
}

static bool _ParseNumber( const hm_wxss_string& str, double& dOut ) {
	if ( str.empty() )
		return false;
	TCHAR* end = NULL;
	double d = _tcstod( str.c_str(), &end );
	if ( end == str.c_str() )
		return false;
	while ( *end && _IsSpace( *end ) )
		++end;
	if ( *end )
		return false;
	dOut = d;
	return true;
}

//////////////////////////////////////////////////////////////////////////
// selectors
// an+b as :nth-child writes it: odd, even, 3, n, 2n+1, -n+3, 3n-1
static bool _ParseNth( const hm_wxss_string& strIn, int& a, int& b ) {
	hm_wxss_string s = strIn;
	_Trim( s );
	if ( s == _T("odd") ) { a = 2; b = 1; return true; }
	if ( s == _T("even") ) { a = 2; b = 0; return true; }
	size_t n = 0;
	while ( n < s.size() && s[ n ] != _T('n') && s[ n ] != _T('N') )
		++n;
	if ( n == s.size() ) {
		double d = 0.0;
		if ( !_ParseNumber( s, d ) )
			return false;
		a = 0;
		b = (int)d;
		return true;
	}
	hm_wxss_string strA = s.substr( 0, n ), strB = s.substr( n + 1 );
	_Trim( strA );
	_Trim( strB );
	if ( strA.empty() || strA == _T("+") ) a = 1;
	else if ( strA == _T("-") ) a = -1;
	else {
		double d = 0.0;
		if ( !_ParseNumber( strA, d ) )
			return false;
		a = (int)d;
	}
	if ( strB.empty() ) b = 0;
	else {
		double d = 0.0;
		if ( !_ParseNumber( strB, d ) )
			return false;
		b = (int)d;
	}
	return true;
}

// the parent's children as the DOM has them: a wx:for template and a node
// wx:if dropped are not in it, a <block> has no element of its own ( its
// children are the parent's ), a display: none one is
static void _DomKids( const hm_css_node* pParent, std::vector< const hm_css_node* >& out ) {
	for ( size_t i = 0; i < pParent->m_containerChildren.size(); ++i ) {
		const hm_css_node* pKid = pParent->m_containerChildren[ i ];
		if ( pKid->m_bLoopTpl || pKid->m_bHidden || pKid->m_bPseudoChild )
			continue;
		if ( pKid->m_bTransparent ) {
			_DomKids( pKid, out );
			continue;
		}
		out.push_back( pKid );
	}
}

// the node's place among its parent's rendered children ( 1 based ) and their count
static bool _DomPosition( const hm_css_node* pNode, int& nIndex, int& nCount ) {
	if ( !pNode->m_pParent )
		return false;
	const hm_css_node* pParent = pNode->m_pParent;
	while ( pParent->m_bTransparent && pParent->m_pParent )   // a <block>'s children are its ancestor's
		pParent = pParent->m_pParent;
	std::vector< const hm_css_node* > kids;
	_DomKids( pParent, kids );
	for ( size_t i = 0; i < kids.size(); ++i ) {
		if ( kids[ i ] == pNode ) {
			nIndex = (int)i + 1;
			nCount = (int)kids.size();
			return true;
		}
	}
	return false;
}

// the ')' closing the '(' at nOpen ( npos = unbalanced ); quotes and nesting respected
static size_t _CloseParen( const hm_wxss_string& str, size_t nOpen ) {
	int nDepth = 0;
	TCHAR q = 0;
	for ( size_t i = nOpen; i < str.size(); ++i ) {
		const TCHAR c = str[ i ];
		if ( q ) {
			if ( c == _T('\\') )
				++i;
			else if ( c == q )
				q = 0;
			continue;
		}
		if ( c == _T('"') || c == _T('\'') )
			q = c;
		else if ( c == _T('(' ) )
			++nDepth;
		else if ( c == _T(')') && --nDepth == 0 )
			return i;
	}
	return hm_wxss_string::npos;
}

// the inside of an attribute selector: a name, an operator, a value ( its
// quotes taken off )
static bool _ParseAttrSel( const hm_wxss_string& strIn, hm_wxss_attr_sel& attr ) {
	hm_wxss_string str = strIn;
	_Trim( str );
	size_t p = str.find( _T('=') );
	if ( p == hm_wxss_string::npos ) {
		attr.m_strName = str;
		attr.m_eOp = HM_WXSS_ATTR_PRESENT;
	} else {
		if ( p == 0 )
			return false;
		attr.m_eOp = HM_WXSS_ATTR_EQ;
		const TCHAR c = str[ p - 1 ];
		if ( c == _T('~') ) attr.m_eOp = HM_WXSS_ATTR_WORD;
		else if ( c == _T('^') ) attr.m_eOp = HM_WXSS_ATTR_PREFIX;
		else if ( c == _T('$') ) attr.m_eOp = HM_WXSS_ATTR_SUFFIX;
		else if ( c == _T('*') ) attr.m_eOp = HM_WXSS_ATTR_SUBSTR;
		else if ( c == _T('|') ) attr.m_eOp = HM_WXSS_ATTR_DASH;
		if ( attr.m_eOp != HM_WXSS_ATTR_EQ )
			p -= 1;
		attr.m_strName = str.substr( 0, p );
		hm_wxss_string strValue = str.substr( str.find( _T('=') ) + 1 );
		_Trim( strValue );
		if ( strValue.size() >= 2 && ( strValue[ 0 ] == _T('"') || strValue[ 0 ] == _T('\'') ) && strValue[ strValue.size() - 1 ] == strValue[ 0 ] )
			strValue = strValue.substr( 1, strValue.size() - 2 );
		attr.m_strValue = strValue;
	}
	_Trim( attr.m_strName );
	return !attr.m_strName.empty();
}

static int _ParseCompound( hm_wxss_string str, hm_wxss_compound& part ) {
	// tag / .class / .a.b, a leading ":host" ( the custom component's host
	// node ), attribute selectors, :not( ... ) - anything else ( id, other
	// pseudo-classes, * ) is unsupported
	_Trim( str );
	int nSpec = 0;
	size_t i = 0;
	if ( str.compare( 0, 5, _T( ":host" ) ) == 0 ) {
		part.m_bHost = true;
		nSpec += 10;
		str.erase( 0, 5 );
	}
	while ( i < str.size() ) {
		if ( str[ i ] == _T('.') ) {
			size_t s = ++i;
			while ( i < str.size() && ( _istalnum( (unsigned char)str[ i ] ) || str[ i ] == _T('-') || str[ i ] == _T('_') || (unsigned short)str[ i ] > 127 ) )
				++i;
			if ( i == s )
				return -1;
			part.m_containerCls.push_back( str.substr( s, i - s ) );
			nSpec += 10;
		} else if ( str[ i ] == _T('[' ) ) {
			// an attribute selector: [a], [a=v], [a~=v], [a^=v], [a$=v], [a*=v], [a|=v]
			size_t e = i + 1;
			TCHAR q = 0;
			for ( ; e < str.size(); ++e ) {
				if ( q ) {
					if ( str[ e ] == q )
						q = 0;
				} else if ( str[ e ] == _T('"') || str[ e ] == _T('\'') ) {
					q = str[ e ];
				} else if ( str[ e ] == _T(']') ) {
					break;
				}
			}
			if ( e >= str.size() )
				return -1;
			hm_wxss_attr_sel attr;
			if ( !_ParseAttrSel( str.substr( i + 1, e - i - 1 ), attr ) )
				return -1;
			part.m_containerAttrs.push_back( attr );
			i = e + 1;
			nSpec += 10;   // counts like a class ( css )
		} else if ( _istalpha( (unsigned char)str[ i ] ) || str[ i ] == _T('-') ) {
			size_t s = i;
			while ( i < str.size() && ( _istalnum( (unsigned char)str[ i ] ) || str[ i ] == _T('-') ) )
				++i;
			if ( !part.m_strTag.empty() )
				return -1;
			part.m_strTag = str.substr( s, i - s );
			nSpec += 1;
		} else if ( str[ i ] == _T(':') ) {
			// a structural pseudo-class ( css ): :first-child, :last-child,
			// :nth-child( an+b ), :nth-last-child( an+b ), and :not( a, b );
			// a pseudo-element, ::before / ::after ( the single-colon spelling
			// too ): the last simple selector of its compound; anything else is
			// unsupported
			if ( i + 1 < str.size() && str[ i + 1 ] == _T(':') )
				++i;
			size_t s = i + 1;
			while ( s < str.size() && str[ s ] != _T('(' ) && str[ s ] != _T('.') && str[ s ] != _T(':') && str[ s ] != _T('[' ) )
				++s;
			const hm_wxss_string name = str.substr( i + 1, s - ( i + 1 ) );
			if ( ( name == _T("before") || name == _T("after") ) && s >= str.size() ) {
				part.m_ePseudo = ( name == _T("before") ) ? HM_WXSS_PSEUDO_BEFORE : HM_WXSS_PSEUDO_AFTER;
				nSpec += 1;   // counts like a type selector ( css )
				i = s;
				continue;
			}
			if ( name == _T("not") && s < str.size() && str[ s ] == _T('(' ) ) {
				// :not( a, b ): the node must match none of the list; its
				// specificity is the most specific of them ( css )
				const size_t e = _CloseParen( str, s );
				if ( e == hm_wxss_string::npos )
					return -1;
				std::vector< hm_wxss_string > args;
				_SplitTopLevel( str.substr( s + 1, e - s - 1 ), _T(','), args );
				if ( args.empty() )
					return -1;
				int nMax = 0;
				for ( size_t k = 0; k < args.size(); ++k ) {
					hm_wxss_compound inner;
					const int n = _ParseCompound( args[ k ], inner );
					if ( n < 0 )
						return -1;
					if ( n > nMax )
						nMax = n;
					part.m_containerNot.push_back( inner );
				}
				nSpec += nMax;
				s = e + 1;
			} else if ( name == _T("first-child") || name == _T("last-child") ) {
				part.m_bNth = ( name == _T("first-child") );
				part.m_bNthLast = ( name == _T("last-child") );
				part.m_nNthA = 0;
				part.m_nNthB = 1;
			} else if ( ( name == _T("nth-child") || name == _T("nth-last-child") ) && s < str.size() && str[ s ] == _T('(' ) ) {
				size_t e = str.find( _T(')' ), s );
				if ( e == hm_wxss_string::npos )
					return -1;
				if ( !_ParseNth( str.substr( s + 1, e - s - 1 ), part.m_nNthA, part.m_nNthB ) )
					return -1;
				part.m_bNth = ( name == _T("nth-child") );
				part.m_bNthLast = ( name == _T("nth-last-child") );
				s = e + 1;
			} else {
				return -1;
			}
			i = s;
			nSpec += 10;   // a pseudo-class counts like a class
		} else {
			return -1;
		}
	}
	return nSpec;
}

static bool _ParseSelector( const hm_wxss_string& str, hm_wxss_selector& sel ) {
	// descendant and child combinators: ".a .b", "view", "page", ".list > .item";
	// inside "[ ]" and "( )" the signs belong to the value / the expression
	std::vector< hm_wxss_string > parts;
	std::vector< bool > child;   // parts[ i ] is the child of parts[ i - 1 ]
	hm_wxss_string cur;
	int nDepth = 0, nBracket = 0;
	bool bChildNext = false;
	for ( size_t i = 0; i < str.size(); ++i ) {
		TCHAR c = str[ i ];
		if ( _IsSpace( c ) && nDepth == 0 && nBracket == 0 ) {
			if ( !cur.empty() ) {
				parts.push_back( cur );
				child.push_back( bChildNext );
				cur.clear();
				bChildNext = false;
			}
			continue;
		}
		if ( c == _T(':') && cur.empty() && str.compare( i, 5, _T(":host") ) == 0 ) {
			cur += _T( ":host" );
			i += 4;
			continue;
		}
		if ( c == _T('(' ) )
			++nDepth;
		else if ( c == _T(')') && nDepth > 0 )
			--nDepth;
		else if ( nDepth == 0 && c == _T('[') )
			++nBracket;
		else if ( nDepth == 0 && c == _T(']') && nBracket > 0 )
			--nBracket;
		if ( nDepth == 0 && nBracket == 0 ) {
			if ( c == _T('>') ) {
				// the child combinator: what follows is the child of what came
				// before ( ".a > .b" or ".a>.b" ); a leading one is refused below
				if ( !cur.empty() ) {
					parts.push_back( cur );
					child.push_back( bChildNext );
					cur.clear();
				}
				bChildNext = true;
				continue;
			}
			// the combinators and the selectors we do not have ( inside "( )" - :nth-child( 2n + 1 ) - the signs are the expression's )
			if ( c == _T('+') || c == _T('~') || c == _T('*') || c == _T('#') )
				return false;
		}
		cur += c;
	}
	if ( !cur.empty() ) {
		parts.push_back( cur );
		child.push_back( bChildNext );
	}
	if ( parts.empty() || child[ 0 ] )
		return false;
	sel.m_containerParts.clear();
	sel.m_nSpecificity = 0;
	for ( size_t i = 0; i < parts.size(); ++i ) {
		hm_wxss_compound part;
		int n = _ParseCompound( parts[ i ], part );
		if ( n < 0 )
			return false;
		part.m_bChild = child[ i ];
		sel.m_nSpecificity += n;
		sel.m_containerParts.push_back( part );
	}
	return true;
}

// an attribute condition against the value the data left ( css )
static bool _MatchAttr( const hm_css_node* pNode, const hm_wxss_attr_sel& attr ) {
	std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapBoundAttrs.find( attr.m_strName );
	if ( it == pNode->m_mapBoundAttrs.end() )
		return false;
	if ( attr.m_eOp == HM_WXSS_ATTR_PRESENT )
		return true;
	const hm_wxss_string& v = it->second;
	const hm_wxss_string& w = attr.m_strValue;
	switch ( attr.m_eOp ) {
	case HM_WXSS_ATTR_EQ:
		return v == w;
	case HM_WXSS_ATTR_DASH:
		return v == w || ( v.size() > w.size() && v.compare( 0, w.size() + 1, w + _T("-") ) == 0 );
	case HM_WXSS_ATTR_WORD:
		{
			// a whole word of a space separated list
			size_t p = v.find( w );
			while ( p != hm_wxss_string::npos ) {
				const size_t e = p + w.size();
				if ( ( p == 0 || _IsSpace( v[ p - 1 ] ) ) && ( e == v.size() || _IsSpace( v[ e ] ) ) )
					return true;
				p = v.find( w, p + 1 );
			}
			return false;
		}
	case HM_WXSS_ATTR_PREFIX:
		return v.size() >= w.size() && v.compare( 0, w.size(), w ) == 0;
	case HM_WXSS_ATTR_SUFFIX:
		return v.size() >= w.size() && v.compare( v.size() - w.size(), w.size(), w ) == 0;
	case HM_WXSS_ATTR_SUBSTR:
		return v.find( w ) != hm_wxss_string::npos;
	}
	return false;
}

// the element a compound's simple selectors describe: the node itself, or
// - for a pseudo box's rule - the element the box hangs off
static bool _MatchElementPart( const hm_css_node* pNode, const hm_wxss_compound& part, unsigned int uScope ) {
	if ( !part.m_strTag.empty() && pNode->m_strTag != part.m_strTag )
		return false;
	if ( part.m_bHost ) {
		// ":host" = the node the stylesheet's component is hosted on; the
		// page's own ":host" is the page root
		const bool bHost = pNode->m_bHost ? ( pNode->m_uHostOf == uScope ) : ( uScope == 0 && !pNode->m_pParent );
		if ( !bHost )
			return false;
	}
	for ( size_t i = 0; i < part.m_containerCls.size(); ++i ) {
		if ( !pNode->HasClass( part.m_containerCls[ i ] ) )
			return false;
	}
	for ( size_t i = 0; i < part.m_containerAttrs.size(); ++i ) {
		if ( !_MatchAttr( pNode, part.m_containerAttrs[ i ] ) )
			return false;
	}
	for ( size_t i = 0; i < part.m_containerNot.size(); ++i ) {
		if ( _MatchElementPart( pNode, part.m_containerNot[ i ], uScope ) )   // a :not( ) argument never names a pseudo box
			return false;
	}
	if ( part.m_bNth || part.m_bNthLast ) {
		// the structural pseudo-class: index = a*n + b for some n >= 0 ( css )
		int nIndex = 0, nCount = 0;
		if ( !_DomPosition( pNode, nIndex, nCount ) )
			return false;
		const int nPos = part.m_bNthLast ? ( nCount - nIndex + 1 ) : nIndex;
		const int a = part.m_nNthA, b = part.m_nNthB;
		const int d = nPos - b;
		const bool bHit = ( a == 0 ) ? ( d == 0 ) : ( d % a == 0 && ( ( a > 0 ) ? ( d >= 0 ) : ( d <= 0 ) ) );
		if ( !bHit )
			return false;
	}
	return true;
}

static bool _MatchCompound( const hm_css_node* pNode, const hm_wxss_compound& part, unsigned int uScope ) {
	// a pseudo-element's rule matches only its pseudo box ( of that kind ); a
	// plain compound never matches one - its box is what the pseudo rules make
	if ( ( part.m_ePseudo != HM_WXSS_PSEUDO_NONE ) != ( pNode->m_ePseudo != HM_WXSS_PSEUDO_NONE ) )
		return false;
	if ( part.m_ePseudo != HM_WXSS_PSEUDO_NONE ) {
		if ( part.m_ePseudo != pNode->m_ePseudo || !pNode->m_pParent )
			return false;
		pNode = pNode->m_pParent;   // the rest describes the element the box hangs off
	}
	return _MatchElementPart( pNode, part, uScope );
}

bool HMLIB_API hm_wxss_compound_matches( const hm_css_node* pNode, const hm_wxss_compound& part, unsigned int uScope ) {
	return _MatchCompound( pNode, part, uScope );
}

bool HMLIB_API hm_wxss_element_part_matches( const hm_css_node* pNode, const hm_wxss_compound& part, unsigned int uScope ) {
	return _MatchElementPart( pNode, part, uScope );
}

// the one place a rule meets a node: first how far the selector reaches,
// then what it selects
static bool _MatchSelector( const hm_css_node* pNode, const hm_wxss_selector& sel ) {
	if ( sel.m_containerParts.empty() )
		return false;
	if ( sel.m_eReach == HM_WXSS_REACH_SCOPED && pNode->m_uScope != sel.m_uScope )
		return false;
	if ( sel.m_eReach == HM_WXSS_REACH_SHARED && !pNode->m_bAcceptShared )
		return false;
	if ( !_MatchCompound( pNode, sel.m_containerParts.back(), sel.m_uScope ) )
		return false;
	// ancestors, right to left; a part marked m_bChild is the parent element
	// itself ( a <block> in between is none: it has no box ). a pseudo box's
	// compound already described its element: the walk starts above that
	const hm_css_node* pAnc = pNode->m_pParent;
	if ( pNode->m_ePseudo != HM_WXSS_PSEUDO_NONE && pAnc )
		pAnc = pAnc->m_pParent;
	while ( pAnc && pAnc->m_bTransparent )
		pAnc = pAnc->m_pParent;
	for ( int i = (int)sel.m_containerParts.size() - 2; i >= 0; --i ) {
		const bool bChild = sel.m_containerParts[ i + 1 ].m_bChild;
		while ( pAnc && !_MatchCompound( pAnc, sel.m_containerParts[ i ], sel.m_uScope ) ) {
			if ( bChild )
				return false;
			pAnc = pAnc->m_pParent;
			while ( pAnc && pAnc->m_bTransparent )
				pAnc = pAnc->m_pParent;
		}
		if ( !pAnc )
			return false;
		pAnc = pAnc->m_pParent;
		while ( pAnc && pAnc->m_bTransparent )
			pAnc = pAnc->m_pParent;
	}
	return true;
}

//////////////////////////////////////////////////////////////////////////
// values
static bool _ResolveVar( const hm_wxss_string& str, const hm_wxss_var_map* pVars, hm_wxss_string& out );

// substitute every var(--x) in str with its value ( nested fallbacks unsupported )
static bool _ResolveVar( const hm_wxss_string& str, const hm_wxss_var_map* pVars, hm_wxss_string& out ) {
	out = str;
	size_t pos = 0;
	while ( ( pos = out.find( _T("var("), pos ) ) != hm_wxss_string::npos ) {
		size_t e = out.find( _T(')'), pos );
		if ( e == hm_wxss_string::npos )
			return false;
		hm_wxss_string name = out.substr( pos + 4, e - pos - 4 );
		_Trim( name );
		hm_wxss_string val;
		bool bFound = false;
		if ( pVars ) {
			hm_wxss_var_map::const_iterator it = pVars->find( name );
			if ( it != pVars->end() ) {
				val = it->second;
				bFound = true;
			}
		}
		if ( !bFound ) {
			size_t comma = name.find( _T(',') );
			if ( comma != hm_wxss_string::npos ) {
				val = name.substr( comma + 1 );
				_Trim( val );
				bFound = !val.empty();
			}
		}
		if ( !bFound )
			return false;
		out.replace( pos, e - pos + 1, val );
		pos += val.size();
	}
	return true;
}

// env( safe-area-inset-* ): the device's insets ( step 4 ); any other name is 0
static bool _EnvInset( const hm_wxss_string& strName, const hm_wxss_ctx& ctx, double& dInset ) {
	hm_wxss_string name = strName;
	_Trim( name );
	if ( name == _T("safe-area-inset-top") )
		dInset = ctx.m_dInsetTop;
	else if ( name == _T("safe-area-inset-right") )
		dInset = ctx.m_dInsetRight;
	else if ( name == _T("safe-area-inset-bottom") )
		dInset = ctx.m_dInsetBottom;
	else if ( name == _T("safe-area-inset-left") )
		dInset = ctx.m_dInsetLeft;
	else
		return false;
	return true;
}

// a length as css px text ( the decimal point is ours, not the locale's )
static hm_wxss_string _PxText( double dPx ) {
	TCHAR buf[ 48 ];
	int nWhole = (int)dPx;
	int nFrac = (int)( ( dPx - nWhole ) * 1000.0 + 0.5 );
	if ( nFrac >= 1000 ) {
		nWhole += 1;
		nFrac -= 1000;
	}
	_stprintf_s( buf, _T( "%d.%03dpx" ), nWhole, nFrac );
	return hm_wxss_string( buf );
}

// calc( a + b - c ): terms are lengths ( rpx / px / em / 0 / env() ) - a percent
// term keeps the length a percent with the px terms as its offset ( lllclient's
// two columns: calc(50% - 4px) )
// a whole number and nothing else
static bool _ParseInt( const hm_wxss_string& str, int& nOut ) {
	hm_wxss_string v;
	if ( !_ResolveVar( str, NULL, v ) )
		return false;
	_Trim( v );
	if ( v.empty() )
		return false;
	size_t i = ( v[ 0 ] == _T('-') || v[ 0 ] == _T('+') ) ? 1 : 0;
	if ( i >= v.size() )
		return false;
	for ( ; i < v.size(); ++i ) {
		if ( !_istdigit( (unsigned char)v[ i ] ) )
			return false;
	}
	nOut = _tstoi( v.c_str() );
	return true;
}

static bool _ParseCalc( const hm_wxss_string& inner, const hm_wxss_ctx& ctx, hm_css_len& len ) {
	hm_wxss_string expr = inner;
	// env( ... ) -> its inset in px before the terms are split ( the name
	// itself has hyphens )
	for ( ; ; ) {
		size_t p = expr.find( _T("env(") );
		if ( p == hm_wxss_string::npos )
			break;
		size_t e = expr.find( _T(')'), p );
		if ( e == hm_wxss_string::npos )
			return false;
		double dInset = 0.0;
		_EnvInset( expr.substr( p + 4, e - p - 4 ), ctx, dInset );
		expr.replace( p, e - p + 1, _PxText( dInset ) );
	}
	double dTotal = 0.0, dPct = 0.0;
	double dSign = 1.0;
	size_t i = 0;
	int nTerms = 0;
	while ( i < expr.size() ) {
		TCHAR c = expr[ i ];
		if ( _IsSpace( c ) ) {
			++i;
			continue;
		}
		if ( c == _T('+') ) {
			dSign = 1.0;
			++i;
			continue;
		}
		if ( c == _T('-') ) {
			dSign = -1.0;
			++i;
			continue;
		}
		size_t s = i;
		while ( i < expr.size() && !_IsSpace( expr[ i ] ) && expr[ i ] != _T('+') && expr[ i ] != _T('-') )
			++i;
		hm_wxss_string term = expr.substr( s, i - s );
		hm_css_len l;
		if ( !hm_wxss_parse_len( term, ctx, l ) || !l.IsDefinite() )
			return false;
		if ( l.IsPercent() )
			dPct += dSign * l.m_dValue;
		else
			dTotal += dSign * l.m_dValue;
		++nTerms;
	}
	if ( nTerms == 0 )
		return false;
	len = ( dPct != 0.0 ) ? hm_css_len::PctPx( dPct, dTotal ) : hm_css_len::Px( dTotal );
	return true;
}

bool HMLIB_API hm_wxss_parse_len( const hm_wxss_string& strValue, const hm_wxss_ctx& ctx, hm_css_len& len ) {
	hm_wxss_string v;
	if ( !_ResolveVar( strValue, ctx.m_pVars, v ) )
		return false;
	_Trim( v );
	if ( v.empty() )
		return false;
	if ( v == _T("auto") ) {
		len = hm_css_len::Auto();
		return true;
	}
	if ( v.size() > 5 && v.compare( 0, 5, _T("calc(") ) == 0 && v[ v.size() - 1 ] == _T(')') )
		return _ParseCalc( v.substr( 5, v.size() - 6 ), ctx, len );
	if ( v.size() > 4 && v.compare( 0, 4, _T("env(") ) == 0 && v[ v.size() - 1 ] == _T(')') ) {
		double dInset = 0.0;
		_EnvInset( v.substr( 4, v.size() - 5 ), ctx, dInset );
		len = hm_css_len::Px( dInset );
		return true;
	}
	double dNum = 0.0;
	if ( _ParseNumber( v, dNum ) ) {
		if ( dNum != 0.0 )
			return false;   // a non-zero length needs a unit
		len = hm_css_len::Px( 0 );
		return true;
	}
	// number + unit
	size_t i = 0;
	if ( v[ i ] == _T('-') || v[ i ] == _T('+') )
		++i;
	size_t s = i;
	while ( i < v.size() && ( _istdigit( (unsigned char)v[ i ] ) || v[ i ] == _T('.') ) )
		++i;
	if ( i == s )
		return false;
	dNum = _tcstod( v.substr( 0, i ).c_str(), NULL );
	hm_wxss_string unit = v.substr( i );
	_Trim( unit );
	if ( unit == _T("rpx") ) {
		if ( ctx.m_dDesignWidth <= 0.0 )
			return false;
		len = hm_css_len::Px( ctx.Rpx( dNum ) );
		return true;
	}
	if ( unit == _T("px") ) {
		len = hm_css_len::Px( dNum );
		return true;
	}
	if ( unit == _T("%") ) {
		len = hm_css_len::Pct( dNum );
		return true;
	}
	if ( unit == _T("vh") && ctx.m_dViewportH > 0.0 ) {
		len = hm_css_len::Px( dNum * ctx.m_dViewportH / 100.0 );
		return true;
	}
	if ( unit == _T("vw") && ctx.m_dDesignWidth > 0.0 ) {
		len = hm_css_len::Px( dNum * ctx.m_dDesignWidth / 100.0 );
		return true;
	}
	if ( unit == _T("em") && ctx.m_dFontPx > 0.0 ) {
		len = hm_css_len::Px( dNum * ctx.m_dFontPx );   // of the element's own font size, whatever the declaration order
		return true;
	}
	return false;
}

struct _NAMEDCOLOR { const TCHAR* m_szName; COLORREF m_clr; };
static const _NAMEDCOLOR s_aryNamedColors[] = {
	{ _T("black"), RGB( 0, 0, 0 ) }, { _T("white"), RGB( 255, 255, 255 ) },
	{ _T("red"), RGB( 255, 0, 0 ) }, { _T("green"), RGB( 0, 128, 0 ) },
	{ _T("blue"), RGB( 0, 0, 255 ) }, { _T("gray"), RGB( 128, 128, 128 ) },
	{ _T("grey"), RGB( 128, 128, 128 ) }, { _T("orange"), RGB( 255, 165, 0 ) },
	{ _T("yellow"), RGB( 255, 255, 0 ) }, { _T("purple"), RGB( 128, 0, 128 ) },
	{ _T("pink"), RGB( 255, 192, 203 ) }, { _T("transparent"), RGB( 0, 0, 0 ) },
	{ NULL, 0 } };

static int _HexDigit( TCHAR c ) {
	if ( c >= _T('0') && c <= _T('9') ) return c - _T('0');
	if ( c >= _T('a') && c <= _T('f') ) return c - _T('a') + 10;
	if ( c >= _T('A') && c <= _T('F') ) return c - _T('A') + 10;
	return -1;
}

// 0..1 ( or a percentage ) -> 0..255, the way an 8-bit compositing chain rounds it
static unsigned char _Alpha255( const hm_wxss_string& v ) {
	hm_wxss_string s = v;
	_Trim( s );
	double d = 0.0;
	bool bPct = false;
	if ( !s.empty() && s[ s.size() - 1 ] == _T('%') ) {
		s.erase( s.size() - 1 );
		bPct = true;
	}
	if ( !_ParseNumber( s, d ) || d < 0.0 )
		return 255;
	if ( bPct )
		d /= 100.0;
	if ( d > 1.0 )
		d = 1.0;
	return (unsigned char)( d * 255.0 + 0.5 );
}

bool HMLIB_API hm_wxss_parse_color( const hm_wxss_string& strValue, COLORREF& clr, unsigned char* pAlpha ) {
	hm_wxss_string v = strValue;
	_Trim( v );
	if ( v.empty() || v[ 0 ] == _T('#') ) {
		// #rgb, #rgba, #rrggbb, #rrggbbaa: css color 4 - the 8-digit form measured in the devtools
		const size_t nDigits = v.size() - 1;
		if ( nDigits == 3 || nDigits == 4 || nDigits == 6 || nDigits == 8 ) {
			const int nPer = ( nDigits <= 4 ) ? 1 : 2;
			int ary[ 4 ] = { 0, 0, 0, 0 };
			for ( size_t k = 0; k < nDigits; ++k ) {
				const int d = _HexDigit( v[ 1 + k ] );
				if ( d < 0 )
					return false;
				ary[ k / nPer ] = ( nPer == 1 ) ? d * 17 : ( ( ary[ k / nPer ] << 4 ) | d );
			}
			clr = RGB( ary[ 0 ], ary[ 1 ], ary[ 2 ] );
			if ( pAlpha )
				*pAlpha = ( nDigits == 4 || nDigits == 8 ) ? (unsigned char)ary[ 3 ] : 255;
			return true;
		}
		return false;
	}
	if ( v.compare( 0, 4, _T("rgb(") ) == 0 || v.compare( 0, 5, _T("rgba(") ) == 0 ) {
		size_t off = ( v[ 3 ] == _T('(') ) ? 4 : 5;
		hm_wxss_string inner = v.substr( off );
		if ( !inner.empty() && inner[ inner.size() - 1 ] == _T(')') )
			inner.erase( inner.size() - 1 );   // the closing bracket is not part of the fourth number
		std::vector< hm_wxss_string > parts;
		_SplitTopLevel( inner, _T(','), parts );
		if ( parts.size() < 3 )
			return false;
		double r = 0, g = 0, b = 0;
		if ( !_ParseNumber( parts[ 0 ], r ) || !_ParseNumber( parts[ 1 ], g ) || !_ParseNumber( parts[ 2 ], b ) )
			return false;
		clr = RGB( (int)r, (int)g, (int)b );
		if ( pAlpha )
			*pAlpha = ( off == 5 && parts.size() >= 4 ) ? _Alpha255( parts[ 3 ] ) : 255;   // rgba's fourth number is the transparency
		return true;
	}
	for ( int i = 0; s_aryNamedColors[ i ].m_szName; ++i ) {
		if ( v == s_aryNamedColors[ i ].m_szName ) {
			clr = s_aryNamedColors[ i ].m_clr;
			if ( pAlpha && v == _T("transparent") )
				*pAlpha = 0;
			return true;
		}
	}
	return false;
}

// 1-4 value shorthand -> left / top / right / bottom ( CSS order )
static bool _ParseEdges( const hm_wxss_string& strValue, const hm_wxss_ctx& ctx, hm_css_edges& edges ) {
	std::vector< hm_wxss_string > parts;
	_SplitTopLevel( strValue, _T(' '), parts );
	if ( parts.empty() || parts.size() > 4 )
		return false;
	hm_css_len v[ 4 ];
	for ( size_t i = 0; i < parts.size(); ++i ) {
		if ( !hm_wxss_parse_len( parts[ i ], ctx, v[ i ] ) )
			return false;
	}
	if ( parts.size() == 1 ) {
		edges.m_left = edges.m_top = edges.m_right = edges.m_bottom = v[ 0 ];
	} else if ( parts.size() == 2 ) {
		edges.m_top = edges.m_bottom = v[ 0 ];
		edges.m_left = edges.m_right = v[ 1 ];
	} else if ( parts.size() == 3 ) {
		edges.m_top = v[ 0 ];
		edges.m_left = edges.m_right = v[ 1 ];
		edges.m_bottom = v[ 2 ];
	} else {
		edges.m_top = v[ 0 ];
		edges.m_right = v[ 1 ];
		edges.m_bottom = v[ 2 ];
		edges.m_left = v[ 3 ];
	}
	return true;
}

static hm_wxss_string _Lower( const hm_wxss_string& s ) {
	hm_wxss_string r = s;
	for ( size_t i = 0; i < r.size(); ++i )
		r[ i ] = (TCHAR)_totlower( (unsigned char)r[ i ] );
	return r;
}

// the picture a background value names: "url( ... )" with its quotes off. empty
// = none, or more than a url follows it in a shorthand ( not supported: a
// closing bracket, or - unquoted - a blank, which an svg data url has inside )
static hm_wxss_string _UrlPayload( const hm_wxss_string& value ) {
	if ( value.size() < 6 || value.compare( 0, 4, _T("url(") ) != 0 || value[ value.size() - 1 ] != _T(')') )
		return hm_wxss_string();
	hm_wxss_string r = value.substr( 4, value.size() - 5 );
	_Trim( r );
	bool bQuoted = false;
	if ( r.size() >= 2 && ( r[ 0 ] == _T('"') || r[ 0 ] == _T('\'') ) && r[ r.size() - 1 ] == r[ 0 ] ) {
		r = r.substr( 1, r.size() - 2 );
		_Trim( r );
		bQuoted = true;
	}
	if ( r.empty() || r.find( _T(')') ) != hm_wxss_string::npos )
		return hm_wxss_string();
	if ( !bQuoted && r.find_first_of( _T(" \t") ) != hm_wxss_string::npos )
		return hm_wxss_string();
	return r;
}

// what the background shorthand resets when it does not name them
static void _ResetBgFit( hm_css_style& style ) {
	style.m_eBgSize = HM_CSS_BG_SIZE_AUTO;
	style.m_bgSize[ 0 ] = style.m_bgSize[ 1 ] = hm_css_len::Auto();
	style.m_bgPos[ 0 ] = style.m_bgPos[ 1 ] = hm_css_len::Pct( 0 );
	style.m_eBgRepeat = HM_CSS_BG_TILE;
}

// background-size: contain | cover | auto | <length> | <percentage>, once or twice
// background-size / mask-size: contain | cover | one or two of auto and a length
static bool _ParseSizeInto( const hm_wxss_string& value, const hm_wxss_ctx& ctx, HM_CSS_BG_SIZE& eSize, hm_css_len* size ) {
	if ( value == _T("contain") ) {
		eSize = HM_CSS_BG_SIZE_CONTAIN;
		return true;
	}
	if ( value == _T("cover") ) {
		eSize = HM_CSS_BG_SIZE_COVER;
		return true;
	}
	std::vector< hm_wxss_string > parts;
	_SplitTopLevel( value, _T(' '), parts );
	if ( parts.empty() || parts.size() > 2 )
		return false;
	hm_css_len lens[ 2 ];
	for ( size_t i = 0; i < parts.size(); ++i ) {
		if ( parts[ i ] == _T("auto") )
			lens[ i ] = hm_css_len::Auto();
		else if ( !hm_wxss_parse_len( parts[ i ], ctx, lens[ i ] ) || lens[ i ].IsAuto() || lens[ i ].HasOffset() )
			return false;
	}
	size[ 0 ] = lens[ 0 ];
	size[ 1 ] = ( parts.size() > 1 ) ? lens[ 1 ] : hm_css_len::Auto();
	eSize = ( size[ 0 ].IsAuto() && size[ 1 ].IsAuto() ) ? HM_CSS_BG_SIZE_AUTO : HM_CSS_BG_SIZE_LENGTHS;
	return true;
}

static bool _ParseBgSize( const hm_wxss_string& value, const hm_wxss_ctx& ctx, hm_css_style& style ) {
	return _ParseSizeInto( value, ctx, style.m_eBgSize, style.m_bgSize );
}

// background-position: one or two values, a keyword being the percentage it
// stands for ( center 50 %, right / bottom 100 % ); one value leaves the other
// axis centred
static bool _ParsePosInto( const hm_wxss_string& value, const hm_wxss_ctx& ctx, hm_css_len* pos ) {
	std::vector< hm_wxss_string > parts;
	_SplitTopLevel( value, _T(' '), parts );
	if ( parts.empty() || parts.size() > 2 )
		return false;
	hm_css_len lens[ 2 ];
	int nAxis[ 2 ] = { 0, 0 };   // 1 = x only ( left / right ), 2 = y only ( top / bottom )
	for ( size_t i = 0; i < parts.size(); ++i ) {
		const hm_wxss_string& p = parts[ i ];
		if ( p == _T("left") ) {
			lens[ i ] = hm_css_len::Pct( 0 );
			nAxis[ i ] = 1;
		} else if ( p == _T("right") ) {
			lens[ i ] = hm_css_len::Pct( 100 );
			nAxis[ i ] = 1;
		} else if ( p == _T("center") ) {
			lens[ i ] = hm_css_len::Pct( 50 );
		} else if ( p == _T("top") ) {
			lens[ i ] = hm_css_len::Pct( 0 );
			nAxis[ i ] = 2;
		} else if ( p == _T("bottom") ) {
			lens[ i ] = hm_css_len::Pct( 100 );
			nAxis[ i ] = 2;
		} else if ( !hm_wxss_parse_len( p, ctx, lens[ i ] ) || lens[ i ].IsAuto() || lens[ i ].HasOffset() ) {
			return false;
		}
	}
	if ( parts.size() == 1 ) {
		if ( nAxis[ 0 ] == 2 ) {
			pos[ 0 ] = hm_css_len::Pct( 50 );
			pos[ 1 ] = lens[ 0 ];
		} else {
			pos[ 0 ] = lens[ 0 ];
			pos[ 1 ] = hm_css_len::Pct( 50 );
		}
		return true;
	}
	if ( nAxis[ 0 ] == 2 && nAxis[ 1 ] == 1 ) {   // "top left": keyword pairs may come in either order
		pos[ 0 ] = lens[ 1 ];
		pos[ 1 ] = lens[ 0 ];
		return true;
	}
	if ( nAxis[ 0 ] == 2 || nAxis[ 1 ] == 1 )
		return false;
	pos[ 0 ] = lens[ 0 ];
	pos[ 1 ] = lens[ 1 ];
	return true;
}

static bool _ParseBgPos( const hm_wxss_string& value, const hm_wxss_ctx& ctx, hm_css_style& style ) {
	return _ParsePosInto( value, ctx, style.m_bgPos );
}

static bool _ParseBgRepeat( const hm_wxss_string& value, HM_CSS_BG_REPEAT& eRepeat );

// a mask shorthand ( "-webkit-mask: url(..) no-repeat 50% 50%" ): the url, the
// repeat keyword, the rest is the position - in any order
static bool _ParseMask( const hm_wxss_string& value, const hm_wxss_ctx& ctx, hm_css_style& style ) {
	std::vector< hm_wxss_string > parts;
	_SplitTopLevel( value, _T(' '), parts );
	hm_wxss_string strPos;
	hm_css_len pos[ 2 ];
	bool bOk = true;
	style.m_eMaskSize = HM_CSS_BG_SIZE_AUTO;   // the shorthand resets the longhands ( css )
	style.m_maskSize[ 0 ] = style.m_maskSize[ 1 ] = hm_css_len::Auto();
	style.m_eMaskRepeat = HM_CSS_BG_TILE;
	style.m_maskPos[ 0 ] = style.m_maskPos[ 1 ] = hm_css_len::Pct( 0 );
	for ( size_t i = 0; i < parts.size() && bOk; ++i ) {
		if ( parts[ i ].compare( 0, 4, _T("url(") ) == 0 )
			style.m_strMaskImage = _UrlPayload( parts[ i ] );
		else if ( parts[ i ] == _T("/") )
			;   // "center / contain": the slash between the position and the size
		else if ( parts[ i ] == _T("contain") || parts[ i ] == _T("cover") )
			style.m_eMaskSize = ( parts[ i ] == _T("contain") ) ? HM_CSS_BG_SIZE_CONTAIN : HM_CSS_BG_SIZE_COVER;
		else if ( _ParseBgRepeat( parts[ i ], style.m_eMaskRepeat ) )
			;
		else if ( parts[ i ] == _T("none") )
			style.m_strMaskImage.clear();
		else if ( parts[ i ] == _T("center") || parts[ i ] == _T("left") || parts[ i ] == _T("right")
		          || parts[ i ] == _T("top") || parts[ i ] == _T("bottom") || parts[ i ].find( _T('%') ) != hm_wxss_string::npos
		          || hm_wxss_parse_len( parts[ i ], ctx, pos[ 0 ] ) )
			strPos += ( strPos.empty() ? _T("") : _T(" ") ) + parts[ i ];
		else
			bOk = false;
	}
	if ( bOk && !strPos.empty() )
		bOk = _ParsePosInto( strPos, ctx, style.m_maskPos );
	return bOk;
}

static bool _ParseBgRepeat( const hm_wxss_string& value, HM_CSS_BG_REPEAT& eRepeat ) {
	if ( value == _T("repeat") )
		eRepeat = HM_CSS_BG_TILE;
	else if ( value == _T("no-repeat") )
		eRepeat = HM_CSS_BG_TILE_NO;
	else if ( value == _T("repeat-x") )
		eRepeat = HM_CSS_BG_TILE_X;
	else if ( value == _T("repeat-y") )
		eRepeat = HM_CSS_BG_TILE_Y;
	else
		return false;
	return true;
}

// transform: the engine applies translate( x [, y] ) / translateX / translateY
// ( step 4-4 ). a function after the translate ( scale, rotate ... ) is
// ignored and named in the diagnostics; one before it would turn the vector -
// then nothing of the declaration applies. false = not applied
// rotate( <angle> ) as whole quarter turns: deg / rad / grad / turn; false for
// a fraction of a quarter or anything else
static bool _RotateQuarters( const hm_wxss_string& strArgs, int& nQuarter ) {
	hm_wxss_string v = strArgs;
	_Trim( v );
	size_t i = ( !v.empty() && ( v[ 0 ] == _T('-') || v[ 0 ] == _T('+') ) ) ? 1 : 0;
	const size_t s = i;
	while ( i < v.size() && ( _istdigit( (unsigned char)v[ i ] ) || v[ i ] == _T('.') ) )
		++i;
	if ( i == s )
		return false;
	const double dNum = _tcstod( v.substr( 0, i ).c_str(), NULL );
	hm_wxss_string unit = v.substr( i );
	_Trim( unit );
	unit = _Lower( unit );
	double dTurns = 0.0;
	if ( unit == _T("deg") )
		dTurns = dNum / 360.0;
	else if ( unit == _T("rad") )
		dTurns = dNum / 6.283185307179586;
	else if ( unit == _T("grad") )
		dTurns = dNum / 400.0;
	else if ( unit == _T("turn") )
		dTurns = dNum;
	else
		return false;
	const double dQuarters = dTurns * 4.0;
	if ( fabs( dQuarters - floor( dQuarters + 0.5 ) ) > 1e-6 )
		return false;
	nQuarter = (int)floor( dQuarters + 0.5 );
	return true;
}

static bool _ParseTransform( const hm_wxss_string& value, const hm_wxss_ctx& ctx, hm_css_transform& xf,
                             std::vector< std::string >* pDiagnostics ) {
	xf = hm_css_transform();
	if ( value == _T("none" ) )
		return true;
	bool bHaveTranslate = false;
	int nQuarter = 0;
	size_t i = 0;
	while ( i < value.size() ) {
		while ( i < value.size() && _IsSpace( value[ i ] ) )
			++i;
		if ( i >= value.size() )
			break;
		const size_t nName = i;
		while ( i < value.size() && _istalpha( (unsigned char)value[ i ] ) )
			++i;
		const hm_wxss_string strFn = _Lower( value.substr( nName, i - nName ) );
		while ( i < value.size() && _IsSpace( value[ i ] ) )
			++i;
		if ( strFn.empty() || i >= value.size() || value[ i ] != _T( '(' ) ) {
			xf.m_bUnsupported = true;
			return false;
		}
		size_t j = i + 1;   // to the matching bracket
		int nDepth = 1;
		while ( j < value.size() && nDepth > 0 ) {
			if ( value[ j ] == _T( '(' ) )
				++nDepth;
			else if ( value[ j ] == _T( ')' ) )
				--nDepth;
			++j;
		}
		if ( nDepth != 0 ) {
			xf.m_bUnsupported = true;
			return false;
		}
		const hm_wxss_string strArgs = value.substr( i + 1, j - i - 2 );
		i = j;
		const bool bX = ( strFn == _T( "translatex" ) ), bY = ( strFn == _T( "translatey" ) );
		if ( strFn == _T( "translate" ) || bX || bY ) {
			std::vector< hm_wxss_string > args;
			_SplitTopLevel( strArgs, _T( ',' ), args );
			hm_css_len lx, ly;
			bool bOk = bHaveTranslate == false && !args.empty() && args.size() <= 2 && !( ( bX || bY ) && args.size() > 1 )
			           && hm_wxss_parse_len( args[ 0 ], ctx, lx ) && lx.IsDefinite();
			if ( bOk && args.size() > 1 )
				bOk = hm_wxss_parse_len( args[ 1 ], ctx, ly ) && ly.IsDefinite();
			if ( !bOk ) {
				xf.m_bUnsupported = true;
				return false;
			}
			if ( bY ) {
				xf.m_x = hm_css_len::Px( 0 );
				xf.m_y = lx;
			} else if ( bX ) {
				xf.m_x = lx;
				xf.m_y = hm_css_len::Px( 0 );
			} else {
				xf.m_x = lx;
				xf.m_y = ( args.size() > 1 ) ? ly : hm_css_len::Px( 0 );
			}
			bHaveTranslate = true;
		} else if ( strFn == _T( "rotate" ) && xf.m_nRotateQuarter == 0 && !bHaveTranslate && _RotateQuarters( strArgs, nQuarter ) ) {
			// rotate( 90deg ): a whole quarter turn is exact for a leaf box the
			// painter draws as one rect ( its rect comes out with the sides
			// swapped ); any other angle, or a second rotate, is not done
			xf.m_nRotateQuarter = nQuarter;
		} else if ( !bHaveTranslate ) {
			xf.m_bUnsupported = true;   // before the translate: the vector would turn
			return false;
		} else if ( pDiagnostics ) {
			std::string s = "transform: ";
			s += _Narrow( strFn );
			s += "( ... ) ignored ( not done )";
			pDiagnostics->push_back( s );
		}
	}
	return true;
}

// ---- border ( css ): the shorthand in any order with every part optional, the
// 1-4 value spread of border-width / -style / -color, the per-edge shorthands.
// dashed / dotted are the painter's ( roadmap step 6 ); a width counts only where
// the style is not none
static bool _ParseBorderStyle( const hm_wxss_string& v, HM_CSS_BORDER_STYLE& e ) {
	if ( v == _T("none") || v == _T("hidden") ) e = HM_CSS_BORDER_NONE;
	else if ( v == _T("solid") ) e = HM_CSS_BORDER_SOLID;
	else if ( v == _T("dashed") ) e = HM_CSS_BORDER_DASHED;
	else if ( v == _T("dotted") ) e = HM_CSS_BORDER_DOTTED;
	else if ( v == _T("double") ) e = HM_CSS_BORDER_DOUBLE;
	else if ( v == _T("groove") ) e = HM_CSS_BORDER_GROOVE;
	else if ( v == _T("ridge") ) e = HM_CSS_BORDER_RIDGE;
	else if ( v == _T("inset") ) e = HM_CSS_BORDER_INSET;
	else if ( v == _T("outset") ) e = HM_CSS_BORDER_OUTSET;
	else
		return false;
	return true;
}

// a border width: a length, or thin / medium / thick ( css: 1 / 3 / 5 px )
static bool _ParseBorderWidth( const hm_wxss_string& v, const hm_wxss_ctx& ctx, hm_css_len& len ) {
	if ( v == _T("thin") ) len = hm_css_len::Px( 1.0 );
	else if ( v == _T("medium") ) len = hm_css_len::Px( 3.0 );
	else if ( v == _T("thick") ) len = hm_css_len::Px( 5.0 );
	else if ( !hm_wxss_parse_len( v, ctx, len ) || !len.IsPx() )
		return false;
	return len.m_dValue >= 0.0;
}

// "border: 1px solid red" / "border-bottom: 1rpx solid rgba(..)": every part
// optional, any order. what is not written stays as it was ( the shorthand's
// own defaults - medium, none, currentColor - are the initial values )
static bool _ParseBorderShorthand( const hm_wxss_string& value, const hm_wxss_ctx& ctx,
                                   hm_css_len& w, bool& bW, HM_CSS_BORDER_STYLE& e, bool& bE, hm_css_color& clr, bool& bClr ) {
	std::vector< hm_wxss_string > parts;
	_SplitTopLevel( value, _T(' '), parts );
	bW = bE = bClr = false;
	for ( size_t i = 0; i < parts.size(); ++i ) {
		const hm_wxss_string& v = parts[ i ];
		if ( v.empty() )
			continue;
		if ( !bW && _ParseBorderWidth( v, ctx, w ) ) {
			bW = true;
			continue;
		}
		if ( !bE && _ParseBorderStyle( v, e ) ) {
			bE = true;
			continue;
		}
		COLORREF c = 0;
		unsigned char a = 255;
		if ( !bClr && hm_wxss_parse_color( v, c, &a ) ) {
			clr = hm_css_color( c, a );
			bClr = true;
			continue;
		}
		return false;
	}
	return bW || bE || bClr;
}

// the css 1-4 value spread ( top, right, bottom, left )
static void _Spread4( const std::vector< hm_wxss_string >& parts, int ary[ 4 ] ) {
	ary[ 0 ] = 0;
	ary[ 1 ] = ( parts.size() > 1 ) ? 1 : 0;
	ary[ 2 ] = ( parts.size() > 2 ) ? 2 : 0;
	ary[ 3 ] = ( parts.size() > 3 ) ? 3 : ( ( parts.size() > 1 ) ? 1 : 0 );
}

// border-width / -style / -color, border-top(-width/-style/-color) .. : nEdge < 0 = all edges
static bool _ApplyBorderNamed( const hm_wxss_string& name, const hm_wxss_string& value, const hm_wxss_ctx& ctx, hm_css_style& style ) {
	static const TCHAR* s_arySides[] = { _T("top"), _T("right"), _T("bottom"), _T("left") };
	int nEdge = -1;
	hm_wxss_string strWhat = name.substr( 7 );   // after "border-"
	for ( int i = 0; i < 4; ++i ) {
		if ( strWhat.compare( 0, _tcslen( s_arySides[ i ] ), s_arySides[ i ] ) == 0
		     && ( strWhat.size() == _tcslen( s_arySides[ i ] ) || strWhat[ _tcslen( s_arySides[ i ] ) ] == _T('-') ) ) {
			nEdge = i;
			strWhat.erase( 0, _tcslen( s_arySides[ i ] ) + ( strWhat.size() > _tcslen( s_arySides[ i ] ) ? 1 : 0 ) );
			break;
		}
	}
	if ( strWhat.empty() ) {
		// border-top / -right / -bottom / -left: the one-edge shorthand
		if ( nEdge < 0 )
			return false;
		if ( value == _T("none") || value == _T("0") ) {
			style.m_border.m_styles[ nEdge ] = HM_CSS_BORDER_NONE;
			return true;
		}
		hm_css_len w;
		bool bW = false, bE = false, bClr = false;
		HM_CSS_BORDER_STYLE e = HM_CSS_BORDER_NONE;
		hm_css_color clr;
		if ( !_ParseBorderShorthand( value, ctx, w, bW, e, bE, clr, bClr ) )
			return false;
		if ( bW ) style.m_border.m_widths[ nEdge ] = w;
		if ( bE ) style.m_border.m_styles[ nEdge ] = e;
		if ( bClr ) style.m_border.m_colors[ nEdge ] = clr;
		else if ( bW || bE ) style.m_border.m_colors[ nEdge ] = style.m_clrText;   // currentColor
		return true;
	}
	std::vector< hm_wxss_string > parts;
	_SplitTopLevel( value, _T(' '), parts );
	if ( parts.empty() || parts.size() > 4 )
		return false;
	int ary[ 4 ];
	_Spread4( parts, ary );
	if ( strWhat == _T("width") ) {
		hm_css_len lens[ 4 ];
		for ( size_t i = 0; i < parts.size(); ++i ) {
			if ( !_ParseBorderWidth( parts[ i ], ctx, lens[ i ] ) )
				return false;
		}
		for ( int k = 0; k < 4; ++k ) {
			if ( nEdge < 0 || nEdge == k )
				style.m_border.m_widths[ k ] = lens[ ary[ k ] ];
		}
		if ( nEdge >= 0 )
			style.m_border.m_widths[ nEdge ] = lens[ 0 ];
		return true;
	}
	if ( strWhat == _T("style") ) {
		HM_CSS_BORDER_STYLE es[ 4 ];
		for ( size_t i = 0; i < parts.size(); ++i ) {
			if ( !_ParseBorderStyle( parts[ i ], es[ i ] ) )
				return false;
		}
		for ( int k = 0; k < 4; ++k ) {
			if ( nEdge < 0 || nEdge == k )
				style.m_border.m_styles[ k ] = es[ ary[ k ] ];
		}
		if ( nEdge >= 0 )
			style.m_border.m_styles[ nEdge ] = es[ 0 ];
		return true;
	}
	if ( strWhat == _T("color") ) {
		hm_css_color clrs[ 4 ];
		for ( size_t i = 0; i < parts.size(); ++i ) {
			COLORREF c = 0;
			unsigned char a = 255;
			if ( parts[ i ] == _T("currentColor") ) {
				clrs[ i ] = style.m_clrText;
				continue;
			}
			if ( !hm_wxss_parse_color( parts[ i ], c, &a ) )
				return false;
			clrs[ i ] = hm_css_color( c, a );
		}
		for ( int k = 0; k < 4; ++k ) {
			if ( nEdge < 0 || nEdge == k )
				style.m_border.m_colors[ k ] = clrs[ ary[ k ] ];
		}
		if ( nEdge >= 0 )
			style.m_border.m_colors[ nEdge ] = clrs[ 0 ];
		return true;
	}
	return false;
}

// ---- linear-gradient( [ <angle> , ] <stop> [, <stop>]* ): the angle Ndeg or
// "to top / right / bottom / left [ .. ]" ( css: 0 = to top, clockwise ); a
// stop is a colour with an optional position in percent. a stop without one
// is spread evenly between its neighbours ( the first at 0, the last at 100 )
static bool _ParseLinearGradient( const hm_wxss_string& strValue, hm_css_gradient& out ) {
	if ( strValue.compare( 0, 16, _T("linear-gradient(") ) != 0 )
		return false;
	hm_wxss_string inner = strValue.substr( 16 );
	if ( !inner.empty() && inner[ inner.size() - 1 ] == _T(')') )
		inner.erase( inner.size() - 1 );
	std::vector< hm_wxss_string > parts;
	_SplitTopLevel( inner, _T(','), parts );
	if ( parts.size() < 2 )
		return false;
	out = hm_css_gradient();
	size_t nFirst = 0;
	hm_wxss_string head = parts[ 0 ];
	_Trim( head );
	bool bAngle = false;
	if ( head.size() >= 2 && head.compare( 0, 2, _T("to") ) == 0 && ( head.size() == 2 || _IsSpace( head[ 2 ] ) ) ) {
		// the keywords: to top = 0, to right = 90, to bottom = 180, to left = 270;
		// two words name the corner: the diagonal through the box's centre
		std::vector< hm_wxss_string > words;
		_SplitTopLevel( head.substr( 2 ), _T(' '), words );
		double dx = 0.0, dy = 0.0;
		for ( size_t i = 0; i < words.size(); ++i ) {
			if ( words[ i ] == _T("top") ) dy -= 1.0;
			else if ( words[ i ] == _T("bottom") ) dy += 1.0;
			else if ( words[ i ] == _T("left") ) dx -= 1.0;
			else if ( words[ i ] == _T("right") ) dx += 1.0;
			else
				return false;
		}
		if ( dx == 0.0 && dy == 0.0 )
			return false;
		out.m_dAngle = atan2( dx, -dy ) * 180.0 / 3.14159265358979323846;
		if ( out.m_dAngle < 0.0 )
			out.m_dAngle += 360.0;
		bAngle = true;
	} else if ( head.size() > 3 && head.compare( head.size() - 3, 3, _T("deg") ) == 0 ) {
		if ( !_ParseNumber( head.substr( 0, head.size() - 3 ), out.m_dAngle ) )
			return false;
		bAngle = true;
	}
	if ( bAngle )
		nFirst = 1;
	if ( parts.size() - nFirst < 2 )
		return false;
	for ( size_t i = nFirst; i < parts.size(); ++i ) {
		std::vector< hm_wxss_string > toks;
		_SplitTopLevel( parts[ i ], _T(' '), toks );
		hm_css_gradient_stop stop;
		bool bClr = false;
		for ( size_t k = 0; k < toks.size(); ++k ) {
			if ( toks[ k ].empty() )
				continue;
			if ( !bClr ) {
				COLORREF c = 0;
				unsigned char a = 255;
				if ( !hm_wxss_parse_color( toks[ k ], c, &a ) )
					return false;
				stop.m_clr = hm_css_color( c, a );
				bClr = true;
			} else {
				hm_wxss_string p = toks[ k ];
				if ( !p.empty() && p[ p.size() - 1 ] == _T('%') )
					p.erase( p.size() - 1 );
				if ( !_ParseNumber( p, stop.m_dPos ) )
					return false;
			}
		}
		if ( !bClr )
			return false;
		out.m_stops.push_back( stop );
	}
	// the stops without a position ( css ): the first sits at 0, the last at 100,
	// one between two that have one is spread evenly
	if ( out.m_stops.front().m_dPos < 0.0 )
		out.m_stops.front().m_dPos = 0.0;
	if ( out.m_stops.back().m_dPos < 0.0 )
		out.m_stops.back().m_dPos = 100.0;
	for ( size_t i = 1; i < out.m_stops.size(); ) {
		if ( out.m_stops[ i ].m_dPos >= 0.0 ) {
			++i;
			continue;
		}
		size_t j = i;
		while ( j < out.m_stops.size() && out.m_stops[ j ].m_dPos < 0.0 )
			++j;
		const double dFrom = out.m_stops[ i - 1 ].m_dPos, dTo = out.m_stops[ j ].m_dPos;
		for ( size_t k = i; k < j; ++k )
			out.m_stops[ k ].m_dPos = dFrom + ( dTo - dFrom ) * (double)( k - i + 1 ) / (double)( j - i + 1 );
		i = j;
	}
	return true;
}

bool HMLIB_API hm_wxss_apply_declaration( const hm_wxss_string& strName, const hm_wxss_string& strValue,
                                           const hm_wxss_ctx& ctx, hm_css_style& style,
                                           std::vector< std::string>* pDiagnostics ) {
	hm_wxss_string name = _Lower( strName );
	hm_wxss_string value;
	if ( !_ResolveVar( strValue, ctx.m_pVars, value ) )
		return false;
	_Trim( value );
	bool bOk = true;
	if ( name == _T("display") ) {
		// inline-block is a block box that keeps its content width ( the mini
		// button, measured: its width is the text plus the padding )
		style.m_bInlineBlock = ( value == _T("inline-block") );
		if ( value == _T("flex") ) style.m_eDisplay = HM_CSS_DISPLAY_FLEX;
		else if ( value == _T("none") ) style.m_eDisplay = HM_CSS_DISPLAY_NONE;
		else if ( value == _T("block") || value == _T("inline") || value == _T("inline-block") || value == _T("-webkit-box") ) {
			// -webkit-box is the line-clamp pair's container: a block here ( its
			// text gets one line and an ellipsis )
			style.m_eDisplay = HM_CSS_DISPLAY_BLOCK;
		}
		else bOk = false;
	} else if ( name == _T("flex-direction") ) {
		if ( value == _T("row") ) style.m_eFlexDirection = HM_CSS_FLEX_ROW;
		else if ( value == _T("row-reverse") ) style.m_eFlexDirection = HM_CSS_FLEX_ROW_REVERSE;
		else if ( value == _T("column") ) style.m_eFlexDirection = HM_CSS_FLEX_COLUMN;
		else if ( value == _T("column-reverse") ) style.m_eFlexDirection = HM_CSS_FLEX_COLUMN_REVERSE;
		else bOk = false;
	} else if ( name == _T("justify-content") ) {
		if ( value == _T("flex-start") || value == _T("start") ) style.m_eJustifyContent = HM_CSS_JUSTIFY_START;
		else if ( value == _T("flex-end") || value == _T("end") ) style.m_eJustifyContent = HM_CSS_JUSTIFY_END;
		else if ( value == _T("center") ) style.m_eJustifyContent = HM_CSS_JUSTIFY_CENTER;
		else if ( value == _T("space-between") ) style.m_eJustifyContent = HM_CSS_JUSTIFY_BETWEEN;
		else if ( value == _T("space-around") ) style.m_eJustifyContent = HM_CSS_JUSTIFY_AROUND;
		else bOk = false;
	} else if ( name == _T("align-items") ) {
		if ( value == _T("stretch") ) style.m_eAlignItems = HM_CSS_ALIGN_STRETCH;
		else if ( value == _T("flex-start") || value == _T("start") ) style.m_eAlignItems = HM_CSS_ALIGN_START;
		else if ( value == _T("flex-end") || value == _T("end") ) style.m_eAlignItems = HM_CSS_ALIGN_END;
		else if ( value == _T("center") ) style.m_eAlignItems = HM_CSS_ALIGN_CENTER;
		else if ( value == _T("baseline") ) style.m_eAlignItems = HM_CSS_ALIGN_BASELINE;
		else bOk = false;
	} else if ( name == _T("flex-wrap") ) {
		if ( value == _T("nowrap") ) style.m_eFlexWrap = HM_CSS_WRAP_NOWRAP;
		else if ( value == _T("wrap") ) style.m_eFlexWrap = HM_CSS_WRAP;
		else if ( value == _T("wrap-reverse") ) style.m_eFlexWrap = HM_CSS_WRAP_REVERSE;
		else bOk = false;
	} else if ( name == _T("align-content") ) {
		if ( value == _T("normal") || value == _T("stretch") ) style.m_eAlignContent = HM_CSS_ALIGN_CONTENT_NORMAL;
		else if ( value == _T("flex-start") || value == _T("start") ) style.m_eAlignContent = HM_CSS_ALIGN_CONTENT_START;
		else if ( value == _T("flex-end") || value == _T("end") ) style.m_eAlignContent = HM_CSS_ALIGN_CONTENT_END;
		else if ( value == _T("center") ) style.m_eAlignContent = HM_CSS_ALIGN_CONTENT_CENTER;
		else if ( value == _T("space-between") ) style.m_eAlignContent = HM_CSS_ALIGN_CONTENT_BETWEEN;
		else if ( value == _T("space-around") ) style.m_eAlignContent = HM_CSS_ALIGN_CONTENT_AROUND;
		else bOk = false;
	} else if ( name == _T("gap") || name == _T("row-gap") || name == _T("column-gap") ) {
		// gap: <row> [<column>]: one value sets both ( css names the physical
		// axes ); normal = auto = 0
		hm_wxss_string v;
		std::vector< hm_wxss_string > parts;
		hm_css_len lRow, lCol;
		if ( !_ResolveVar( value, ctx.m_pVars, v ) ) {
			bOk = false;
		} else {
			_SplitTopLevel( v, _T( ' ' ), parts );
			if ( parts.size() == 1 && parts[ 0 ] == _T("normal") ) {
				lRow = lCol = hm_css_len::Auto();
			} else if ( parts.empty() || parts.size() > 2 || !hm_wxss_parse_len( parts[ 0 ], ctx, lRow ) || !lRow.IsDefinite() ) {
				bOk = false;
			} else {
				lCol = lRow;
				if ( parts.size() == 2 && ( !hm_wxss_parse_len( parts[ 1 ], ctx, lCol ) || !lCol.IsDefinite() ) )
					bOk = false;
			}
			if ( bOk ) {
				if ( name == _T("gap") || name == _T("row-gap") )
					style.m_rowGap = lRow;
				if ( name == _T("gap") || name == _T("column-gap") )
					style.m_columnGap = lCol;
			}
		}
	} else if ( name == _T("position") ) {
		if ( value == _T("static") ) style.m_ePosition = HM_CSS_POSITION_STATIC;
		else if ( value == _T("relative") ) style.m_ePosition = HM_CSS_POSITION_RELATIVE;
		else if ( value == _T("absolute") ) style.m_ePosition = HM_CSS_POSITION_ABSOLUTE;
		else if ( value == _T("fixed") ) style.m_ePosition = HM_CSS_POSITION_FIXED;
		else bOk = false;
	} else if ( name == _T("z-index") ) {
		// an integer ( negative too ) or auto; only a positioned box reads it ( css: on a static one it is nothing )
		if ( value == _T("auto") ) {
			style.m_nZIndex = 0;
			style.m_bZAuto = true;
		} else if ( _ParseInt( value, style.m_nZIndex ) ) {
			style.m_bZAuto = false;
		} else {
			bOk = false;
		}
	} else if ( name == _T("box-sizing") ) {
		if ( value == _T("border-box") ) style.m_eBoxSizing = HM_CSS_BORDER_BOX;
		else if ( value == _T("content-box") ) style.m_eBoxSizing = HM_CSS_CONTENT_BOX;
		else bOk = false;
	} else if ( name == _T("overflow") || name == _T("overflow-x") || name == _T("overflow-y") ) {
		HM_CSS_OVERFLOW e;
		if ( value == _T("visible") ) e = HM_CSS_OVERFLOW_VISIBLE;
		else if ( value == _T("hidden") ) e = HM_CSS_OVERFLOW_HIDDEN;
		else if ( value == _T("scroll") || value == _T("auto") ) e = HM_CSS_OVERFLOW_SCROLL;
		else { bOk = false; e = HM_CSS_OVERFLOW_VISIBLE; }
		if ( bOk ) {
			if ( name == _T("overflow") ) style.m_eOverflowX = style.m_eOverflowY = e;
			else if ( name == _T("overflow-x") ) style.m_eOverflowX = e;
			else style.m_eOverflowY = e;
		}
	} else if ( name == _T("white-space") ) {
		if ( value == _T("nowrap") ) style.m_eWhiteSpace = HM_CSS_WHITE_SPACE_NOWRAP;
		else if ( value == _T("normal") ) style.m_eWhiteSpace = HM_CSS_WHITE_SPACE_NORMAL;
		else bOk = false;
	} else if ( name == _T("text-overflow") ) {
		if ( value == _T("ellipsis") ) style.m_bTextEllipsis = true;
		else if ( value == _T("clip") ) style.m_bTextEllipsis = false;
		else bOk = false;
	} else if ( name == _T("content") ) {
		// what a ::before / ::after box holds: none / normal = no box; a string
		// or a url makes the box ( its text / picture is not drawn here )
		if ( value == _T("none") || value == _T("normal") ) {
			style.m_bContentSet = true;
			style.m_bContentNone = true;
			style.m_strContent.clear();
		} else if ( value.size() >= 2 && ( value[ 0 ] == _T('"') || value[ 0 ] == _T('\'') ) && value[ value.size() - 1 ] == value[ 0 ] ) {
			style.m_bContentSet = true;
			style.m_bContentNone = false;
			style.m_strContent = value.substr( 1, value.size() - 2 );
			if ( !style.m_strContent.empty() && pDiagnostics )
				pDiagnostics->push_back( "content: a string is not drawn ( the box is )" );
		} else if ( value.compare( 0, 4, _T("url(") ) == 0 ) {
			style.m_bContentSet = true;
			style.m_bContentNone = false;
			style.m_strContent.clear();
			if ( pDiagnostics )
				pDiagnostics->push_back( "content: url( .. ) is not drawn ( the box is )" );
		} else {
			bOk = false;
		}
	} else if ( name == _T("-webkit-line-clamp") ) {
		// the multi-line clamp ( display: -webkit-box ): the engine lays a text
		// out on one line, so every clamp of one or more lines is an ellipsis
		int nLines = 0;
		if ( value == _T("none") ) {
			style.m_bTextEllipsis = false;
		} else if ( _ParseInt( value, nLines ) && nLines >= 0 ) {
			style.m_bTextEllipsis = ( nLines >= 1 );   // 0 is none
		} else {
			bOk = false;
		}
	} else if ( name == _T("text-align") ) {
		if ( value == _T("left") ) style.m_eTextAlign = HM_CSS_TEXT_ALIGN_LEFT;
		else if ( value == _T("center") ) style.m_eTextAlign = HM_CSS_TEXT_ALIGN_CENTER;
		else if ( value == _T("right") ) style.m_eTextAlign = HM_CSS_TEXT_ALIGN_RIGHT;
		else bOk = false;
	} else if ( name == _T("left") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_left );
	} else if ( name == _T("top") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_top );
	} else if ( name == _T("right") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_right );
	} else if ( name == _T("bottom") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_bottom );
	} else if ( name == _T("width") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_width );
	} else if ( name == _T("height") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_height );
	} else if ( name == _T("min-width") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_minWidth );
	} else if ( name == _T("max-width") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_maxWidth );
	} else if ( name == _T("min-height") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_minHeight );
	} else if ( name == _T("max-height") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_maxHeight );
	} else if ( name == _T("margin") ) {
		bOk = _ParseEdges( value, ctx, style.m_margin );
	} else if ( name == _T("margin-left") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_margin.m_left );
	} else if ( name == _T("margin-top") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_margin.m_top );
	} else if ( name == _T("margin-right") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_margin.m_right );
	} else if ( name == _T("margin-bottom") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_margin.m_bottom );
	} else if ( name == _T("padding") ) {
		bOk = _ParseEdges( value, ctx, style.m_padding );
	} else if ( name == _T("padding-left") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_padding.m_left );
	} else if ( name == _T("padding-top") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_padding.m_top );
	} else if ( name == _T("padding-right") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_padding.m_right );
	} else if ( name == _T("padding-bottom") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_padding.m_bottom );
	} else if ( name == _T("flex") ) {
		// none | <grow> | <grow> <shrink> | <grow> <shrink> <basis>; a bare number is "1 1 0%"
		if ( value == _T("none") ) {
			style.m_dFlexGrow = 0.0;
			style.m_dFlexShrink = 0.0;
			style.m_flexBasis = hm_css_len::Auto();
		} else {
			std::vector< hm_wxss_string > parts;
			_SplitTopLevel( value, _T(' '), parts );
			if ( parts.empty() || parts.size() > 3 ) {
				bOk = false;
			} else {
				double dGrow = 0.0, dShrink = 1.0;
				bOk = _ParseNumber( parts[ 0 ], dGrow );
				if ( bOk && parts.size() >= 2 )
					bOk = _ParseNumber( parts[ 1 ], dShrink );
				if ( bOk ) {
					style.m_dFlexGrow = dGrow;
					style.m_dFlexShrink = dShrink;
					if ( parts.size() == 3 ) {
						hm_css_len basis;
						bOk = hm_wxss_parse_len( parts[ 2 ], ctx, basis );
						if ( bOk )
							style.m_flexBasis = basis;
					} else {
						style.m_flexBasis = hm_css_len::Pct( 0 );
					}
				}
			}
		}
	} else if ( name == _T("flex-grow") ) {
		bOk = _ParseNumber( value, style.m_dFlexGrow );
	} else if ( name == _T("flex-shrink") ) {
		bOk = _ParseNumber( value, style.m_dFlexShrink );
	} else if ( name == _T("flex-basis") ) {
		bOk = hm_wxss_parse_len( value, ctx, style.m_flexBasis );
	} else if ( name == _T("font-size") ) {
		hm_css_len l;
		hm_wxss_ctx ctxInherit = ctx;   // an em in font-size is of the INHERITED size ( css )
		ctxInherit.m_dFontPx = ctx.m_dFontPxParent;
		bOk = hm_wxss_parse_len( value, ctxInherit, l ) && l.IsPx();
		if ( bOk )
			style.m_dFontSize = l.m_dValue;
	} else if ( name == _T("font-family") ) {
		style.m_strFontFamily = value;   // the whole stack: hm_css_resolve_font_family picks the installed one
	} else if ( name == _T("font-style") ) {
		if ( value == _T("italic") || value == _T("oblique") ) style.m_bItalic = true;
		else if ( value == _T("normal") ) style.m_bItalic = false;
		else bOk = false;
	} else if ( name == _T("font-weight") ) {
		if ( value == _T("bold") ) style.m_nFontWeight = 700;
		else if ( value == _T("normal") ) style.m_nFontWeight = 400;
		else {
			double d = 0.0;
			bOk = _ParseNumber( value, d );
			if ( bOk )
				style.m_nFontWeight = (int)d;
		}
	} else if ( name == _T("line-height") ) {
		if ( value == _T("normal") ) {
			style.m_dLineHeight = 0.0;
		} else {
			double d = 0.0;
			if ( _ParseNumber( value, d ) ) {
				// unitless multiplier of the font size
				style.m_dLineHeight = -d;
			} else {
				hm_css_len l;
				bOk = hm_wxss_parse_len( value, ctx, l ) && l.IsPx();
				if ( bOk )
					style.m_dLineHeight = l.m_dValue;
			}
		}
	} else if ( name == _T("color") ) {
		COLORREF clr = 0;
		unsigned char a = 255;
		bOk = hm_wxss_parse_color( value, clr, &a );
		if ( bOk )
			style.m_clrText = hm_css_color( clr, a );
	} else if ( name == _T("background") || name == _T("background-color") ) {
		// the shorthand resets the picture and its placement, the color does not
		const bool bShorthand = ( name == _T("background") );
		if ( value == _T("transparent") ) {
			style.m_bBackground = false;
			if ( bShorthand ) {
				style.m_strBackgroundImage.clear();
				style.m_bGradient = false;
				_ResetBgFit( style );
			}
		} else if ( value.compare( 0, 16, _T("linear-gradient(") ) == 0 ) {
			// the picture of the background is a gradient ( css background-image )
			bOk = _ParseLinearGradient( value, style.m_gradient );
			if ( bOk ) {
				style.m_bGradient = true;
				style.m_strBackgroundImage.clear();
				_ResetBgFit( style );
			}
		} else if ( value.compare( 0, 4, _T("url(") ) == 0 ) {
			style.m_strBackgroundImage = _UrlPayload( value );
			_ResetBgFit( style );
			bOk = !style.m_strBackgroundImage.empty();   // a shorthand with more behind the url: not supported
		} else {
			COLORREF clr = 0;
			unsigned char a = 255;
			bOk = hm_wxss_parse_color( value, clr, &a );
			if ( bOk ) {
				style.m_clrBackground = hm_css_color( clr, a );
				style.m_bBackground = true;
				if ( bShorthand ) {
					style.m_strBackgroundImage.clear();
					_ResetBgFit( style );
				}
			}
		}
	} else if ( name == _T("background-image") ) {
		if ( value == _T("none") ) {
			style.m_strBackgroundImage.clear();
			style.m_bGradient = false;
		} else if ( value.compare( 0, 16, _T("linear-gradient(") ) == 0 ) {
			bOk = _ParseLinearGradient( value, style.m_gradient );
			if ( bOk ) {
				style.m_bGradient = true;
				style.m_strBackgroundImage.clear();
			}
		} else if ( value.compare( 0, 4, _T("url(") ) == 0 ) {
			style.m_strBackgroundImage = _UrlPayload( value );
			bOk = !style.m_strBackgroundImage.empty();
		} else
			bOk = false;
	} else if ( name == _T("background-size") ) {
		bOk = _ParseBgSize( value, ctx, style );
	} else if ( name == _T("background-position") ) {
		bOk = _ParseBgPos( value, ctx, style );
	} else if ( name == _T("background-repeat") ) {
		bOk = _ParseBgRepeat( value, style.m_eBgRepeat );
	} else if ( name == _T("-webkit-mask") || name == _T("mask") ) {
		bOk = _ParseMask( value, ctx, style );
	} else if ( name == _T("-webkit-mask-image") || name == _T("mask-image") ) {
		if ( value == _T("none") )
			style.m_strMaskImage.clear();
		else {
			style.m_strMaskImage = _UrlPayload( value );
			bOk = !style.m_strMaskImage.empty();
		}
	} else if ( name == _T("-webkit-mask-size") || name == _T("mask-size") ) {
		bOk = _ParseSizeInto( value, ctx, style.m_eMaskSize, style.m_maskSize );
	} else if ( name == _T("-webkit-mask-position") || name == _T("mask-position") ) {
		bOk = _ParsePosInto( value, ctx, style.m_maskPos );
	} else if ( name == _T("-webkit-mask-repeat") || name == _T("mask-repeat") ) {
		bOk = _ParseBgRepeat( value, style.m_eMaskRepeat );
	} else if ( name == _T("border") ) {
		// the shorthand: all four edges at once, every part optional
		if ( value == _T("none") || value == _T("0") ) {
			for ( int k = 0; k < 4; ++k )
				style.m_border.m_styles[ k ] = HM_CSS_BORDER_NONE;
			bOk = true;
		} else {
			hm_css_len w;
			bool bW = false, bE = false, bClr = false;
			HM_CSS_BORDER_STYLE e = HM_CSS_BORDER_NONE;
			hm_css_color clr;
			bOk = _ParseBorderShorthand( value, ctx, w, bW, e, bE, clr, bClr );
			if ( bOk ) {
				for ( int k = 0; k < 4; ++k ) {
					if ( bW ) style.m_border.m_widths[ k ] = w;
					if ( bE ) style.m_border.m_styles[ k ] = e;
					if ( bClr ) style.m_border.m_colors[ k ] = clr;
					else if ( bW || bE ) style.m_border.m_colors[ k ] = style.m_clrText;   // currentColor
				}
			}
		}
	} else if ( name.compare( 0, 7, _T("border-") ) == 0 && name != _T("border-radius") && name.compare( 0, 12, _T("border-image") ) != 0 ) {
		bOk = _ApplyBorderNamed( name, value, ctx, style );
	} else if ( name == _T("border-radius") ) {
		// 1 - 4 values spread the css way: all; tl / br + tr / bl; tl, tr / bl, br; tl tr br bl
		std::vector< hm_wxss_string > parts;
		_SplitTopLevel( value, _T(' '), parts );
		hm_css_len ary[ 4 ];
		bOk = !parts.empty() && parts.size() <= 4;
		for ( size_t i = 0; bOk && i < parts.size(); ++i )
			bOk = hm_wxss_parse_len( parts[ i ], ctx, ary[ i ] ) && ( ary[ i ].IsPx() || ary[ i ].IsPercent() ) && !ary[ i ].HasOffset();   // "a / b" ( elliptical ) is not supported
		if ( bOk ) {
			style.m_radius[ 0 ] = ary[ 0 ];
			style.m_radius[ 1 ] = ( parts.size() > 1 ) ? ary[ 1 ] : ary[ 0 ];
			style.m_radius[ 2 ] = ( parts.size() > 2 ) ? ary[ 2 ] : ary[ 0 ];
			style.m_radius[ 3 ] = ( parts.size() > 3 ) ? ary[ 3 ] : ( ( parts.size() > 1 ) ? ary[ 1 ] : ary[ 0 ] );
		}
	} else if ( name == _T("opacity") ) {
		bOk = _ParseNumber( value, style.m_dOpacity );
	} else if ( name == _T("transform") ) {
		bOk = _ParseTransform( value, ctx, style.m_transform, pDiagnostics );
	} else if ( name == _T("visibility") ) {
		if ( value == _T("visible") )
			style.m_eVisibility = HM_CSS_VISIBILITY_VISIBLE;
		else if ( value == _T("hidden") )
			style.m_eVisibility = HM_CSS_VISIBILITY_HIDDEN;
		else
			bOk = false;
	} else if ( name == _T("pointer-events") ) {
		if ( value == _T("none") )
			style.m_bNoPointerEvents = true;
		else if ( value == _T("auto") )
			style.m_bNoPointerEvents = false;
		else
			bOk = false;
	} else if ( name == _T("box-shadow") ) {
		style.m_strBoxShadow = value;   // rendering only ( step 2 )
	} else if ( name == _T("font-family") || name == _T("transition") || name == _T("animation")
	            || name == _T("-webkit-box-orient") || name == _T("word-break")
	            || name == _T("animation-fill-mode") || name == _T("animation-iteration-count") ) {
		// known, not part of the layout: accepted silently ( kept out of the diagnostics )
	} else {
		bOk = false;
	}
	if ( !bOk && pDiagnostics ) {
		std::string s = "skipped '";
		s += _Narrow( strName );
		s += ": ";
		s += _Narrow( strValue );
		s += "'";
		pDiagnostics->push_back( s );
	}
	return bOk;
}

//////////////////////////////////////////////////////////////////////////
// parser
static void _ParseDeclarations( const hm_wxss_string& strBody, std::vector< hm_wxss_declaration>& out ) {
	std::vector< hm_wxss_string > decls;
	_SplitTopLevel( strBody, _T(';'), decls );
	for ( size_t i = 0; i < decls.size(); ++i ) {
		// the first top-level ':' splits name / value
		int depth = 0;
		TCHAR quote = 0;
		size_t colon = hm_wxss_string::npos;
		const hm_wxss_string& d = decls[ i ];
		for ( size_t j = 0; j < d.size(); ++j ) {
			TCHAR c = d[ j ];
			if ( quote ) {
				if ( c == quote )
					quote = 0;
				continue;
			}
			if ( c == _T('"') || c == _T('\'') )
				quote = c;
			else if ( c == _T('(' ) )
				++depth;
			else if ( c == _T(')') )
				--depth;
			else if ( c == _T(':') && depth == 0 ) {
				colon = j;
				break;
			}
		}
		if ( colon == hm_wxss_string::npos )
			continue;
		hm_wxss_declaration decl;
		decl.m_strName = d.substr( 0, colon );
		decl.m_strValue = d.substr( colon + 1 );
		_Trim( decl.m_strName );
		_Trim( decl.m_strValue );
		// !important is honored implicitly: later rules win anyway per order
		hm_wxss_string lower = _Lower( decl.m_strValue );
		size_t imp = lower.find( _T("!important") );
		if ( imp != hm_wxss_string::npos ) {
			decl.m_strValue = decl.m_strValue.substr( 0, imp );
			_Trim( decl.m_strValue );
		}
		if ( !decl.m_strName.empty() && !decl.m_strValue.empty() )
			out.push_back( decl );
	}
}

static void _SkipAtRule( const hm_wxss_string& src, size_t& pos, hm_wxss_sheet& sheet, std::vector< std::string>& diags ) {
	// @keyframes name { ... } / @media ... { ... } / @import ...;  - keyframes are kept, the rest skipped
	size_t s = pos;
	size_t brace = src.find( _T('{'), pos );
	size_t semi = src.find( _T(';'), pos );
	if ( brace == hm_wxss_string::npos || ( semi != hm_wxss_string::npos && semi < brace ) ) {
		pos = ( semi == hm_wxss_string::npos ) ? src.size() : semi + 1;
		hm_wxss_string what = src.substr( s, pos - s );
		_Trim( what );
		diags.push_back( "skipped at-rule '" + _Narrow( what ) + "'" );
		return;
	}
	int depth = 0;
	size_t i = brace;
	for ( ; i < src.size(); ++i ) {
		if ( src[ i ] == _T('{') )
			++depth;
		else if ( src[ i ] == _T('}') ) {
			--depth;
			if ( depth == 0 )
				break;
		}
	}
	hm_wxss_string head = src.substr( s, brace - s );
	_Trim( head );
	hm_wxss_string body = ( i < src.size() ) ? src.substr( brace + 1, i - brace - 1 ) : src.substr( brace + 1 );
	if ( head.compare( 0, 10, _T("@keyframes") ) == 0 ) {
		hm_wxss_string name = head.substr( 10 );
		_Trim( name );
		sheet.m_mapKeyframes[ name ] = body;
	} else {
		diags.push_back( "skipped at-rule '" + _Narrow( head ) + "'" );
	}
	pos = ( i < src.size() ) ? i + 1 : src.size();
}

bool HMLIB_API hm_wxss_parse( const TCHAR* szText, hm_wxss_sheet& sheet, const hm_wxss_origin& origin ) {
	if ( !szText )
		return false;
	hm_wxss_string src;
	_StripComments( hm_wxss_string( szText ), src );
	size_t pos = 0;
	bool bBalanced = true;
	while ( pos < src.size() ) {
		TCHAR c = src[ pos ];
		if ( _IsSpace( c ) ) {
			++pos;
			continue;
		}
		if ( c == _T('@') ) {
			_SkipAtRule( src, pos, sheet, sheet.m_containerDiagnostics );
			continue;
		}
		size_t brace = src.find( _T('{'), pos );
		if ( brace == hm_wxss_string::npos )
			break;
		hm_wxss_string selText = src.substr( pos, brace - pos );
		int depth = 1;
		size_t i = brace + 1;
		for ( ; i < src.size(); ++i ) {
			if ( src[ i ] == _T('{') ) ++depth;
			else if ( src[ i ] == _T('}') ) {
				--depth;
				if ( depth == 0 )
					break;
			}
		}
		if ( i >= src.size() ) {
			bBalanced = false;
			break;
		}
		hm_wxss_string body = src.substr( brace + 1, i - brace - 1 );
		hm_wxss_rule rule;
		rule.m_nOrder = sheet.m_nMaxOrder++;
		std::vector< hm_wxss_string > sels;
		_SplitTopLevel( selText, _T(','), sels );
		for ( size_t k = 0; k < sels.size(); ++k ) {
			hm_wxss_selector sel;
			if ( _ParseSelector( sels[ k ], sel ) ) {
				sel.m_uScope = origin.m_uScope;
				bool bClassed = false;   // a tag-name selector is not subject to the isolation
				for ( size_t c = 0; c < sel.m_containerParts.size() && !bClassed; ++c )
					bClassed = !sel.m_containerParts[ c ].m_containerCls.empty();
				sel.m_eReach = ( origin.m_bAlways || !bClassed ) ? HM_WXSS_REACH_ALWAYS
				             : ( origin.m_bShared ? HM_WXSS_REACH_SHARED : HM_WXSS_REACH_SCOPED );
				rule.m_containerSelectors.push_back( sel );
			} else {
				sheet.m_containerDiagnostics.push_back( "skipped selector '" + _Narrow( sels[ k ] ) + "'" );
			}
		}
		_ParseDeclarations( body, rule.m_containerDecls );
		rule.m_bBuiltin = origin.m_bAlways;   // the builtin component styles: not the author's word
		if ( !rule.m_containerSelectors.empty() && !rule.m_containerDecls.empty() )
			sheet.m_containerRules.push_back( rule );
		pos = i + 1;
	}
	return bBalanced;
}

//////////////////////////////////////////////////////////////////////////
// cascade
struct _MatchedRule {
	const hm_wxss_rule* m_pRule;
	int m_nSpecificity;
};
struct _MatchedRuleLess {
	bool operator()( const _MatchedRule& a, const _MatchedRule& b ) const {
		if ( a.m_nSpecificity != b.m_nSpecificity )
			return a.m_nSpecificity < b.m_nSpecificity;
		return a.m_pRule->m_nOrder < b.m_pRule->m_nOrder;
	}
};

HM_CSS_IMG_MODE hm_css_img_mode_of( const TCHAR* szMode ) {
	static const struct { const TCHAR* m_szName; HM_CSS_IMG_MODE m_eMode; } s_ary[] = {
		{ _T( "scaleToFill" ), HM_CSS_IMG_SCALE_TO_FILL }, { _T( "aspectFit" ), HM_CSS_IMG_ASPECT_FIT },
		{ _T( "aspectFill" ), HM_CSS_IMG_ASPECT_FILL }, { _T( "widthFix" ), HM_CSS_IMG_WIDTH_FIX },
		{ _T( "heightFix" ), HM_CSS_IMG_HEIGHT_FIX }, { _T( "top" ), HM_CSS_IMG_TOP },
		{ _T( "bottom" ), HM_CSS_IMG_BOTTOM }, { _T( "center" ), HM_CSS_IMG_CENTER },
		{ _T( "left" ), HM_CSS_IMG_LEFT }, { _T( "right" ), HM_CSS_IMG_RIGHT },
		{ _T( "top left" ), HM_CSS_IMG_TOP_LEFT }, { _T( "top right" ), HM_CSS_IMG_TOP_RIGHT },
		{ _T( "bottom left" ), HM_CSS_IMG_BOTTOM_LEFT }, { _T( "bottom right" ), HM_CSS_IMG_BOTTOM_RIGHT },
	};
	if ( szMode ) {
		for ( size_t i = 0; i < sizeof( s_ary ) / sizeof( s_ary[ 0 ] ); ++i ) {
			if ( _tcscmp( szMode, s_ary[ i ].m_szName ) == 0 )
				return s_ary[ i ].m_eMode;
		}
	}
	return HM_CSS_IMG_SCALE_TO_FILL;
}

// component defaults: block-level stacking for containers, the WeChat image
// default size, text inherits its font. lowest priority ( specificity 0 ).
// an image in widthFix / heightFix leaves the sized-by-the-picture edge open:
// the layout fills it from the picture's ratio ( measured: 100 wide, a 2:1
// picture, is 50 high; a picture that never loads leaves the 240 )
static void _ApplyDefaults( const hm_css_node* pNode, hm_css_style& style ) {
	if ( pNode->m_strTag == _T("image") ) {
		if ( style.m_width.IsAuto() && pNode->m_eImgMode != HM_CSS_IMG_HEIGHT_FIX )
			style.m_width = hm_css_len::Px( 320.0 );
		if ( style.m_height.IsAuto() && pNode->m_eImgMode != HM_CSS_IMG_WIDTH_FIX )
			style.m_height = hm_css_len::Px( 240.0 );
	}
}

static void _ComputeNode( const hm_wxss_sheet& sheet, hm_css_node* pNode, const hm_css_style& inherited,
                          const hm_wxss_ctx& ctxIn, std::vector< std::string>& diags ) {
	std::vector< _MatchedRule > matches;
	for ( size_t i = 0; i < sheet.m_containerRules.size(); ++i ) {
		const hm_wxss_rule& rule = sheet.m_containerRules[ i ];
		for ( size_t k = 0; k < rule.m_containerSelectors.size(); ++k ) {
			if ( _MatchSelector( pNode, rule.m_containerSelectors[ k ] ) ) {
				_MatchedRule m;
				m.m_pRule = &rule;
				m.m_nSpecificity = rule.m_containerSelectors[ k ].m_nSpecificity;
				matches.push_back( m );
				break;
			}
		}
	}
	std::sort( matches.begin(), matches.end(), _MatchedRuleLess() );

	// start from the inherited text properties, reset the rest
	hm_css_style style;
	style.m_dFontSize = inherited.m_dFontSize;
	style.m_nFontWeight = inherited.m_nFontWeight;
	style.m_bItalic = inherited.m_bItalic;
	style.m_strFontFamily = inherited.m_strFontFamily;
	style.m_clrText = inherited.m_clrText;
	style.m_dLineHeight = inherited.m_dLineHeight;
	style.m_eTextAlign = inherited.m_eTextAlign;
	style.m_mapVars = inherited.m_mapVars;

	hm_wxss_ctx ctx = ctxIn;
	// pass 1: collect custom properties ( they may be referenced earlier in the same rule set )
	std::vector< hm_wxss_declaration > decls;
	std::vector< bool > declAuthor;   // from the page's / a component's rules or the inline style, not the builtin styles
	for ( size_t i = 0; i < matches.size(); ++i ) {
		const hm_wxss_rule& rule = *matches[ i ].m_pRule;
		for ( size_t k = 0; k < rule.m_containerDecls.size(); ++k ) {
			decls.push_back( rule.m_containerDecls[ k ] );
			declAuthor.push_back( !rule.m_bBuiltin );
		}
	}
	std::vector< hm_wxss_declaration > inlineDecls;
	if ( !pNode->m_strStyle.empty() )
		_ParseDeclarations( pNode->m_strStyle, inlineDecls );
	for ( size_t k = 0; k < inlineDecls.size(); ++k ) {
		decls.push_back( inlineDecls[ k ] );
		declAuthor.push_back( true );
	}
	for ( size_t i = 0; i < decls.size(); ++i ) {
		hm_wxss_string name = _Lower( decls[ i ].m_strName );
		if ( name.size() > 2 && name[ 0 ] == _T('-') && name[ 1 ] == _T('-') ) {
			hm_wxss_string v;
			if ( _ResolveVar( decls[ i ].m_strValue, &style.m_mapVars, v ) )
				style.m_mapVars[ name ] = v;
		}
	}
	ctx.m_pVars = &style.m_mapVars;
	// an em length ( gap, padding, ... ) resolves against the font size this
	// element ends up with, whatever the declaration order: the last font-size
	// of the set decides it before anything is applied ( its own em is of the inherited size )
	ctx.m_dFontPx = inherited.m_dFontSize;
	ctx.m_dFontPxParent = inherited.m_dFontSize;
	for ( size_t i = 0; i < decls.size(); ++i ) {
		if ( _Lower( decls[ i ].m_strName ) == _T("font-size") ) {
			hm_css_len l;
			hm_wxss_ctx ctxParent = ctx;
			ctxParent.m_dFontPx = inherited.m_dFontSize;
			if ( hm_wxss_parse_len( decls[ i ].m_strValue, ctxParent, l ) && l.IsPx() )
				ctx.m_dFontPx = l.m_dValue;
		}
	}
	// pass 2: apply; what the author declared for color / background is remembered - WeChat's
	// default pressed look gives way to it ( measured: a styled button does not change pressed )
	for ( size_t i = 0; i < decls.size(); ++i ) {
		hm_wxss_apply_declaration( decls[ i ].m_strName, decls[ i ].m_strValue, ctx, style, &diags );
		if ( declAuthor[ i ] ) {
			const hm_wxss_string name = _Lower( decls[ i ].m_strName );
			if ( name == _T("color") )
				style.m_bTextColorSet = true;
			else if ( name == _T("background") || name == _T("background-color") )
				style.m_bBgColorSet = true;
		}
	}
	_ApplyDefaults( pNode, style );
	pNode->m_style = style;

	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_ComputeNode( sheet, pNode->m_containerChildren[ i ], style, ctxIn, diags );
}

bool HMLIB_API hm_wxss_compute( const hm_wxss_sheet& sheet, hm_css_node* pRoot,
                                double dblDesignWidth, double dblViewportH ) {
	hm_wxss_ctx ctx;
	ctx.m_dDesignWidth = dblDesignWidth;
	ctx.m_dViewportH = dblViewportH;
	return hm_wxss_compute( sheet, pRoot, ctx );
}

bool HMLIB_API hm_wxss_compute( const hm_wxss_sheet& sheet, hm_css_node* pRoot, const hm_wxss_ctx& ctx ) {
	if ( !pRoot )
		return false;
	hm_css_style base;
	std::vector< std::string > computeDiags;
	_ComputeNode( sheet, pRoot, base, ctx, computeDiags );
	return true;
}

static hm_wxss_string _NodeAttr( const hm_css_node* pNode, const TCHAR* szName ) {
	std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.find( szName );
	return ( it == pNode->m_mapAttrs.end() ) ? hm_wxss_string() : it->second;
}

// WeChat's default pressed look where the author declared nothing ( measured in
// the devtools ): the base library's button-hover rule - 10% black over the
// background, the text rgba( 0, 0, 0, .6 ) - beats its own default look but
// loses to whatever the author declared for the element ( same specificity,
// the page's sheet comes later ): a styled button does not change pressed.
// the background is flattened over the element's own look ( the rule paints
// over the base library's inner layer, not over the page ); the text keeps
// its transparency and paints over whatever the pressed look is
static hm_css_color _OverBlack( const hm_css_color& clr, double dBlack ) {
	return hm_css_color( RGB( (BYTE)( GetRValue( clr.m_clr ) * ( 1.0 - dBlack ) + 0.5 ),
	                          (BYTE)( GetGValue( clr.m_clr ) * ( 1.0 - dBlack ) + 0.5 ),
	                          (BYTE)( GetBValue( clr.m_clr ) * ( 1.0 - dBlack ) + 0.5 ) ), clr.m_a );
}

static void _ComputeStates( const hm_wxss_sheet& sheet, hm_css_node* pNode, const hm_wxss_ctx& ctx ) {
	pNode->m_stateStyles.clear();   // rebuilt by every bind pass
	if ( pNode->m_strTag == _T( "button" ) ) {
		const hm_css_style& s = pNode->m_style;
		hm_css_style sPressed, sDisabled;
		hm_wxss_string strHover = _NodeAttr( pNode, _T( "hover-class" ) );
		if ( strHover.empty() || strHover.find( _T( "{{" ) ) != hm_wxss_string::npos )
			strHover = _T( "button-hover" );   // the default ( a binding nobody can decide = the default )
		if ( strHover != _T( "none" )
		     && hm_wxss_compute_with( sheet, pNode, strHover, ctx, sPressed )
		     && ( sPressed.m_clrText != s.m_clrText || sPressed.m_clrBackground != s.m_clrBackground
		          || sPressed.m_bBackground != s.m_bBackground ) ) {
			;   // the author styled the pressed look
		} else {
			sPressed = s;
			if ( !s.m_bBgColorSet && s.m_bBackground )
				sPressed.m_clrBackground = _OverBlack( s.m_clrBackground, 0.1 );
			if ( !s.m_bTextColorSet )
				sPressed.m_clrText = hm_css_color( RGB( 0, 0, 0 ), 153 );   // rgba( 0, 0, 0, .6 )
		}
		if ( !hm_wxss_compute_with( sheet, pNode, _T( HM_WXSS_BTN_DISABLED_CLS ), ctx, sDisabled ) )
			sDisabled = s;
		pNode->m_stateStyles.push_back( sPressed );
		pNode->m_stateStyles.push_back( sDisabled );
	}
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_ComputeStates( sheet, pNode->m_containerChildren[ i ], ctx );
}

bool HMLIB_API hm_wxss_compute_states( const hm_wxss_sheet& sheet, hm_css_node* pRoot,
                                       double dblDesignWidth, double dblViewportH ) {
	hm_wxss_ctx ctx;
	ctx.m_dDesignWidth = dblDesignWidth;
	ctx.m_dViewportH = dblViewportH;
	return hm_wxss_compute_states( sheet, pRoot, ctx );
}

bool HMLIB_API hm_wxss_compute_states( const hm_wxss_sheet& sheet, hm_css_node* pRoot, const hm_wxss_ctx& ctx ) {
	if ( !pRoot )
		return false;
	_ComputeStates( sheet, pRoot, ctx );
	return true;
}

bool HMLIB_API hm_wxss_compute_with( const hm_wxss_sheet& sheet, hm_css_node* pNode,
                                     const hm_wxss_string& strExtraClass,
                                     double dblDesignWidth, double dblViewportH, hm_css_style& styleOut ) {
	hm_wxss_ctx ctx;
	ctx.m_dDesignWidth = dblDesignWidth;
	ctx.m_dViewportH = dblViewportH;
	return hm_wxss_compute_with( sheet, pNode, strExtraClass, ctx, styleOut );
}

bool HMLIB_API hm_wxss_compute_with( const hm_wxss_sheet& sheet, hm_css_node* pNode,
                                     const hm_wxss_string& strExtraClass, const hm_wxss_ctx& ctx, hm_css_style& styleOut ) {
	if ( !pNode )
		return false;
	hm_css_style inherited;
	if ( pNode->m_pParent )
		inherited = pNode->m_pParent->m_style;
	// the node alone: children detached so the recursion below it stops,
	// classes and computed style restored afterwards
	hm_css_style styleKeep = pNode->m_style;
	std::vector< hm_wxss_string > clsKeep;
	clsKeep.swap( pNode->m_containerCls );
	hm_css_node::container_type kidsKeep;
	kidsKeep.swap( pNode->m_containerChildren );
	pNode->m_containerCls = clsKeep;
	pNode->m_containerCls.push_back( strExtraClass );
	std::vector< std::string > computeDiags;
	_ComputeNode( sheet, pNode, inherited, ctx, computeDiags );
	styleOut = pNode->m_style;
	pNode->m_containerCls.swap( clsKeep );
	kidsKeep.swap( pNode->m_containerChildren );
	pNode->m_style = styleKeep;
	return true;
}
