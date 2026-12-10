#include "stdafx.h"
#include <stdio.h>
#include <io.h>
#include <string.h>
#include <wchar.h>
#include "win\wcmp\hm_wxml.h"
#include "win\hm_win_misc.h"
#include "json.h"
#include <vector>
#include <utility>

typedef std::vector< std::pair< hm_wxss_string, hm_wxss_string > > _attrs_type;
// literal props of a component usage, visible to wx:if inside the component
typedef std::map< hm_wxss_string, hm_wxss_string > _vars_type;
// element -> slot name ( the usage's children by their "slot" attr, the
// component's <slot> elements by their "name" attr; absent = default slot )
typedef std::map< hm_css_node*, hm_wxss_string > _slots_type;

static void _ParseChildren( const TCHAR* s, size_t& i, size_t n, hm_css_node* pParent, const hm_wxml_ctx& ctx,
                            _slots_type& slots, const _vars_type* pVars, int nDepth,
                            const hm_wxss_string& strClose, bool& bError );

static bool _IsSpace( TCHAR c ) {
	return c == _T( ' ' ) || c == _T( '\t' ) || c == _T( '\r' ) || c == _T( '\n' );
}

static hm_wxss_string _Trim( const hm_wxss_string& strIn ) {
	size_t a = 0, b = strIn.size();
	while ( a < b && _IsSpace( strIn[ a ] ) ) ++a;
	while ( b > a && _IsSpace( strIn[ b - 1 ] ) ) --b;
	return strIn.substr( a, b - a );
}

// "{{...}}" removed, whitespace runs collapsed to one space, ends trimmed
static hm_wxss_string _StripBindings( const hm_wxss_string& strIn ) {
	hm_wxss_string strOut;
	bool bSpace = false;
	for ( size_t i = 0; i < strIn.size(); ) {
		if ( strIn.compare( i, 2, _T( "{{" ) ) == 0 ) {
			size_t j = strIn.find( _T( "}}" ), i + 2 );
			i = ( j == hm_wxss_string::npos ) ? strIn.size() : j + 2;
			continue;
		}
		TCHAR c = strIn[ i++ ];
		if ( _IsSpace( c ) ) {
			bSpace = true;
			continue;
		}
		if ( bSpace && !strOut.empty() )
			strOut += _T( ' ' );
		bSpace = false;
		strOut += c;
	}
	return strOut;
}

// text up to the next '<' ( a few entities decoded, bindings stripped )
static hm_wxss_string _ReadText( const TCHAR* s, size_t& i, size_t n ) {
	static const struct { const TCHAR* m_szName; TCHAR m_c; } s_aryEntity[] = {
		{ _T( "&nbsp;" ), _T( ' ' ) }, { _T( "&lt;" ), _T( '<' ) }, { _T( "&gt;" ), _T( '>' ) },
		{ _T( "&quot;" ), _T( '"' ) }, { _T( "&amp;" ), _T( '&' ) } };
	hm_wxss_string strRaw;
	while ( i < n && s[ i ] != _T( '<' ) ) {
		size_t k;
		for ( k = 0; k < 5; ++k ) {
			size_t len = _tcslen( s_aryEntity[ k ].m_szName );
			if ( _tcsncmp( s + i, s_aryEntity[ k ].m_szName, len ) == 0 ) {
				strRaw += s_aryEntity[ k ].m_c;
				i += len;
				break;
			}
		}
		if ( k == 5 )
			strRaw += s[ i++ ];
	}
	return _StripBindings( strRaw );
}

// tag / attribute name
static hm_wxss_string _ReadName( const TCHAR* s, size_t& i, size_t n ) {
	size_t a = i;
	while ( i < n && !_IsSpace( s[ i ] ) && s[ i ] != _T( '=' ) && s[ i ] != _T( '>' ) && s[ i ] != _T( '/' ) )
		++i;
	return hm_wxss_string( s + a, i - a );
}

static bool _IsQuote( TCHAR c ) {
	return c == _T( '"' ) || c == _T( '\'' );
}

// from inside a tag to just past its '>'
static void _SkipToTagEnd( const TCHAR* s, size_t& i, size_t n ) {
	while ( i < n ) {
		if ( _IsQuote( s[ i ] ) ) {
			TCHAR cQuote = s[ i++ ];
			while ( i < n && s[ i ] != cQuote ) ++i;
			if ( i < n ) ++i;
		} else if ( s[ i ] == _T( '>' ) ) {
			++i;
			return;
		} else {
			++i;
		}
	}
}

