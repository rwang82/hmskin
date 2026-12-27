#include "stdafx.h"
#include "hmskin_event_listener_base.h"
#include "win\wndctrl_repository\hm_wndctrl_popup.h"
#include <intrin.h>
#include "hmskin.h"
#include "tchar.h"
//#include <stdio.h>
//for gdi+ begin
#include <unknwn.h>
#include <Rpc.h>
#include <gdiplus.h>
//for gdi+ end 
#include "win\hook_system\hm_hs_wnd_proc_hook.h"
#include "win\hook_system\hm_hs_mouse_proc_hook.h"
#include "win\frame\hm_msg_sink.h"
#include "win\frame\hm_keel_obj.h"
#include "win\frame\hm_coordinate_system_hwnd.h"
#include "win\frame\hm_layout_obj.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\frame\hm_uiroot.h"
#include "win\wmp\hm_wmp_display.h"
#include "win\frame\hm_perf_stats.h"
#include "win\hm_layoutobj_defs.h"
#include "win\paint_system\hm_ps_paint_layer_pic.h"
#include "win\wmp\hm_wmp_button.h"
#include "win\wmp\hm_wmp_layouttrigger.h"
#include "win\wmp\hm_wmp_drawtrigger.h"
#include "win\wmp\hm_wmp_bkgnd.h"
#include "win\wmp\hm_wmp_drawtrigger_nca.h"
#include "win\wmp\hm_wmp_bkgnd_nca.h"
#include "win\wmp\hm_wmp_button_nca.h"
#include "win\wmp\hm_wmp_rootmenu.h"
#include "win\wmp\hm_wmp_popupmenu.h"
#include "win\wmp\hm_wmp_scrollbar.h"
#include "win\wmp\hm_wmp_msgout.h"
#include "win\wmp\hm_wmp_page.h"
#include "win\loader\hm_wcmp_ids.h"
#include "win\loader\hm_wcmp_runtime.h"
#include "win\loader\hm_wcmp_program.h"
#include "win\loader\hm_manifest_loader.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include <vector>
#include "win\hook_system\hm_hs_apihook.h"
#include "win\wndctrl_repository\hm_wndctrl_base.h"
#include "win\resource_system\hm_rs_rawres_base.h"
#include "win\resource_system\hm_rs_uires_pic.h"
#include "win\resource_system\hm_rs_uires_text.h"
#include "win\resource_system\hm_rs_wndmark.h"
#include "win\paint_system\hm_ps_drawtool_gdi.h"
#include "win\paint_system\hm_ps_drawtool_gdiplus.h"
#include "win\paint_system\hm_ps_drawtool_d2d.h"
#include "win\loader\hm_manifest_loader.h"
#include "win\loader\hm_loader_wndstyle.h"
#include <dwmapi.h>
//#include "hmlog.h"
#include "common\FuncPack.h"
#include "common\MemFuncPack.h"
//
#include "io.h"
#include <string>

///////////////////////////////////////////////////////////////////////
using namespace Gdiplus;
extern GdiplusStartupInput gdiplusStartupInput;
extern ULONG_PTR           gdiplusToken;
///////////////////////////////////////////////////////////////////////
extern HMODULE g_hModule;
///////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_connect_msgsink( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp );
HMLIB_API bool hm_wndpropid_disconnect_msgsink( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp );
HMLIB_API bool hm_wndpropid_connect_coordsys( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp );
HMLIB_API bool hm_wndpropid_disconnect_coordsys( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp );
///////////////////////////////////////////////////////////////////////
static bool ParseUIManifest( const TCHAR* szUIManifestFilePath, hm_uiroot* pHMUIRoot );
static bool hm_wndcls_reg( HINSTANCE hInst );
///////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////
// DPI layout scale ( see hmskin.h )
static double g_dblLayoutScale = 1.0;
double hm_layout_scale() {
	return g_dblLayoutScale;
}
int hm_layout_scale_px( int nValue96 ) {
	return (int)( nValue96 * g_dblLayoutScale + 0.5 );
}

// single-uiroot contract counter ( see hm_lib_startup )
static void __cdecl hm_count_uiroot( hm_uiroot* /*pRoot*/, void* pParam ) {
	++*( unsigned int* )pParam;
}

// one skin session per process ( see hmskin.h ): stays true across
// shutdown - the factory count alone would bless a post-shutdown restart.
static bool s_bSessionUsed = false;

