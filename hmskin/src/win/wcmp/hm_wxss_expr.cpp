#include "stdafx.h"
#include "win\wcmp\hm_wxss_expr.h"
#include "win\hm_win_misc.h"
#include "json.h"
#include <math.h>
#include <tchar.h>

//////////////////////////////////////////////////////////////////////////
// hm_js_value
static bool _ExprIsSpace( TCHAR c ) {
	return c == _T( ' ' ) || c == _T( '\t' ) || c == _T( '\r' ) || c == _T( '\n' );
}

// a number as js prints it: integers without a fraction, else up to 10
// significant digits
static hm_wxss_string _NumberToString( double d ) {
	TCHAR szBuf[ 48 ];
	if ( d != d )
		return _T( "NaN" );
	if ( d > -1e15 && d < 1e15 && d == floor( d ) ) {
		_stprintf_s( szBuf, 48, _T( "%.0f" ), d );
		return szBuf;
	}
	_stprintf_s( szBuf, 48, _T( "%.10g" ), d );
	return szBuf;
}

// a tchar text -> an utf-8 string ( jsoncpp reads utf-8 )
static std::string _TCharToUtf8( const hm_wxss_string& str ) {
	std::string s;
	int n = ::WideCharToMultiByte( CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0, NULL, NULL );
	s.resize( n );
	if ( n > 0 )
		::WideCharToMultiByte( CP_UTF8, 0, str.c_str(), (int)str.size(), &s[ 0 ], n, NULL, NULL );
	return s;
}

hm_js_value::hm_js_value()
: m_eType( UNDEFINED )
, m_bBool( false )
, m_dNumber( 0.0 ) {
}

hm_js_value::~hm_js_value() {
	_Clear();
}

hm_js_value::hm_js_value( const hm_js_value& other )
: m_eType( UNDEFINED )
, m_bBool( false )
, m_dNumber( 0.0 ) {
	_Copy( other );
}

hm_js_value& hm_js_value::operator=( const hm_js_value& other ) {
	if ( this != &other ) {
		hm_js_value tmp( other );
		Take( &tmp );
	}
	return *this;
}

void hm_js_value::_Clear() {
	for ( size_t i = 0; i < m_arr.size(); ++i )
		delete m_arr[ i ];
	m_arr.clear();
	for ( size_t i = 0; i < m_obj.size(); ++i )
		delete m_obj[ i ].second;
	m_obj.clear();
	m_str.clear();
	m_bBool = false;
	m_dNumber = 0.0;
	m_eType = UNDEFINED;
}

void hm_js_value::_Copy( const hm_js_value& other ) {
	_Clear();
	m_eType = other.m_eType;
	m_bBool = other.m_bBool;
	m_dNumber = other.m_dNumber;
	m_str = other.m_str;
	for ( size_t i = 0; i < other.m_arr.size(); ++i )
		m_arr.push_back( new hm_js_value( *other.m_arr[ i ] ) );
	for ( size_t i = 0; i < other.m_obj.size(); ++i ) {
		member_type m( other.m_obj[ i ].first, new hm_js_value( *other.m_obj[ i ].second ) );
		m_obj.push_back( m );
	}
}

void hm_js_value::Take( hm_js_value* pOther ) {
	if ( !pOther || pOther == this )
		return;
	_Clear();
	m_eType = pOther->m_eType;
	m_bBool = pOther->m_bBool;
	m_dNumber = pOther->m_dNumber;
	m_str.swap( pOther->m_str );
	m_arr.swap( pOther->m_arr );
	m_obj.swap( pOther->m_obj );
	pOther->m_eType = UNDEFINED;
	pOther->m_bBool = false;
	pOther->m_dNumber = 0.0;
}

void hm_js_value::SetUndefined() {
	_Clear();
}

void hm_js_value::SetNull() {
	_Clear();
	m_eType = NULLV;
}

void hm_js_value::SetBool( bool bValue ) {
	_Clear();
	m_eType = BOOLV;
	m_bBool = bValue;
}

void hm_js_value::SetNumber( double dValue ) {
	_Clear();
	m_eType = NUMBER;
	m_dNumber = dValue;
}

void hm_js_value::SetString( const hm_wxss_string& strValue ) {
	_Clear();
	m_eType = STRING;
	m_str = strValue;
}

void hm_js_value::SetString( const TCHAR* szValue ) {
	_Clear();
	m_eType = STRING;
	if ( szValue )
		m_str = szValue;
}

hm_js_value* hm_js_value::SetArray() {
	_Clear();
	m_eType = ARRAY;
	return this;
}

hm_js_value* hm_js_value::SetObject() {
	_Clear();
	m_eType = OBJECT;
	return this;
}

