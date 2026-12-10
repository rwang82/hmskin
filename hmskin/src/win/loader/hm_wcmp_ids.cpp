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

unsigned int hm_wcmp_font_id( const TCHAR* szFace, unsigned int uDevicePx, bool bBold ) {
	TCHAR szKey[ 128 ];
	_stprintf_s( szKey, 128, _T( "%ls|%u|%u" ), szFace ? szFace : _T( "" ), uDevicePx, bBold ? 1u : 0u );
	return HM_WCMP_RAWID_FONT_BASE | _Hash24( szKey );
}

unsigned int hm_wcmp_pic_id( const TCHAR* szPath ) {
	if ( !szPath || !*szPath || _taccess( szPath, 0 ) != 0 )
		return 0;
	return HM_WCMP_RAWID_PIC_BASE | _Hash24( szPath );
}