// i = just after the tag name; returns false on a truncated tag
static bool _ParseAttrs( const TCHAR* s, size_t& i, size_t n, _attrs_type& attrs, bool& bSelfClose ) {
	bSelfClose = false;
	while ( i < n ) {
		while ( i < n && _IsSpace( s[ i ] ) ) ++i;
		if ( i >= n )
			return false;
		if ( s[ i ] == _T( '>' ) ) {
			++i;
			return true;
		}
		if ( s[ i ] == _T( '/' ) ) {
			++i;
			bSelfClose = true;
			continue;
		}
		hm_wxss_string strName = _ReadName( s, i, n );
		hm_wxss_string strValue;
		while ( i < n && _IsSpace( s[ i ] ) ) ++i;
		if ( i < n && s[ i ] == _T( '=' ) ) {
			++i;
			while ( i < n && _IsSpace( s[ i ] ) ) ++i;
			if ( i < n && _IsQuote( s[ i ] ) ) {
				TCHAR cQuote = s[ i++ ];
				size_t v = i;
				while ( i < n && s[ i ] != cQuote ) ++i;
				strValue.assign( s + v, i - v );
				if ( i < n ) ++i;
			} else {
				size_t v = i;
				while ( i < n && !_IsSpace( s[ i ] ) && s[ i ] != _T( '>' ) ) ++i;
				strValue.assign( s + v, i - v );
			}
		}
		attrs.push_back( std::make_pair( strName, strValue ) );
	}
	return false;
}

static const TCHAR* _Attr( const _attrs_type& attrs, const TCHAR* szName ) {
	for ( size_t i = 0; i < attrs.size(); ++i ) {
		if ( attrs[ i ].first == szName )
			return attrs[ i ].second.c_str();
	}
	return NULL;
}

// a bare data field ( "{{loading}}" ): letters, digits, '_' - no operators
static bool _IsIdentifier( const hm_wxss_string& str ) {
	if ( str.empty() )
		return false;
	for ( size_t i = 0; i < str.size(); ++i ) {
		TCHAR c = str[ i ];
		if ( !( ( c >= _T( 'a' ) && c <= _T( 'z' ) ) || ( c >= _T( 'A' ) && c <= _T( 'Z' ) )
		       || ( c >= _T( '0' ) && c <= _T( '9' ) ) || c == _T( '_' ) ) )
			return false;
	}
	return true;
}

// decidable without page data: literal true / false, a literal prop of the
// enclosing component usage, and a data field nobody set yet ( falsy, as in
// a real page before setData ). every other expression is not decidable.
static bool _LiteralBool( const hm_wxss_string& strExpr, const _vars_type* pVars, bool& bValue ) {
	hm_wxss_string str = _Trim( strExpr );
	if ( str.size() >= 4 && str.compare( 0, 2, _T( "{{" ) ) == 0 && str.compare( str.size() - 2, 2, _T( "}}" ) ) == 0 ) {
		str = _Trim( str.substr( 2, str.size() - 4 ) );
		_vars_type::const_iterator it = pVars ? pVars->find( str ) : _vars_type::const_iterator();
		if ( !pVars || it == pVars->end() ) {
			if ( _IsIdentifier( str ) ) {
				bValue = false;
				return true;
			}
			return false;
		}
		str = it->second;
	}
	if ( str == _T( "true" ) ) { bValue = true; return true; }
	if ( str == _T( "false" ) ) { bValue = false; return true; }
	return false;
}

// a wx:if / wx:elif condition without page data: a literal false ( and an
// unset bare field ) is false, everything else counts as taken
static bool _CondTrue( const TCHAR* szExpr, const _vars_type* pVars ) {
	bool bValue = true;
	return !( _LiteralBool( szExpr, pVars, bValue ) && !bValue );
}

