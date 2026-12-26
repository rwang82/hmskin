#ifndef __HM_RS_UIRES_TEXT_H__
#define __HM_RS_UIRES_TEXT_H__
#include "win\resource_system\hm_rs_uires_i.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "win\hm_export_defs.h"
#include "tchar.h"
#include <string>
#include <vector>

struct HMLIB_API hm_uires_text_data {
public:
	typedef std::basic_string< TCHAR > tstring_type;
	typedef enum _ENUMTEXTFALG {
		TEXTFLAG_SINGLELINE = 0x00,
		TEXTFLAG_MULTILINE = 0x01,
		TEXTFLAG_ELLIPSIS = 0x02,
		// the district is the text's own box, exactly as wide as the text was
		// measured ( a page skin ): the pen starts on the district's left
		// edge and the layout rect does not clip ( page skins book fonts in px )
		TEXTFLAG_EXACT_ADVANCE = 0x04,
		// with EXACT_ADVANCE: the element clips its overflow ( css ), the
		// district is the clip box
		TEXTFLAG_CLIP_BOX = 0x08,
		// the line sits in the middle of the district's height ( a browser's
		// <input> does; page skins set it for an input's text )
		TEXTFLAG_VCENTER = 0x10
	} ENUMTEXTFALG;
	typedef enum _ENUMALGINMENT {
		EALGINMENT_LEFT = 0,
		EALGINMENT_VCENTER,
		EALGINMENT_RIGHT
	} ENUMALGINMENT;
public:
	hm_uires_text_data();
	~hm_uires_text_data();

public:
	void setAlignment( int nAlignment );

public:
	// a stretch of the text in one face ( css font fallback, page skins ):
	// drawn with its own raw font starting m_dX logical px from the text's
	// left, m_dW its advance; empty = one face for the whole text
	struct hm_uires_text_run {
		size_t m_nFrom, m_nLen;
		hm_rs_rawres_font_factory::obj_id_type m_idRawResFont;
		hm_rawres_pic_factory::obj_id_type m_idRawResPic;   // a colour emoji: the picture drawn in place of the text ( 0 = text )
		double m_dX, m_dW, m_dH;                            // logical px: where the run starts, its advance, its line height ( the picture's box )
		hm_uires_text_run() : m_nFrom( 0 ), m_nLen( 0 ), m_idRawResFont( 0 ), m_idRawResPic( 0 ), m_dX( 0.0 ), m_dW( 0.0 ), m_dH( 0.0 ) {}
	};

public:
#pragma warning(push)
#pragma warning(disable:4251)
	tstring_type m_tstrData;
	std::vector< hm_uires_text_run > m_runs;   // the runs, one face each ( css font fallback; empty: one face )
#pragma warning(pop)
	hm_rs_rawres_font_factory::obj_id_type m_idRawResFont;
	hm_rs_rawres_color_factory::obj_id_type m_idRawResColor;
	ENUMTEXTFALG m_eTextFlag;
	ENUMALGINMENT m_eAlginment;
	int m_nAlignment;
	double m_dTextW;                            // the whole text's advance in logical px ( the runs' sum )
	// the ellipsis cut the painter made for an available width ( css
	// text-overflow, computed at draw time where the box's width is known ):
	// the width it was computed for ( -1 = none yet ) and how many units of the
	// text it keeps
	mutable double m_dEllipsisAvail;
	mutable size_t m_nEllipsisCut;
};

class HMLIB_API hm_rs_uires_text: public hm_rs_uires_i{
public:
	typedef std::basic_string< TCHAR > tstring_type;
public:
	hm_rs_uires_text( const hm_uires_text_data& data );
	virtual ~hm_rs_uires_text();

	// interface of hm_rs_uires_i
public:
	virtual void show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool );
	//
	virtual bool loadRawRes( hm_ps_drawtool_i* pDrawTool );
	//
	virtual bool unloadRawRes( hm_ps_drawtool_i* pDrawTool );

public:
	const hm_uires_text_data* getData() { return &m_data; }
	void setFontId( unsigned int uFontId );
	void setColorId( unsigned int uColorId );
	void setText( const tstring_type& tstrText );

protected:
	hm_rs_rawres_font* getRawResFont();
	hm_rs_rawres_color* getRawResColor();

protected:
	hm_uires_text_data m_data;
	hm_rs_rawres_font* m_pRawResFont;
	hm_rs_rawres_color* m_pRawResColor;
};

#endif //__HM_RS_UIRES_TEXT_H__