bool hm_lib_startup( hm_startup_param* pParam, const TCHAR* szResFilePath, hm_uiroot** ppHMUIRoot )
{
	// single-uiroot contract ( see hmskin.h ): refuse a second session.
	unsigned int uLiveUIRoots = 0;
	HMUIROOTFACTORY_INSTANCE->enumObjs( hm_count_uiroot, &uLiveUIRoots );
	if ( s_bSessionUsed || uLiveUIRoots > 0 ) {
		::OutputDebugString( _T("hmskin: second uiroot refused ( single-uiroot contract ).\n") );
		return false;
	}
	// a listener is the host's only event surface - refuse fast instead
	// of asserting deep inside the uiroot ctor.
	if ( !pParam || !pParam->m_pHMSkinEventListener ) {
		::OutputDebugString( _T("hmskin: startup refused - an event listener is required.\n") );
		return false;
	}

	if ( !g_hModule ) {
		::OutputDebugString( _T("error: g_hModule == NULL.\n") );
		return false;
	} else	{
		::OutputDebugString( _T("ok: g_hModule != NULL.\n") );
	}
	
	// show which module calling hm library
	{
	HMODULE hCallerModule = NULL;   
	TCHAR szModuleName[MAX_PATH] = _T("");   
	void *callerAddress = _ReturnAddress();   
	if (GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCTSTR)callerAddress, &hCallerModule))   
	{   
		GetModuleFileName(hCallerModule, szModuleName, MAX_PATH );   
		_tprintf( _T("%s is calling hm lib"), szModuleName );
	}

	}
	// Initialize GDI+
	_tprintf( _T("call GdiplusStartup().\n") );
	GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	// register window class of hm lib
	if ( !hm_wndcls_reg( pParam->m_hInst ) )
		return false;
	hm_uiroot* pHMUIRootNew = NULL;
	hm_uiroot_factory_type::obj_id_type idHMUIRoot;

	idHMUIRoot = HMUIROOTFACTORY_INSTANCE->createObj< hm_uiroot >( pParam->m_pHMSkinEventListener );
	pHMUIRootNew = HMUIROOTFACTORY_INSTANCE->getObj( idHMUIRoot );
	if ( !pHMUIRootNew )
		return false;
	CMemFuncPack mfpkDestroyHMUIRoot( HMUIROOTFACTORY_INSTANCE, &hm_uiroot_factory_type::destroyObj, idHMUIRoot );

	// DPI: apply the layout scale BEFORE any manifest number is parsed
	// ( hm_startup_param::m_uDpi, 96 baseline ). authors write 96dpi
	// manifests; the runtime works in physical pixels. the session value
	// lives on the uiroot ( loaders read it ); the global is only the
	// app-facing mirror ( hm_layout_scale/hm_layout_scale_px ).
	pHMUIRootNew->m_cfg.m_dblLayoutScale = ( pParam->m_uDpi > 0 ? pParam->m_uDpi : 96 ) / 96.0;
	pHMUIRootNew->m_cfg.m_uPageWndPropId = pParam->m_uPageWndPropId;
	g_dblLayoutScale = pHMUIRootNew->m_cfg.m_dblLayoutScale;

	hm_wcmp_program::release( pHMUIRootNew );   // the program of a session is new ( doc/WCMP.md section 10 )
	if ( !ParseUIManifest( szResFilePath, pHMUIRootNew ) )
		return false;

	//
	hs_wnd_proc_hook_start( g_hModule );
	//
	// the LL hook feeds the wheel DIRECTION to the whellengine ( the WH_MOUSE
	// MOUSEHOOKSTRUCT carries no wheel delta ) - without it every inertia tick
	// is "forward" and wheel-up never scrolls up.
	hs_mouse_ll_proc_hook_start( g_hModule );
	//
	hs_mouse_proc_hook_start( g_hModule );
	//

	mfpkDestroyHMUIRoot.Cancel();
	s_bSessionUsed = true;
	*ppHMUIRoot = pHMUIRootNew;
	return true;
}

// transparent TrackPopupMenu takeover: the session root handoff for the
// hook shim below ( file-local - the popup subsystem itself never needs it ).
static hm_uiroot* s_pMenuRootTPM = NULL;
static bool s_bTPMHookEnabled = false;

// intercepted native call: show the ENGINE popup ( transparent skinning,
// selection is delivered to the owner as native WM_COMMAND ).
static BOOL WINAPI hmTrackPopupMenu( HMENU hMenu, UINT uFlags, int x, int y,
    int nReserved, HWND hWnd, CONST RECT* prcRect ) {
	UNREFERENCED_PARAMETER( uFlags );
	UNREFERENCED_PARAMETER( nReserved );
	UNREFERENCED_PARAMETER( prcRect );
	if ( s_pMenuRootTPM && hm_lib_popupmenu_show( s_pMenuRootTPM, hMenu, x, y, hWnd ) )
		return TRUE;
	return FALSE;
}

bool hm_lib_enable_trackpopupmenu_hook( hm_uiroot* pHMUIRoot, BOOL bEnable )
{
	if ( !pHMUIRoot )
		return false;
	if ( bEnable ) {
		if ( s_bTPMHookEnabled )
			return true;
		s_pMenuRootTPM = pHMUIRoot;
		if ( !APIHOOK_INSTANCE->hookOn( _T("TrackPopupMenu"), _T("user32.dll"), &hmTrackPopupMenu ) )
			return false;
		s_bTPMHookEnabled = true;
	} else {
		if ( !s_bTPMHookEnabled )
			return true;
		APIHOOK_INSTANCE->hookOff( _T("TrackPopupMenu"), _T("user32.dll") );
		s_pMenuRootTPM = NULL;
		s_bTPMHookEnabled = false;
	}
	return true;
}

void hm_lib_shutdown( hm_uiroot* pHMUIRoot )
{
	// A/B perf counters outlast everything else ( plain statics, no engine
	// state ) - dump first thing so even a crashy teardown never eats them.
	hm_perf_dump();
	// the program's page table points at decoders that die with the tree
	hm_wcmp_program::release( pHMUIRoot );

	// a popup that outlived its modal pump must not outlive the engine.
	if ( hm_tpm_destroy_live_popup( pHMUIRoot ) )
		::OutputDebugString( _T("hmskin: live popup destroyed at shutdown ( host closed mid-menu ).\n") );

	// restore patched user32 bytes BEFORE anything tears down - a patched
	// API pointing into a dying DLL would crash the host at next menu call.
	if ( s_bTPMHookEnabled ) {
		APIHOOK_INSTANCE->hookOff( _T("TrackPopupMenu"), _T("user32.dll") );
		s_pMenuRootTPM = NULL;
		s_bTPMHookEnabled = false;
	}
	//
	//g_instanceAPIHook.hookOff( _T("TrackPopupMenu"), _T("user32.dll") );
	//
	hs_mouse_proc_hook_stop();
	//
	hs_mouse_ll_proc_hook_stop();
	//
	hs_wnd_proc_hook_stop();

	// deterministic teardown: destroy the uiroot NOW ( trees first, then
	// the WMP pool - see ~hm_uiroot ) while every process-wide facility
	// ( rawres factories, drawtool singletons, GDI+ token ) is still alive.
	// leaving it to DLL static destruction made the order depend on link
	// order - the raw-font factory died BEFORE the WMPs ( crash, 2026-11-22 ).
	hm_uiroot_factory_type::obj_id_type idHMUIRoot;
	if ( HMUIROOTFACTORY_INSTANCE->getObjId( pHMUIRoot, idHMUIRoot ) )
		HMUIROOTFACTORY_INSTANCE->destroyObj( idHMUIRoot );
}

