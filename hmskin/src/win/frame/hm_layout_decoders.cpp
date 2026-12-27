#include "stdafx.h"
#include "hmskin.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\frame\hm_coordinate_system_hwnd.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include <math.h>

hm_layoutdecoder_clientarea::hm_layoutdecoder_clientarea( out_obj_ptr_type pOutObj )
: hm_layoutdecoder_i( pOutObj )
{
		
}

hm_layoutdecoder_clientarea::~hm_layoutdecoder_clientarea()
{
	
}

void hm_layoutdecoder_clientarea::decoderLayout()
{
	const coordinate_system_hwnd* pCoordSysHwnd = NULL;
	HWND hWndCoordSys;
	RECT rcClient;
	
	pCoordSysHwnd = ( const coordinate_system_hwnd* )m_pOutObj->getCoordinateSystem();
	hWndCoordSys = pCoordSysHwnd->getHWnd();
	if ( !hWndCoordSys ){
		::OutputDebugString( _T("err 1.\n") );
		return;
	}
	if ( !::GetClientRect( hWndCoordSys, &rcClient ) ) {

		::OutputDebugString( _T("err 2.\n") );
		return;
	}
	//
	setOutObjRect( rcClient );

	//TCHAR szDebug[ 100 ];
	//_stprintf_s( szDebug, _T("l:%d,r:%d,t:%d,b:%d\n"), m_pOutObj->m_rect.left, m_pOutObj->m_rect.right, m_pOutObj->m_rect.top, m_pOutObj->m_rect.bottom );
	//::OutputDebugString( szDebug );
}
///////////////////////////////////////////////////////
hm_layoutdecoder_wndarea::hm_layoutdecoder_wndarea( out_obj_ptr_type pOutObj )
: hm_layoutdecoder_i( pOutObj )
{}

hm_layoutdecoder_wndarea::~hm_layoutdecoder_wndarea()
{}

