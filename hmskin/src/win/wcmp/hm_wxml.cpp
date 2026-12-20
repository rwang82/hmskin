#include "stdafx.h"
#include <stdio.h>
#include <io.h>
#include <string.h>
#include <wchar.h>
#include "win\wcmp\hm_wxml.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include "win\hm_win_misc.h"
#include "json.h"
#include <vector>
#include <utility>

// the parser builds STRUCTURE and nothing else: every element goes into the
// tree, wx:if / hidden / {{ ... }} stay as written in the attributes and
// the text templates - hm_wcmp_doc::bind decides them against the data.
// <block> ( and <page-meta> ) become transparent nodes: no box of their own,
// their children join the parent's flow ( hm_css_layout ).

typedef std::vector< std::pair< hm_wxss_string, hm_wxss_string > > _attrs_type;
// element -> slot name ( the usage's children by their "slot" attr, the
// component's <slot> elements by their "name" attr; absent = default slot )
typedef std::map< hm_css_node*, hm_wxss_string > _slots_type;

static void _ParseChildren( const TCHAR* s, size_t& i, size_t n, hm_css_node* pParent, const hm_wxml_ctx& ctx,
                            _slots_type& slots, int nDepth, const hm_wxss_string& strClose, bool& bError );

static bool _IsSpace( TCHAR c ) {
	return c == _T( ' ' ) || c == _T( '\t' ) || c == _T( '\r' ) || c == _T( '\n' );
}

// text up to the next '<' as a TEMPLATE: entities decoded, whitespace runs
// outside bindings collapsed to one space, the ends trimmed, "{{ ... }}"
// kept verbatim for bind()
static hm_wxss_string _ReadText( const TCHAR* s, size_t& i, size_t n ) {
	static const struct { const TCHAR* m_szName; TCHAR m_c; } s_aryEntity[] = {
		{ _T( "&nbsp;" ), _T( ' ' ) }, { _T( "&lt;" ), _T( '<' ) }, { _T( "&gt;" ), _T( '>' ) },
		{ _T( "&quot;" ), _T( '"' ) }, { _T( "&amp;" ), _T( '&' ) } };
	hm_wxss_string strOut;
	bool bSpace = false;
	while ( i < n && s[ i ] != _T( '<' ) ) {
		if ( s[ i ] == _T( '{' ) && i + 1 < n && s[ i + 1 ] == _T( '{' ) ) {
			size_t j = i + 2;
			while ( j + 1 < n && !( s[ j ] == _T( '}' ) && s[ j + 1 ] == _T( '}' ) ) )
				++j;
			size_t e = ( j + 1 < n ) ? j + 2 : n;
			if ( bSpace && !strOut.empty() )
				strOut += _T( ' ' );
			strOut.append( s + i, e - i );
			bSpace = false;
			i = e;
			continue;
		}
		size_t k;
		for ( k = 0; k < 5; ++k ) {
			size_t len = _tcslen( s_aryEntity[ k ].m_szName );
			if ( i + len <= n && _tcsncmp( s + i, s_aryEntity[ k ].m_szName, len ) == 0 ) {
				if ( bSpace && !strOut.empty() )
					strOut += _T( ' ' );
				bSpace = false;
				strOut += s_aryEntity[ k ].m_c;
				i += len;
				break;
			}
		}
		if ( k == 5 ) {
			TCHAR c = s[ i++ ];
			if ( _IsSpace( c ) )
				bSpace = true;
			else {
				if ( bSpace && !strOut.empty() )
					strOut += _T( ' ' );
				bSpace = false;
				strOut += c;
			}
		}
	}
	return strOut;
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

// i = just past an open tag; skips the whole element ( nested same-name
// elements tracked ). false = the file ended inside it.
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

static void _ApplyAttrs( hm_css_node* pNode, const _attrs_type& attrs, _slots_type& slots ) {
	for ( size_t i = 0; i < attrs.size(); ++i ) {
		const hm_wxss_string& strName = attrs[ i ].first;
		pNode->m_mapAttrs[ strName ] = attrs[ i ].second;   // kept as written for bind()
		if ( strName == _T( "slot" ) || ( strName == _T( "name" ) && pNode->m_strTag == _T( "slot" ) ) )
			slots[ pNode ] = attrs[ i ].second;
	}
}

// the style scope a piece of markup is written in ( hm_css_node::m_uScope / m_bAcceptShared )
struct _scope {
	unsigned int m_uScope;
	bool m_bAcceptShared;
	_scope( unsigned int uScope, bool bAcceptShared ) : m_uScope( uScope ), m_bAcceptShared( bAcceptShared ) {}
};

static void _ParseChildren( const TCHAR* s, size_t& i, size_t n, hm_css_node* pParent, const hm_wxml_ctx& ctx,
                            _slots_type& slots, int nDepth, const _scope& sc, const hm_wxss_string& strClose, bool& bError );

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
			pUsageKid->m_bFromSlot = true;   // bound in the page's scope
			kids.insert( kids.begin() + i, pUsageKid );
			usageKids.erase( usageKids.begin() + j );
			++i;
		}
	}
}

