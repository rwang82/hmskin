#include "stdafx.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include "win\wcmp\hm_wxml.h"
#include "win\wcmp\hm_css_layout.h"
#include "win\loader\hm_wcmp_ids.h"
#include <algorithm>

// base-library component defaults: below every author style
static const TCHAR s_szBuiltinWxss[] =
	_T( "button { display: block; position: relative; margin-left: auto; margin-right: auto;" )
	_T( " padding-left: 14px; padding-right: 14px; box-sizing: border-box; font-size: 18px;" )
	_T( " text-align: center; line-height: 2.55555556; overflow: hidden; color: #000000; background-color: #f8f8f8; border-radius: 4px; }" )
	_T( "input { display: block; overflow: hidden; }" )
	// the disabled look ( WeChat: button[disabled] ); a class the engine adds, written
	// twice so it outranks the author's class rules like the attribute selector does
	_T( "." HM_WXSS_BTN_DISABLED_CLS "." HM_WXSS_BTN_DISABLED_CLS " { color: #aeaeae; background-color: #f7f7f7; }" );

// the same base library under app.json's "style": "v2": the button's newer look,
// which the page's own styles still outrank as before
static const TCHAR s_szBuiltinWxssV2[] =
	// the base library's three rules as it writes them: the look is a TAG rule ( an
	// author's class still outranks it - mine's .btn-logout keeps its 30rpx font,
	// measured: computed 15px there ), the 184px centring is the :not() rule ( a
	// single author class loses to it, measured ), the mini one is inline-block
	// with its own padding / size / line-height
	_T( "button { border-radius: 4px; font-size: 17px; font-weight: 700; line-height: 1.41176471; padding: 8px 24px; }" )
	_T( "button:not([size=mini]) { width: 184px; margin-left: auto; margin-right: auto; }" )
	_T( "button[size=mini] { display: inline-block; font-size: 16px; line-height: 2; padding: 0 12px; margin: 0; }" );

//////////////////////////////////////////////////////////////////////////
// bind
static hm_wxss_string _Trim( const hm_wxss_string& strIn ) {
	size_t a = strIn.find_first_not_of( _T( " \t\r\n" ) );
	if ( a == hm_wxss_string::npos )
		return hm_wxss_string();
	size_t b = strIn.find_last_not_of( _T( " \t\r\n" ) );
	return strIn.substr( a, b - a + 1 );
}

static const hm_wxss_string* _Attr( const hm_css_node* pNode, const TCHAR* szName ) {
	std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.find( szName );
	return ( it == pNode->m_mapAttrs.end() ) ? NULL : &it->second;
}

// the value is exactly one binding, "{{ expr }}": nothing else in it
static bool _OneBinding( const hm_wxss_string& str ) {
	if ( str.size() < 4 || str.compare( 0, 2, _T( "{{" ) ) != 0 || str.compare( str.size() - 2, 2, _T( "}}" ) ) != 0 )
		return false;
	size_t j = str.find( _T( "}}" ), 2 );
	return ( j != hm_wxss_string::npos ) && ( j + 2 == str.size() );
}

// an attribute evaluated: one binding keeps its type ( a number, an array ),
// literals mixed with bindings render as text. false = no such attribute
static bool _AttrValue( const hm_css_node* pNode, const TCHAR* szName, const hm_wxss_scope& scope, hm_js_value& out ) {
	out.SetUndefined();
	const hm_wxss_string* pstrValue = _Attr( pNode, szName );
	if ( !pstrValue )
		return false;
	hm_wxss_string strValue = _Trim( *pstrValue );
	if ( _OneBinding( strValue ) )
		hm_wxss_expr_eval( strValue.c_str() + 2, strValue.size() - 4, scope, out );
	else
		out.SetString( hm_wxss_interp( strValue.c_str(), scope ) );
	return true;
}

// what a "disabled" attribute means on a tag ( WeChat's component attribute
// table, checked in its devtools ): 0 = the tag has no such attribute ( a
// view, a text, an image ), 1 = it has, taps still reach it ( input,
// textarea, picker, slider, movable-view ), 2 = a disabled control answers
// no tap at all ( button, checkbox, radio, switch )
static int _DisabledKind( const hm_wxss_string& strTag ) {
	static const TCHAR* s_aryDead[] = { _T( "button" ), _T( "checkbox" ), _T( "radio" ), _T( "switch" ) };
	static const TCHAR* s_aryLive[] = { _T( "input" ), _T( "movable-view" ), _T( "picker" ), _T( "slider" ), _T( "textarea" ) };
	for ( int i = 0; i < 4; ++i ) {
		if ( strTag == s_aryDead[ i ] )
			return 2;
	}
	for ( int i = 0; i < 5; ++i ) {
		if ( strTag == s_aryLive[ i ] )
			return 1;
	}
	return 0;
}

// a boolean attribute ( hidden / disabled / scroll-y / wx:if ): present
// without a value = true, one binding = the js truthiness of its value, the
// literal "false" = false, anything else = its text is not empty
static bool _AttrTruth( const hm_css_node* pNode, const TCHAR* szName, const hm_wxss_scope& scope ) {
	const hm_wxss_string* pstrValue = _Attr( pNode, szName );
	if ( !pstrValue )
		return false;
	hm_wxss_string strValue = _Trim( *pstrValue );
	if ( strValue.empty() )
		return true;
	if ( _OneBinding( strValue ) ) {
		hm_js_value v;
		return hm_wxss_expr_eval( strValue.c_str() + 2, strValue.size() - 4, scope, v ) && v.IsTruthy();
	}
	if ( strValue == _T( "false" ) )
		return false;
	return !hm_wxss_interp( strValue.c_str(), scope ).empty();
}

// a numeric attribute and its default ( scroll-view thresholds, an input's
// maxlength ): absent, empty or not a number = the default
static double _AttrNumber( const hm_css_node* pNode, const TCHAR* szName, const hm_wxss_scope& scope, double dDefault ) {
	hm_js_value v;
	if ( !_AttrValue( pNode, szName, scope, v ) || v.IsUndefined() )
		return dDefault;
	const double d = v.ToNumber();
	return ( d == d ) ? d : dDefault;
}

// a text attribute and its default ( an input's type / confirm-type ):
// absent, empty or undefined = the default
static void _AttrText( const hm_css_node* pNode, const TCHAR* szName, const hm_wxss_scope& scope,
                       hm_wxss_string& strOut, const TCHAR* szDefault ) {
	hm_js_value v;
	strOut = ( _AttrValue( pNode, szName, scope, v ) && !v.ToString().empty() ) ? v.ToString() : szDefault;
}

// an attribute the selectors may ask for: not a wx:* directive, not an event
// binding ( a data-* is one in WeChat's dom, [data-x] asks for it )
static bool _IsCssAttr( const hm_wxss_string& strName ) {
	if ( strName.compare( 0, 3, _T("wx:") ) == 0 )
		return false;
	static const TCHAR* s_aryPrefix[] = { _T("bind"), _T("catch"), _T("mut-bind"), _T("capture-bind"), _T("capture-catch") };
	for ( size_t i = 0; i < sizeof( s_aryPrefix ) / sizeof( s_aryPrefix[ 0 ] ); ++i ) {
		if ( strName.compare( 0, _tcslen( s_aryPrefix[ i ] ), s_aryPrefix[ i ] ) == 0 )
			return false;
	}
	return true;
}

static void _SplitClasses( const hm_wxss_string& strCls, std::vector< hm_wxss_string >& containerCls ) {
	containerCls.clear();
	size_t a = 0;
	while ( a < strCls.size() ) {
		size_t b = strCls.find_first_of( _T( " \t\r\n" ), a );
		if ( b == hm_wxss_string::npos )
			b = strCls.size();
		if ( b > a )
			containerCls.push_back( strCls.substr( a, b - a ) );
		a = b + 1;
	}
}

