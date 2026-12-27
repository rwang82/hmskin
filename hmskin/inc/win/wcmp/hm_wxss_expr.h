#ifndef __HM_WXSS_EXPR_H__
#define __HM_WXSS_EXPR_H__
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <utility>
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_wxss.h"

// The data-binding expressions of WeChat mini-programs ( "{{ ... }}" ),
// evaluated the JavaScript way over a small value tree ( step 3 of the wcmp
// skin source ). subset scoped by the real north-star pages: data paths,
// [ index ], .length, === == !== < > <= >=, ! && ||, the ternary, string /
// number literals, + ( concat and numeric ), -, parentheses, [ x ], and
// arr.indexOf( x ). a missing path is undefined and renders as "".

#pragma warning(push)
#pragma warning(disable:4251)
class HMLIB_API hm_js_value {
public:
	typedef std::vector< hm_js_value* > array_type;
	typedef std::pair< hm_wxss_string, hm_js_value* > member_type;
	typedef std::vector< member_type > object_type;
	enum TYPE { UNDEFINED = 0, NULLV, BOOLV, NUMBER, STRING, ARRAY, OBJECT };

	hm_js_value();
	~hm_js_value();                              // owns array elements and object members
	hm_js_value( const hm_js_value& other );     // deep copy
	hm_js_value& operator=( const hm_js_value& other );

	TYPE GetType() const { return m_eType; }
	bool IsUndefined() const { return m_eType == UNDEFINED; }

	// builders ( each resets the value first )
	void SetUndefined();
	void SetNull();
	void SetBool( bool bValue );
	void SetNumber( double dValue );
	void SetString( const hm_wxss_string& strValue );
	void SetString( const TCHAR* szValue );
	hm_js_value* SetArray();
	hm_js_value* SetObject();
	const array_type& GetArray() const { return m_arr; }
	const object_type& GetObject() const { return m_obj; }
	hm_js_value* ArrayAppend();                  // a new undefined element ( owned )
	hm_js_value* ObjectSet( const hm_wxss_string& strName );   // find or append ( owned )
	// take another value's content ( the other is left undefined )
	void Take( hm_js_value* pOther );

	// readers
	bool IsTruthy() const;                       // js rules: 0, "", null, undefined, false are falsy
	hm_wxss_string ToString() const;             // js conversion; undefined -> ""
	double ToNumber() const;
	const hm_js_value* Member( const hm_wxss_string& strName ) const;   // an object's member, NULL when absent
	const hm_js_value* Index( size_t nIndex ) const;                     // array element
	size_t Size() const;                         // array length ( string length for strings )
	bool StrictEquals( const hm_js_value& other ) const;                // ===
	bool LooseEquals( const hm_js_value& other ) const;                 // ==
	int FindIndex( const hm_js_value& other ) const;                    // indexOf: arrays / strings, -1 when absent
	bool NumberAt( size_t nIndex, double& dOut ) const;                 // a numeric array element

private:
	void _Clear();
	void _Copy( const hm_js_value& other );

	TYPE m_eType;
	bool m_bBool;
	double m_dNumber;
	hm_wxss_string m_str;
	array_type m_arr;
	object_type m_obj;
};

// a host formatter: what a <wxs> helper function would be ( the engine runs no
// wxs - the host registers the functions the markup calls as
// "module.fn( args )" where module is not in the data ). pArgs: the call's
// arguments in order; out: the value the binding shows; false = undefined
typedef bool ( *hm_page_formatter_fn )( void* pUser, const hm_js_value* const* pArgs, size_t nArgs, hm_js_value& out );
struct HMLIB_API hm_page_formatter {
	hm_page_formatter_fn m_fn;
	void* m_pUser;
	hm_page_formatter() : m_fn( NULL ), m_pUser( NULL ) {}
	hm_page_formatter( hm_page_formatter_fn fn, void* pUser ) : m_fn( fn ), m_pUser( pUser ) {}
};
typedef std::map< hm_wxss_string, hm_page_formatter > hm_page_formatter_map;

// the frames a binding is evaluated in, innermost first: the page data,
// a component's literal props, a loop's item / index; and the host's
// formatter functions, shared by every page of the program
class HMLIB_API hm_wxss_scope {
public:
	hm_wxss_scope() : m_pFormatters( NULL ) {}
	void Push( const hm_js_value* pFrame ) { if ( pFrame ) m_frames.push_back( pFrame ); }
	void Pop() { if ( !m_frames.empty() ) m_frames.pop_back(); }
	const hm_js_value* Lookup( const hm_wxss_string& strName ) const;   // NULL when no frame has it
	void setFormatters( const hm_page_formatter_map* pMap ) { m_pFormatters = pMap; }
	const hm_page_formatter_map* formatters() const { return m_pFormatters; }
private:
	std::vector< const hm_js_value* > m_frames;
	const hm_page_formatter_map* m_pFormatters;
};
#pragma warning(pop)

// a setData payload: a JSON object text -> an owned value tree
bool HMLIB_API hm_js_parse_json( const TCHAR* szJson, hm_js_value& out, hm_wxss_string* pstrError );
// merge one "a.b[0].c" key into the data ( missing objects / arrays are
// created ); the value's CONTENT is taken ( it is left undefined, never freed )
bool HMLIB_API hm_js_path_set( hm_js_value& data, const TCHAR* szPath, hm_js_value* pValueTaken );
// an object as JSON text ( event datasets ); anything else -> ""
hm_wxss_string HMLIB_API hm_js_to_json( const hm_js_value& v );

// one expression body ( without the braces ). false = a syntax error, the
// result is undefined then
bool HMLIB_API hm_wxss_expr_eval( const TCHAR* szExpr, size_t nLen, const hm_wxss_scope& scope, hm_js_value& out );
// a template with "{{ ... }}" inside ( text, class / style / src values ):
// every binding evaluated and rendered between the literal parts
hm_wxss_string HMLIB_API hm_wxss_interp( const TCHAR* szTpl, const hm_wxss_scope& scope, bool* pbBound = NULL );

#endif //__HM_WXSS_EXPR_H__
