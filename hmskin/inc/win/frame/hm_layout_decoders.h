
#ifndef __HM_LAYOUT_DECODERS_H__
#define __HM_LAYOUT_DECODERS_H__
#include "win\frame\hm_layout_obj.h"
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_css_layout.h"
//
class hm_wcmp_doc;
class HMLIB_API hm_layoutdecoder_clientarea : public hm_layoutdecoder_i
{
public:
	hm_layoutdecoder_clientarea( out_obj_ptr_type pOutObj );
	virtual ~hm_layoutdecoder_clientarea();

	//interface
public:
	virtual void decoderLayout();	

};
//
class HMLIB_API hm_layoutdecoder_wndarea : public hm_layoutdecoder_i
{
public:
	hm_layoutdecoder_wndarea( out_obj_ptr_type pOutObj );
	virtual ~hm_layoutdecoder_wndarea();

	//interface
public:
	virtual void decoderLayout();

};

//////////////////////////////////////////////////////////////////////////
//class hm_layoutdecoder_corner
//
// CORNER_LT:
//		-----------------------------------------
//		|m_pRefObj			|					|
//		|				  m_space2				|
//		|					|					|
//		|			----------------- ---		|
//		|		 	|m_pOutObj		|  |		|
//		|- m_space1-|				| m_height	|
//		|			|				|  |		|
//		|			----------------- ---		|
//		|			|--- m_width ---|			|
//		|										|
//		|										|
//		-----------------------------------------
//
// CORNER_LB:
//		-----------------------------------------
//		|m_pRefObj								|
//		|										|
//		|			|--- m_width ---|			|
//		|			----------------- ---		|
//		|		 	|m_pOutObj		|  |		|
//		|- m_space1-|				| m_height	|
//		|			|				|  |		|
//		|			----------------- ---		|
//		|					|					|
//		|				m_space2				|
//		|					|					|
//		-----------------------------------------
//
// CORNER_RB:
//		-----------------------------------------
//		|m_pRefObj								|
//		|										|
//		|			|--- m_width ---|			|
//		|		---	-----------------			|
//		|		 |	|m_pOutObj		|  			|
//		|	m_height|				|- m_space1-|
//		|		 |	|				|  			|
//		|		---	-----------------			|
//		|					|					|
//		|				m_space2				|
//		|					|					|
//		-----------------------------------------
//
// CORNER_RT:
//		-----------------------------------------
//		|m_pRefObj			|					|
//		|				  m_space1				|
//		|					|					|
//		|		---	-----------------			|
//		|		 |	|m_pOutObj		|			|
//		|	m_height|				|- m_space2-|
//		|		 |	|				|			|
//		|		---	-----------------			|
//		|			|--- m_width ---|			|
//		|										|
//		|										|
//		-----------------------------------------
#define LD_CORNER_INT_CORNERTYPE ( 0 )
#define LD_CORNER_INT_SPACE1 ( 1 )
#define LD_CORNER_INT_SPACE2 ( 2 )
#define LD_CORNER_INT_WIDTH ( 3 )
#define LD_CORNER_INT_HEIGHT ( 4 )
class HMLIB_API hm_layoutdecoder_corner : public hm_layoutdecoder_i
{
	//type define
public:
	typedef enum _ENUMCORNERTYPE{
		CORNER_LT = 0,
		CORNER_LB,
		CORNER_RB,
		CORNER_RT
	} ENUMCORNERTYPE;

public:
	hm_layoutdecoder_corner( out_obj_ptr_type pOutObj );
	virtual ~hm_layoutdecoder_corner();
	