// the inline style with its bindings evaluated; a declaration left without a
// value ( "color: {{c}}" ) is dropped
static hm_wxss_string _BoundStyle( const hm_wxss_string& strTpl, const hm_wxss_scope& scope ) {
	hm_wxss_string strOut;
	hm_wxss_string strIn = hm_wxss_interp( strTpl.c_str(), scope );
	size_t a = 0;
	while ( a < strIn.size() ) {
		size_t b = strIn.find( _T( ';' ), a );
		if ( b == hm_wxss_string::npos )
			b = strIn.size();
		hm_wxss_string strDecl = _Trim( strIn.substr( a, b - a ) );
		a = b + 1;
		size_t c = strDecl.find( _T( ':' ) );
		if ( c == hm_wxss_string::npos || _Trim( strDecl.substr( c + 1 ) ).empty() )
			continue;
		if ( !strOut.empty() )
			strOut += _T( "; " );
		strOut += strDecl;
	}
	return strOut;
}

// the dataset of an element: its data-* attributes evaluated, as the JSON an
// event carries. WeChat's key rules: lowercased, a hyphen upper-cases the
// next letter ( data-element-type -> elementType, data-elementType -> elementtype )
static void _BindDataset( hm_css_node* pNode, const hm_wxss_scope& scope ) {
	hm_js_value ds;
	bool bAny = false;
	for ( std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.begin();
	      it != pNode->m_mapAttrs.end(); ++it ) {
		if ( it->first.compare( 0, 5, _T( "data-" ) ) != 0 )
			continue;
		if ( !bAny ) {
			ds.SetObject();
			bAny = true;
		}
		hm_wxss_string strKey;
		bool bUpper = false;
		for ( size_t c = 5; c < it->first.size(); ++c ) {
			TCHAR ch = it->first[ c ];
			if ( ch == _T( '-' ) ) {
				bUpper = true;
				continue;
			}
			if ( ch >= _T( 'A' ) && ch <= _T( 'Z' ) )
				ch = (TCHAR)( ch - _T( 'A' ) + _T( 'a' ) );   // upper-case turns lower-case first
			if ( bUpper && ch >= _T( 'a' ) && ch <= _T( 'z' ) )
				ch = (TCHAR)( ch - _T( 'a' ) + _T( 'A' ) );
			bUpper = false;
			strKey += ch;
		}
		hm_js_value v;
		if ( _AttrValue( pNode, it->first.c_str(), scope, v ) )
			( *ds.ObjectSet( strKey ) ) = v;
	}
	pNode->m_strDataset = bAny ? hm_js_to_json( ds ) : hm_wxss_string();
}

// an event binding's attribute name: bind / catch / mut-bind / capture-bind /
// capture-catch, the ":" before the event name optional and outdated ( bindtap
// is bind:tap )
static bool _ParseEventAttr( const hm_wxss_string& strName, hm_wxss_string& strEvent,
                             bool& bCatch, bool& bMut, bool& bCapture ) {
	bCatch = bMut = bCapture = false;
	size_t n = 0;
	if ( strName.compare( 0, 8, _T( "capture-" ) ) == 0 ) {
		bCapture = true;
		n = 8;
	}
	if ( strName.compare( n, 4, _T( "mut-" ) ) == 0 ) {
		bMut = true;
		n += 4;
	}
	if ( strName.compare( n, 5, _T( "catch" ) ) == 0 )
		bCatch = true;
	else if ( strName.compare( n, 4, _T( "bind" ) ) == 0 )
		n += 4;
	else
		return false;
	if ( bCatch )
		n += 5;
	if ( n < strName.size() && strName[ n ] == _T( ':' ) )
		n++;
	strEvent = strName.substr( n );
	return !strEvent.empty();
}

// the event listeners of an element the way WeChat ( exparser, measured in
// its devtools ) keeps them: ONE per event and phase. the bindings apply in
// attribute-name order, a later one replaces the handler's name while the
// first one's kind ( catch / mut-bind ) stays. the name is bound like any
// attribute and taken as written ( it may be chosen by the data, it is never
// trimmed ); an empty first name registers nothing
static void _BindHandlers( hm_css_node* pNode, const hm_wxss_scope& scope ) {
	std::vector< hm_css_handler >& container = pNode->m_containerHandlers;
	container.clear();
	for ( std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.begin();
	      it != pNode->m_mapAttrs.end(); ++it ) {
		hm_css_handler h;
		if ( !_ParseEventAttr( it->first, h.m_strEvent, h.m_bCatch, h.m_bMut, h.m_bCapture ) )
			continue;
		hm_js_value v;
		_AttrValue( pNode, it->first.c_str(), scope, v );
		size_t i = 0;
		while ( i < container.size()
		        && ( container[ i ].m_strEvent != h.m_strEvent || container[ i ].m_bCapture != h.m_bCapture ) )
			++i;
		if ( i == container.size() ) {
			h.m_strHandler = v.ToString();
			if ( h.m_strHandler.empty() )
				continue;
			container.push_back( h );
		} else {
			container[ i ].m_strHandler = v.ToString();
		}
	}
}

// the attributes of a component usage that are no prop: the look of the host
// node itself, slot placement, events, the dataset
static bool _IsPropName( const hm_wxss_string& strName ) {
	static const TCHAR* s_arySkip[] = { _T( "class" ), _T( "style" ), _T( "hidden" ), _T( "slot" ), _T( "id" ) };
	hm_wxss_string strEvent;
	bool bCatch, bMut, bCapture;
	if ( strName.compare( 0, 3, _T( "wx:" ) ) == 0 || strName.compare( 0, 5, _T( "data-" ) ) == 0
	     || _ParseEventAttr( strName, strEvent, bCatch, bMut, bCapture ) )
		return false;
	for ( int i = 0; i < 5; ++i ) {
		if ( strName == s_arySkip[ i ] )
			return false;
	}
	return true;
}

// what a bind pass hands on: where the numbers of the elements that leave
// the tree go, for the owner of their engine objects; and the frames of the
// script stand-ins ( the data a component's script would have set: the
// navigation bar's computed from the device, the tab bar's handed over by
// the host ), NULL = none
struct _BindCtx {
	std::vector< unsigned int >* m_pIdsGone;
	const hm_js_value* m_pStandIn;
	const hm_js_value* m_pTabBar;
	const hm_wcmp_device* m_pDevice;   // the navigation bar's stand-in reads the capsule's room
	unsigned int* m_pNextLoopId;   // the page's loop-instance counter ( a scratch tree: a local one )
	_BindCtx() : m_pIdsGone( NULL ), m_pStandIn( NULL ), m_pTabBar( NULL ), m_pDevice( NULL ), m_pNextLoopId( NULL ) {}
};

static const hm_js_value* _StandInFrame( unsigned int uStandIn, const _BindCtx& ctx ) {
	if ( uStandIn == HM_WCMP_STANDIN_TAB_BAR )
		return ctx.m_pTabBar;
	if ( uStandIn == HM_WCMP_STANDIN_WEUI_NAVBAR )
		return ctx.m_pStandIn;
	return NULL;
}