void hm_layoutdecoder_wndarea::decoderLayout()
{
	const coordinate_system_hwnd* pCoordSysHwnd = NULL;
	HWND hWndCoordSys;
	RECT rcWnd;
	
	pCoordSysHwnd = ( const coordinate_system_hwnd* )m_pOutObj->getCoordinateSystem();
	hWndCoordSys = pCoordSysHwnd->getHWnd();
	if ( !hWndCoordSys )
		return;
	if ( !::GetWindowRect( hWndCoordSys, &rcWnd ) )
		return;
	rcWnd.right -= rcWnd.left;
	rcWnd.bottom -= rcWnd.top;
	rcWnd.left = 0;
	rcWnd.top = 0;
	//
	setOutObjRect( rcWnd );
}
///////////////////////////////////////////////////////
hm_layoutdecoder_corner::hm_layoutdecoder_corner( out_obj_ptr_type pOutObj )
: hm_layoutdecoder_i( pOutObj )
{}
//
hm_layoutdecoder_corner::~hm_layoutdecoder_corner()
{
	
}
//
void hm_layoutdecoder_corner::decoderLayout()
{
	const coordinate_system_hwnd* pCoordSysOutObj = NULL;
	const coordinate_system_hwnd* pCoordSysRefObj = NULL;
	hm_layout_obj::coordinate_system_ptr_type pCoordSysTmp = NULL;
	if ( !m_pOutObj || !m_pRefObj )
		return;
	pCoordSysTmp = m_pOutObj->getCoordinateSystem();
	if ( !pCoordSysTmp ) 
		return;
	pCoordSysOutObj = ( coordinate_system_hwnd* )pCoordSysTmp;
	pCoordSysTmp = m_pRefObj->getCoordinateSystem();
	if ( !pCoordSysTmp ) 
		return;
	pCoordSysRefObj = ( coordinate_system_hwnd* )pCoordSysTmp;
	
	if ( pCoordSysOutObj->isSameSystem( *pCoordSysRefObj ) )
	{
		switch( m_eCornerType ) {
		case CORNER_LT:
			{
				m_pOutObj->m_rect.left = m_pRefObj->m_rect.left + m_space1;
				m_pOutObj->m_rect.right = m_pOutObj->m_rect.left + m_width;
				m_pOutObj->m_rect.top = m_pRefObj->m_rect.top + m_space2;
				m_pOutObj->m_rect.bottom = m_pOutObj->m_rect.top + m_height;
			}
			break;
		case CORNER_LB:
			{
				m_pOutObj->m_rect.left = m_pRefObj->m_rect.left + m_space1;
				m_pOutObj->m_rect.right = m_pOutObj->m_rect.left + m_width;
				m_pOutObj->m_rect.bottom = m_pRefObj->m_rect.bottom - m_space2;
				m_pOutObj->m_rect.top = m_pOutObj->m_rect.bottom - m_height;
			}
			break;
		case CORNER_RB:
			{
				m_pOutObj->m_rect.right = m_pRefObj->m_rect.right - m_space1;
				m_pOutObj->m_rect.left = m_pOutObj->m_rect.right - m_width;
				m_pOutObj->m_rect.bottom = m_pRefObj->m_rect.bottom - m_space2;
				m_pOutObj->m_rect.top = m_pOutObj->m_rect.bottom - m_height;
			}
			break;
		case CORNER_RT:
			{
				m_pOutObj->m_rect.right = m_pRefObj->m_rect.right - m_space2;
				m_pOutObj->m_rect.left = m_pOutObj->m_rect.right - m_width;
				m_pOutObj->m_rect.top = m_pRefObj->m_rect.top + m_space1;
				m_pOutObj->m_rect.bottom = m_pOutObj->m_rect.top + m_height;
			}
			break;
		default:
			break;
		}
	}
	else
	{
		
	}
	
	//	
//	TCHAR szDebug[ 100 ];
//	_stprintf_s( szDebug, _T("l:%d,r:%d,t:%d,b:%d\n"), m_pOutObj->m_rect.left, m_pOutObj->m_rect.right, m_pOutObj->m_rect.top, m_pOutObj->m_rect.bottom );
//	::OutputDebugString( szDebug );
}
///////////////////////////////////////////////////////////////////////////////////
hm_layoutdecoder_dock::hm_layoutdecoder_dock( out_obj_ptr_type pOutObj )
: hm_layoutdecoder_i( pOutObj )
, m_eDockType( DOCK_TOP )
, m_space1( 0 )
, m_space2( 0 )
, m_space3( 0 )
, m_thickness( 0 )
{}
//
hm_layoutdecoder_dock::~hm_layoutdecoder_dock(){}
//
void hm_layoutdecoder_dock::decoderLayout(){
	const coordinate_system_hwnd* pCoordSysOutObj = NULL;
	const coordinate_system_hwnd* pCoordSysRefObj = NULL;
	hm_layout_obj::coordinate_system_ptr_type pCoordSysTmp = NULL;
	if ( !m_pOutObj || !m_pRefObj )
		return;
	pCoordSysTmp = m_pOutObj->getCoordinateSystem();
	if ( !pCoordSysTmp ) 
		return;
	pCoordSysOutObj = ( coordinate_system_hwnd* )pCoordSysTmp;
	pCoordSysTmp = m_pRefObj->getCoordinateSystem();
	if ( !pCoordSysTmp ) 
		return;
	pCoordSysRefObj = ( coordinate_system_hwnd* )pCoordSysTmp;
	//
	if ( pCoordSysOutObj->isSameSystem( *pCoordSysRefObj ) ) {
		switch ( m_eDockType ) {
		case DOCK_TOP:
			{
				m_pOutObj->m_rect.left = m_pRefObj->m_rect.left + m_space2;
				m_pOutObj->m_rect.right = m_pRefObj->m_rect.right - m_space3;
				m_pOutObj->m_rect.top = m_pRefObj->m_rect.top + m_space1;
				m_pOutObj->m_rect.bottom = m_pOutObj->m_rect.top + m_thickness;
			}
			break;
		case DOCK_LEFT:
			{
				m_pOutObj->m_rect.left = m_pRefObj->m_rect.left + m_space1;
				m_pOutObj->m_rect.right = m_pOutObj->m_rect.left + m_thickness;
				m_pOutObj->m_rect.top = m_pRefObj->m_rect.top + m_space2;
				m_pOutObj->m_rect.bottom = m_pRefObj->m_rect.bottom - m_space3;
			}
			break;
		case DOCK_RIGHT:
			{
				m_pOutObj->m_rect.right = m_pRefObj->m_rect.right - m_space1;
				m_pOutObj->m_rect.left = m_pOutObj->m_rect.right - m_thickness;
				m_pOutObj->m_rect.top = m_pRefObj->m_rect.top + m_space2;
				m_pOutObj->m_rect.bottom = m_pRefObj->m_rect.bottom - m_space3;
			}
			break;
		case DOCK_BOTTOM:
			{
				m_pOutObj->m_rect.left = m_pRefObj->m_rect.left + m_space2;
				m_pOutObj->m_rect.right = m_pRefObj->m_rect.right - m_space3;
				m_pOutObj->m_rect.bottom = m_pRefObj->m_rect.bottom - m_space1;
				m_pOutObj->m_rect.top = m_pOutObj->m_rect.bottom - m_thickness;
			}
			break;
		default:
			break;
		}
		
	} else {
		
	}
}
//
hm_layoutdecoder_offset::hm_layoutdecoder_offset( out_obj_ptr_type pOutObj )
: hm_layoutdecoder_i( pOutObj )
, m_nOffsetL( 0 )
, m_nOffsetT( 0 )
, m_nOffsetR( 0 )
, m_nOffsetB( 0 )
{
	
}
//
hm_layoutdecoder_offset::~hm_layoutdecoder_offset() {
	
}
//
void hm_layoutdecoder_offset::decoderLayout() {
	// R/B offsets are insets from the reference edges ( manifest authors write
	// positive values expecting padding semantics ). the old "+" pushed rects
	// past the reference right/bottom - invisible while only CORNER_LT
	// children consumed left/top, exposed when the sec.4 scrollbar first
	// anchored to a reference right edge ( drew 912px outside the client ).
	m_pOutObj->m_rect.left = m_pRefObj->m_rect.left + m_nOffsetL;
	m_pOutObj->m_rect.right = m_pRefObj->m_rect.right - m_nOffsetR;
	m_pOutObj->m_rect.top = m_pRefObj->m_rect.top + m_nOffsetT;
	m_pOutObj->m_rect.bottom = m_pRefObj->m_rect.bottom - m_nOffsetB;
	// a reference smaller than the insets pushes edges past each other
	// ( e.g. window narrowed below the left inset ): an inverted rect
	// poisons everything downstream - districts compute mirrored rects,
	// BitBlt with negative extents smears cached pixels, PtInRect always
	// misses. collapse to an empty rect instead ( control cleanly hidden
	// until the reference is wide enough again ).
	if ( m_pOutObj->m_rect.left > m_pOutObj->m_rect.right )
		m_pOutObj->m_rect.right = m_pOutObj->m_rect.left;
	if ( m_pOutObj->m_rect.top > m_pOutObj->m_rect.bottom )
		m_pOutObj->m_rect.bottom = m_pOutObj->m_rect.top;
}
///////////////////////////////////////////////////////
// the css engine works in logical px; the scale is applied per edge here
static int _CssScalePx( double dblLogical ) {
	return (int)floor( dblLogical * hm_layout_scale() + 0.5 );   // floor: an element scrolled above the viewport is negative px
}