hm_js_value* hm_js_value::ArrayAppend() {
	hm_js_value* pNew = new hm_js_value();
	m_arr.push_back( pNew );
	return pNew;
}

hm_js_value* hm_js_value::ObjectSet( const hm_wxss_string& strName ) {
	for ( size_t i = 0; i < m_obj.size(); ++i ) {
		if ( m_obj[ i ].first == strName )
			return m_obj[ i ].second;
	}
	hm_js_value* pNew = new hm_js_value();
	member_type m( strName, pNew );
	m_obj.push_back( m );
	return pNew;
}

bool hm_js_value::IsTruthy() const {
	switch ( m_eType ) {
	case UNDEFINED:
	case NULLV:
		return false;
	case BOOLV:
		return m_bBool;
	case NUMBER:
		return ( m_dNumber == m_dNumber ) && m_dNumber != 0.0;
	case STRING:
		return !m_str.empty();
	default:
		return true;   // arrays and objects are always truthy
	}
}

hm_wxss_string hm_js_value::ToString() const {
	switch ( m_eType ) {
	case UNDEFINED:
		return hm_wxss_string();
	case NULLV:
		return _T( "null" );
	case BOOLV:
		return m_bBool ? _T( "true" ) : _T( "false" );
	case NUMBER:
		return _NumberToString( m_dNumber );
	case STRING:
		return m_str;
	case ARRAY: {
		// js: the elements joined by commas, undefined / null become ""
		hm_wxss_string s;
		for ( size_t i = 0; i < m_arr.size(); ++i ) {
			if ( i )
				s += _T( ',' );
			if ( m_arr[ i ]->GetType() != UNDEFINED && m_arr[ i ]->GetType() != NULLV )
				s += m_arr[ i ]->ToString();
		}
		return s;
	}
	default:
		return _T( "[object Object]" );
	}
}

double hm_js_value::ToNumber() const {
	switch ( m_eType ) {
	case BOOLV:
		return m_bBool ? 1.0 : 0.0;
	case NUMBER:
		return m_dNumber;
	case STRING: {
		// js Number( "" ) is 0; whitespace around a number is allowed
		size_t a = 0, b = m_str.size();
		while ( a < b && _ExprIsSpace( m_str[ a ] ) ) ++a;
		while ( b > a && _ExprIsSpace( m_str[ b - 1 ] ) ) --b;
		if ( a == b )
			return 0.0;
		hm_wxss_string t = m_str.substr( a, b - a );
		TCHAR* pEnd = NULL;
		double d = _tcstod( t.c_str(), &pEnd );
		return ( pEnd && *pEnd == 0 ) ? d : sqrt( -1.0 );
	}
	case ARRAY:
		return ( m_arr.size() == 0 ) ? 0.0 : ( m_arr.size() > 1 ? sqrt( -1.0 ) : m_arr[ 0 ]->ToNumber() );
	case NULLV:
		return 0.0;
	default:
		return sqrt( -1.0 );   // undefined, objects
	}
}

const hm_js_value* hm_js_value::Member( const hm_wxss_string& strName ) const {
	if ( m_eType != OBJECT )
		return NULL;
	for ( size_t i = 0; i < m_obj.size(); ++i ) {
		if ( m_obj[ i ].first == strName )
			return m_obj[ i ].second;
	}
	return NULL;
}

const hm_js_value* hm_js_value::Index( size_t nIndex ) const {
	if ( m_eType != ARRAY || nIndex >= m_arr.size() )
		return NULL;
	return m_arr[ nIndex ];
}

size_t hm_js_value::Size() const {
	if ( m_eType == ARRAY )
		return m_arr.size();
	if ( m_eType == STRING )
		return m_str.size();
	return 0;
}

bool hm_js_value::StrictEquals( const hm_js_value& other ) const {
	if ( m_eType != other.m_eType ) {
		// numbers are all one type to us; nothing else crosses types
		return false;
	}
	switch ( m_eType ) {
	case UNDEFINED:
	case NULLV:
		return true;
	case BOOLV:
		return m_bBool == other.m_bBool;
	case NUMBER:
		return ( m_dNumber == other.m_dNumber ) && ( m_dNumber == m_dNumber );
	case STRING:
		return m_str == other.m_str;
	default:
		return this == &other;   // arrays and objects compare by identity
	}
}