// a length the way a script prints it: "94", "94.5" ( two decimals at most )
static hm_wxss_string _NumText( double d ) {
	TCHAR buf[ 48 ];
	int nWhole = (int)d;
	int nFrac = (int)( ( d - nWhole ) * 100.0 + 0.5 );
	if ( nFrac >= 100 ) {
		nWhole += 1;
		nFrac -= 100;
	}
	if ( nFrac == 0 )
		_stprintf_s( buf, _T( "%d" ), nWhole );
	else if ( nFrac % 10 == 0 )
		_stprintf_s( buf, _T( "%d.%d" ), nWhole, nFrac / 10 );
	else
		_stprintf_s( buf, _T( "%d.%02d" ), nWhole, nFrac );
	return hm_wxss_string( buf );
}

// the weui navigation-bar's left slot's own padding ( its --left ): with no
// room asked for, the slot is still this wide
static const double s_dNavBarLeft = 16.0;

// the weui navigation-bar's attached(), which we do not run: what it sets
// from the device. the room it keeps on the right is for WeChat's capsule (
// the client's "..." and close buttons, which the skin does not draw ): its
// gap to the window edge plus its width ( WeChat's windowWidth - rect.left
// for a capsule that hugs the right edge ). a device without one gets the
// title centred - the right room equals the left slot. on android and in the
// devtools the safe area's top ( the window info's ) goes into an inline
// style, elsewhere env() carries it
// the room the bar keeps on its right: the capsule's ( gap + width ), or the
// left slot's own padding where there is none; never less than dMin ( a bar
// with the back / home button needs its wrapper's 46px: with no capsule the
// slot would be its 16px padding and the centred title would cover the button )
static double _NavBarRoom( const hm_wcmp_device& dev, double dMin ) {
	const double dRoom = dev.m_bMenu ? ( dev.m_dMenuGap + dev.m_dMenuW ) : s_dNavBarLeft;
	return ( dRoom >= dMin ) ? dRoom : dMin;
}

// the back / home button's wrapper: the 12px chevron and its padding, the
// negative margins taken back off
static const double s_dNavBarBack = 46.0;

static void _StandInNavBar( hm_js_value& frame, const hm_wcmp_device& dev, double dMinRoom = 0.0 ) {
	const double dRoom = _NavBarRoom( dev, dMinRoom );
	const bool bLeft = ( dMinRoom > 0.0 ) ? true : dev.m_bMenu;
	hm_wxss_string strRoom = _NumText( dRoom );
	hm_wxss_string strLeft = _NumText( bLeft ? dRoom : 0.0 );
	frame.SetObject();
	frame.ObjectSet( _T( "ios" ) )->SetBool( !dev.m_bAndroid );
	frame.ObjectSet( _T( "innerPaddingRight" ) )->SetString( _T( "padding-right: " ) + strRoom + _T( "px" ) );
	frame.ObjectSet( _T( "leftWidth" ) )->SetString( _T( "width: " ) + strLeft + _T( "px" ) );
	hm_js_value* pTop = frame.ObjectSet( _T( "safeAreaTop" ) );
	if ( dev.m_bAndroid || dev.m_bDevtools ) {
		hm_wxss_string strTop = _NumText( dev.m_dSafeTop );
		pTop->SetString( _T( "height: calc(var(--height) + " ) + strTop + _T( "px); padding-top: " ) + strTop + _T( "px" ) );
	} else {
		pTop->SetString( _T( "" ) );
	}
}

static void _BindNode( hm_css_node* pNode, hm_wxss_scope& scope, bool bHide, _BindCtx& ctx );

// an element the engine keeps a keelobj and a surface for
static bool _HasEngineBox( const hm_css_node* pNode ) {
	return !pNode->m_bTransparent && !pNode->m_bLoopTpl;
}

// the numbers of a subtree that leaves the tree
static void _ForgetIds( hm_css_node* pNode, _BindCtx& ctx ) {
	if ( pNode->m_uId && ctx.m_pIdsGone )
		ctx.m_pIdsGone->push_back( pNode->m_uId );
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_ForgetIds( pNode->m_containerChildren[ i ], ctx );
}

// loop instances are numbered as they are cloned, never reused: out of the
// page's own slot ( a scratch tree counts from the loop base )
static void _AssignLoopIds( hm_css_node* pNode, _BindCtx& ctx ) {
	if ( _HasEngineBox( pNode ) )
		pNode->m_uId = ( *ctx.m_pNextLoopId )++;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_AssignLoopIds( pNode->m_containerChildren[ i ], ctx );
}

static hm_css_node::container_type::iterator _ChildPos( hm_css_node* pParent, hm_css_node* pKid ) {
	return std::find( pParent->m_containerChildren.begin(), pParent->m_containerChildren.end(), pKid );
}

// wx:for: the template stays in the tree and is never rendered; one clone of
// its subtree per item sits before it. while the item count holds the clones
// are kept and only bound anew - the engine objects are not churned - else
// the tail grows or goes ( no key diff: item i is instance i )
static void _ExpandLoop( hm_css_node* pTpl, hm_wxss_scope& scope, _BindCtx& ctx ) {
	hm_js_value vList;
	_AttrValue( pTpl, _T( "wx:for" ), scope, vList );
	const bool bArr = ( vList.GetType() == hm_js_value::ARRAY );
	const bool bStr = ( vList.GetType() == hm_js_value::STRING );   // WeChat: a string loops over its characters
	const bool bObj = ( vList.GetType() == hm_js_value::OBJECT );   // ... an object over its key-value pairs
	const bool bNum = ( vList.GetType() == hm_js_value::NUMBER );   // ... a number that many times, the item being the index
	size_t nCount = 0;
	if ( bArr || bStr )
		nCount = vList.Size();
	else if ( bObj )
		nCount = vList.GetObject().size();
	else if ( bNum ) {
		const double dN = vList.ToNumber();
		if ( dN >= 1.0 && dN < 1.0e6 )
			nCount = (size_t)dN;
	}
	const hm_wxss_string strList = bStr ? vList.ToString() : hm_wxss_string();
	const hm_wxss_string* pstrItem = _Attr( pTpl, _T( "wx:for-item" ) );
	const hm_wxss_string* pstrIndex = _Attr( pTpl, _T( "wx:for-index" ) );
	const hm_wxss_string strItem = ( pstrItem && !pstrItem->empty() ) ? _Trim( *pstrItem ) : _T( "item" );
	const hm_wxss_string strIndex = ( pstrIndex && !pstrIndex->empty() ) ? _Trim( *pstrIndex ) : _T( "index" );
	//
	hm_css_node::container_type& kids = pTpl->m_pParent->m_containerChildren;
	std::vector< hm_css_node* >& ins = pTpl->m_containerInstances;
	while ( ins.size() > nCount ) {   // fewer items: the tail goes
		hm_css_node* pDead = ins.back();
		_ForgetIds( pDead, ctx );
		kids.erase( _ChildPos( pTpl->m_pParent, pDead ) );
		delete pDead;
		ins.pop_back();
	}
	while ( ins.size() < nCount ) {   // more items: a clone joins before the template
		hm_css_node* pIns = pTpl->Clone();
		pIns->m_bLoopIns = true;
		pIns->m_bLoopTpl = false;
		pIns->m_pParent = pTpl->m_pParent;
		_AssignLoopIds( pIns, ctx );
		kids.insert( _ChildPos( pTpl->m_pParent, pTpl ), pIns );
		ins.push_back( pIns );
	}
	for ( size_t i = 0; i < ins.size(); ++i ) {   // every instance gets its item / index
		hm_css_node* pIns = ins[ i ];
		if ( !pIns->m_pLoopFrame )
			pIns->m_pLoopFrame = new hm_js_value();
		pIns->m_pLoopFrame->SetObject();
		hm_js_value* pItem = pIns->m_pLoopFrame->ObjectSet( strItem );
		hm_js_value* pIndex = pIns->m_pLoopFrame->ObjectSet( strIndex );
		if ( bArr ) {
			*pItem = *vList.Index( i );
			pIndex->SetNumber( (double)i );
		} else if ( bStr ) {
			pItem->SetString( strList.substr( i, 1 ) );
			pIndex->SetNumber( (double)i );
		} else if ( bObj ) {
			const hm_js_value::member_type& member = vList.GetObject()[ i ];
			*pItem = *member.second;
			pIndex->SetString( member.first );
		} else {
			pItem->SetNumber( (double)i );
			pIndex->SetNumber( (double)i );
		}
		_BindNode( pIns, scope, false, ctx );
	}
}