bool ParseUIManifest( const TCHAR* szUIManifestFilePath, hm_uiroot* pHMUIRoot ) {
	hm_manifest_loader* pManifestLoader = NULL;

	pManifestLoader = new hm_manifest_loader( szUIManifestFilePath );
	
	if ( !pManifestLoader->load( pHMUIRoot ) ) {
		delete pManifestLoader;
		return false;
	}

	delete pManifestLoader;
	return true;
}

//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_connect( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp )
{
	if ( !pHMUIRoot )
		return false;
	bool bResult = true;

	if ( !pHMUIRoot->m_pHWNDDespository->bindHWND2PropId( hWnd, idWndProp ) )
		return false;
	CMemFuncPack mfpkUnBindHWND( pHMUIRoot->m_pHWNDDespository, &hm_rs_hwnddepository::unBindHWND, hWnd ); 
	if ( !hm_wndpropid_connect_msgsink( pHMUIRoot, hWnd, idWndProp ) )
		return false;
	CFuncPack fpkDisconnectMsgSink( hm_wndpropid_disconnect_msgsink, pHMUIRoot, hWnd, idWndProp );
	if ( !hm_wndpropid_connect_coordsys( pHMUIRoot, hWnd, idWndProp ) )
		return false;
	CFuncPack fpkDisconnectCoordSys( hm_wndpropid_disconnect_coordsys, pHMUIRoot, hWnd, idWndProp );

	// window style adaptation ( windows 11+ corner preference etc. ).
	// on windows 10 and older DwmSetWindowAttribute fails harmlessly for this
	// attribute id, so no version check is needed.
	if ( pHMUIRoot->m_cfg.m_nWndCornerPref != HM_WNDCORNER_NOTSET ) {
		INT nPref = (INT)pHMUIRoot->m_cfg.m_nWndCornerPref;
		::DwmSetWindowAttribute( hWnd, HM_DWMWA_WINDOW_CORNER_PREFERENCE,
		                         &nPref, sizeof( nPref ) );
	}

	mfpkUnBindHWND.Cancel();
	fpkDisconnectMsgSink.Cancel();
	fpkDisconnectCoordSys.Cancel();
	return true;
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_disconnect( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp )
{
	if ( !pHMUIRoot )
		return false;
	bool bResult = true;
	
	if ( !hm_wndpropid_disconnect_msgsink( pHMUIRoot, hWnd, idWndProp ) ) {
		bResult = false;
	}
	if ( !hm_wndpropid_disconnect_coordsys( pHMUIRoot, hWnd, idWndProp ) ) {
		bResult = false;
	}
	pHMUIRoot->m_pHWNDDespository->unBindHWND( hWnd );
	
	return bResult;
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_connect_msgsink( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp )
{
	if ( !pHMUIRoot || ( !hWnd ) || ( !IsWindow( hWnd ) ) )
		return false;
	hm_rs_wndmark wndMark;

	wndMark.m_eflag = hm_rs_wndmark::WNDMARK_WNDPROPID;
	wndMark.m_uWndPropID = idWndProp;
	return ConnectHwnd2MsgSink( pHMUIRoot, hWnd, wndMark );
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_disconnect_msgsink( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp )
{
	if ( !pHMUIRoot || ( !hWnd )  )
		return false;

	hm_rs_wndmark wndMark;

	wndMark.m_eflag = hm_rs_wndmark::WNDMARK_WNDPROPID;
	wndMark.m_uWndPropID = idWndProp;
	//
	return DisconnectHwnd2MsgSink( pHMUIRoot, hWnd, wndMark );
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_connect_coordsys( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp )
{		
	if ( !pHMUIRoot || ( !hWnd ) || ( !IsWindow( hWnd ) ) )
		return false;
	hm_rs_wndmark wndMark;

	wndMark.m_eflag = hm_rs_wndmark::WNDMARK_WNDPROPID;
	wndMark.m_uWndPropID = idWndProp;
	return ConnectHwnd2CoordSys( pHMUIRoot, hWnd, wndMark );
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_wndpropid_disconnect_coordsys( hm_uiroot* pHMUIRoot, HWND hWnd, unsigned int idWndProp )
{
	if ( !pHMUIRoot || !hWnd )
		return false;
	hm_rs_wndmark wndMark;
	
	wndMark.m_eflag = hm_rs_wndmark::WNDMARK_WNDPROPID;
	wndMark.m_uWndPropID = idWndProp;
	//
	return DisconnectHwnd2CoordSys( pHMUIRoot, hWnd, wndMark );
}

bool hm_wndcls_reg( HINSTANCE hInst ) {
	hm_wndctrl_base::RegWndClass( hInst );
	return true;
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_get_keelobj( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, hm_keel_obj** ppKeelObj ) {
	if ( !pHMUIRoot || !ppKeelObj )
		return false;
	hm_keel_obj* pKeelObj = NULL;

	pKeelObj = pHMUIRoot->m_pKeelObjFactory->getObj( uKeelObjId );
	*ppKeelObj = pKeelObj;
	return true;
}
//////////////////////////////////////////////////////////////////////////
// id-based keelobj runtime controls ( see hmskin.h )
HMLIB_API bool hm_keelobj_set_visible( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, BOOL bVisible ) {
	hm_keel_obj* pKeelObj = NULL;
	if ( !hm_get_keelobj( pHMUIRoot, uKeelObjId, &pKeelObj ) || !pKeelObj )
		return false;
	pKeelObj->setVisible( bVisible );
	return true;
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_keelobj_set_clip_children( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, BOOL bClip ) {
	hm_keel_obj* pKeelObj = NULL;
	if ( !hm_get_keelobj( pHMUIRoot, uKeelObjId, &pKeelObj ) || !pKeelObj )
		return false;
	pKeelObj->setClipChildren( bClip );
	return true;
}
//////////////////////////////////////////////////////////////////////////
HMLIB_API bool hm_keelobj_get_layout_rect( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, RECT* prc ) {
	hm_keel_obj* pKeelObj = NULL;
	if ( !prc || !hm_get_keelobj( pHMUIRoot, uKeelObjId, &pKeelObj ) || !pKeelObj )
		return false;
	hm_layout_obj* pLayout = pKeelObj->getLayoutObj();
	if ( !pLayout )
		return false;
	*prc = pLayout->m_rect;
	return true;
}
//////////////////////////////////////////////////////////////////////////
// wcmp node lookup by css class ( see hmskin.h ): the page tree hangs off
// the one layout decoder of its class, then it is a document-order walk.
// szClass may name several classes separated by spaces - all must be present
struct hm_wcmp_query_ctx {
	std::vector< hm_wxss_string > containerCls;
	int nIndex;
	hm_css_node* m_pNode;
};

// a hidden subtree ( wx:if not taken, hidden ) is not rendered: not found.
// a <block> has no box of its own, only its children are found
static bool hm_wcmp_find_node( hm_css_node* pNode, hm_wcmp_query_ctx* pCtx ) {
	if ( pNode->m_bHidden )
		return false;
	if ( !pNode->m_bTransparent ) {
		size_t nHit = 0;
		for ( size_t i = 0; i < pCtx->containerCls.size(); ++i ) {
			if ( pNode->HasClass( pCtx->containerCls[ i ] ) )
				++nHit;
		}
		if ( nHit == pCtx->containerCls.size() && !pCtx->containerCls.empty() ) {
			if ( pCtx->nIndex == 0 ) {
				pCtx->m_pNode = pNode;
				return true;
			}
			--pCtx->nIndex;
		}
	}
	for ( size_t i = 0; i < pNode->m_containerChildren.size(); ++i ) {
		if ( hm_wcmp_find_node( pNode->m_containerChildren[ i ], pCtx ) )
			return true;
	}
	return false;
}

static bool hm_wcmp_find( hm_uiroot* pHMUIRoot, const TCHAR* szClass, int nIndex, hm_css_node** ppNode ) {
	if ( !ppNode || !pHMUIRoot || !pHMUIRoot->m_pKeelObjFactory || !szClass || nIndex < 0 )
		return false;
	hm_wcmp_query_ctx ctx;
	ctx.nIndex = nIndex;
	ctx.m_pNode = NULL;
	// the class list: separated by whitespace
	for ( const TCHAR* p = szClass; *p; ) {
		while ( *p == _T( ' ' ) || *p == _T( '\t' ) )
			++p;
		hm_wxss_string strCls;
		while ( *p && *p != _T( ' ' ) && *p != _T( '\t' ) )
			strCls += *p++;
		if ( !strCls.empty() )
			ctx.containerCls.push_back( strCls );
	}
	if ( ctx.containerCls.empty() )
		return false;
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder( pHMUIRoot );
	if ( !pDecoder || !pDecoder->getRoot() )
		return false;
	if ( !hm_wcmp_find_node( pDecoder->getRoot(), &ctx ) || !ctx.m_pNode )
		return false;
	*ppNode = ctx.m_pNode;
	return true;
}

HMLIB_API bool hm_wcmp_query_rect( hm_uiroot* pHMUIRoot, const TCHAR* szClass, int nIndex, RECT* prc ) {
	hm_css_node* pNode = NULL;
	hm_layout_obj* pLayoutObj = NULL;
	if ( !prc || !hm_wcmp_find( pHMUIRoot, szClass, nIndex, &pNode ) )
		return false;
	pLayoutObj = ( hm_layout_obj* )pNode->m_pUser;
	if ( !pLayoutObj )
		return false;
	*prc = pLayoutObj->m_rect;
	return true;
}

HMLIB_API bool hm_wcmp_query_node( hm_uiroot* pHMUIRoot, const TCHAR* szClass, int nIndex, hm_wcmp_node_info* pInfo ) {
	hm_css_node* pNode = NULL;
	hm_layout_obj* pLayoutObj = NULL;
	if ( !pInfo || !hm_wcmp_find( pHMUIRoot, szClass, nIndex, &pNode ) )
		return false;
	pLayoutObj = ( hm_layout_obj* )pNode->m_pUser;
	if ( !pLayoutObj )
		return false;
	pInfo->m_rc = pLayoutObj->m_rect;
	pInfo->m_bDisabled = pNode->m_bDisabled ? TRUE : FALSE;
	if ( pInfo->m_szText && pInfo->m_nTextMax > 0 ) {
		int n = (int)pNode->m_strText.size();
		if ( n >= pInfo->m_nTextMax )
			n = pInfo->m_nTextMax - 1;
		_tcsncpy( pInfo->m_szText, pNode->m_strText.c_str(), n );
		pInfo->m_szText[ n ] = 0;
	}
	return true;
}

//////////////////////////////////////////////////////////////////////////
// page skins, step 3 ( doc/WCMP.md ): the data. a JSON object whose keys may
// be data paths ( "parkingList[0].price" ), merged the setData way
// the controller of the page in slot uPageIndex, or of the page in front (
// doc/WCMP.md section 10 ): every page-skin API without a page names that one
static hm_wmp_page* _PageController( hm_uiroot* pHMUIRoot, unsigned int uPageIndex ) {
	return pHMUIRoot ? dynamic_cast< hm_wmp_page* >( pHMUIRoot->m_pWMPFactory->getObj( hm_wcmp_page_wmp_id( uPageIndex, HM_WCMP_PAGE_WMP_CONTROLLER ) ) ) : NULL;
}

static hm_wmp_page* _CurrentController( hm_uiroot* pHMUIRoot ) {
	hm_wcmp_program* pProgram = pHMUIRoot ? hm_wcmp_program::find( pHMUIRoot ) : NULL;
	return pProgram ? _PageController( pHMUIRoot, pProgram->currentIndex() ) : NULL;
}

HMLIB_API bool hm_page_set_data( hm_uiroot* pHMUIRoot, const TCHAR* szJson ) {
	if ( !pHMUIRoot || !szJson )
		return false;
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder( pHMUIRoot );
	if ( !pDecoder || !pDecoder->m_pDoc )
		return false;
	if ( !pDecoder->m_pDoc->setData( szJson, NULL ) )
		return false;
	// only the data changed: the render itself runs from a posted message,
	// never inside a mouse message ( a handler may call this synchronously )
	hm_wmp_page* pPage = _CurrentController( pHMUIRoot );
	if ( pPage )
		pPage->requestRender();
	return true;
}

//////////////////////////////////////////////////////////////////////////
// page skins, section 10 ( doc/WCMP.md ): the program's pages. a page that was
// not built yet goes through the first-load chain in the next free slot of the
// number space, hidden until it is in front; the page in front goes behind it
struct _PageIdScan {
	unsigned int m_uPageIndex;
	std::vector< unsigned int > m_ids;
};

static void __cdecl _OnPageKeelObjOfPage( hm_keel_obj* pKeelObj, void* pParam ) {
	_PageIdScan* pScan = ( _PageIdScan* )pParam;
	if ( hm_wcmp_page_owns_id( pScan->m_uPageIndex, pKeelObj->getId() ) )
		pScan->m_ids.push_back( pKeelObj->getId() );
}

// a page whose first load failed halfway: the engine objects built so far go
static void _ReleasePage( hm_uiroot* pHMUIRoot, unsigned int uPageIndex ) {
	_PageIdScan scan;
	scan.m_uPageIndex = uPageIndex;
	pHMUIRoot->m_pKeelObjFactory->enumObjs( _OnPageKeelObjOfPage, &scan );
	for ( size_t i = 0; i < scan.m_ids.size(); ++i ) {
		pHMUIRoot->m_pKeelObjFactory->destroyObj( scan.m_ids[ i ] );
		pHMUIRoot->m_pWMPFactory->destroyObj( hm_wcmp_surface_id( scan.m_ids[ i ] ) );
	}
	for ( int k = 0; k < 3; ++k )
		pHMUIRoot->m_pWMPFactory->destroyObj( hm_wcmp_page_wmp_id( uPageIndex, k ) );
}

static hm_keel_obj* _PageRoot( hm_uiroot* pHMUIRoot, hm_wcmp_program::Page* pPage ) {
	return ( pPage && pPage->m_pDecoder && pPage->m_pDecoder->m_pDoc )
	       ? pHMUIRoot->m_pKeelObjFactory->getObj( pPage->m_pDecoder->m_pDoc->rootId() ) : NULL;
}

HMLIB_API bool hm_page_show( hm_uiroot* pHMUIRoot, const TCHAR* szPagePath ) {
	if ( !pHMUIRoot || !szPagePath )
		return false;
	hm_wcmp_program& program = hm_wcmp_program::of( pHMUIRoot );
	const hm_wxss_string strPath = hm_wcmp_program::normalize( szPagePath );
	hm_wcmp_program::Page* pPage = program.find( strPath );
	if ( !pPage ) {
		unsigned int uIndex = 0;
		if ( !program.add( strPath, uIndex ) )
			return false;   // alive already, or the program is full
		hm_manifest_wcmp page( program.pageFile( strPath ).c_str(), uIndex );
		hm_manifest_loader loaders( NULL );
		if ( !loaders.load( &page, pHMUIRoot ) ) {
			_ReleasePage( pHMUIRoot, uIndex );
			program.removeLast();
			return false;   // no such page file, or its objects could not be built
		}
		pPage = program.at( uIndex );
	}
	hm_keel_obj* pRoot = _PageRoot( pHMUIRoot, pPage );
	if ( !pRoot )
		return false;
	const unsigned int uIndex = pPage->m_uIndex;
	if ( uIndex != program.currentIndex() ) {
		// the page in front goes behind: nothing of it is in flight any more
		hm_wcmp_program::Page* pOld = program.current();
		hm_wmp_page* pOldCtl = pOld ? _PageController( pHMUIRoot, pOld->m_uIndex ) : NULL;
		if ( pOldCtl )
			pOldCtl->deactivate();
		hm_keel_obj* pOldRoot = _PageRoot( pHMUIRoot, pOld );
		if ( pOldRoot )
			pOldRoot->setVisible( FALSE );
		program.setCurrent( uIndex );
		pRoot->setVisible( TRUE );
	}
	// laid out and painted now: a page that slept through a resize has stale
	// units, and one just built has never been laid out for this window
	hm_wcmp_sync_viewport( pHMUIRoot );
	hm_wcmp_render_at( pHMUIRoot, uIndex );
	hm_wmp_page* pCtl = _PageController( pHMUIRoot, uIndex );
	if ( pCtl )
		pCtl->clearRenderPending();   // a request it posted while behind is answered
	return true;
}

HMLIB_API bool hm_page_set_data_at( hm_uiroot* pHMUIRoot, const TCHAR* szPagePath, const TCHAR* szJson ) {
	if ( !pHMUIRoot || !szPagePath || !szJson )
		return false;
	hm_wcmp_program* pProgram = hm_wcmp_program::find( pHMUIRoot );
	hm_wcmp_program::Page* pPage = pProgram ? pProgram->find( hm_wcmp_program::normalize( szPagePath ) ) : NULL;
	if ( !pPage || !pPage->m_pDecoder || !pPage->m_pDecoder->m_pDoc )
		return false;
	if ( !pPage->m_pDecoder->m_pDoc->setData( szJson, NULL ) )
		return false;
	// in front: the posted render; behind: the request waits for hm_page_show
	hm_wmp_page* pCtl = _PageController( pHMUIRoot, pPage->m_uIndex );
	if ( pCtl )
		pCtl->requestRender();
	return true;
}

HMLIB_API bool hm_page_input_text( hm_uiroot* pHMUIRoot, const TCHAR* szValue ) {
	hm_wmp_page* pPage = _CurrentController( pHMUIRoot );
	return pPage ? pPage->inputText( szValue, false ) : false;
}

HMLIB_API bool hm_page_input_confirm( hm_uiroot* pHMUIRoot, const TCHAR* szValue ) {
	hm_wmp_page* pPage = _CurrentController( pHMUIRoot );
	return pPage ? pPage->inputText( szValue, true ) : false;
}

//////////////////////////////////////////////////////////////////////////
// page skins, step 4 ( doc/WCMP.md ): the device. only the profile changes,
// the render runs from the posted message like hm_page_set_data's
HMLIB_API bool hm_page_set_device( hm_uiroot* pHMUIRoot, const TCHAR* szJson ) {
	if ( !pHMUIRoot )
		return false;
	hm_wcmp_program* pProgram = hm_wcmp_program::find( pHMUIRoot );
	if ( !pProgram || pProgram->pageCount() == 0 )
		return false;
	bool bOk = true;   // the device is the program's: every alive page takes it
	for ( size_t i = 0; i < pProgram->pageCount(); ++i ) {
		hm_wcmp_program::Page* pPage = pProgram->at( (unsigned int)i );
		if ( !pPage || !pPage->m_pDecoder || !pPage->m_pDecoder->m_pDoc )
			continue;
		if ( !pPage->m_pDecoder->m_pDoc->setDevice( szJson, NULL ) )
			bOk = false;
		hm_wmp_page* pCtl = _PageController( pHMUIRoot, pPage->m_uIndex );
		if ( pCtl )
			pCtl->requestRender();
	}
	return bOk;
}

// page skins, roadmap step 5 ( doc/WCMP.md 9.5 ): a <wxs> helper the markup
// calls as "module.fn( .. )" - the program's table, every page alive re-renders
HMLIB_API bool hm_page_set_formatter( hm_uiroot* pHMUIRoot, const TCHAR* szName, hm_page_formatter_fn fn, void* pUser ) {
	if ( !pHMUIRoot || !szName || !*szName )
		return false;
	hm_wcmp_program* pProgram = hm_wcmp_program::find( pHMUIRoot );
	if ( !pProgram )
		return false;
	if ( !fn )
		pProgram->formatters().erase( szName );
	else
		pProgram->formatters()[ szName ] = hm_page_formatter( fn, pUser );
	for ( size_t i = 0; i < pProgram->pageCount(); ++i ) {
		hm_wcmp_program::Page* pPage = pProgram->at( (unsigned int)i );
		if ( !pPage || !pPage->m_pDecoder || !pPage->m_pDecoder->m_pDoc )
			continue;
		hm_wmp_page* pCtl = _PageController( pHMUIRoot, pPage->m_uIndex );
		if ( pCtl )
			pCtl->requestRender();
	}
	return true;
}

// page skins, step 4-3 ( doc/WCMP.md 8.7 ): the custom tab bar's data, what
// getTabBar().setData takes. only the data changes, the render runs from the
// posted message like hm_page_set_data's ( at once while no window is connected )
HMLIB_API bool hm_page_set_tab_bar_data( hm_uiroot* pHMUIRoot, const TCHAR* szJson ) {
	if ( !pHMUIRoot )
		return false;
	hm_layoutdecoder_css* pDecoder = hm_wcmp_page_decoder( pHMUIRoot );
	if ( !pDecoder || !pDecoder->m_pDoc )
		return false;
	if ( !pDecoder->m_pDoc->setTabBarData( szJson, NULL ) )
		return false;
	hm_wmp_page* pPage = _CurrentController( pHMUIRoot );
	if ( pPage )
		pPage->requestRender();
	return true;
}

//////////////////////////////////////////////////////////////////////////
// agent/debug aid: keelobj tree JSON dump ( see hmskin.h ). hand-rolled
// JSON - the payload is numbers/bools only, no escaping is needed.
struct hm_dump_ctx {
	HWND hWnd;
	std::basic_string< TCHAR > strJson;
	unsigned int nCount;
};

static void __cdecl hm_dump_one( hm_keel_obj* pKeelObj, void* pParam ) {
	hm_dump_ctx* p = ( hm_dump_ctx* )pParam;
	hm_keel_obj* pParent = pKeelObj->getParent();
	hm_layout_obj* pLayout = pKeelObj->getLayoutObj();
	RECT rc;
	BOOL bMapped = FALSE;
	if ( pLayout && pLayout->hasCoordinateSystem() )
		bMapped = pLayout->mapPosition( p->hWnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rc );
	if ( p->nCount )
		p->strJson += _T(",\n");
	TCHAR szNode[ 256 ];
	if ( bMapped ) {
		_stprintf_s( szNode, 256,
			_T("    { \"id\": %u, \"parentId\": %d, \"visible\": %s, \"rect\": { \"l\": %ld, \"t\": %ld, \"r\": %ld, \"b\": %ld } }"),
			pKeelObj->getId(),
			pParent ? (int)pParent->getId() : -1,
			pKeelObj->isVisible() ? _T("true") : _T("false"),
			rc.left, rc.top, rc.right, rc.bottom );
	} else {
		RECT rcEmpty = { 0, 0, 0, 0 };
		const RECT& rcRaw = pLayout ? pLayout->m_rect : rcEmpty;
		_stprintf_s( szNode, 256,
			_T("    { \"id\": %u, \"parentId\": %d, \"visible\": %s, \"rect\": null, \"rectRaw\": { \"l\": %ld, \"t\": %ld, \"r\": %ld, \"b\": %ld } }"),
			pKeelObj->getId(),
			pParent ? (int)pParent->getId() : -1,
			pKeelObj->isVisible() ? _T("true") : _T("false"),
			rcRaw.left, rcRaw.top, rcRaw.right, rcRaw.bottom );
	}
	p->strJson += szNode;
	p->nCount++;
}

HMLIB_API unsigned int hm_keelobj_dump_tree( hm_uiroot* pHMUIRoot, HWND hWndMain, const TCHAR* szJsonPath ) {
	if ( !pHMUIRoot || !pHMUIRoot->m_pKeelObjFactory || !szJsonPath || !szJsonPath[ 0 ] || !hWndMain )
		return 0;
	hm_dump_ctx ctx;
	ctx.hWnd = hWndMain;
	ctx.nCount = 0;
	TCHAR szHead[ 64 ];
	_stprintf_s( szHead, 64, _T("{\n  \"hwnd\": %lu,\n  \"hmskin_tree\": [\n"), (unsigned long)(ULONG_PTR)hWndMain );
	ctx.strJson = szHead;
	pHMUIRoot->m_pKeelObjFactory->enumObjs( hm_dump_one, &ctx );
	ctx.strJson += _T("\n  ]\n}\n");
	FILE* fp = _tfopen( szJsonPath, _T("w") );
	if ( !fp )
		return 0;
	_fputts( ctx.strJson.c_str(), fp );
	fclose( fp );
	return ctx.nCount;
}
//////////////////////////////////////////////////////////////////////////
// startup flash elimination ( see hmskin.h ): every tree root that maps
// against hWnd is drawn once, fully ( no dirty cull ), into a throwaway
// memory DC - the cold-path costs burn offscreen.
struct hm_warm_ctx {
	HWND hWnd;
	HDC hDCMem;
};

static void __cdecl hm_warm_one( hm_keel_obj* pKeelObj, void* pParam ) {
	hm_warm_ctx* p = ( hm_warm_ctx* )pParam;
	hm_layout_obj* pLayout = pKeelObj->getLayoutObj();
	RECT rc;
	if ( pKeelObj->getParent() || !pLayout || !pLayout->hasCoordinateSystem() )
		return;
	if ( !pLayout->mapPosition( p->hWnd, coordinate_system_hwnd::CSH_CLIENT_TYPE, rc ) )
		return;
	if ( rc.left >= rc.right || rc.top >= rc.bottom )
		return;
	pKeelObj->doDrawAll( p->hDCMem, p->hWnd );
}

HMLIB_API bool hm_lib_warm_render( hm_uiroot* pHMUIRoot, HWND hWnd ) {
	if ( !pHMUIRoot || !pHMUIRoot->m_pKeelObjFactory || !hWnd )
		return false;
	RECT rcWnd;
	::GetWindowRect( hWnd, &rcWnd );
	int cx = rcWnd.right - rcWnd.left, cy = rcWnd.bottom - rcWnd.top;
	if ( cx <= 0 || cy <= 0 )
		return false;
	HDC hDCWnd = ::GetDC( hWnd );
	HDC hDCMem = ::CreateCompatibleDC( hDCWnd );
	HBITMAP hBmp = ::CreateCompatibleBitmap( hDCWnd, cx, cy );
	HGDIOBJ hBmpOld = ::SelectObject( hDCMem, hBmp );
	hm_warm_ctx ctx;
	ctx.hWnd = hWnd;
	ctx.hDCMem = hDCMem;
	pHMUIRoot->m_pKeelObjFactory->enumObjs( hm_warm_one, &ctx );
	::SelectObject( hDCMem, hBmpOld );
	::DeleteObject( hBmp );
	::DeleteDC( hDCMem );
	::ReleaseDC( hWnd, hDCWnd );
	return true;
}
//////////////////////////////////////////////////////////////////////////
struct hm_settool_ctx {
	hm_ps_drawtool_i* pTool;
};

static void __cdecl hm_settool_one( hm_wndmsgprocessor_i* pWMP, void* pParam ) {
	hm_wmp_display* pDisp = dynamic_cast< hm_wmp_display* >( pWMP );
	if ( pDisp )
		pDisp->setDrawTool( static_cast< hm_settool_ctx* >( pParam )->pTool );
}

// swap the draw tool of every display WMP ( see hmskin.h )
HMLIB_API bool hm_set_drawtool_all( hm_uiroot* pHMUIRoot, int eTool ) {
	if ( !pHMUIRoot || !pHMUIRoot->m_pWMPFactory )
		return false;
	hm_ps_drawtool_i* pTool = NULL;
	switch ( eTool ) {
	case HM_DRAWTOL_D2D:
		pTool = hm_ps_drawtool_d2d::getInstance();
		break;
	case HM_DRAWTOL_GDIPLUS:
		pTool = hm_ps_drawtool_gdiplus::getInstance();
		break;
	case HM_DRAWTOL_GDI:
		pTool = hm_ps_drawtool_gdi::getInstance();
		break;
	default:
		return false;
	}
	hm_settool_ctx ctx;
	ctx.pTool = pTool;
	pHMUIRoot->m_pWMPFactory->enumObjs( hm_settool_one, &ctx );
	return true;
}
//////////////////////////////////////////////////////////////////////////
// host text API ( see hmskin.h ): locate the WMP by manifest ids, then the
// text uires - first-in-declaration-order, or exact ( district, index )
static hm_rs_uires_text* _find_wmp_text_first( hm_wmp_display* pWMPDisplay ) {
	hm_wmp_display::district_id_container_type containerIds;
	hm_wmp_display::district_id_container_type::iterator itId, iendId;

	pWMPDisplay->getAllDistrictId( containerIds );
	iendId = containerIds.end();
	for ( itId = containerIds.begin(); itId != iendId; ++itId ) {
		hm_districtobj* pDistrict = NULL;
		if ( !pWMPDisplay->getDistrictObj( *itId, &pDistrict ) || !pDistrict )
			continue;
		for ( unsigned int i = 0; i < pDistrict->getShowObjCount(); ++i ) {
			hm_rs_uires_text* pText =
			    dynamic_cast< hm_rs_uires_text* >( pDistrict->getShowObj( i )->m_pUIRes );
			if ( pText )
				return pText;
		}
	}
	return NULL;
}

// MsgOutEditor front door ( see hmskin.h ): id-addressed forwarding.
static hm_wmp_msgout* _get_wmp_msgout( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId ) {
	hm_keel_obj* pKeelObj = NULL;
	if ( !hm_get_keelobj( pHMUIRoot, uKeelObjId, &pKeelObj ) || !pKeelObj )
		return NULL;
	return dynamic_cast< hm_wmp_msgout* >( pKeelObj->getWMP( uWMPId ) );
}

HMLIB_API bool hm_msgout_append_text( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int eSender, const TCHAR* szText ) {
	if ( !pHMUIRoot || !szText )
		return false;
	hm_wmp_msgout* pWMPMsgOut = _get_wmp_msgout( pHMUIRoot, uKeelObjId, uWMPId );
	if ( !pWMPMsgOut )
		return false;
	return pWMPMsgOut->appendText( eSender, szText );
}

HMLIB_API bool hm_msgout_append_item( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, hm_msgout_item_i* pItem, int eSender ) {
	if ( !pHMUIRoot || !pItem )
		return false;
	hm_wmp_msgout* pWMPMsgOut = _get_wmp_msgout( pHMUIRoot, uKeelObjId, uWMPId );
	if ( !pWMPMsgOut )
		return false;
	return pWMPMsgOut->appendItem( pItem, eSender );
}

HMLIB_API bool hm_msgout_append_image( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int eSender, const TCHAR* szImagePath, HBITMAP hBmp ) {
	if ( !pHMUIRoot )
		return false;
	hm_wmp_msgout* pWMPMsgOut = _get_wmp_msgout( pHMUIRoot, uKeelObjId, uWMPId );
	if ( !pWMPMsgOut )
		return false;
	return pWMPMsgOut->appendImage( eSender, szImagePath, hBmp );
}

HMLIB_API bool hm_msgout_get_scroll_top( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int* pnTop ) {
	if ( !pHMUIRoot || !pnTop )
		return false;
	hm_wmp_msgout* pWMPMsgOut = _get_wmp_msgout( pHMUIRoot, uKeelObjId, uWMPId );
	if ( !pWMPMsgOut )
		return false;
	*pnTop = pWMPMsgOut->getScrollTop();
	return true;
}

HMLIB_API bool hm_msgout_set_scroll_top( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, int nTop ) {
	if ( !pHMUIRoot )
		return false;
	hm_wmp_msgout* pWMPMsgOut = _get_wmp_msgout( pHMUIRoot, uKeelObjId, uWMPId );
	if ( !pWMPMsgOut )
		return false;
	return pWMPMsgOut->setScrollTop( nTop );
}

HMLIB_API bool hm_msgout_clear( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId ) {
	if ( !pHMUIRoot )
		return false;
	hm_wmp_msgout* pWMPMsgOut = _get_wmp_msgout( pHMUIRoot, uKeelObjId, uWMPId );
	if ( !pWMPMsgOut )
		return false;
	pWMPMsgOut->clear();
	return true;
}

HMLIB_API bool hm_wmp_set_text( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId, const TCHAR* szText ) {
	if ( !pHMUIRoot || !szText )
		return false;
	hm_keel_obj* pKeelObj = NULL;
	if ( !hm_get_keelobj( pHMUIRoot, uKeelObjId, &pKeelObj ) || !pKeelObj )
		return false;
	hm_wmp_display* pWMPDisplay = dynamic_cast< hm_wmp_display* >( pKeelObj->getWMP( uWMPId ) );
	if ( !pWMPDisplay )
		return false;
	hm_rs_uires_text* pText = _find_wmp_text_first( pWMPDisplay );
	if ( !pText )
		return false;
	pText->setText( szText );   // broadcast invalidates the pixel cache
	return true;
}

HMLIB_API bool hm_wmp_set_text_at( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId,
                                   int nDistrictId, unsigned int uShowObjIndex, const TCHAR* szText ) {
	if ( !pHMUIRoot || !szText )
		return false;
	hm_keel_obj* pKeelObj = NULL;
	if ( !hm_get_keelobj( pHMUIRoot, uKeelObjId, &pKeelObj ) || !pKeelObj )
		return false;
	hm_wmp_display* pWMPDisplay = dynamic_cast< hm_wmp_display* >( pKeelObj->getWMP( uWMPId ) );
	if ( !pWMPDisplay )
		return false;
	hm_districtobj* pDistrict = NULL;
	if ( !pWMPDisplay->getDistrictObj( nDistrictId, &pDistrict ) || !pDistrict )
		return false;
	if ( uShowObjIndex >= pDistrict->getShowObjCount() )
		return false;
	hm_rs_uires_text* pText =
	    dynamic_cast< hm_rs_uires_text* >( pDistrict->getShowObj( uShowObjIndex )->m_pUIRes );
	if ( !pText )
		return false;
	pText->setText( szText );
	return true;
}

// read back the first text uires ( see hmskin.h for the two-call contract )
HMLIB_API unsigned int hm_wmp_get_text( hm_uiroot* pHMUIRoot, unsigned int uKeelObjId, unsigned int uWMPId,
                                        LPTSTR lpszBuf, int nMaxTextCount ) {
	hm_keel_obj* pKeelObj = NULL;
	if ( !pHMUIRoot || !hm_get_keelobj( pHMUIRoot, uKeelObjId, &pKeelObj ) || !pKeelObj )
		return 0;
	hm_wmp_display* pWMPDisplay = dynamic_cast< hm_wmp_display* >( pKeelObj->getWMP( uWMPId ) );
	if ( !pWMPDisplay )
		return 0;
	hm_rs_uires_text* pText = _find_wmp_text_first( pWMPDisplay );
	if ( !pText )
		return 0;
	const hm_uires_text_data* pTextData = pText->getData();
	if ( !pTextData )
		return 0;
	unsigned int uLenText = (unsigned int)pTextData->m_tstrData.length();
	if ( !lpszBuf )
		return uLenText + 1;   // chars the caller needs to allocate
	if ( nMaxTextCount == 0 )
		return 0;
	unsigned int uLenCopy = ( unsigned int )min( ( unsigned int )( nMaxTextCount - 1 ), uLenText );
	_tcsncpy_s( lpszBuf, nMaxTextCount, pTextData->m_tstrData.c_str(), uLenCopy );
	return uLenCopy;
}