// js "==" across types: null is undefined, a bool is its number, a string
// against a number compares as numbers, anything else as text
bool hm_js_value::LooseEquals( const hm_js_value& other ) const {
	bool bNullThis = ( m_eType == NULLV || m_eType == UNDEFINED );
	bool bNullOther = ( other.m_eType == NULLV || other.m_eType == UNDEFINED );
	if ( bNullThis || bNullOther )
		return bNullThis && bNullOther;
	if ( m_eType == other.m_eType )
		return StrictEquals( other );
	if ( m_eType == BOOLV ) {
		hm_js_value n;
		n.SetNumber( ToNumber() );
		return n.LooseEquals( other );
	}
	if ( other.m_eType == BOOLV ) {
		hm_js_value n;
		n.SetNumber( other.ToNumber() );
		return LooseEquals( n );
	}
	if ( ( m_eType == NUMBER && other.m_eType == STRING ) || ( m_eType == STRING && other.m_eType == NUMBER ) )
		return ToNumber() == other.ToNumber();
	return ToString() == other.ToString();
}

int hm_js_value::FindIndex( const hm_js_value& other ) const {
	if ( m_eType == ARRAY ) {
		for ( size_t i = 0; i < m_arr.size(); ++i ) {
			if ( m_arr[ i ]->StrictEquals( other ) )
				return (int)i;
		}
		return -1;
	}
	if ( m_eType == STRING && other.m_eType == STRING ) {
		size_t p = m_str.find( other.m_str );
		return ( p == hm_wxss_string::npos ) ? -1 : (int)p;
	}
	return -1;
}

bool hm_js_value::NumberAt( size_t nIndex, double& dOut ) const {
	const hm_js_value* p = Index( nIndex );
	if ( !p || p->m_eType != NUMBER ) {
		dOut = sqrt( -1.0 );
		return false;
	}
	dOut = p->m_dNumber;
	return true;
}

//////////////////////////////////////////////////////////////////////////
// hm_wxss_scope
const hm_js_value* hm_wxss_scope::Lookup( const hm_wxss_string& strName ) const {
	for ( size_t k = m_frames.size(); k > 0; --k ) {
		const hm_js_value* p = m_frames[ k - 1 ]->Member( strName );
		if ( p )
			return p;
	}
	return NULL;
}

//////////////////////////////////////////////////////////////////////////
// json
static void _JsonToValue( const Json::Value& json, hm_js_value& out ) {
	switch ( json.type() ) {
	case Json::nullValue:
		out.SetNull();
		break;
	case Json::intValue:
		out.SetNumber( (double)json.asInt() );
		break;
	case Json::uintValue:
		out.SetNumber( (double)json.asUInt() );
		break;
	case Json::realValue:
		out.SetNumber( json.asDouble() );
		break;
	case Json::stringValue:
		{
			hm_wxss_string s;
			MultiByteToTChar( json.asString(), s );
			out.SetString( s );
		}
		break;
	case Json::booleanValue:
		out.SetBool( json.asBool() ? true : false );
		break;
	case Json::arrayValue:
		out.SetArray();
		for ( unsigned int i = 0; i < json.size(); ++i )
			_JsonToValue( json[ i ], *out.ArrayAppend() );
		break;
	case Json::objectValue:
		{
			out.SetObject();
			Json::Value::Members names = json.getMemberNames();
			for ( size_t i = 0; i < names.size(); ++i ) {
				hm_wxss_string k;
				MultiByteToTChar( names[ i ], k );
				_JsonToValue( json[ names[ i ] ], *out.ObjectSet( k ) );
			}
		}
		break;
	default:
		out.SetUndefined();
		break;
	}
}

bool HMLIB_API hm_js_parse_json( const TCHAR* szJson, hm_js_value& out, hm_wxss_string* pstrError ) {
	out.SetUndefined();
	if ( !szJson )
		return false;
	Json::Value root;
	Json::Reader reader;
	if ( !reader.parse( _TCharToUtf8( szJson ), root ) ) {
		if ( pstrError )
			MultiByteToTChar( reader.getFormattedErrorMessages(), *pstrError );
		return false;
	}
	_JsonToValue( root, out );
	return true;
}

static void _JsonEscape( const hm_wxss_string& s, hm_wxss_string& out ) {
	out += _T( '"' );
	for ( size_t i = 0; i < s.size(); ++i ) {
		TCHAR c = s[ i ];
		if ( c == _T( '"' ) || c == _T( '\\' ) ) {
			out += _T( '\\' );
			out += c;
		} else if ( c == _T( '\n' ) ) {
			out += _T( "\\n" );
		} else if ( c == _T( '\r' ) ) {
			out += _T( "\\r" );
		} else if ( c == _T( '\t' ) ) {
			out += _T( "\\t" );
		} else if ( c < 0x20 ) {
			TCHAR szCode[ 8 ];
			_stprintf_s( szCode, 8, _T( "\\u%04x" ), (unsigned int)c );
			out += szCode;
		} else {
			out += c;
		}
	}
	out += _T( '"' );
}