// the children of one element, in two passes: slot content is bound in the
// scope given ( the PAGE's - it was written there ), the rest in the frame
// the component pushes. the wx:if / elif / else chains run per pass; a loop
// template is expanded in place and ends a chain
static void _BindChildren( hm_css_node* pParent, hm_wxss_scope& scope, bool bSlot, _BindCtx& ctx ) {
	bool bChain = false, bChainTaken = false;
	for ( size_t i = 0; i < pParent->m_containerChildren.size(); ++i ) {
		hm_css_node* pKid = pParent->m_containerChildren[ i ];
		if ( pKid->m_bFromSlot != bSlot )
			continue;
		if ( pKid->m_bLoopIns )
			continue;   // bound with its template
		if ( pKid->m_bLoopTpl ) {
			const size_t nBefore = pParent->m_containerChildren.size();
			pKid->m_bHidden = true;
			_ExpandLoop( pKid, scope, ctx );
			i += pParent->m_containerChildren.size() - nBefore;   // the clones sit before the template
			bChain = false;
			continue;
		}
		bool bHide = false;
		if ( _Attr( pKid, _T( "wx:if" ) ) ) {
			bHide = !_AttrTruth( pKid, _T( "wx:if" ), scope );
			bChain = true;
			bChainTaken = !bHide;
		} else if ( bChain && _Attr( pKid, _T( "wx:else" ) ) ) {
			bHide = bChainTaken;
			bChain = false;
		} else if ( bChain && _Attr( pKid, _T( "wx:elif" ) ) ) {
			bHide = bChainTaken || !_AttrTruth( pKid, _T( "wx:elif" ), scope );
			bChainTaken = bChainTaken || !bHide;
		} else {
			bChain = false;   // a plain element ends the chain
		}
		_BindNode( pKid, scope, bHide, ctx );
	}
}

static void _BindNode( hm_css_node* pNode, hm_wxss_scope& scope, bool bHide, _BindCtx& ctx ) {
	// a loop instance's own attributes see its item / index
	const bool bLoopScope = ( pNode->m_bLoopIns && pNode->m_pLoopFrame != NULL );
	if ( bLoopScope )
		scope.Push( pNode->m_pLoopFrame );
	if ( pNode->m_bLoopIns && _Attr( pNode, _T( "wx:if" ) ) )
		bHide = !_AttrTruth( pNode, _T( "wx:if" ), scope );   // wx:for + wx:if on one element: the item decides
	hm_js_value v;
	if ( _AttrValue( pNode, _T( "class" ), scope, v ) )
		_SplitClasses( v.ToString(), pNode->m_containerCls );
	else
		pNode->m_containerCls.clear();
	const hm_wxss_string* pstrStyle = _Attr( pNode, _T( "style" ) );
	pNode->m_strStyle = pstrStyle ? _BoundStyle( *pstrStyle, scope ) : hm_wxss_string();
	pNode->m_strSrc = _AttrValue( pNode, _T( "src" ), scope, v ) ? v.ToString() : hm_wxss_string();
	if ( pNode->m_strTag == _T( "image" ) ) {   // the mode may be bound ( mode="{{m}}" ); an unknown name is the default
		hm_wxss_string strMode;
		_AttrText( pNode, _T( "mode" ), scope, strMode, _T( "scaleToFill" ) );
		pNode->m_eImgMode = hm_css_img_mode_of( _Trim( strMode ).c_str() );
	}
	pNode->m_strPlaceholder = _AttrValue( pNode, _T( "placeholder" ), scope, v ) ? v.ToString() : hm_wxss_string();
	// the ends are trimmed like a css line box trims them ( a binding that
	// renders nothing must not leave its surrounding space behind )
	pNode->m_strText = _Trim( hm_wxss_interp( pNode->m_strTextTpl.c_str(), scope ) );
	if ( pNode->m_strTag == _T( "input" ) ) {
		// an input shows what the user typed, else its value, else the
		// placeholder. the typed text goes only when the bound value changes
		// ( WeChat keeps what was typed across re-renders )
		hm_js_value vValue;
		hm_wxss_string strValue;
		if ( _AttrValue( pNode, _T( "value" ), scope, vValue ) )
			strValue = vValue.ToString();
		if ( strValue != pNode->m_strBoundValue ) {
			pNode->m_strBoundValue = strValue;
			pNode->m_bTyped = false;   // a new value from the data replaces what the user typed
		}
		hm_wxss_string strShown = pNode->m_bTyped ? pNode->m_strTypedValue : strValue;
		pNode->m_bPlaceholder = strShown.empty() && !pNode->m_strPlaceholder.empty();
		pNode->m_strText = pNode->m_bPlaceholder ? pNode->m_strPlaceholder : strShown;
		pNode->m_nMaxLength = (int)_AttrNumber( pNode, _T( "maxlength" ), scope, 140.0 );
		_AttrText( pNode, _T( "type" ), scope, pNode->m_strInputType, _T( "text" ) );
		_AttrText( pNode, _T( "confirm-type" ), scope, pNode->m_strConfirmType, _T( "done" ) );
	}
	pNode->m_bHidden = bHide || _AttrTruth( pNode, _T( "hidden" ), scope );
	pNode->m_bDisabled = _DisabledKind( pNode->m_strTag ) != 0 && _AttrTruth( pNode, _T( "disabled" ), scope );
	pNode->m_bNoTap = _DisabledKind( pNode->m_strTag ) == 2 && pNode->m_bDisabled;
	pNode->m_dLowerThreshold = _AttrNumber( pNode, _T( "lower-threshold" ), scope, 50.0 );   // WeChat's defaults
	pNode->m_dUpperThreshold = _AttrNumber( pNode, _T( "upper-threshold" ), scope, 50.0 );
	pNode->m_bScrollY = _AttrTruth( pNode, _T( "scroll-y" ), scope );
	_BindDataset( pNode, scope );
	_BindHandlers( pNode, scope );
	// the attributes as the selectors see them ( [disabled], [size=mini] ): the
	// value after the data was bound - a false / null binding removes the
	// attribute, as WeChat's dom does ( measured: disabled="{{false}}" is no
	// attribute at all, "{{true}}" is disabled="" )
	pNode->m_mapBoundAttrs.clear();
	for ( std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.begin(); it != pNode->m_mapAttrs.end(); ++it ) {
		if ( !_IsCssAttr( it->first ) )
			continue;
		hm_js_value v;
		if ( !_AttrValue( pNode, it->first.c_str(), scope, v ) || v.IsUndefined() || v.GetType() == hm_js_value::NULLV )
			continue;
		if ( v.GetType() == hm_js_value::BOOLV ) {
			if ( !v.IsTruthy() )
				continue;
			pNode->m_mapBoundAttrs[ it->first ] = _T( "true" );
			continue;
		}
		pNode->m_mapBoundAttrs[ it->first ] = v.ToString();
	}
	// a component's props: the usage attributes evaluated in the enclosing
	// scope, the frame of its own markup
	if ( pNode->m_bHost ) {
		if ( !pNode->m_pFrame )
			pNode->m_pFrame = new hm_js_value();
		pNode->m_pFrame->SetObject();
		for ( std::map< hm_wxss_string, hm_wxss_string >::const_iterator it = pNode->m_mapAttrs.begin();
		      it != pNode->m_mapAttrs.end(); ++it ) {
			if ( !_IsPropName( it->first ) )
				continue;
			hm_js_value prop;
			if ( _AttrValue( pNode, it->first.c_str(), scope, prop ) )
				( *pNode->m_pFrame->ObjectSet( it->first ) ) = prop;
		}
	}
	_BindChildren( pNode, scope, true, ctx );
	if ( pNode->m_pFrame )
		scope.Push( pNode->m_pFrame );
	// what the script set at attach ( or the host handed over ) is the
	// component's data: no prop of the same name outranks it
	const hm_js_value* pStandIn = _StandInFrame( pNode->m_uStandIn, ctx );
	hm_js_value standInBar;
	if ( pStandIn && pNode->m_uStandIn == HM_WCMP_STANDIN_WEUI_NAVBAR && ctx.m_pDevice
	     && ( _AttrTruth( pNode, _T( "back" ), scope ) || _AttrTruth( pNode, _T( "homeButton" ), scope ) ) ) {
		// a bar with the back / home button: the wrapper needs its 46px on the left even
		// where no capsule asks for room ( css: the slot is its 16px padding then and the
		// centre covers the button ); both sides get the room, the title stays centred
		_StandInNavBar( standInBar, *ctx.m_pDevice, s_dNavBarBack );
		pStandIn = &standInBar;
	}
	if ( pStandIn )
		scope.Push( pStandIn );
	_BindChildren( pNode, scope, false, ctx );
	if ( pStandIn )
		scope.Pop();
	if ( pNode->m_pFrame )
		scope.Pop();
	if ( bLoopScope )
		scope.Pop();
}