// pNode's border box sits at ( dblOrigin + m_dX/Y ), dblOrigin = the parent's
// CONTENT box origin in logical px; padding is read as the resolved px value.
// a hidden subtree ( wx:if not taken, hidden ) collapses to an empty rect at
// the parent's content origin. a <block> has no box: its children were laid
// out in the grandparent's content box, i.e. at the origin it is given
// dblViewX / dblViewY: the viewport's origin on the canvas - a fixed box sits
// against it ( its position already is in viewport coordinates )
// dblShiftX / dblShiftY: the transforms of the ancestors, translate added to
// translate - the node's own joins them here ( css: a transform moves what
// the author sees, layout stays; percentages are of the node's own border box )
static void _CssApplyTree( hm_css_node* pNode, double dblOriginX, double dblOriginY, double dblViewX, double dblViewY,
                           bool bHidden, hm_layout_obj* pOutObj, double dblShiftX = 0.0, double dblShiftY = 0.0 ) {
	const bool bNone = bHidden || pNode->m_bHidden;
	if ( pNode->m_bTransparent ) {
		for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
			_CssApplyTree( pNode->m_containerChildren[ i ], dblOriginX, dblOriginY, dblViewX, dblViewY, bNone, pOutObj, dblShiftX, dblShiftY );
		return;
	}
	// a fixed box is placed against the viewport: no ancestor's offset, no
	// scroll position reaches it ( the subtree goes on from its own origin )
	if ( pNode->m_style.m_ePosition == HM_CSS_POSITION_FIXED ) {
		dblOriginX = dblViewX;
		dblOriginY = dblViewY;
	}
	const hm_css_transform& xf = pNode->m_style.m_transform;
	if ( !xf.m_bUnsupported ) {
		if ( xf.m_x.IsDefinite() )
			dblShiftX += xf.m_x.IsPercent() ? pNode->m_dW * xf.m_x.m_dValue / 100.0 + xf.m_x.m_dPx : xf.m_x.m_dValue;
		if ( xf.m_y.IsDefinite() )
			dblShiftY += xf.m_y.IsPercent() ? pNode->m_dH * xf.m_y.m_dValue / 100.0 + xf.m_y.m_dPx : xf.m_y.m_dValue;
	}
	RECT rc;
	if ( bNone ) {
		rc.left = rc.right = _CssScalePx( dblOriginX + dblShiftX );
		rc.top = rc.bottom = _CssScalePx( dblOriginY + dblShiftY );
	} else if ( ( pNode->m_style.m_transform.m_nRotateQuarter & 1 ) && hm_css_rotatable_leaf( pNode ) ) {
		// rotate( 90deg ) or 270 on a box the painter draws as one rect: the
		// rect with its sides swapped about the centre is that box turned
		const double cx = dblOriginX + dblShiftX + pNode->m_dX + pNode->m_dW * 0.5;
		const double cy = dblOriginY + dblShiftY + pNode->m_dY + pNode->m_dH * 0.5;
		rc.left = _CssScalePx( cx - pNode->m_dH * 0.5 );
		rc.top = _CssScalePx( cy - pNode->m_dW * 0.5 );
		rc.right = _CssScalePx( cx + pNode->m_dH * 0.5 );
		rc.bottom = _CssScalePx( cy + pNode->m_dW * 0.5 );
	} else {
		rc.left = _CssScalePx( dblOriginX + dblShiftX + pNode->m_dX );
		rc.top = _CssScalePx( dblOriginY + dblShiftY + pNode->m_dY );
		rc.right = _CssScalePx( dblOriginX + dblShiftX + pNode->m_dX + pNode->m_dW );
		rc.bottom = _CssScalePx( dblOriginY + dblShiftY + pNode->m_dY + pNode->m_dH );
	}
	hm_layout_obj* pLayoutObj = ( hm_layout_obj* )pNode->m_pUser;
	if ( pLayoutObj && pLayoutObj != pOutObj )
		pLayoutObj->applyRect( rc );   // the out obj is written by the caller ( one POSCHANGED )
	// percent padding is resolved inside the layout engine only: it adds
	// no px offset here ( none of the north-star styles uses it )
	if ( !bNone ) {
		dblOriginX += pNode->m_dX + ( pNode->m_style.m_padding.m_left.IsPx() ? pNode->m_style.m_padding.m_left.m_dValue : 0.0 );
		dblOriginY += pNode->m_dY + ( pNode->m_style.m_padding.m_top.IsPx() ? pNode->m_style.m_padding.m_top.m_dValue : 0.0 );
		// a scroll container shows a window of its content: everything in it
		// sits higher by the scroll position, never beyond what there is to scroll
		if ( pNode->m_bScrollY ) {
			const double dblMax = pNode->MaxScrollTop();
			if ( pNode->m_dScrollTop > dblMax )
				pNode->m_dScrollTop = dblMax;
			dblOriginY -= pNode->m_dScrollTop;
		}
	}
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i )
		_CssApplyTree( pNode->m_containerChildren[ i ], dblOriginX, dblOriginY, dblViewX, dblViewY, bNone, pOutObj, dblShiftX, dblShiftY );
}

