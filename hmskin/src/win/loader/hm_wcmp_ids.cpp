#include "stdafx.h"
#include <io.h>
#include <stdio.h>
#include "win\loader\hm_wcmp_ids.h"

// the file must exist ( bindings and data: urls name nothing ) and the id
// is a hash of the path: 24 bits of FNV-1a
// 24 bits of FNV-1a over a text
static unsigned int _Hash24( const TCHAR* s ) {
	unsigned int uHash = 2166136261u;
	for ( ; *s; ++s ) {
		unsigned int uC = (unsigned int)*s;
		uHash = ( uHash ^ ( uC & 0xFF ) ) * 16777619u;
		uHash = ( uHash ^ ( uC >> 8 ) ) * 16777619u;
	}
	return uHash & 0x00FFFFFF;
}

unsigned int hm_wcmp_font_id( const TCHAR* szFace, unsigned int uDevicePx, bool bBold, bool bItalic ) {
	TCHAR szKey[ 128 ];
	// the upright keys are what they always were; only an italic font adds its mark
	_stprintf_s( szKey, 128, _T( "%ls|%u|%u%ls" ), szFace ? szFace : _T( "" ), uDevicePx, bBold ? 1u : 0u, bItalic ? _T( "|i" ) : _T( "" ) );
	return HM_WCMP_RAWID_FONT_BASE | _Hash24( szKey );
}

HMLIB_API unsigned int hm_wcmp_color_id( COLORREF clr, unsigned char a ) {
	if ( a == 255 )
		return HM_WCMP_RAWID_COLOR_BASE | ( (unsigned int)clr & 0x00FFFFFF );
	TCHAR szKey[ 40 ];
	_stprintf_s( szKey, 40, _T( "%06lX|%u" ), (unsigned long)( clr & 0x00FFFFFF ), (unsigned int)a );
	return HM_WCMP_RAWID_COLORA_BASE | _Hash24( szKey );
}

HMLIB_API unsigned int hm_wcmp_color_id( const hm_css_color& clr ) {
	return hm_wcmp_color_id( clr.m_clr, clr.m_a );
}

unsigned int hm_wcmp_pic_id( const TCHAR* szPath ) {
	if ( !szPath || !*szPath || _taccess( szPath, 0 ) != 0 )
		return 0;
	return HM_WCMP_RAWID_PIC_BASE | _Hash24( szPath );
}

// the media type of an svg data url, before its parameters ( ";charset=utf-8" )
static const TCHAR* s_szSvgDataUri = _T( "data:image/svg+xml" );

static int _HexDigit( TCHAR c ) {
	if ( c >= _T( '0' ) && c <= _T( '9' ) )
		return c - _T( '0' );
	if ( c >= _T( 'a' ) && c <= _T( 'f' ) )
		return c - _T( 'a' ) + 10;
	if ( c >= _T( 'A' ) && c <= _T( 'F' ) )
		return c - _T( 'A' ) + 10;
	return -1;
}

HM_WCMP_DATAURI hm_wcmp_data_uri( const TCHAR* szUrl, std::string* pstrUtf8 ) {
	if ( !szUrl )
		return HM_WCMP_DATAURI_NONE;
	while ( *szUrl == _T( ' ' ) || *szUrl == _T( '\t' ) )
		++szUrl;
	const TCHAR cQuote = ( *szUrl == _T( '"' ) || *szUrl == _T( '\'' ) ) ? *szUrl++ : 0;
	if ( _tcsnicmp( szUrl, _T( "data:" ), 5 ) != 0 )
		return HM_WCMP_DATAURI_NONE;
	const TCHAR* pComma = _tcschr( szUrl, _T( ',' ) );
	if ( !pComma || !pComma[ 1 ] )
		return HM_WCMP_DATAURI_UNSUPPORTED;
	const size_t nHead = _tcslen( s_szSvgDataUri );
	if ( _tcsnicmp( szUrl, s_szSvgDataUri, nHead ) != 0 )
		return HM_WCMP_DATAURI_UNSUPPORTED;
	for ( const TCHAR* p = szUrl + nHead; p < pComma; ++p ) {   // ";base64" among the parameters
		if ( _tcsnicmp( p, _T( "base64" ), 6 ) == 0 )
			return HM_WCMP_DATAURI_UNSUPPORTED;
	}
	if ( !pstrUtf8 )
		return HM_WCMP_DATAURI_SVG;

	std::string str;
	for ( const TCHAR* p = pComma + 1; *p; ++p ) {
		TCHAR c = *p;
		if ( cQuote && c == cQuote )
			break;
		const int nH = _HexDigit( p[ 1 ] ), nL = _HexDigit( p[ 2 ] );
		if ( c == _T( '%' ) && nH >= 0 && nL >= 0 ) {
			str += (char)( nH * 16 + nL );
			p += 2;
		} else if ( c < 0x80 ) {
			str += (char)c;   // "+" included: a data url does not encode spaces
		} else if ( c < 0x800 ) {
			str += (char)( 0xC0 | ( c >> 6 ) );
			str += (char)( 0x80 | ( c & 0x3F ) );
		} else {
			str += (char)( 0xE0 | ( c >> 12 ) );
			str += (char)( 0x80 | ( ( c >> 6 ) & 0x3F ) );
			str += (char)( 0x80 | ( c & 0x3F ) );
		}
	}
	if ( str.empty() )
		return HM_WCMP_DATAURI_UNSUPPORTED;
	*pstrUtf8 = str;
	return HM_WCMP_DATAURI_SVG;
}

static unsigned int _Hash24A( const char* s ) {
	unsigned int uHash = 2166136261u;
	for ( ; *s; ++s )
		uHash = ( uHash ^ (unsigned char)*s ) * 16777619u;
	return uHash & 0x00FFFFFF;
}

unsigned int hm_wcmp_svg_id( const std::string& strSvgUtf8 ) {
	return HM_WCMP_RAWID_SVG_BASE | _Hash24A( strSvgUtf8.c_str() );
}

unsigned int hm_wcmp_mask_id( const std::string& strSvgUtf8, COLORREF clr, unsigned char a ) {
	std::string strKey( strSvgUtf8 );
	char szNum[ 40 ];
	sprintf_s( szNum, 40, "|%06lX|%u", (unsigned long)( clr & 0x00FFFFFF ), (unsigned int)a );
	strKey += szNum;
	return HM_WCMP_RAWID_MASK_BASE | _Hash24A( strKey.c_str() );
}

unsigned int hm_wcmp_emoji_id( const TCHAR* szText, const TCHAR* szFace, unsigned int uDevicePx, COLORREF clr, unsigned char a ) {
	std::basic_string< TCHAR > strKey( szFace ? szFace : _T( "" ) );
	TCHAR szNum[ 40 ];
	_stprintf_s( szNum, 40, _T( "|%u|%06X|%u|" ), uDevicePx, (unsigned int)( clr & 0x00FFFFFF ), (unsigned int)a );
	strKey += szNum;
	strKey += szText ? szText : _T( "" );
	return HM_WCMP_RAWID_EMOJI_BASE | _Hash24( strKey.c_str() );
}