// what the cascade says about painting and hitting ( step 4-4 ), derived after
// it: opacity 0 and visibility hidden paint nothing - of the whole subtree (
// an unpainted box's keelobj hides its children ); an opacity 0 box still
// takes taps ( css ), visibility hidden and pointer-events none take none -
// what is under them gets them. opacity is not inherited in css but nothing
// under an opacity 0 box is painted: the verdict holds for the subtree (
// visibility: visible under a hidden ancestor is not honoured: deferred )
static void _DeriveVisuals( hm_css_node* pNode, bool bNoPaintIn, bool bNoHitIn ) {
	const bool bHidden = ( pNode->m_style.m_eVisibility == HM_CSS_VISIBILITY_HIDDEN );
	pNode->m_bNoPaint = bNoPaintIn || bHidden || pNode->m_style.m_dOpacity == 0.0;
	pNode->m_bNoHit = bNoHitIn || bHidden || pNode->m_style.m_bNoPointerEvents;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_DeriveVisuals( pNode->m_containerChildren[ i ], pNode->m_bNoPaint, pNode->m_bNoHit );
}

// fallback faces for a character the primary face lacks ( css font fallback ).
// measured on the engine's VM: Segoe UI Emoji has every emoji and symbol the
// north-star program writes in text, Segoe UI Symbol all but the newest; the
// colour emoji are rasterised ( hm_emoji_raster ), the rest drawn monochrome
static const TCHAR* s_aryFallbackFaces[] = { _T( "Segoe UI Emoji" ), _T( "Segoe UI Symbol" ) };

// the code point at i and its length in UTF-16 units ( a surrogate pair is one )
static unsigned int _CodeAt( const hm_wxss_string& s, size_t i, size_t& nLen ) {
	const unsigned int u = (unsigned int)s[ i ];
	if ( u >= 0xD800 && u <= 0xDBFF && i + 1 < s.size() ) {
		const unsigned int v = (unsigned int)s[ i + 1 ];
		if ( v >= 0xDC00 && v <= 0xDFFF ) {
			nLen = 2;
			return 0x10000 + ( ( u - 0xD800 ) << 10 ) + ( v - 0xDC00 );
		}
	}
	nLen = 1;
	return u;
}

// a code point that shows as an emoji by default ( Unicode's Emoji_Presentation,
// the BMP ranges the symbol font covers too, and the emoji planes ): the emoji face
// draws it. every other
// symbol - the check mark, arrows, the scissors - is text by default, and a browser's
// fallback asks the symbol face first ( measured: Segoe UI Emoji's check sits left in
// its advance, Symbol's is centred - lllclient's agreement box )
static bool _EmojiByDefault( unsigned int u ) {
	return ( u >= 0x231A && u <= 0x231B ) || ( u >= 0x23E9 && u <= 0x23F3 ) || ( u >= 0x23F8 && u <= 0x23FA )
	        || u == 0x25FD || u == 0x25FE || u == 0x2614 || u == 0x2615 || ( u >= 0x2648 && u <= 0x2653 )
	        || u == 0x267F || u == 0x2693 || u == 0x26A0 || u == 0x26A1 || u == 0x26AA || u == 0x26AB
	        || u == 0x26BD || u == 0x26BE || u == 0x26C4 || u == 0x26C5 || u == 0x26CE || u == 0x26D4
	        || u == 0x26EA || u == 0x26F2 || u == 0x26F3 || u == 0x26F5 || u == 0x26FA || u == 0x26FD
	        || u == 0x2705 || u == 0x270A || u == 0x270B || u == 0x2728 || u == 0x274C || u == 0x274E
	        || ( u >= 0x2753 && u <= 0x2755 ) || u == 0x2757 || u == 0x2763 || u == 0x2764
	        || ( u >= 0x2795 && u <= 0x2797 ) || u == 0x27B0 || u == 0x27BF
	        || u == 0x2B1B || u == 0x2B1C || u == 0x2B50 || u == 0x2B55
	        || u >= 0x1F000;   // the emoji planes ( the symbol face has monochrome ones too )
}

// which face draws the code point: the primary one if it has the glyph, else the
// first fallback face that has - the emoji face first for an emoji by default, else
// the symbol face - else the primary ( a box, as before )
static const TCHAR* _FaceFor( hm_css_text_metrics_i* pMetrics, const TCHAR* szFace, double dblPx, int nWeight, unsigned int uCodePoint ) {
	if ( pMetrics->HasGlyph( dblPx, nWeight, uCodePoint, szFace ) )
		return szFace;
	const size_t nFirst = _EmojiByDefault( uCodePoint ) ? 0 : 1;   // s_aryFallbackFaces: 0 emoji, 1 symbol
	for ( size_t k = 0; k < 2; ++k ) {
		const TCHAR* szTry = s_aryFallbackFaces[ ( nFirst + k ) % 2 ];
		if ( pMetrics->HasGlyph( dblPx, nWeight, uCodePoint, szTry ) )
			return szTry;
	}
	return szFace;
}