// which script stand-in a component needs: the weui navigation-bar is known
// by the data its markup reads ( its attached() sets them from the device ),
// wherever its files live and whatever the tag is called
static unsigned int _StandInOf( const TCHAR* szComp ) {
	if ( _tcsstr( szComp, _T( "innerPaddingRight" ) ) && _tcsstr( szComp, _T( "leftWidth" ) )
	     && _tcsstr( szComp, _T( "safeAreaTop" ) ) )
		return HM_WCMP_STANDIN_WEUI_NAVBAR;
	return HM_WCMP_STANDIN_NONE;
}

// a custom component usage: the tag itself is a node - the component's HOST
// ( as in WeChat without virtualHost ) - carrying the usage attributes (
// class / style / hidden / slot ... ); the component's markup hangs below
// it and the usage's children fill its slots. the usage attributes stay
// templates on the host: bind() evaluates them into the component's props
static void _SpawnComponent( const TCHAR* szComp, const TCHAR* s, size_t& i, size_t n, bool bSelfClose, const _attrs_type& attrs,
                             hm_css_node* pParent, const hm_wxml_ctx& ctx, _slots_type& slots, int nDepth, const _scope& sc,
                             const hm_wxss_string& strTag, bool& bError ) {
	hm_css_node* pHost = pParent->AddChild();
	pHost->m_strTag = strTag;
	pHost->m_bHost = true;
	// the usage tag is the USER's node ( its class is the user's ); it hosts
	// the component's scope, whose isolation decides what its own markup takes
	pHost->m_uScope = sc.m_uScope;
	pHost->m_bAcceptShared = sc.m_bAcceptShared;
	pHost->m_uHostOf = sc.m_uScope;
	pHost->m_uStandIn = _StandInOf( szComp );
	_scope scInner( sc.m_uScope, false );   // not registered ( a hand-built context ): an isolated piece of the user's scope
	std::map< hm_wxss_string, hm_wxml_component >::const_iterator itInfo = ctx.m_mapStyles.find( strTag );
	if ( itInfo != ctx.m_mapStyles.end() ) {
		pHost->m_uHostOf = itInfo->second.m_uScope;
		scInner = _scope( itInfo->second.m_uScope, itInfo->second.m_bAcceptShared );
	}
	_ApplyAttrs( pHost, attrs, slots );
	//
	hm_css_node usage;
	_slots_type slotsUsage;
	if ( !bSelfClose )
		_ParseChildren( s, i, n, &usage, ctx, slotsUsage, nDepth, sc, strTag, bError );
	//
	hm_css_node comp;
	_slots_type slotsComp;
	size_t iComp = 0;
	_ParseChildren( szComp, iComp, _tcslen( szComp ), &comp, ctx, slotsComp, nDepth + 1, scInner, hm_wxss_string(), bError );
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
                            _slots_type& slots, int nDepth, const _scope& sc, const hm_wxss_string& strClose, bool& bError ) {
	while ( i < n ) {
		if ( s[ i ] != _T( '<' ) ) {
			hm_wxss_string strText = _ReadText( s, i, n );
			if ( !strText.empty() )
				pParent->m_strTextTpl = pParent->m_strTextTpl.empty() ? strText : pParent->m_strTextTpl + _T( ' ' ) + strText;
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
			pParent->m_strTextTpl += _T( '<' );
			continue;
		}
		_attrs_type attrs;
		bool bSelfClose = false;
		if ( !_ParseAttrs( s, i, n, attrs, bSelfClose ) ) {   // the file ended inside a tag
			bError = true;
			return;
		}
		if ( strTag == _T( "wxs" ) ) {   // a wxs module: script, no markup
			if ( !bSelfClose && !_SkipElement( s, i, n, strTag ) )
				bError = true;
			continue;
		}
		std::map< hm_wxss_string, hm_wxss_string >::const_iterator itComp = ctx.m_mapComponents.find( strTag );
		if ( itComp != ctx.m_mapComponents.end() ) {
			if ( nDepth < 16 )
				_SpawnComponent( itComp->second.c_str(), s, i, n, bSelfClose, attrs, pParent, ctx, slots, nDepth, sc, strTag, bError );
			else if ( !bSelfClose && !_SkipElement( s, i, n, strTag ) )
				bError = true;
			continue;
		}
		hm_css_node* pNode = pParent->AddChild();
		pNode->m_strTag = strTag;
		pNode->m_uScope = sc.m_uScope;   // styled by the scope this markup was written in
		pNode->m_bAcceptShared = sc.m_bAcceptShared;
		pNode->m_bTransparent = ( strTag == _T( "block" ) || strTag == _T( "page-meta" ) );
		_ApplyAttrs( pNode, attrs, slots );
		pNode->m_bLoopTpl = ( pNode->m_mapAttrs.find( _T( "wx:for" ) ) != pNode->m_mapAttrs.end() );
		if ( !bSelfClose )
			_ParseChildren( s, i, n, pNode, ctx, slots, nDepth, sc, strTag, bError );
	}
	if ( !strClose.empty() )   // the file ended inside the element
		bError = true;
}

