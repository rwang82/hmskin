#ifndef __HM_WCMP_DEVICE_H__
#define __HM_WCMP_DEVICE_H__
#include <windows.h>
#include <string>
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_wxss.h"

// the device a page believes it runs on ( step 4 of the wcmp skin source ):
// what wx.getWindowInfo / getDeviceInfo / getMenuButtonBoundingClientRect
// tell a page, in LOGICAL px and window coordinates. the host hands it over
// as JSON ( hm_page_set_device ); untouched it is the desktop default. the
// capsule itself ( WeChat's "..." and close buttons ) is the client's, not
// the page's: the skin never draws it, it only decides how much room the
// navigation bar leaves for it.

struct HMLIB_API hm_wcmp_device {
	hm_wxss_string m_strPlatform;    // "ios" / "android" / "windows" / "mac" / "devtools" ...
	bool m_bAndroid;
	bool m_bDevtools;
	double m_dStatusBarH;           // statusBarHeight
	double m_dSafeTop;              // safeArea.top ( what a script reads from the window info; env( top ) may differ )
	double m_dInsetTop;             // env( safe-area-inset-* )
	double m_dInsetRight;
	double m_dInsetBottom;
	double m_dInsetLeft;
	bool m_bMenu;                   // the device has WeChat's capsule: the navigation bar leaves room for it
	double m_dMenuW;                // the capsule's width and its distance to the window's right edge = the room
	double m_dMenuGap;
	double m_dWindowW;              // the page's window while it has none ( the first frame ): windowWidth /
	double m_dWindowH;              // windowHeight, a phone's screen, else HM_WCMP_WINDOW_W x _H
	double m_dPixelRatio;           // pixelRatio ( 1 on the desktop; a phone that does not say: 2 )
	hm_wcmp_device();               // the desktop default
	// what an rpx length below 1px becomes: 0.5 on an iPhone ( the base library
	// asks platform === "ios" - the devtools, whose platform is "devtools", rounds
	// up to 1 like every other device ), 1 everywhere else
	double RpxMin() const { return ( m_strPlatform == _T( "ios" ) && m_dPixelRatio != 1.0 ) ? 0.5 : 1.0; }
};

// the window of a page that has neither a window size nor a phone device ( logical px )
#define HM_WCMP_WINDOW_W ( 375.0 )
#define HM_WCMP_WINDOW_H ( 667.0 )

// a JSON object with WeChat's field names ( all optional ): platform,
// screenWidth / screenHeight, windowWidth / windowHeight, pixelRatio, statusBarHeight,
// safeArea { left, top, right, bottom }, menuButton { width, right, ... } and
// safeAreaInsets { top, right, bottom, left } - what env() answers, which a
// device may report differently from safeArea ( the devtools: top 0 ); derived
// from safeArea and the screen when absent. a phone ( ios / android / devtools
// / ohos ) has the capsule, a desktop has not unless menuButton says so; a
// phone's window is its screen, a desktop's screen is the monitor's ( never
// the page's window ). every field left out keeps its default.
// false = not a JSON object ( dev is left as it was )
bool HMLIB_API hm_wcmp_device_parse( hm_wcmp_device& dev, const TCHAR* szJson, hm_wxss_string* pstrError );

#endif //__HM_WCMP_DEVICE_H__