// the text's runs: stretches of one face each, every run measured with its own
// face ( DirectWrite advances, as the layout measured the whole text ); the
// whole text is the runs, so the painter draws run by run. nothing when the
// primary face has every glyph ( the one-font path )
static void _DeriveTextRuns( hm_css_node* pNode, hm_css_text_metrics_i* pMetrics ) {
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_DeriveTextRuns( pNode->m_containerChildren[ i ], pMetrics );
	pNode->m_textruns.clear();
	pNode->m_dTextW = 0.0;
	const hm_wxss_string& s = pNode->m_strText;
	if ( s.empty() || !( pNode->IsTextLeaf() || pNode->m_strTag == _T( "input" ) ) )
		return;
	const TCHAR* szFace = hm_css_resolve_font_family( pNode->m_style.m_strFontFamily );
	const double dblPx = pNode->m_style.m_dFontSize;
	const int nWeight = pNode->m_style.m_nFontWeight;
	bool bAny = false;
	for ( size_t i = 0; i < s.size(); ) {
		size_t nLen = 1;
		const unsigned int u = _CodeAt( s, i, nLen );
		if ( _FaceFor( pMetrics, szFace, dblPx, nWeight, u ) != szFace ) {
			bAny = true;
			break;
		}
		i += nLen;
	}
	if ( !bAny ) {
		// nothing to split: the painter still needs the whole text's advance
		// when it must cut it with an ellipsis ( text-overflow )
		if ( pNode->m_style.m_bTextEllipsis )
			pNode->m_dTextW = pMetrics->Measure( s.c_str(), dblPx, nWeight, -1.0, szFace, pNode->m_style.m_bItalic ).m_dW;
		return;
	}
	size_t nFrom = 0, nFaceLen = 1;
	const TCHAR* szRunFace = _FaceFor( pMetrics, szFace, dblPx, nWeight, _CodeAt( s, 0, nFaceLen ) );
	double dX = 0.0;
	for ( size_t i = nFaceLen; i <= s.size(); ) {
		size_t nLen = 1;
		const TCHAR* szFaceHere = ( i < s.size() ) ? _FaceFor( pMetrics, szFace, dblPx, nWeight, _CodeAt( s, i, nLen ) ) : NULL;
		if ( szFaceHere != szRunFace ) {
			// the run [ nFrom, i ) in szRunFace
			hm_css_textrun run;
			run.m_nFrom = nFrom;
			run.m_nLen = i - nFrom;
			run.m_strFace = szRunFace;
			run.m_dX = dX;
			const hm_css_text_size size = pMetrics->Measure( s.substr( nFrom, i - nFrom ).c_str(), dblPx, nWeight, -1.0, szRunFace, pNode->m_style.m_bItalic );
			run.m_dW = size.m_dW;
			run.m_dH = size.m_dH;
			pNode->m_textruns.push_back( run );
			dX += run.m_dW;
			nFrom = i;
			szRunFace = szFaceHere;
		}
		if ( i >= s.size() )
			break;
		i += nLen;
	}
	pNode->m_dTextW = dX;
}

// does a rule's subject describe a ::before / ::after box of this element?
// the element part of that compound is matched against the element itself
static bool _PseudoRuleApplies( const hm_css_node* pNode, const hm_wxss_sheet& sheet, HM_WXSS_PSEUDO ePseudo ) {
	for ( size_t r = 0; r < sheet.m_containerRules.size(); ++r ) {
		const hm_wxss_rule& rule = sheet.m_containerRules[ r ];
		for ( size_t s = 0; s < rule.m_containerSelectors.size(); ++s ) {
			const hm_wxss_selector& sel = rule.m_containerSelectors[ s ];
			if ( sel.m_containerParts.empty() )
				continue;
			const hm_wxss_compound& subject = sel.m_containerParts.back();
			if ( subject.m_ePseudo != ePseudo )
				continue;
			if ( sel.m_eReach == HM_WXSS_REACH_SCOPED && pNode->m_uScope != sel.m_uScope )
				continue;
			if ( sel.m_eReach == HM_WXSS_REACH_SHARED && !pNode->m_bAcceptShared )
				continue;
			if ( !hm_wxss_element_part_matches( pNode, subject, sel.m_uScope ) )
				continue;   // the element part of the pseudo box's compound
			// the ancestors, right to left, as _MatchSelector walks them
			const hm_css_node* pAnc = pNode->m_pParent;
			while ( pAnc && pAnc->m_bTransparent )
				pAnc = pAnc->m_pParent;
			size_t k = sel.m_containerParts.size() - 1;
			bool bOk = true;
			while ( k-- > 0 ) {
				const bool bChild = sel.m_containerParts[ k + 1 ].m_bChild;
				while ( pAnc && !hm_wxss_compound_matches( pAnc, sel.m_containerParts[ k ], sel.m_uScope ) ) {
					if ( bChild ) {
						bOk = false;
						break;
					}
					pAnc = pAnc->m_pParent;
					while ( pAnc && pAnc->m_bTransparent )
						pAnc = pAnc->m_pParent;
				}
				if ( !bOk || !pAnc ) {
					bOk = false;
					break;
				}
				pAnc = pAnc->m_pParent;
				while ( pAnc && pAnc->m_bTransparent )
					pAnc = pAnc->m_pParent;
			}
			if ( bOk )
				return true;
		}
	}
	return false;
}

// the ::before / ::after boxes ( css ): one per kind per element, made where a
// pseudo rule applies to it and dropped where none does any more ( a class the
// data turned off ); the last of the children for after, the first for before.
// their numbers come from the loop counter: they are not markup, nothing
// static was ever numbered for them
static void _SyncPseudoChildren( hm_css_node* pNode, const hm_wxss_sheet& sheet, _BindCtx& ctx ) {
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
		if ( !pNode->m_containerChildren[ i ]->m_bPseudoChild )
			_SyncPseudoChildren( pNode->m_containerChildren[ i ], sheet, ctx );
	}
	if ( pNode->m_bLoopTpl || pNode->m_bTransparent || pNode->m_ePseudo != HM_WXSS_PSEUDO_NONE )
		return;
	static const HM_WXSS_PSEUDO s_aryKind[ 2 ] = { HM_WXSS_PSEUDO_BEFORE, HM_WXSS_PSEUDO_AFTER };
	for ( int k = 0; k < 2; ++k ) {
		const HM_WXSS_PSEUDO eKind = s_aryKind[ k ];
		hm_css_node* pPseudo = NULL;
		for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
			if ( pNode->m_containerChildren[ i ]->m_bPseudoChild && pNode->m_containerChildren[ i ]->m_ePseudo == eKind ) {
				pPseudo = pNode->m_containerChildren[ i ];
				break;
			}
		}
		const bool bWanted = _PseudoRuleApplies( pNode, sheet, eKind );
		if ( bWanted && !pPseudo ) {
			pPseudo = pNode->AddChild();
			pPseudo->m_ePseudo = eKind;
			pPseudo->m_bPseudoChild = true;
			pPseudo->m_uScope = pNode->m_uScope;
			pPseudo->m_bAcceptShared = pNode->m_bAcceptShared;
			pPseudo->m_uStandIn = 0;
			if ( ctx.m_pNextLoopId )
				pPseudo->m_uId = ( *ctx.m_pNextLoopId )++;
			if ( eKind == HM_WXSS_PSEUDO_BEFORE ) {
				// the first child, as css places it
				hm_css_node::container_type& kids = pNode->m_containerChildren;
				kids.insert( kids.begin(), pPseudo );
				kids.pop_back();
			}
		} else if ( !bWanted && pPseudo ) {
			hm_css_node::container_type& kids = pNode->m_containerChildren;
			for ( size_t i = 0; i < kids.size(); ++i ) {
				if ( kids[ i ] == pPseudo ) {
					kids.erase( kids.begin() + i );
					break;
				}
			}
			_ForgetIds( pPseudo, ctx );
			delete pPseudo;
		}
	}
}

// css: a ::before / ::after whose content is none / normal ( or never set )
// generates no box - it leaves the tree again, so an element whose only pseudo
// rule says nothing ( a button's border reset ) stays the text leaf it was
static void _DropEmptyPseudo( hm_css_node* pNode, _BindCtx& ctx ) {
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_DropEmptyPseudo( pNode->m_containerChildren[ i ], ctx );
	if ( !pNode->m_bPseudoChild || ( pNode->m_style.m_bContentSet && !pNode->m_style.m_bContentNone ) )
		return;
	hm_css_node::container_type& kids = pNode->m_pParent->m_containerChildren;
	for ( size_t i = 0; i < kids.size(); ++i ) {
		if ( kids[ i ] == pNode ) {
			kids.erase( kids.begin() + i );
			break;
		}
	}
	_ForgetIds( pNode, ctx );
	delete pNode;
}