bool HMLIB_API hm_wxml_parse( const TCHAR* szText, hm_css_node* pRoot, const hm_wxml_ctx& ctx, unsigned int uScope, bool bAcceptShared ) {
	if ( !szText || !pRoot )
		return false;
	_slots_type slots;
	size_t i = 0;
	bool bError = false;
	_ParseChildren( szText, i, _tcslen( szText ), pRoot, ctx, slots, 0, _scope( uScope, bAcceptShared ), hm_wxss_string(), bError );
	// the tree as it renders without data: every binding is undefined
	hm_wcmp_bind_tree( pRoot, NULL, NULL, 0.0, 0.0 );
	return !bError;
}

HMLIB_API hm_css_node* hm_wxml_spawn( const TCHAR* szTag, hm_css_node* pParent, const hm_wxml_ctx& ctx,
                                      unsigned int uScope, bool bAcceptShared ) {
	if ( !szTag || !*szTag || !pParent )
		return NULL;
	std::map< hm_wxss_string, hm_wxss_string >::const_iterator itComp = ctx.m_mapComponents.find( hm_wxss_string( szTag ) );
	if ( itComp == ctx.m_mapComponents.end() )
		return NULL;
	_attrs_type attrs;
	_slots_type slots;
	bool bError = false;
	size_t i = 0, n = 0;   // no usage markup: nothing to parse around the host
	const hm_wxss_string strEmpty;
	const size_t nBefore = pParent->m_containerChildren.size();
	_SpawnComponent( itComp->second.c_str(), strEmpty.c_str(), i, n, true, attrs, pParent, ctx, slots, 0,
	                 _scope( uScope, bAcceptShared ), hm_wxss_string( szTag ), bError );
	return ( pParent->m_containerChildren.size() == nBefore + 1 ) ? pParent->m_containerChildren.back() : NULL;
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
// "styleIsolation" of a page / component json, as WeChat has it ( measured
// in its devtools ): isolated = its class rules stay inside, it takes no
// shared ones; apply-shared = stays inside, takes shared; shared = reaches
// whoever takes shared, and takes shared. the page-* forms are the same
// three with app.wxss off in that page. anything else = the defaults
static void _ReadIsolation( const TCHAR* szJsonPath, bool& bShared, bool& bAcceptShared, bool& bAppOff ) {
	std::string strJson;
	if ( !_ReadFile( szJsonPath, strJson ) )
		return;
	Json::Value valRoot;
	Json::Reader reader;
	if ( !reader.parse( strJson, valRoot ) || !valRoot[ "styleIsolation" ].isString() )
		return;
	const std::string strVal = valRoot[ "styleIsolation" ].asString();
	if ( strVal == "isolated" || strVal == "apply-shared" || strVal == "shared"
	     || strVal == "page-isolated" || strVal == "page-apply-shared" || strVal == "page-shared" ) {
		bShared = ( strVal == "shared" || strVal.compare( 0, 6, "page-" ) == 0 );
		bAcceptShared = !( strVal == "isolated" || strVal == "page-isolated" );
		bAppOff = ( strVal.compare( 0, 6, "page-" ) == 0 );
	}
}

// a path for comparing: forward slashes, lower-case, no leading slash
static void _NormPath( hm_wxss_string& strPath ) {
	for ( size_t i = 0; i < strPath.size(); ++i ) {
		if ( strPath[ i ] == _T( '\\' ) )
			strPath[ i ] = _T( '/' );
		else if ( strPath[ i ] >= _T( 'A' ) && strPath[ i ] <= _T( 'Z' ) )
			strPath[ i ] = (TCHAR)( strPath[ i ] - _T( 'A' ) + _T( 'a' ) );
	}
	if ( !strPath.empty() && strPath[ 0 ] == _T( '/' ) )
		strPath.erase( 0, 1 );
}

// app.json: "style": "v2" = the base library's newer component looks; its
// tabBar: custom, with this page in its list = a tab page, which WeChat
// gives the developer's custom-tab-bar/index component. the page may be
// named by any path to its wxml; a pagePath is relative to the root and
// without ".wxml"
static void _ReadAppJson( const TCHAR* szAppJson, const TCHAR* szPagePath, bool& bTabBar, bool& bStyleV2 ) {
	std::string strJson;
	if ( !_ReadFile( szAppJson, strJson ) )
		return;
	Json::Value valRoot;
	Json::Reader reader;
	if ( !reader.parse( strJson, valRoot ) )
		return;
	bStyleV2 = valRoot[ "style" ].isString() && valRoot[ "style" ].asString() == "v2";
	const Json::Value& valBar = valRoot[ "tabBar" ];
	if ( !valBar.isObject() || !valBar[ "custom" ].asBool() || !valBar[ "list" ].isArray() )
		return;
	hm_wxss_string strPage( szPagePath );
	_NormPath( strPage );
	const Json::Value& valList = valBar[ "list" ];
	for ( Json::ArrayIndex i = 0; i < valList.size(); ++i ) {
		if ( !valList[ i ].isObject() || !valList[ i ][ "pagePath" ].isString() )
			continue;
		hm_wxss_string strListPath;
		MultiByteToTChar( valList[ i ][ "pagePath" ].asString(), strListPath );
		_NormPath( strListPath );
		if ( strListPath.empty() )
			continue;
		const hm_wxss_string strWant = strListPath + _T( ".wxml" );
		if ( strPage == strWant || ( strPage.size() > strWant.size() + 1
		     && strPage.compare( strPage.size() - strWant.size() - 1, strWant.size() + 1, _T( "/" ) + strWant ) == 0 ) ) {
			bTabBar = true;
			return;
		}
	}
}

// the scope of a component path: the same file is one scope however many
// tags and pages use it
static unsigned int _ScopeOf( hm_wxml_ctx& ctx, const _path_string& strPath ) {
	hm_wxss_string strScope( strPath );
	for ( size_t i = 0; i < ctx.m_strScopes.size(); ++i ) {
		if ( ctx.m_strScopes[ i ] == strScope )
			return (unsigned int)i + 1;
	}
	ctx.m_strScopes.push_back( strScope );
	return (unsigned int)ctx.m_strScopes.size();
}

// the components' markup joins the context, their wxss the cascade ( a
// component's own wxss before the components it uses itself )
static bool _RegisterComponent( const hm_wxss_string& strTag, const _path_string& strBasePath, const _path_string& strRoot,
                                hm_wxml_ctx& ctx, std::vector< hm_wxml_style >& styles, int nDepth );

static void _LoadComponents( const TCHAR* szJsonPath, const _path_string& strRoot, const _path_string& strDir,
                             hm_wxml_ctx& ctx, std::vector< hm_wxml_style >& styles, int nDepth ) {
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
		_RegisterComponent( strTag, strBasePath, strRoot, ctx, styles, nDepth );
	}
}