static void _ValueToJson( const hm_js_value& v, hm_wxss_string& out ) {
	switch ( v.GetType() ) {
	case hm_js_value::UNDEFINED:
		out += _T( "null" );   // inside a container
		break;
	case hm_js_value::NULLV:
		out += _T( "null" );
		break;
	case hm_js_value::BOOLV:
		out += v.IsTruthy() ? _T( "true" ) : _T( "false" );
		break;
	case hm_js_value::NUMBER:
		out += _NumberToString( v.ToNumber() );
		break;
	case hm_js_value::STRING:
		_JsonEscape( v.ToString(), out );
		break;
	case hm_js_value::ARRAY:
		out += _T( '[' );
		for ( size_t i = 0; i < v.Size(); ++i ) {
			if ( i )
				out += _T( ',' );
			_ValueToJson( *v.Index( i ), out );
		}
		out += _T( ']' );
		break;
	case hm_js_value::OBJECT:
		{
			out += _T( '{' );
			bool bFirst = true;
			const hm_js_value::object_type& obj = v.GetObject();
			for ( size_t i = 0; i < obj.size(); ++i ) {
				if ( obj[ i ].second->GetType() == hm_js_value::UNDEFINED )
					continue;
				if ( !bFirst )
					out += _T( ',' );
				bFirst = false;
				_JsonEscape( obj[ i ].first, out );
				out += _T( ':' );
				_ValueToJson( *obj[ i ].second, out );
			}
			out += _T( '}' );
		}
		break;
	default:
		break;
	}
}

hm_wxss_string HMLIB_API hm_js_to_json( const hm_js_value& v ) {
	hm_wxss_string out;
	if ( v.GetType() != hm_js_value::OBJECT )
		return hm_wxss_string();
	_ValueToJson( v, out );
	return out;
}

//////////////////////////////////////////////////////////////////////////
// data paths: "a.b[0].c"
// syntax pass: returns the length of the path prefix that is well formed
static size_t _PathScan( const TCHAR* szPath ) {
	size_t i = 0;
	bool bNeedName = true;
	for ( ;; ) {
		TCHAR c = szPath[ i ];
		if ( !c )
			break;
		if ( c == _T( '.' ) || c == _T( '[' ) ) {
			if ( bNeedName )
				return 0;
			bNeedName = true;
			++i;
			if ( c == _T( '[' ) ) {
				size_t d = i;
				while ( szPath[ d ] >= _T( '0' ) && szPath[ d ] <= _T( '9' ) )
					++d;
				if ( d == i || szPath[ d ] != _T( ']' ) )
					return 0;
				i = d + 1;
				bNeedName = false;
			}
			continue;
		}
		if ( !bNeedName )
			return 0;
		size_t a = i;
		while ( szPath[ i ] && szPath[ i ] != _T( '.' ) && szPath[ i ] != _T( '[' ) )
			++i;
		if ( i == a )
			return 0;
		bNeedName = false;
	}
	return ( bNeedName && i > 0 ) ? 0 : i;
}

bool HMLIB_API hm_js_path_set( hm_js_value& data, const TCHAR* szPath, hm_js_value* pValueTaken ) {
	if ( !szPath || !*szPath || !pValueTaken || data.GetType() != hm_js_value::OBJECT )
		return false;
	if ( _PathScan( szPath ) != _tcslen( szPath ) )
		return false;
	//
	hm_js_value* pSlot = NULL;
	size_t i = 0;
	for ( ;; ) {
		// a name
		size_t a = i;
		while ( szPath[ i ] && szPath[ i ] != _T( '.' ) && szPath[ i ] != _T( '[' ) )
			++i;
		hm_wxss_string name( szPath + a, i - a );
		if ( !pSlot ) {
			pSlot = data.ObjectSet( name );   // the first segment is a data field
		} else {
			if ( pSlot->GetType() != hm_js_value::OBJECT )
				pSlot->SetObject();
			pSlot = pSlot->ObjectSet( name );
		}
		TCHAR c = szPath[ i ];
		if ( !c )
			break;
		if ( c == _T( '.' ) ) {
			++i;
			continue;
		}
		// "[n]"
		++i;
		size_t n = 0;
		while ( szPath[ i ] >= _T( '0' ) && szPath[ i ] <= _T( '9' ) ) {
			n = n * 10 + (size_t)( szPath[ i ] - _T( '0' ) );
			++i;
		}
		++i;   // ']'
		if ( pSlot->GetType() != hm_js_value::ARRAY )
			pSlot->SetArray();
		while ( pSlot->Size() <= n )
			pSlot->ArrayAppend();
		pSlot = const_cast< hm_js_value* >( pSlot->Index( n ) );
		if ( szPath[ i ] == _T( '.' ) )
			++i;
		else
			break;
	}
	pSlot->Take( pValueTaken );   // the caller's object is left undefined, not freed
	return true;
}