// i = just past a rejected open tag; skips the whole element ( nested
// same-name elements tracked ). false = the file ended inside it.
static bool _SkipElement( const TCHAR* s, size_t& i, size_t n, const hm_wxss_string& strTag ) {
	int nDepth = 1;
	while ( i < n && nDepth > 0 ) {
		if ( s[ i ] != _T( '<' ) ) {
			++i;
			continue;
		}
		if ( _tcsncmp( s + i, _T( "<!--" ), 4 ) == 0 ) {
			const TCHAR* pEnd = _tcsstr( s + i, _T( "-->" ) );
			i = pEnd ? (size_t)( pEnd - s ) + 3 : n;
			continue;
		}
		bool bClose = ( _tcsncmp( s + i, _T( "</" ), 2 ) == 0 );
		i += bClose ? 2 : 1;
		hm_wxss_string strName = _ReadName( s, i, n );
		_attrs_type attrs;
		bool bSelfClose = false;
		_ParseAttrs( s, i, n, attrs, bSelfClose );
		if ( strName != strTag )
			continue;
		if ( bClose )
			--nDepth;
		else if ( !bSelfClose )
			++nDepth;
	}
	return nDepth == 0;
}

static void _PushClasses( hm_css_node* pNode, const hm_wxss_string& strCls ) {
	size_t a = 0;
	while ( a < strCls.size() ) {
		size_t b = strCls.find( _T( ' ' ), a );
		if ( b == hm_wxss_string::npos )
			b = strCls.size();
		pNode->m_containerCls.push_back( strCls.substr( a, b - a ) );
		a = b + 1;
	}
}