	//interface
public:
	virtual void decoderLayout();

public:
	ENUMCORNERTYPE m_eCornerType;
	int m_space1;
	int m_space2;
	int m_width;
	int m_height;
};
///////////////////////////////////////////////////////////////////////////////
// 
// DOCK_TOP:
//		-----------------------------------------
//		|m_pRefObj			|					|
//		|				  m_space1				|
//		|					|					|
//		|		---	-----------------			|
//		|		 |	|m_pOutObj		|			|
//		|m_thickness|				|- m_space3-|
//		|		 |	|				|			|
//		|		---	-----------------			|
//		|- m_space2-|							|
//		|										|
//		|										|
//		-----------------------------------------
// 
// DOCK_LEFT:
//		-----------------------------------------
//		|m_pRefObj			|					|
//		|				  m_space2				|
//		|					|					|
//		|			-----------------			|
//		|		 	|m_pOutObj		|			|
//		|- m_space1-|				|			|
//		|		 	|				|			|
//		|		---	-----------------			|
//		|		 |	|- m_thickness -|			|
//		|	m_space3							|
//		|		 |								|
//		-----------------------------------------
// 
// DOCK_RIGHT:
//		-----------------------------------------
//		|m_pRefObj			|					|
//		|				  m_space2				|
//		|					|					|
//		|			-----------------			|
//		|		 	|m_pOutObj		|			|
//		|			|				|- m_space1-|
//		|		 	|				|			|
//		|		---	-----------------			|
//		|		 |	|- m_thickness -|			|
//		|	m_space3							|
//		|		 |								|
//		-----------------------------------------
// 
// DOCK_BOTTOM:
//		-----------------------------------------
//		|m_pRefObj								|
//		|				  						|
//		|										|
//		|		---	-----------------			|
//		|		 |	|m_pOutObj		|			|
//		|m_thickness|				|- m_space3-|
//		|		 |	|				|			|
//		|		---	-----------------			|
//		|- m_space2-|		|					|
//		|				m_space1				|
//		|					|					|
//		-----------------------------------------
class HMLIB_API hm_layoutdecoder_dock : public hm_layoutdecoder_i
{
	//type define
public:
	typedef enum _ENUMDOCKTYPE {
		DOCK_TOP = 0,
		DOCK_LEFT,
		DOCK_RIGHT,
		DOCK_BOTTOM
	} ENUMDOCKTYPE;

public:
	hm_layoutdecoder_dock( out_obj_ptr_type pOutObj );
	virtual ~hm_layoutdecoder_dock();

	//interface
public:
	virtual void decoderLayout();

public:
	ENUMDOCKTYPE m_eDockType;
	int m_space1;
	int m_space2;
	int m_space3;
	int m_thickness;
};
///////////////////////////////////////////////////////////////////////////////
// 
//		---------------------------------------------
//		|m_pRefObj			|						|
//		|				 m_nOffsetT					|
//		|					|						|
//		|			-----------------				|
//		|		 	|m_pOutObj		|				|
//		|			|				|-  m_nOffsetR -|
//		|		 	|				|				|
//		|			-----------------				|
//		|-m_nOffsetL-|		|						|
//		|				m_nOffsetB					|
//		|					|						|
//		---------------------------------------------
//
class HMLIB_API hm_layoutdecoder_offset : public hm_layoutdecoder_i
{
public:
	hm_layoutdecoder_offset( out_obj_ptr_type pOutObj );
	virtual ~hm_layoutdecoder_offset();

	//interface
public:
	virtual void decoderLayout();
	
public:
	int m_nOffsetL;
	int m_nOffsetT;
	int m_nOffsetR;
	int m_nOffsetB;
};
//
// wcmp adapter ( doc/WCMP.md step 1' ): ONE decoder lays a css tree out
// inside the reference rect ( else the client area ) and writes every node's
// absolute rect into the layout object the node maps to
// ( hm_css_node::m_pUser ). the root is this decoder's out obj, the children
// carry NO decoder of their own - applyRect fires the normal POSCHANGED
// cascade for each of them. the decoder also OWNS the page document (
// hm_wcmp_doc: tree + stylesheet + data ) - it dies with the page root's
// keelobj, first at shutdown.
class hm_layoutdecoder_css : public hm_layoutdecoder_i
{
public:
	hm_layoutdecoder_css( out_obj_ptr_type pOutObj );
	virtual ~hm_layoutdecoder_css();

	//interface
public:
	virtual void decoderLayout();
	// the tree as it was laid out, written again after only a scroll
	// position changed ( a wheel notch ): no layout, the rects alone
	void applyScroll();

public:
	// both OWNED ( the document is handed over by hm_manifest_wcmp, which
	// dies right after the visit )
	hm_wcmp_doc* m_pDoc;                // NULL = no layout
	hm_css_text_metrics_i* m_pMetrics;  // NULL = no layout
	hm_css_node* getRoot() const;

private:
	bool _Viewport( RECT& rcViewport );
};

#endif //__HM_LAYOUT_DECODERS_H__