//////////////////////////////////////////////////////////////////////////
// the expression parser: recursive descent over the expression text
struct _ExprParser {
	const TCHAR* m_s;
	size_t m_n;
	size_t m_i;
	const hm_wxss_scope* m_pScope;
	bool m_bError;

	void _Ws() {
		while ( m_i < m_n && _ExprIsSpace( m_s[ m_i ] ) )
			++m_i;
	}
	TCHAR _Peek() {
		_Ws();
		return ( m_i < m_n ) ? m_s[ m_i ] : 0;
	}
	bool _Op( const TCHAR* szOp ) {
		_Ws();
		size_t k = 0;
		while ( szOp[ k ] && m_i + k < m_n && m_s[ m_i + k ] == szOp[ k ] )
			++k;
		if ( szOp[ k ] != 0 )
			return false;
		m_i += k;
		return true;
	}
	static bool _IsIdentStart( TCHAR c ) {
		return ( c >= _T( 'a' ) && c <= _T( 'z' ) ) || ( c >= _T( 'A' ) && c <= _T( 'Z' ) ) || c == _T( '_' ) || c == _T( '$' );
	}
	static bool _IsIdentChar( TCHAR c ) {
		return _IsIdentStart( c ) || ( c >= _T( '0' ) && c <= _T( '9' ) );
	}
	hm_wxss_string _Ident() {
		_Ws();
		size_t a = m_i;
		while ( m_i < m_n && _IsIdentChar( m_s[ m_i ] ) )
			++m_i;
		return hm_wxss_string( m_s + a, m_i - a );
	}
	void _Fail() {
		m_bError = true;
	}
	bool _Depth( int nDepth ) {
		if ( nDepth > 64 )
			_Fail();
		return !m_bError;
	}

	hm_wxss_string _StringLiteral() {
		hm_wxss_string out;
		TCHAR cQuote = m_s[ m_i++ ];
		while ( m_i < m_n && m_s[ m_i ] != cQuote ) {
			TCHAR c = m_s[ m_i++ ];
			if ( c == _T( '\\' ) && m_i < m_n ) {
				TCHAR e = m_s[ m_i++ ];
				if ( e == _T( 'n' ) )
					out += _T( '\n' );
				else if ( e == _T( 't' ) )
					out += _T( '\t' );
				else if ( e == _T( 'r' ) )
					out += _T( '\r' );
				else if ( e == _T( 'u' ) && m_i + 4 <= m_n ) {
					unsigned int u = 0;
					for ( int k = 0; k < 4; ++k ) {
						TCHAR h = m_s[ m_i++ ];
						u = u * 16 + ( ( h >= _T( '0' ) && h <= _T( '9' ) ) ? (unsigned int)( h - _T( '0' ) )
						                     : ( h >= _T( 'a' ) && h <= _T( 'f' ) ) ? (unsigned int)( h - _T( 'a' ) ) + 10u
						                     : ( h >= _T( 'A' ) && h <= _T( 'F' ) ) ? (unsigned int)( h - _T( 'A' ) ) + 10u : 0u );
					}
					out += (TCHAR)u;
				} else
					out += e;
				continue;
			}
			out += c;
		}
		if ( m_i >= m_n )
			_Fail();
		else
			++m_i;   // the closing quote
		return out;
	}
	double _Number() {
		size_t a = m_i;
		while ( m_i < m_n && m_s[ m_i ] >= _T( '0' ) && m_s[ m_i ] <= _T( '9' ) )
			++m_i;
		if ( m_i < m_n && m_s[ m_i ] == _T( '.' ) ) {
			++m_i;
			while ( m_i < m_n && m_s[ m_i ] >= _T( '0' ) && m_s[ m_i ] <= _T( '9' ) )
				++m_i;
		}
		if ( m_i < m_n && ( m_s[ m_i ] == _T( 'e' ) || m_s[ m_i ] == _T( 'E' ) ) ) {
			size_t e = m_i + 1;
			if ( e < m_n && ( m_s[ e ] == _T( '+' ) || m_s[ e ] == _T( '-' ) )
			     && e + 1 < m_n && m_s[ e + 1 ] >= _T( '0' ) && m_s[ e + 1 ] <= _T( '9' ) )
				m_i = e + 1;
			else if ( e < m_n && m_s[ e ] >= _T( '0' ) && m_s[ e ] <= _T( '9' ) )
				m_i = e;
			while ( m_i < m_n && m_s[ m_i ] >= _T( '0' ) && m_s[ m_i ] <= _T( '9' ) )
				++m_i;
		}
		hm_wxss_string t( m_s + a, m_i - a );
		TCHAR* pEnd = NULL;
		double d = _tcstod( t.c_str(), &pEnd );
		if ( !pEnd || *pEnd != 0 )
			_Fail();
		return d;
	}
	// arguments of a call: the opening '(' is consumed
	void _Args( std::vector< hm_js_value* >& args, int nDepth ) {
		_Ws();
		if ( _Op( _T( ")" ) ) )
			return;
		for ( ;; ) {
			hm_js_value* pv = new hm_js_value();
			args.push_back( pv );
			_Ternary( *pv, nDepth + 1 );
			if ( m_bError )
				return;
			if ( _Op( _T( "," ) ) )
				continue;
			if ( _Op( _T( ")" ) ) )
				return;
			_Fail();
			return;
		}
	}
	static void _DeleteArgs( std::vector< hm_js_value* >& args ) {
		for ( size_t i = 0; i < args.size(); ++i )
			delete args[ i ];
		args.clear();
	}