static void _RunBind( hm_css_node* pRoot, const hm_wxss_sheet* pSheet, const hm_js_value* pData,
                      double dblDesignWidth, double dblViewportH, const hm_wcmp_device* pDevice, _BindCtx& ctx,
                      const hm_page_formatter_map* pFormatters = NULL ) {
	hm_wxss_scope scope;
	scope.Push( pData );
	scope.setFormatters( pFormatters );
	hm_js_value standInNavBar;
	if ( pDevice ) {
		ctx.m_pDevice = pDevice;
		_StandInNavBar( standInNavBar, *pDevice );
		ctx.m_pStandIn = &standInNavBar;
	}
	_BindNode( pRoot, scope, false, ctx );
	if ( pSheet )
		_SyncPseudoChildren( pRoot, *pSheet, ctx );   // between the bind and the cascade: the ::before / ::after boxes exist by then
	if ( pSheet ) {
		hm_wxss_ctx styleCtx;
		styleCtx.m_dDesignWidth = dblDesignWidth;
		styleCtx.m_dViewportH = dblViewportH;
		if ( pDevice ) {
			styleCtx.m_dRpxMin = pDevice->RpxMin();
			styleCtx.m_dInsetTop = pDevice->m_dInsetTop;
			styleCtx.m_dInsetRight = pDevice->m_dInsetRight;
			styleCtx.m_dInsetBottom = pDevice->m_dInsetBottom;
			styleCtx.m_dInsetLeft = pDevice->m_dInsetLeft;
		}
		hm_wxss_compute( *pSheet, pRoot, styleCtx );
		hm_wxss_compute_states( *pSheet, pRoot, styleCtx );
		_DropEmptyPseudo( pRoot, ctx );   // css: a ::before / ::after with no content makes no box
	}
	_DeriveVisuals( pRoot, false, false );
	if ( pSheet )
		_DeriveTextRuns( pRoot, hm_css_shared_metrics() );   // the faces come from the cascade
}

bool HMLIB_API hm_wcmp_bind_tree( hm_css_node* pRoot, const hm_wxss_sheet* pSheet, const hm_js_value* pData,
                                  double dblDesignWidth, double dblViewportH, const hm_wcmp_device* pDevice ) {
	if ( !pRoot )
		return false;
	std::vector< unsigned int > idsGone;   // a scratch tree: nobody owns engine objects for it
	unsigned int uNextLoopId = HM_WCMP_ID_LOOP_BASE;
	_BindCtx ctx;
	ctx.m_pIdsGone = &idsGone;
	ctx.m_pNextLoopId = &uNextLoopId;
	_RunBind( pRoot, pSheet, pData, dblDesignWidth, dblViewportH, pDevice, ctx );
	return true;
}

bool HMLIB_API hm_wcmp_node_shown( const hm_css_node* pNode ) {
	for ( const hm_css_node* p = pNode; p; p = p->m_pParent ) {
		if ( p->m_bHidden )
			return false;
	}
	return pNode != NULL;
}

// css paints a negative z-index under the in-flow content, then what is not
// positioned, then the positioned by z-index ( position: relative too:
// measured in the devtools - a relative box declared before an overlapping
// in-flow sibling paints over it ); z-index on a static box is nothing
static int _StackZ( const hm_css_node* p ) {
	return p->m_style.m_bZAuto ? 0 : p->m_style.m_nZIndex;
}

static int _StackRank( const hm_css_node* p ) {
	if ( p->m_style.m_ePosition == HM_CSS_POSITION_STATIC )
		return 1;
	return ( _StackZ( p ) < 0 ) ? 0 : 2;
}

static bool _StacksBefore( const hm_css_node* a, const hm_css_node* b ) {
	const int nRankA = _StackRank( a ), nRankB = _StackRank( b );
	if ( nRankA != nRankB )
		return nRankA < nRankB;
	if ( nRankA == 1 )
		return false;    // both in-flow: document order ( the stable sort keeps it )
	return _StackZ( a ) < _StackZ( b );
}

// the fixed boxes written under pBox belong to the page root's list, in
// document order ( under a fixed one too: css keeps them in the root context
// while it has no z-index - with one they would stay inside it, not done )
static void _StackCollectFixed( hm_css_node* pBox, std::vector< hm_css_node* >& kids ) {
	const size_t n = pBox->m_containerChildren.size();
	for ( size_t i = 0; i < n; ++i ) {
		hm_css_node* pKid = pBox->m_containerChildren[ i ];
		if ( pKid->m_bLoopTpl || pKid->m_bHidden )
			continue;
		if ( pKid->m_bTransparent ) {
			_StackCollectFixed( pKid, kids );
			continue;
		}
		if ( pKid->m_style.m_ePosition == HM_CSS_POSITION_FIXED )
			kids.push_back( pKid );
		_StackCollectFixed( pKid, kids );
	}
}

// the boxes hanging under pParent's keelobj, in document order: through a
// <block>; a fixed one is the page root's ( bRoot: collected wherever it is
// written )
static void _StackCollect( hm_css_node* pParent, bool bRoot, std::vector< hm_css_node* >& kids ) {
	const size_t n = pParent->m_containerChildren.size();
	for ( size_t i = 0; i < n; ++i ) {
		hm_css_node* pKid = pParent->m_containerChildren[ i ];
		if ( pKid->m_bLoopTpl || pKid->m_bHidden )
			continue;
		if ( pKid->m_bTransparent ) {
			_StackCollect( pKid, bRoot, kids );
			continue;
		}
		const bool bFixed = ( pKid->m_style.m_ePosition == HM_CSS_POSITION_FIXED );
		if ( bRoot || !bFixed )
			kids.push_back( pKid );
		if ( bRoot )
			_StackCollectFixed( pKid, kids );
	}
}

bool HMLIB_API hm_wcmp_stacked_kids( hm_css_node* pParent, std::vector< hm_css_node* >& kids ) {
	if ( !pParent || pParent->m_bTransparent || pParent->m_bLoopTpl || pParent->m_bHidden )
		return false;
	const size_t nBase = kids.size();
	_StackCollect( pParent, ( pParent->m_pParent == NULL ), kids );
	std::stable_sort( kids.begin() + nBase, kids.end(), _StacksBefore );
	return true;
}

//////////////////////////////////////////////////////////////////////////
// hm_wcmp_doc
hm_wcmp_doc::hm_wcmp_doc()
: m_pRoot( NULL )
, m_nStaticIds( 0 )
, m_uPageIndex( 0 )
, m_uIdBase( HM_WCMP_KEELOBJID_BASE )
, m_uLoopBase( HM_WCMP_ID_LOOP_BASE )
, m_uNextLoopId( HM_WCMP_ID_LOOP_BASE )
, m_dViewportW( HM_WCMP_WINDOW_W )
, m_dViewportH( HM_WCMP_WINDOW_H )
, m_bViewportFromWindow( false )
, m_pFormatters( NULL ) {
	m_data.SetObject();
	m_tabBarData.SetObject();
}

hm_wcmp_doc::~hm_wcmp_doc() {
	delete m_pRoot;
}

// the static elements are numbered once, in document order; loop instances
// carry numbers of their own and never shift them
static void _AssignStaticIds( hm_css_node* pNode, unsigned int uIdBase, size_t& nCount ) {
	if ( _HasEngineBox( pNode ) )
		pNode->m_uId = uIdBase + (unsigned int)nCount++;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_AssignStaticIds( pNode->m_containerChildren[ i ], uIdBase, nCount );
}