// one component under a tag: its scope and isolation, its markup for the
// context, its wxss for the cascade, then the components it uses itself.
// false = no markup could be read
static bool _RegisterComponent( const hm_wxss_string& strTag, const _path_string& strBasePath, const _path_string& strRoot,
                                hm_wxml_ctx& ctx, std::vector< hm_wxml_style >& styles, int nDepth ) {
	hm_wxml_component& comp = ctx.m_mapStyles[ strTag ];
	comp.m_uScope = _ScopeOf( ctx, strBasePath );
	comp.m_bShared = comp.m_bAcceptShared = false;   // isolated unless its json says otherwise
	bool bAppOff = false;
	_ReadIsolation( ( strBasePath + _T( ".json" ) ).c_str(), comp.m_bShared, comp.m_bAcceptShared, bAppOff );
	hm_wxss_string strText;
	const bool bMarkup = _ReadTextFile( ( strBasePath + _T( ".wxml" ) ).c_str(), strText );
	if ( bMarkup )
		ctx.m_mapComponents[ strTag ] = strText;
	if ( _ReadTextFile( ( strBasePath + _T( ".wxss" ) ).c_str(), strText ) )
		styles.push_back( hm_wxml_style( strText, comp.m_uScope, comp.m_bShared ) );
	_LoadComponents( ( strBasePath + _T( ".json" ) ).c_str(), strRoot, _DirOf( strBasePath + _T( ".wxss" ) ),
	                 ctx, styles, nDepth + 1 );
	return bMarkup;
}

