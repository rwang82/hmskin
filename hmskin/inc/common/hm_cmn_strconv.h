#ifndef __HM_CMN_STRCONV_H__
#define __HM_CMN_STRCONV_H__

#include <windows.h>
#include <string>
#include "common\hm_cmn_envcfg.h"

CMN_NAMESPACE_START

// the engine's one string conversion: a wide string to the ANSI code page,
// for ASCII-only sinks such as GetProcAddress. AtlConv.h used to supply it,
// which made the "C++ ATL" component a prerequisite for a plain Win32 build.
inline std::string wideToAnsi( const wchar_t* s ) {
	if ( !s ) return std::string();
	const int n = ::WideCharToMultiByte( CP_ACP, 0, s, -1, NULL, 0, NULL, NULL );
	if ( n <= 1 ) return std::string();
	std::string strOut( n, '\0' );
	::WideCharToMultiByte( CP_ACP, 0, s, -1, &strOut[0], n, NULL, NULL );
	strOut.resize( n - 1 );
	return strOut;
}

CMN_NAMESPACE_END

#endif //__HM_CMN_STRCONV_H__
