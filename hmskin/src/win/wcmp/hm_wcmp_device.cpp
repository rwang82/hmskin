#include "stdafx.h"
#include "win\wcmp\hm_wcmp_device.h"
#include "win\wcmp\hm_wxss_expr.h"

// WeChat's capsule on a phone: 87 wide, 7 from the window's right edge (
// measured in the devtools, iPhone 12 / 13 )
static const double s_dMenuW = 87.0, s_dMenuGap = 7.0;

hm_wcmp_device::hm_wcmp_device()
: m_strPlatform( _T( "windows" ) )
, m_bAndroid( false )
, m_bDevtools( false )
, m_dStatusBarH( 0.0 )
, m_dSafeTop( 0.0 )
, m_dInsetTop( 0.0 )
, m_dInsetRight( 0.0 )
, m_dInsetBottom( 0.0 )
, m_dInsetLeft( 0.0 )
, m_bMenu( false )
, m_dMenuW( s_dMenuW )
, m_dMenuGap( s_dMenuGap )
, m_dWindowW( HM_WCMP_WINDOW_W )
, m_dWindowH( HM_WCMP_WINDOW_H )
, m_dPixelRatio( 1.0 ) {
}

static double _Max0( double d ) {
	return d > 0.0 ? d : 0.0;
}

// an object's numeric member; false = absent or not a number
static bool _Num( const hm_js_value* pObj, const TCHAR* szName, double& dOut ) {
	const hm_js_value* p = pObj ? pObj->Member( szName ) : NULL;
	if ( !p || p->GetType() != hm_js_value::NUMBER )
		return false;
	dOut = p->ToNumber();
	return true;
}

bool HMLIB_API hm_wcmp_device_parse( hm_wcmp_device& dev, const TCHAR* szJson, hm_wxss_string* pstrError ) {
	hm_js_value v;
	if ( !hm_js_parse_json( szJson, v, pstrError ) )
		return false;
	if ( v.GetType() != hm_js_value::OBJECT ) {
		if ( pstrError )
			*pstrError = _T( "setDevice: the payload is not a JSON object" );
		return false;
	}
	hm_wcmp_device d;   // what the payload leaves out keeps the default
	const hm_js_value* p = v.Member( _T( "platform" ) );
	if ( p && p->GetType() == hm_js_value::STRING )
		d.m_strPlatform = p->ToString();
	d.m_bAndroid = ( d.m_strPlatform == _T( "android" ) );
	d.m_bDevtools = ( d.m_strPlatform == _T( "devtools" ) );
	// a phone has WeChat's capsule, a desktop has not ( unless the host names one )
	const bool bPhone = ( d.m_strPlatform == _T( "ios" ) || d.m_bAndroid || d.m_bDevtools
	                     || d.m_strPlatform == _T( "ohos" ) || d.m_strPlatform == _T( "ohos_pc" ) );
	d.m_bMenu = bPhone;
	double dScrW = -1.0, dScrH = -1.0, dNum = 0.0;
	if ( _Num( &v, _T( "pixelRatio" ), dNum ) && dNum > 0.0 )
		d.m_dPixelRatio = dNum;
	else if ( bPhone )
		d.m_dPixelRatio = 2.0;
	_Num( &v, _T( "screenWidth" ), dScrW );
	_Num( &v, _T( "screenHeight" ), dScrH );
	// the page's window while it has none: a phone's window is its screen, a
	// desktop's screen is the monitor's ( not a page's window )
	double dWinW = -1.0, dWinH = -1.0;
	_Num( &v, _T( "windowWidth" ), dWinW );
	_Num( &v, _T( "windowHeight" ), dWinH );
	if ( bPhone ) {
		if ( dWinW <= 0.0 )
			dWinW = dScrW;
		if ( dWinH <= 0.0 )
			dWinH = dScrH;
	}
	if ( dWinW > 0.0 && dWinH > 0.0 ) {
		d.m_dWindowW = dWinW;
		d.m_dWindowH = dWinH;
	}
	if ( _Num( &v, _T( "statusBarHeight" ), dNum ) )
		d.m_dStatusBarH = _Max0( dNum );
	d.m_dSafeTop = d.m_dStatusBarH;
	double dSaL = -1.0, dSaT = -1.0, dSaR = -1.0, dSaB = -1.0;
	const hm_js_value* pSa = v.Member( _T( "safeArea" ) );
	if ( pSa && pSa->GetType() == hm_js_value::OBJECT ) {
		_Num( pSa, _T( "left" ), dSaL );
		if ( _Num( pSa, _T( "top" ), dSaT ) )
			d.m_dSafeTop = _Max0( dSaT );
		_Num( pSa, _T( "right" ), dSaR );
		_Num( pSa, _T( "bottom" ), dSaB );
	}
	const hm_js_value* pMenu = v.Member( _T( "menuButton" ) );
	if ( pMenu && pMenu->GetType() == hm_js_value::OBJECT ) {
		d.m_bMenu = true;
		if ( _Num( pMenu, _T( "width" ), dNum ) )
			d.m_dMenuW = _Max0( dNum );
		if ( _Num( pMenu, _T( "right" ), dNum ) && dScrW > 0.0 )
			d.m_dMenuGap = _Max0( dScrW - dNum );
	}
	const hm_js_value* pEnv = v.Member( _T( "safeAreaInsets" ) );
	if ( pEnv && pEnv->GetType() == hm_js_value::OBJECT ) {
		d.m_dInsetTop = d.m_dInsetRight = d.m_dInsetBottom = d.m_dInsetLeft = 0.0;
		if ( _Num( pEnv, _T( "top" ), dNum ) )
			d.m_dInsetTop = _Max0( dNum );
		if ( _Num( pEnv, _T( "right" ), dNum ) )
			d.m_dInsetRight = _Max0( dNum );
		if ( _Num( pEnv, _T( "bottom" ), dNum ) )
			d.m_dInsetBottom = _Max0( dNum );
		if ( _Num( pEnv, _T( "left" ), dNum ) )
			d.m_dInsetLeft = _Max0( dNum );
	} else {
		d.m_dInsetTop = _Max0( dSaT >= 0.0 ? dSaT : d.m_dStatusBarH );
		d.m_dInsetLeft = _Max0( dSaL );
		d.m_dInsetRight = ( dScrW > 0.0 && dSaR >= 0.0 ) ? _Max0( dScrW - dSaR ) : 0.0;
		d.m_dInsetBottom = ( dScrH > 0.0 && dSaB >= 0.0 ) ? _Max0( dScrH - dSaB ) : 0.0;
	}
	dev = d;
	return true;
}