bool hm_wcmp_doc::load( const TCHAR* szPagePath, unsigned int uPageIndex ) {
	hm_wxml_page page;
	if ( !hm_wxml_load_page( szPagePath, page ) )
		return false;
	// the page's slot of the number space: every id it hands out sits in it
	if ( uPageIndex >= HM_WCMP_MAX_PAGES )
		return false;   // no slot left: a page beyond it would share another's numbers
	m_uPageIndex = uPageIndex;
	m_uIdBase = hm_wcmp_page_id_base( m_uPageIndex );
	m_uLoopBase = hm_wcmp_page_loop_base( m_uPageIndex );
	m_uNextLoopId = m_uLoopBase;
	m_strPageDir = page.m_strPageDir;
	m_strRoot = page.m_strRoot;
	hm_wxss_parse( s_szBuiltinWxss, m_sheet, hm_wxss_origin( 0, true, true ) );   // the builtin styles are never gated
	if ( page.m_bStyleV2 )
		hm_wxss_parse( s_szBuiltinWxssV2, m_sheet, hm_wxss_origin( 0, true, true ) );
	for ( size_t i = 0; i < page.m_styles.size(); ++i )
		hm_wxss_parse( page.m_styles[ i ].m_strText.c_str(), m_sheet, hm_wxss_origin( page.m_styles[ i ].m_uScope, page.m_styles[ i ].m_bShared ) );
	m_pRoot = new hm_css_node();
	m_pRoot->m_strTag = _T( "page" );
	if ( !hm_wxml_parse( page.m_strMarkup.c_str(), m_pRoot, page.m_ctx, 0, page.m_bPageAcceptShared ) )
		::OutputDebugString( _T( "hmskin: page markup is not balanced, the rest of it is used as parsed.\n" ) );
	// a tab page's custom tab bar: WeChat instantiates the component at the
	// end of the page, whatever the page's own markup says. its data is the
	// host's ( the script would have set it ), hence the stand-in
	if ( page.m_bTabBar ) {
		hm_css_node* pTabBar = hm_wxml_spawn( _T( "tab-bar" ), m_pRoot, page.m_ctx, 0, page.m_bPageAcceptShared );
		if ( pTabBar )
			pTabBar->m_uStandIn = HM_WCMP_STANDIN_TAB_BAR;
	}
	size_t nCount = 0;
	_AssignStaticIds( m_pRoot, m_uIdBase, nCount );
	m_nStaticIds = nCount;
	bind();
	return true;
}

void hm_wcmp_doc::bind() {
	_BindCtx ctx;
	ctx.m_pIdsGone = &m_idsGone;
	ctx.m_pTabBar = &m_tabBarData;
	ctx.m_pNextLoopId = &m_uNextLoopId;
	ctx.m_pDevice = &m_device;
	_RunBind( m_pRoot, &m_sheet, &m_data, m_dViewportW, m_dViewportH, &m_device, ctx, m_pFormatters );
	reindex();
	// the page scrolls by itself unless it hides its overflow ( css: the document's
	// scroller - lllclient's about page has no scroll-view and its footer sits a bar
	// below the fold, settings writes overflow: hidden ): the root is a scroll
	// container of a kind - its items still flex against the window's height
	if ( m_pRoot )
		m_pRoot->m_bScrollY = ( m_pRoot->m_style.m_eOverflowX != HM_CSS_OVERFLOW_HIDDEN && m_pRoot->m_style.m_eOverflowY != HM_CSS_OVERFLOW_HIDDEN );
}

bool hm_wcmp_doc::setViewport( double dblW, double dblH, bool bFromWindow ) {
	if ( dblW <= 0.0 || dblH <= 0.0 )
		return false;
	if ( bFromWindow )
		m_bViewportFromWindow = true;
	else if ( m_bViewportFromWindow )
		return false;   // from the moment the window has a size it decides
	if ( dblW == m_dViewportW && dblH == m_dViewportH )
		return false;
	m_dViewportW = dblW;
	m_dViewportH = dblH;
	return true;
}

bool hm_wcmp_doc::setDevice( const TCHAR* szJson, hm_wxss_string* pstrError ) {
	if ( !szJson || !*szJson ) {
		m_device = hm_wcmp_device();   // the desktop default
	} else if ( !hm_wcmp_device_parse( m_device, szJson, pstrError ) ) {
		return false;
	}
	// a page without a window is the device's window ( a phone profile set
	// before the connect: its first frame is already the phone's )
	setViewport( m_device.m_dWindowW, m_device.m_dWindowH, false );
	return true;
}

// a setData payload merged into data: a JSON object whose keys may be data paths
static bool _MergeData( hm_js_value& data, const TCHAR* szJson, hm_wxss_string* pstrError, const TCHAR* szWho ) {
	hm_js_value patch;
	if ( !hm_js_parse_json( szJson, patch, pstrError ) )
		return false;
	if ( patch.GetType() != hm_js_value::OBJECT ) {
		if ( pstrError )
			*pstrError = hm_wxss_string( szWho ) + _T( ": the payload is not a JSON object" );
		return false;
	}
	const hm_js_value::object_type& obj = patch.GetObject();
	for ( size_t i = 0; i < obj.size(); ++i )
		hm_js_path_set( data, obj[ i ].first.c_str(), obj[ i ].second );
	return true;
}

bool hm_wcmp_doc::setData( const TCHAR* szJson, hm_wxss_string* pstrError ) {
	return _MergeData( m_data, szJson, pstrError, _T( "setData" ) );
}

bool hm_wcmp_doc::setTabBarData( const TCHAR* szJson, hm_wxss_string* pstrError ) {
	return _MergeData( m_tabBarData, szJson, pstrError, _T( "setTabBarData" ) );
}

hm_wxss_string hm_wcmp_doc::resolvePath( const hm_wxss_string& strSrc ) const {
	if ( !strSrc.empty() && ( strSrc[ 0 ] == _T( '/' ) || strSrc[ 0 ] == _T( '\\' ) ) )
		return m_strRoot + strSrc.substr( 1 );
	return m_strPageDir + strSrc;
}

// pre-order: the page root first, every parent before its children
static void _IndexNodes( hm_css_node* pNode, std::vector< hm_css_node* >& nodes,
                         std::map< unsigned int, hm_css_node* >& mapIds ) {
	nodes.push_back( pNode );
	if ( pNode->m_uId )
		mapIds[ pNode->m_uId ] = pNode;
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_IndexNodes( pNode->m_containerChildren[ i ], nodes, mapIds );
}

void hm_wcmp_doc::reindex() {
	m_nodes.clear();
	m_mapIds.clear();
	if ( m_pRoot )
		_IndexNodes( m_pRoot, m_nodes, m_mapIds );
}

hm_css_node* hm_wcmp_doc::findNode( unsigned int uId ) const {
	std::map< unsigned int, hm_css_node* >::const_iterator it = m_mapIds.find( uId );
	return ( it != m_mapIds.end() ) ? it->second : NULL;
}

bool hm_wcmp_doc::isNodeId( unsigned int uId ) const {
	if ( uId >= m_uLoopBase && uId - m_uLoopBase < HM_WCMP_PAGE_SLOT )
		return true;   // a loop instance's number, this page's
	return ( uId >= m_uIdBase ) && ( uId - m_uIdBase < m_nStaticIds );   // another page's numbers are never this page's
}

void hm_wcmp_doc::takeGoneIds( std::vector< unsigned int >& ids ) {
	ids.clear();
	ids.swap( m_idsGone );
}