	void _Ternary( hm_js_value& out, int nDepth ) {
		if ( !_Depth( nDepth ) )
			return;
		_Or( out, nDepth );
		_Ws();
		if ( m_bError || m_i >= m_n || m_s[ m_i ] != _T( '?' ) )
			return;
		++m_i;
		bool bTake = out.IsTruthy();
		hm_js_value vThen, vElse;
		_Ternary( vThen, nDepth + 1 );
		if ( m_bError )
			return;
		if ( !_Op( _T( ":" ) ) ) {
			_Fail();
			return;
		}
		_Ternary( vElse, nDepth + 1 );
		if ( m_bError )
			return;
		if ( bTake )
			out = vThen;
		else
			out = vElse;
	}
	void _Or( hm_js_value& out, int nDepth ) {
		_And( out, nDepth );
		while ( !m_bError && _Op( _T( "||" ) ) ) {
			if ( out.IsTruthy() ) {
				hm_js_value skip;
				_And( skip, nDepth );
			} else {
				_And( out, nDepth );
			}
		}
	}
	void _And( hm_js_value& out, int nDepth ) {
		_Eq( out, nDepth );
		while ( !m_bError && _Op( _T( "&&" ) ) ) {
			if ( !out.IsTruthy() ) {
				hm_js_value skip;
				_Eq( skip, nDepth );
			} else {
				_Eq( out, nDepth );
			}
		}
	}
	void _Eq( hm_js_value& out, int nDepth ) {
		_Rel( out, nDepth );
		for ( ;; ) {
			hm_js_value v;
			if ( _Op( _T( "===" ) ) ) {
				_Rel( v, nDepth );
				if ( m_bError ) return;
				bool b = out.StrictEquals( v );
				out.SetBool( b );
			} else if ( _Op( _T( "!==" ) ) ) {
				_Rel( v, nDepth );
				if ( m_bError ) return;
				bool b = !out.StrictEquals( v );
				out.SetBool( b );
			} else if ( _Op( _T( "==" ) ) ) {
				_Rel( v, nDepth );
				if ( m_bError ) return;
				bool b = out.LooseEquals( v );
				out.SetBool( b );
			} else if ( _Op( _T( "!=" ) ) ) {
				_Rel( v, nDepth );
				if ( m_bError ) return;
				bool b = !out.LooseEquals( v );
				out.SetBool( b );
			} else {
				break;
			}
		}
	}
	void _Rel( hm_js_value& out, int nDepth ) {
		_Add( out, nDepth );
		for ( ;; ) {
			int nOp = 0;
			if ( _Op( _T( "<=" ) ) )
				nOp = 1;
			else if ( _Op( _T( ">=" ) ) )
				nOp = 2;
			else if ( _Op( _T( "<" ) ) )
				nOp = 3;
			else if ( _Op( _T( ">" ) ) )
				nOp = 4;
			else
				break;
			hm_js_value v;
			_Add( v, nDepth );
			if ( m_bError )
				return;
			bool b = false;
			if ( out.GetType() == hm_js_value::STRING && v.GetType() == hm_js_value::STRING ) {
				int c = out.ToString().compare( v.ToString() );
				b = ( nOp == 1 ) ? ( c <= 0 ) : ( nOp == 2 ) ? ( c >= 0 ) : ( nOp == 3 ) ? ( c < 0 ) : ( c > 0 );
			} else {
				double a = out.ToNumber(), b2 = v.ToNumber();
				if ( a != a || b2 != b2 )
					b = false;   // a NaN comparison is false
				else
					b = ( nOp == 1 ) ? ( a <= b2 ) : ( nOp == 2 ) ? ( a >= b2 ) : ( nOp == 3 ) ? ( a < b2 ) : ( a > b2 );
			}
			out.SetBool( b );
		}
	}
	// js "+": a string, array or object on either side concatenates the two
	// as text, everything else adds numbers ( undefined -> NaN )
	static void _AddValues( hm_js_value& a, const hm_js_value& b ) {
		bool bText = false;
		hm_js_value::TYPE t = a.GetType();
		if ( t == hm_js_value::STRING || t == hm_js_value::ARRAY || t == hm_js_value::OBJECT )
			bText = true;
		t = b.GetType();
		if ( t == hm_js_value::STRING || t == hm_js_value::ARRAY || t == hm_js_value::OBJECT )
			bText = true;
		if ( bText ) {
			hm_wxss_string s = a.ToString();
			s += b.ToString();
			a.SetString( s );
		} else {
			a.SetNumber( a.ToNumber() + b.ToNumber() );
		}
	}
	void _Add( hm_js_value& out, int nDepth ) {
		_Mul( out, nDepth );
		for ( ;; ) {
			if ( _Op( _T( "+" ) ) ) {
				hm_js_value v;
				_Mul( v, nDepth );
				if ( m_bError ) return;
				_AddValues( out, v );
			} else if ( _Op( _T( "-" ) ) ) {
				hm_js_value v;
				_Mul( v, nDepth );
				if ( m_bError ) return;
				out.SetNumber( out.ToNumber() - v.ToNumber() );
			} else {
				break;
			}
		}
	}
	void _Mul( hm_js_value& out, int nDepth ) {
		_Unary( out, nDepth );
		for ( ;; ) {
			if ( _Op( _T( "*" ) ) ) {
				hm_js_value v;
				_Unary( v, nDepth );
				if ( m_bError ) return;
				out.SetNumber( out.ToNumber() * v.ToNumber() );
			} else if ( _Op( _T( "/" ) ) || _Op( _T( "%" ) ) ) {
				hm_js_value v;
				_Unary( v, nDepth );
				if ( m_bError ) return;
				out.SetNumber( out.ToNumber() / v.ToNumber() );
			} else {
				break;
			}
		}
	}
	void _Unary( hm_js_value& out, int nDepth ) {
		if ( !_Depth( nDepth ) )
			return;
		if ( _Op( _T( "!" ) ) ) {
			_Unary( out, nDepth + 1 );
			if ( m_bError ) return;
			bool b = !out.IsTruthy();
			out.SetBool( b );
			return;
		}
		if ( _Op( _T( "-" ) ) ) {
			_Unary( out, nDepth + 1 );
			if ( m_bError ) return;
			out.SetNumber( -out.ToNumber() );
			return;
		}
		if ( _Peek() == _T( '+' ) ) {
			++m_i;
			_Unary( out, nDepth + 1 );
			if ( m_bError ) return;
			out.SetNumber( out.ToNumber() );
			return;
		}
		_Postfix( out, nDepth );
	}
	void _Postfix( hm_js_value& out, int nDepth ) {
		_Primary( out, nDepth );
		for ( ;; ) {
			if ( m_bError )
				return;
			if ( _Op( _T( "." ) ) ) {
				hm_wxss_string name = _Ident();
				if ( name.empty() ) {
					_Fail();
					return;
				}
				if ( _Peek() == _T( '(' ) ) {
					// a method call on the value: indexOf is the one in use; a call
					// on nothing the data holds is a host formatter's ( the wxs
					// helpers: "utils.joinLocation( a, b, c )" - hm_page_set_formatter )
					++m_i;
					std::vector< hm_js_value* > args;
					_Args( args, nDepth );
					if ( m_bError ) {
						_DeleteArgs( args );
						return;
					}
					const hm_page_formatter_map* pFormatters = m_pScope ? m_pScope->formatters() : NULL;
					const hm_page_formatter* pFmt = NULL;
					if ( out.IsUndefined() && pFormatters ) {
						hm_page_formatter_map::const_iterator itF = pFormatters->find( name );
						if ( itF != pFormatters->end() && itF->second.m_fn )
							pFmt = &itF->second;
					}
					if ( name == _T( "indexOf" ) && args.size() == 1 && !pFmt ) {
						out.SetNumber( out.FindIndex( *args[ 0 ] ) );
					} else if ( pFmt ) {
						std::vector< const hm_js_value* > ptrs;
						for ( size_t a = 0; a < args.size(); ++a )
							ptrs.push_back( args[ a ] );
						hm_js_value v;
						if ( !pFmt->m_fn( pFmt->m_pUser, ptrs.empty() ? NULL : &ptrs[ 0 ], ptrs.size(), v ) )
							v.SetUndefined();
						out = v;
					} else {
						out.SetUndefined();
					}
					_DeleteArgs( args );
					continue;
				}
				if ( name == _T( "length" ) ) {
					size_t n = out.Size();
					out.SetNumber( (double)n );
					continue;
				}
				const hm_js_value* p = out.Member( name );
				if ( p ) {
					hm_js_value v( *p );
					out = v;
				} else {
					out.SetUndefined();
				}
			} else if ( _Peek() == _T( '[' ) ) {
				++m_i;
				hm_js_value idx;
				_Ternary( idx, nDepth + 1 );
				if ( m_bError )
					return;
				if ( !_Op( _T( "]" ) ) ) {
					_Fail();
					return;
				}
				const hm_js_value* p = NULL;
				if ( idx.GetType() == hm_js_value::NUMBER && idx.ToNumber() >= 0.0
				     && idx.ToNumber() == floor( idx.ToNumber() ) )
					p = out.Index( (size_t)idx.ToNumber() );
				if ( p ) {
					hm_js_value v( *p );
					out = v;
				} else {
					out.SetUndefined();
				}
			} else {
				break;
			}
		}
	}
	void _Primary( hm_js_value& out, int nDepth ) {
		if ( !_Depth( nDepth ) )
			return;
		TCHAR c = _Peek();
		if ( c == 0 ) {
			_Fail();
			return;
		}
		if ( c == _T( '(' ) ) {
			++m_i;
			_Ternary( out, nDepth + 1 );
			if ( m_bError )
				return;
			if ( !_Op( _T( ")" ) ) )
				_Fail();
			return;
		}
		if ( c == _T( '[' ) ) {
			++m_i;
			out.SetArray();
			if ( _Op( _T( "]" ) ) )
				return;
			for ( ;; ) {
				hm_js_value* pv = out.ArrayAppend();
				_Ternary( *pv, nDepth + 1 );
				if ( m_bError )
					return;
				if ( _Op( _T( "," ) ) )
					continue;
				if ( _Op( _T( "]" ) ) )
					return;
				_Fail();
				return;
			}
		}
		if ( c == _T( '\'' ) || c == _T( '"' ) ) {
			out.SetString( _StringLiteral() );
			return;
		}
		if ( ( c >= _T( '0' ) && c <= _T( '9' ) ) || c == _T( '.' ) ) {
			out.SetNumber( _Number() );
			return;
		}
		if ( _IsIdentStart( c ) ) {
			hm_wxss_string name = _Ident();
			if ( name == _T( "true" ) )
				out.SetBool( true );
			else if ( name == _T( "false" ) )
				out.SetBool( false );
			else if ( name == _T( "null" ) )
				out.SetNull();
			else if ( name == _T( "undefined" ) )
				out.SetUndefined();
			else if ( _Peek() == _T( '(' ) ) {
				// a free function call ( wxs helpers are not supported )
				++m_i;
				std::vector< hm_js_value* > args;
				_Args( args, nDepth );
				_DeleteArgs( args );
				out.SetUndefined();
			} else {
				const hm_js_value* p = m_pScope->Lookup( name );
				if ( p ) {
					hm_js_value v( *p );
					out = v;
				} else {
					out.SetUndefined();
				}
			}
			return;
		}
		_Fail();
	}
};

