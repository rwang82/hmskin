#ifndef __HM_WNDMSG_DEFS_H__
#define __HM_WNDMSG_DEFS_H__
#include <WinUser.h>

/////////////////////////////////////////////////
#define HMWM_BEGIN (WM_USER+600)
/////////////////////////////////////////////////
// HMWM_BINDMENU
// wParam - HMENU hMenu
#define HMWM_BINDMENU ( HMWM_BEGIN + 1 )
/////////////////////////////////////////////////
// HMWM_MOUSEWHEEL
// wParam - specify the m_uNoTriggerTagCount ( the tag count after last trigger. )
// lParam - specify the pointer of m_containerWTD ( container of wheel tag data. )
#define HMWM_MOUSEWHEEL ( HMWM_BEGIN + 2 )
/////////////////////////////////////////////////
// HMWM_PAGE_RENDER
// a page skin re-renders: hm_page_set_data merged new data, the page
// controller binds the tree again and brings the engine objects up to date.
// wParam - none. lParam - none.
#define HMWM_PAGE_RENDER ( HMWM_BEGIN + 3 )
/////////////////////////////////////////////////
// HMWM_PAGE_EVENT
// the page controller hands a tap to the host: lParam = hm_page_event* owned
// by the controller until the message is handled. wParam - none.
#define HMWM_PAGE_EVENT ( HMWM_BEGIN + 4 )



#endif //__HM_WNDMSG_DEFS_H__