bool HMLIB_API hm_wxml_load_page( const TCHAR* szPagePath, hm_wxml_page& page ) {
	if ( !szPagePath || !*szPagePath )
		return false;
	_path_string strPath( szPagePath );
	if ( strPath.size() < 7 || _tcsicmp( strPath.c_str() + strPath.size() - 5, _T( ".wxml" ) ) != 0 )
		return false;   // the page is named by its .wxml
	page.m_strPageDir = _DirOf( strPath );
	page.m_strRoot = _FindProjectRoot( page.m_strPageDir );
	_ReadAppJson( ( page.m_strRoot + _T( "app.json" ) ).c_str(), szPagePath, page.m_bTabBar, page.m_bStyleV2 );
	_path_string strBase = strPath.substr( 0, strPath.size() - 5 );   // without ".wxml"
	// the page root's own isolation ( the page-* forms ), then the cascade
	// order as WeChat has it: app.wxss < the page's own < the components'
	bool bShared = true, bAppOff = false;
	_ReadIsolation( ( strBase + _T( ".json" ) ).c_str(), bShared, page.m_bPageAcceptShared, bAppOff );
	page.m_bAppStyles = !bAppOff;
	hm_wxss_string strText;
	if ( page.m_bAppStyles && _ReadTextFile( ( page.m_strRoot + _T( "app.wxss" ) ).c_str(), strText ) )
		page.m_styles.push_back( hm_wxml_style( strText, 0, true ) );
	if ( _ReadTextFile( ( strBase + _T( ".wxss" ) ).c_str(), strText ) )
		page.m_styles.push_back( hm_wxml_style( strText, 0, true ) );
	_LoadComponents( ( strBase + _T( ".json" ) ).c_str(), page.m_strRoot, page.m_strPageDir, page.m_ctx, page.m_styles, 0 );
	// a tab page's custom tab bar: WeChat's own instance tag is "tab-bar"
	if ( page.m_bTabBar && !_RegisterComponent( _T( "tab-bar" ), page.m_strRoot + _T( "custom-tab-bar/index" ), page.m_strRoot,
	                                            page.m_ctx, page.m_styles, 0 ) ) {
		::OutputDebugString( _T( "hmskin: app.json asks for a custom tabBar but custom-tab-bar/index.wxml is missing\n" ) );
		page.m_bTabBar = false;
	}
	return _ReadTextFile( szPagePath, page.m_strMarkup );
}