hm_layoutdecoder_css::hm_layoutdecoder_css( out_obj_ptr_type pOutObj )
: hm_layoutdecoder_i( pOutObj )
, m_pDoc( NULL )
, m_pMetrics( NULL )
{}

hm_layoutdecoder_css::~hm_layoutdecoder_css()
{
	delete m_pDoc;
	delete m_pMetrics;
}

hm_css_node* hm_layoutdecoder_css::getRoot() const {
	return m_pDoc ? m_pDoc->getRoot() : NULL;
}

// the page's viewport in engine px: the reference rect ( e.g. the
// client-area root ), without a reference the coordinate system's client area
bool hm_layoutdecoder_css::_Viewport( RECT& rcViewport ) {
	::SetRect( &rcViewport, 0, 0, 0, 0 );
	if ( m_pRefObj ) {
		rcViewport = m_pRefObj->m_rect;
		return true;
	}
	const coordinate_system_hwnd* pCoordSysHwnd = ( const coordinate_system_hwnd* )m_pOutObj->getCoordinateSystem();
	if ( !pCoordSysHwnd || !pCoordSysHwnd->getHWnd() )
		return false;
	return ::GetClientRect( pCoordSysHwnd->getHWnd(), &rcViewport ) != FALSE;
}

void hm_layoutdecoder_css::decoderLayout()
{
	if ( !m_pDoc || !m_pDoc->getRoot() )
		return;
	const double dblScale = hm_layout_scale();
	RECT rcViewport;
	if ( !_Viewport( rcViewport ) )
		return;
	hm_css_layout_ctx ctx;
	ctx.m_pMetrics = m_pMetrics;
	hm_css_node* pRoot = m_pDoc->getRoot();
	if ( !hm_css_layout( pRoot, ( rcViewport.right - rcViewport.left ) / dblScale,
	                      ( rcViewport.bottom - rcViewport.top ) / dblScale, ctx ) )
		return;
	//
	RECT rcRoot;
	double dblShiftX = 0.0, dblShiftY = 0.0;   // the page root's own transform, like any node's
	if ( !pRoot->m_style.m_transform.m_bUnsupported ) {
		const hm_css_transform& xf = pRoot->m_style.m_transform;
		if ( xf.m_x.IsDefinite() )
			dblShiftX = xf.m_x.IsPercent() ? pRoot->m_dW * xf.m_x.m_dValue / 100.0 + xf.m_x.m_dPx : xf.m_x.m_dValue;
		if ( xf.m_y.IsDefinite() )
			dblShiftY = xf.m_y.IsPercent() ? pRoot->m_dH * xf.m_y.m_dValue / 100.0 + xf.m_y.m_dPx : xf.m_y.m_dValue;
	}
	rcRoot.left = rcViewport.left + _CssScalePx( dblShiftX );
	rcRoot.top = rcViewport.top + _CssScalePx( dblShiftY );
	rcRoot.right = rcViewport.left + _CssScalePx( dblShiftX + pRoot->m_dW );
	rcRoot.bottom = rcViewport.top + _CssScalePx( dblShiftY + pRoot->m_dH );
	setOutObjRect( rcRoot );
	_CssApplyTree( pRoot, rcViewport.left, rcViewport.top, rcViewport.left, rcViewport.top, false, m_pOutObj );
}

void hm_layoutdecoder_css::applyScroll() {
	if ( !m_pDoc || !m_pDoc->getRoot() )
		return;
	RECT rcViewport;
	if ( !_Viewport( rcViewport ) )
		return;
	_CssApplyTree( m_pDoc->getRoot(), rcViewport.left, rcViewport.top, rcViewport.left, rcViewport.top, false, m_pOutObj );
}
