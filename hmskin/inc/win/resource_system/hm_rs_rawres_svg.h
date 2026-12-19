#ifndef __HM_RS_RAWRES_SVG_H__
#define __HM_RS_RAWRES_SVG_H__
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "win\resource_system\hm_rs_rawres_base.h"

// a picture rasterized from svg text ( a mini-program skin's inline icons ):
// parsed once, a bitmap per size the picture is drawn at. the drawtool draws
// it like any other hm_rs_rawres_pic - through the GDI+ image prepare()
// selected for the size at hand
class HMLIB_API hm_rs_rawres_svg : public hm_rs_rawres_pic
{
public:
	explicit hm_rs_rawres_svg( const std::string& strSvgUtf8 );
	virtual ~hm_rs_rawres_svg();

public:
	virtual void fetchSize( SIZE& sizePic );      // the svg's own size ( css px, rounded )
	virtual bool prepare( int nW, int nH );
	virtual bool hasIntrinsicSize() { return m_bExplicitSize; }

	// interface of hm_cmn_refcnt
protected:
	virtual void doFirstRef( refres_id_type rrId );
	virtual void doFinalRelase( refres_id_type rrId );

private:
	// the bitmap only wraps the buffer ( GDI+ does not copy ): both die here
	struct _Raster {
		std::vector< unsigned char > m_aryRgba;
		Gdiplus::Bitmap* m_pBmp;
		_Raster() : m_pBmp( NULL ) {}
		~_Raster() { delete m_pBmp; }
	};
	void _DropRasters();
	bool _Parse();

#pragma warning(push)
#pragma warning(disable:4251)
	std::string m_strSvgUtf8;
	std::map< std::pair< int, int >, _Raster* > m_mapRasters;
#pragma warning(pop)
	void* m_pSvg;      // hm_svg_raster's parse handle
	bool m_bExplicitSize;   // the <svg> names a width or a height
};

#endif //__HM_RS_RAWRES_SVG_H__
