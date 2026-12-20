#ifndef __HM_RS_RAWRES_EMOJI_H__
#define __HM_RS_RAWRES_EMOJI_H__
#include <string>
#include <vector>
#include "win\resource_system\hm_rs_rawres_base.h"

// what an emoji picture is made of: a text in a colour font at a device font
// size, its monochrome glyphs in a colour ( the css colour of the text layer )
struct hm_emoji_param {
	std::basic_string< TCHAR > m_strText;
	std::basic_string< TCHAR > m_strFace;
	unsigned int m_uDevicePx;
	COLORREF m_clr;
	unsigned char m_a;           // the css colour's transparency ( the brush of the face's monochrome glyphs )
	hm_emoji_param() : m_uDevicePx( 0 ), m_clr( 0 ), m_a( 255 ) {}
};

// a colour emoji ( a COLR font's glyph ) rasterized through Direct2D ( wcmp/
// hm_emoji_raster ) once per size, drawn like any other hm_rs_rawres_pic: the
// picture of a text run, placed by the text's draw. never a PIC showobj of
// its own - the text layer asks prepare() before every draw ( see the gdi+
// drawtool's run loop )
class HMLIB_API hm_rs_rawres_emoji : public hm_rs_rawres_pic
{
public:
	explicit hm_rs_rawres_emoji( const hm_emoji_param& param );
	virtual ~hm_rs_rawres_emoji();

public:
	virtual void fetchSize( SIZE& sizePic );      // the layout's box: the advance x the line height, device px
	virtual bool prepare( int nW, int nH );       // the picture of exactly this size, rasterized on first ask

	// interface of hm_cmn_refcnt
protected:
	virtual void doFirstRef( refres_id_type rrId );
	virtual void doFinalRelase( refres_id_type rrId );

private:
	// the bitmap only wraps the buffer ( GDI+ does not copy ): both die here
	struct _Raster {
		std::vector< unsigned char > m_aryBgra;
		Gdiplus::Bitmap* m_pBmp;
		_Raster() : m_pBmp( NULL ) {}
		~_Raster() { delete m_pBmp; }
	};
	void _DropRaster();

#pragma warning(push)
#pragma warning(disable:4251)
	hm_emoji_param m_param;
	_Raster* m_pRaster;
#pragma warning(pop)
};

#endif //__HM_RS_RAWRES_EMOJI_H__