bool HMLIB_API hm_wxss_expr_eval( const TCHAR* szExpr, size_t nLen, const hm_wxss_scope& scope, hm_js_value& out ) {
	out.SetUndefined();
	if ( !szExpr )
		return false;
	_ExprParser p;
	p.m_s = szExpr;
	p.m_n = nLen;
	p.m_i = 0;
	p.m_pScope = &scope;
	p.m_bError = false;
	p._Ternary( out, 0 );
	p._Ws();
	if ( p.m_bError || p.m_i < nLen ) {
		out.SetUndefined();
		return false;
	}
	return true;
}

hm_wxss_string HMLIB_API hm_wxss_interp( const TCHAR* szTpl, const hm_wxss_scope& scope, bool* pbBound ) {
	hm_wxss_string out;
	if ( !szTpl )
		return out;
	for ( size_t i = 0; szTpl[ i ]; ) {
		if ( szTpl[ i ] == _T( '{' ) && szTpl[ i + 1 ] == _T( '{' ) ) {
			const TCHAR* pEnd = _tcsstr( szTpl + i + 2, _T( "}}" ) );
			size_t nBody = pEnd ? (size_t)( pEnd - ( szTpl + i + 2 ) ) : _tcslen( szTpl + i + 2 );
			hm_js_value v;
			hm_wxss_expr_eval( szTpl + i + 2, nBody, scope, v );
			out += v.ToString();
			if ( pbBound )
				*pbBound = true;
			i += 2 + nBody + ( pEnd ? 2 : 0 );
		} else {
			out += szTpl[ i++ ];
		}
	}
	return out;
}
