#include "stdafx.h"
#include "win\wcmp\hm_svg_raster.h"
#include <vector>
#pragma warning(push)
#pragma warning(disable:4244)   // the rasterizer's own float arithmetic, unmodified
#define NANOSVG_ALL_COLOR_KEYWORDS
#define NANOSVG_IMPLEMENTATION
#include "nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvgrast.h"
#pragma warning(pop)

struct hm_svg_image {
	NSVGimage* pImage;
	bool bExplicitSize;
};

// the <svg> element's tag: from its name to the first '>'
static void _SvgTag( const char* s, const char*& pBegin, const char*& pEnd ) {
	pBegin = pEnd = NULL;
	const char* p = strstr( s, "<svg" );
	if ( !p )
		return;
	pEnd = strchr( p, '>' );
	if ( !pEnd )
		return;
	pBegin = p;
	++pEnd;
}

// is "name=" among the tag's attributes, with a value that is not a percentage
static bool _HasAbsAttr( const char* pBegin, const char* pEnd, const char* szName ) {
	const size_t n = strlen( szName );
	for ( const char* p = pBegin; p + n + 1 < pEnd; ++p ) {
		if ( p != pBegin && !isspace( (unsigned char)p[ -1 ] ) )
			continue;
		if ( strncmp( p, szName, n ) != 0 )
			continue;
		const char* q = p + n;
		while ( q < pEnd && isspace( (unsigned char)*q ) )
			++q;
		if ( q >= pEnd || *q != '=' )
			continue;
		++q;
		while ( q < pEnd && isspace( (unsigned char)*q ) )
			++q;
		if ( q < pEnd && ( *q == '"' || *q == '\'' ) ) {
			const char* pClose = strchr( q + 1, *q );
			if ( pClose && pClose < pEnd && pClose[ -1 ] == '%' )
				return false;
			return true;
		}
		const char* pStop = q;
		while ( pStop < pEnd && !isspace( (unsigned char)*pStop ) && *pStop != '>' )
			++pStop;
		return !( pStop > q && pStop[ -1 ] == '%' );
	}
	return false;
}

static NSVGrasterizer* _Rasterizer() {
	static NSVGrasterizer* s_p = NULL;   // pure memory, no handles: lives as long as the process
	if ( !s_p )
		s_p = nsvgCreateRasterizer();
	return s_p;
}

void* hm_svg_parse( const char* szSvgUtf8 ) {
	if ( !szSvgUtf8 || !*szSvgUtf8 )
		return NULL;
	const char* pBegin = NULL, *pEnd = NULL;
	_SvgTag( szSvgUtf8, pBegin, pEnd );
	if ( !pBegin )
		return NULL;

	hm_svg_image* p = new hm_svg_image;
	p->pImage = NULL;
	p->bExplicitSize = _HasAbsAttr( pBegin, pEnd, "width" ) || _HasAbsAttr( pBegin, pEnd, "height" );

	std::vector<char> buf( szSvgUtf8, szSvgUtf8 + strlen( szSvgUtf8 ) + 1 );   // nsvgParse tokenizes in place
	p->pImage = nsvgParse( &buf[ 0 ], "px", 96.0f );
	if ( !p->pImage || p->pImage->width <= 0.0f || p->pImage->height <= 0.0f ) {
		if ( p->pImage )
			nsvgDelete( p->pImage );
		delete p;
		return NULL;
	}
	return p;
}

void hm_svg_free( void* pSvg ) {
	hm_svg_image* p = (hm_svg_image*)pSvg;
	if ( !p )
		return;
	if ( p->pImage )
		nsvgDelete( p->pImage );
	delete p;
}

bool hm_svg_intrinsic_size( void* pSvg, double& dW, double& dH, bool& bExplicitSize ) {
	hm_svg_image* p = (hm_svg_image*)pSvg;
	if ( !p || !p->pImage )
		return false;
	dW = p->pImage->width;
	dH = p->pImage->height;
	bExplicitSize = p->bExplicitSize;
	return true;
}

bool hm_svg_rasterize( void* pSvg, unsigned int uW, unsigned int uH, unsigned char* rgba ) {
	hm_svg_image* p = (hm_svg_image*)pSvg;
	if ( !p || !p->pImage || !rgba || uW < 1 || uH < 1 )
		return false;
	const double dW = p->pImage->width, dH = p->pImage->height;
	const double dS = ( uW / dW < uH / dH ) ? uW / dW : uH / dH;
	const float fTX = (float)( ( uW - dW * dS ) * 0.5 ), fTY = (float)( ( uH - dH * dS ) * 0.5 );
	nsvgRasterize( _Rasterizer(), p->pImage, fTX, fTY, (float)dS, rgba, (int)uW, (int)uH, (int)( uW * 4 ) );
	return true;
}
