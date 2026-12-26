#ifndef __HM_RS_RAWRES_MASK_H__
#define __HM_RS_RAWRES_MASK_H__
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "win\resource_system\hm_rs_rawres_base.h"

// what a mask picture is made of: an svg's shape ( its alpha ) in the element's
// background colour, with that colour's transparency
struct hm_mask_param {
	std::string m_strSvgUtf8;
	COLORREF m_clr;
	unsigned char m_a;
	hm_mask_param() : m_clr( 0 ), m_a( 255 ) {}
};

// a css mask image over a solid background colour ( the weui navigation bar's
// back chevron ): the svg rasterized once per size, every pixel in the colour
// and the raster's transparency. drawn like any other hm_rs_rawres_pic - a
// PIC showobj's picture placed like a background ( mask-size / position )
class HMLIB_API hm_rs_rawres_mask : public hm_rs_rawres_pic
{
public:
	explicit hm_rs_rawres_mask( const hm_mask_param& param );
	virtual ~hm_rs_rawres_mask();

public:
	virtual void fetchSize( SIZE& sizePic );      // the svg's own size ( css px, rounded )
	virtual bool prepare( int nW, int nH );
	virtual bool hasIntrinsicSize() { return true; }

	// interface of hm_cmn_refcnt
protected:
	virtual void doFirstRef( refres_id_type rrId );
	virtual void doFinalRelase( refres_id_type rrId );

private:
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
	hm_mask_param m_param;
	std::map< std::pair< int, int >, _Raster* > m_mapRasters;
#pragma warning(pop)
	void* m_pSvg;
};

#endif //__HM_RS_RAWRES_MASK_H__