// an inline style with its bindings stripped; declarations left without a
// value ( "color: {{c}}" -> "color:" ) are dropped
static hm_wxss_string _CleanStyle( const hm_wxss_string& strStyle ) {
	hm_wxss_string strOut;
	hm_wxss_string strIn = _StripBindings( strStyle );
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

static void _ApplyAttrs( hm_css_node* pNode, const _attrs_type& attrs, _slots_type& slots ) {
	for ( size_t i = 0; i < attrs.size(); ++i ) {
		const hm_wxss_string& strName = attrs[ i ].first;
		const hm_wxss_string& strValue = attrs[ i ].second;
		pNode->m_mapAttrs[ strName ] = strValue;   // kept as written for the later steps
		if ( strName == _T( "class" ) ) {
			_PushClasses( pNode, _StripBindings( strValue ) );
		} else if ( strName == _T( "style" ) ) {
			pNode->m_strStyle = _CleanStyle( strValue );
		} else if ( strName == _T( "src" ) ) {
			pNode->m_strSrc = _StripBindings( strValue );
		} else if ( strName == _T( "scroll-y" ) ) {
			pNode->m_bScrollY = true;
		} else if ( strName == _T( "placeholder" ) ) {
			pNode->m_strText = _StripBindings( strValue );
		} else if ( strName == _T( "slot" ) ) {
			slots[ pNode ] = strValue;
		} else if ( strName == _T( "name" ) && pNode->m_strTag == _T( "slot" ) ) {
			slots[ pNode ] = strValue;
		}
	}
}

// every <slot> in pNode's subtree gives way to the usage children of the same
// slot name ( default slot = children without a slot attribute )
static void _FillSlots( hm_css_node* pNode, hm_css_node* pUsage, const _slots_type& slotsUsage, const _slots_type& slotsComp ) {
	hm_css_node::container_type& kids = pNode->m_containerChildren;
	for ( size_t i = 0; i < kids.size(); ) {
		hm_css_node* pKid = kids[ i ];
		if ( pKid->m_strTag != _T( "slot" ) ) {
			_FillSlots( pKid, pUsage, slotsUsage, slotsComp );
			++i;
			continue;
		}
		hm_wxss_string strSlot;
		_slots_type::const_iterator itSlot = slotsComp.find( pKid );
		if ( itSlot != slotsComp.end() )
			strSlot = itSlot->second;
		delete pKid;
		kids.erase( kids.begin() + i );
		hm_css_node::container_type& usageKids = pUsage->m_containerChildren;
		for ( size_t j = 0; j < usageKids.size(); ) {
			hm_css_node* pUsageKid = usageKids[ j ];
			hm_wxss_string strWant;
			_slots_type::const_iterator it = slotsUsage.find( pUsageKid );
			if ( it != slotsUsage.end() )
				strWant = it->second;
			if ( strWant != strSlot ) {
				++j;
				continue;
			}
			pUsageKid->m_pParent = pNode;
			kids.insert( kids.begin() + i, pUsageKid );
			usageKids.erase( usageKids.begin() + j );
			++i;
		}
	}
}

// a custom component usage: the tag itself is a node - the component's HOST
// ( as in WeChat without virtualHost ) - carrying the usage attributes (
// class / style / hidden / slot ... ); the component's markup hangs below
// it and the usage's children fill its slots
static void _SpawnComponent( const TCHAR* szComp, const TCHAR* s, size_t& i, size_t n, bool bSelfClose, const _attrs_type& attrs,
                             hm_css_node* pParent, const hm_wxml_ctx& ctx, _slots_type& slots, const _vars_type* pVars, int nDepth,
                             const hm_wxss_string& strTag, bool& bError ) {
	hm_css_node* pHost = pParent->AddChild();
	pHost->m_strTag = strTag;
	pHost->m_bHost = true;
	_ApplyAttrs( pHost, attrs, slots );
	//
	_vars_type vars;   // the usage's literal props, visible to wx:if inside the component
	for ( size_t k = 0; k < attrs.size(); ++k ) {
		hm_wxss_string strV = _Trim( attrs[ k ].second );
		if ( strV.size() >= 4 && strV.compare( 0, 2, _T( "{{" ) ) == 0 && strV.compare( strV.size() - 2, 2, _T( "}}" ) ) == 0 )
			strV = _Trim( strV.substr( 2, strV.size() - 4 ) );
		vars[ attrs[ k ].first ] = strV;
	}
	hm_css_node usage;
	_slots_type slotsUsage;
	if ( !bSelfClose )
		_ParseChildren( s, i, n, &usage, ctx, slotsUsage, pVars, nDepth, strTag, bError );
	//
	hm_css_node comp;
	_slots_type slotsComp;
	size_t iComp = 0;
	_ParseChildren( szComp, iComp, _tcslen( szComp ), &comp, ctx, slotsComp, &vars, nDepth + 1, hm_wxss_string(), bError );
	//
	hm_css_node::container_type& roots = comp.m_containerChildren;
	for ( size_t r = 0; r < roots.size(); ++r ) {
		hm_css_node* pRootComp = roots[ r ];
		pRootComp->m_pParent = pHost;
		_FillSlots( pRootComp, &usage, slotsUsage, slotsComp );
		pHost->m_containerChildren.push_back( pRootComp );
	}
	comp.m_containerChildren.clear();   // the roots moved to the host
}

// strClose = the closing tag that ends this body ( empty = document level )
static void _ParseChildren( const TCHAR* s, size_t& i, size_t n, hm_css_node* pParent, const hm_wxml_ctx& ctx,
                            _slots_type& slots, const _vars_type* pVars, int nDepth,
                            const hm_wxss_string& strClose, bool& bError ) {
	bool bChain = false, bChainTaken = false;   // the wx:if / elif / else chain of the sibling elements
	while ( i < n ) {
		if ( s[ i ] != _T( '<' ) ) {
			hm_wxss_string strText = _ReadText( s, i, n );
			if ( !strText.empty() )
				pParent->m_strText = pParent->m_strText.empty() ? strText : pParent->m_strText + _T( ' ' ) + strText;
			continue;
		}
		if ( _tcsncmp( s + i, _T( "<!--" ), 4 ) == 0 ) {
			const TCHAR* pEnd = _tcsstr( s + i, _T( "-->" ) );
			i = pEnd ? (size_t)( pEnd - s ) + 3 : n;
			continue;
		}
		if ( _tcsncmp( s + i, _T( "<!" ), 2 ) == 0 || _tcsncmp( s + i, _T( "<?" ), 2 ) == 0 ) {
			i += 2;
			_SkipToTagEnd( s, i, n );
			continue;
		}
		if ( _tcsncmp( s + i, _T( "</" ), 2 ) == 0 ) {
			i += 2;
			hm_wxss_string strTagClose = _ReadName( s, i, n );
			_SkipToTagEnd( s, i, n );
			if ( strTagClose != strClose )   // stray or mismatched closing tag
				bError = true;
			return;
		}
		++i;
		hm_wxss_string strTag = _ReadName( s, i, n );
		if ( strTag.empty() ) {   // a bare '<' in text ( must be &lt; - survive it )
			pParent->m_strText += _T( '<' );
			continue;
		}
		_attrs_type attrs;
		bool bSelfClose = false;
		if ( !_ParseAttrs( s, i, n, attrs, bSelfClose ) ) {   // the file ended inside a tag
			bError = true;
			return;
		}
		// conditional rendering: wx:if opens a sibling chain, wx:elif /
		// wx:else continue it ( an orphan elif / else is a plain element )
		bool bRender = true;
		const TCHAR* szIf = _Attr( attrs, _T( "wx:if" ) );
		const TCHAR* szElif = _Attr( attrs, _T( "wx:elif" ) );
		bool bElse = _Attr( attrs, _T( "wx:else" ) ) != NULL;
		if ( szIf ) {
			bRender = _CondTrue( szIf, pVars );
			bChain = true;
			bChainTaken = bRender;
		} else if ( bChain && bElse ) {
			bRender = !bChainTaken;
			bChain = false;
		} else if ( bChain && szElif ) {
			bRender = !bChainTaken && _CondTrue( szElif, pVars );
			bChainTaken = bChainTaken || bRender;
		} else {
			bChain = false;   // a plain element ends the chain
		}
		// hidden: a bare attribute or a literal true hides; a data binding
		// nobody set yet may clear at runtime - shown
		const TCHAR* szHidden = _Attr( attrs, _T( "hidden" ) );
		if ( bRender && szHidden ) {
			bool bHidden = false;
			if ( !*szHidden || ( _LiteralBool( szHidden, pVars, bHidden ) && bHidden ) )
				bRender = false;
		}
		if ( !bRender ) {
			if ( !bSelfClose && !_SkipElement( s, i, n, strTag ) )
				bError = true;
			continue;
		}
		// transparent containers: children join the parent directly
		if ( strTag == _T( "block" ) || strTag == _T( "page-meta" ) ) {
			if ( !bSelfClose )
				_ParseChildren( s, i, n, pParent, ctx, slots, pVars, nDepth, strTag, bError );
			continue;
		}
		std::map< hm_wxss_string, hm_wxss_string >::const_iterator itComp = ctx.m_mapComponents.find( strTag );
		if ( itComp != ctx.m_mapComponents.end() ) {
			if ( nDepth < 16 )
				_SpawnComponent( itComp->second.c_str(), s, i, n, bSelfClose, attrs, pParent, ctx, slots, pVars, nDepth, strTag, bError );
			else if ( !bSelfClose && !_SkipElement( s, i, n, strTag ) )
				bError = true;
			continue;
		}
		hm_css_node* pNode = pParent->AddChild();
		pNode->m_strTag = strTag;
		_ApplyAttrs( pNode, attrs, slots );
		if ( !bSelfClose )
			_ParseChildren( s, i, n, pNode, ctx, slots, pVars, nDepth, strTag, bError );
	}
	if ( !strClose.empty() )   // the file ended inside the element
		bError = true;
}

bool HMLIB_API hm_wxml_parse( const TCHAR* szText, hm_css_node* pRoot, const hm_wxml_ctx& ctx ) {
	if ( !szText || !pRoot )
		return false;
	_slots_type slots;
	size_t i = 0;
	bool bError = false;
	_ParseChildren( szText, i, _tcslen( szText ), pRoot, ctx, slots, NULL, 0, hm_wxss_string(), bError );
	return !bError;
}

//////////////////////////////////////////////////////////////////////////
// project layout
typedef std::basic_string< TCHAR > _path_string;

// whole file as bytes ( a UTF-8 BOM is skipped )
static bool _ReadFile( const TCHAR* szPath, std::string& strOut ) {
	FILE* fp = _tfopen( szPath, _T( "rb" ) );
	if ( !fp )
		return false;
	char szBuf[ 4096 ];
	size_t n;
	while ( ( n = fread( szBuf, 1, sizeof( szBuf ), fp ) ) > 0 )
		strOut.append( szBuf, n );
	fclose( fp );
	if ( strOut.compare( 0, 3, "\xef\xbb\xbf" ) == 0 )
		strOut.erase( 0, 3 );
	return true;
}

// whole UTF-8 file as TCHAR text
static bool _ReadTextFile( const TCHAR* szPath, hm_wxss_string& strOut ) {
	std::string strBytes;
	if ( !_ReadFile( szPath, strBytes ) )
		return false;
	return MultiByteToTChar( strBytes, strOut ) != FALSE;
}

// the directory part of a path, trailing separator included
static _path_string _DirOf( const _path_string& strPath ) {
	size_t p = strPath.find_last_of( _T( "\\/" ) );
	return ( p == _path_string::npos ) ? _path_string() : strPath.substr( 0, p + 1 );
}

static _path_string _ParentDir( const _path_string& strDir ) {
	return _DirOf( strDir.substr( 0, strDir.size() - 1 ) );
}

// the nearest ancestor directory holding app.json, else the page directory
static _path_string _FindProjectRoot( const _path_string& strDir ) {
	_path_string strCur = strDir;
	while ( !strCur.empty() ) {
		if ( _taccess( ( strCur + _T( "app.json" ) ).c_str(), 0 ) == 0 )
			return strCur;
		strCur = _ParentDir( strCur );
	}
	return strDir;
}

// the page / component json carries one thing the markup needs:
// "usingComponents" ( tag -> component path ), read with jsoncpp ( the
// engine's json library; these files allow comments and trailing commas ).
// the components' markup joins the context, their wxss the cascade ( a
// component's own components after ).
static void _LoadComponents( const TCHAR* szJsonPath, const _path_string& strRoot, const _path_string& strDir,
                             hm_wxml_ctx& ctx, std::vector< hm_wxss_string >& strStyles, int nDepth ) {
	std::string strJson;
	if ( nDepth > 8 || !_ReadFile( szJsonPath, strJson ) )
		return;
	Json::Value valRoot;
	Json::Reader reader;
	if ( !reader.parse( strJson, valRoot ) )
		return;
	const Json::Value& valUsing = valRoot[ "usingComponents" ];
	if ( !valUsing.isObject() )
		return;
	Json::Value::Members members = valUsing.getMemberNames();
	for ( size_t i = 0; i < members.size(); ++i ) {
		hm_wxss_string strTag, strBase;
		if ( !valUsing[ members[ i ] ].isString() )
			continue;
		MultiByteToTChar( members[ i ], strTag );
		MultiByteToTChar( valUsing[ members[ i ] ].asString(), strBase );
		_path_string strBasePath = ( !strBase.empty() && strBase[ 0 ] == _T( '/' ) )
		                           ? strRoot + strBase.substr( 1 ) : strDir + strBase;
		hm_wxss_string strText;
		if ( _ReadTextFile( ( strBasePath + _T( ".wxml" ) ).c_str(), strText ) )
			ctx.m_mapComponents[ strTag ] = strText;
		if ( _ReadTextFile( ( strBasePath + _T( ".wxss" ) ).c_str(), strText ) )
			strStyles.push_back( strText );
		_LoadComponents( ( strBasePath + _T( ".json" ) ).c_str(), strRoot, _DirOf( strBasePath + _T( ".wxss" ) ),
		                 ctx, strStyles, nDepth + 1 );
	}
}

bool HMLIB_API hm_wxml_load_page( const TCHAR* szPagePath, hm_wxml_page& page ) {
	if ( !szPagePath || !*szPagePath )
		return false;
	_path_string strPath( szPagePath );
	if ( strPath.size() < 7 || _tcsicmp( strPath.c_str() + strPath.size() - 5, _T( ".wxml" ) ) != 0 )
		return false;   // the page is named by its .wxml
	page.m_strPageDir = _DirOf( strPath );
	page.m_strRoot = _FindProjectRoot( page.m_strPageDir );
	_path_string strBase = strPath.substr( 0, strPath.size() - 5 );   // without ".wxml"
	// cascade order: app.wxss < the components' wxss < the page's own
	hm_wxss_string strText;
	if ( _ReadTextFile( ( page.m_strRoot + _T( "app.wxss" ) ).c_str(), strText ) )
		page.m_styles.push_back( strText );
	_LoadComponents( ( strBase + _T( ".json" ) ).c_str(), page.m_strRoot, page.m_strPageDir, page.m_ctx, page.m_styles, 0 );
	if ( _ReadTextFile( ( strBase + _T( ".wxss" ) ).c_str(), strText ) )
		page.m_styles.push_back( strText );
	return _ReadTextFile( szPagePath, page.m_strMarkup );
}
