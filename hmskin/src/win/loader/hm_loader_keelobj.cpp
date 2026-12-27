#include "stdafx.h"
#include "win\loader\hm_loader_keelobj.h"
#include "win\loader\hm_manifest_wcmp.h"
#include "win\loader\hm_wcmp_ids.h"
#include "win\loader\hm_wcmp_program.h"
#include "win\wcmp\hm_wcmp_doc.h"
#include "win\loader\hm_wcmp_runtime.h"
#include "win\wmp\hm_wmp_display.h"
#include <map>
#include "win\frame\hm_keel_obj.h"
#include "win\frame\hm_layout_decoders.h"
#include "win\frame\hm_uiroot.h"
#include "win\hook_system\hm_hs_wnd_msg_dispatch.h"
#include "win\wmp\hm_wndmsgprocessor_i.h"
#include "common\FuncPack.h"
#include <algorithm>
#include <assert.h>


// DPI: scale from the session owner ( uiroot ), see hmskin.h.
static int _ScalePx( hm_uiroot* pHMUIRoot, int nValue96 ) {
	return (int)( nValue96 * pHMUIRoot->m_cfg.m_dblLayoutScale + 0.5 );
}


hm_loader_keelobj::hm_loader_keelobj() {

}

hm_loader_keelobj::~hm_loader_keelobj() {

}

bool hm_loader_keelobj::load( hm_manifest_json* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData ) return false;
	Json::Value& rootVal = pManifestData->getRootVal();
	Json::Value aryKeelObjVal;
	Json::Value keelobjVal;
	Json::Value valLayOutObj;
	Json::Value aryWMPVal;
	Json::Value valWMP;
	Json::Value aryRegEvts;
	Json::Value valRegEvt;
	Json::Value valTmp;
	unsigned int uIndex, uCount;
	unsigned int uIndexWMP, uCountWMP;
	unsigned int uIndexRegEvt, uCountRegEvt;
	unsigned int uRegEvtId;
	hm_keel_obj_factory::obj_id_type objId;
	std::string strWndMsgSourceType;
	hm_keel_obj* pNewKeelObj = NULL;
	std::string strLayOutDecoder;
	hm_layoutdecoder_i* pLayOutDecoder = NULL;
	//hm_keel_obj_factory::obj_id_type idKeelObjRef;
	//hm_keel_obj* pKeelObjRef = NULL;
	hm_keel_obj* pKeelObjParent = NULL;
	hm_layout_obj* pLayOutRef = NULL;
	hm_layout_obj* pLayOutObj = NULL;
	coordinate_system_hwnd* pCoordSys = NULL;
	hm_wmp_factory::obj_id_type idWMP;
	hm_wndmsgprocessor_i* pWMP = NULL;
	hm_wndmsg_publisher* pWndMsgPublisher = NULL;

	aryKeelObjVal = rootVal["KeelObj"];
	if ( !aryKeelObjVal.isArray() )
		return false;
	
	uCount = aryKeelObjVal.size();
	for ( uIndex = 0; uIndex < uCount; uIndex++ ) {
		keelobjVal = aryKeelObjVal[ uIndex ];
		if ( !keelobjVal.isObject() )
			return false;
		
		// id
		valTmp = keelobjVal["idKeelObj"];
		if ( !valTmp.isInt() )
			return false;
		objId = valTmp.asInt();
		// a doubled id would make the factory throw ( nothing catches it ):
		// fail the load with a breadcrumb instead of crashing the host
		if ( pHMUIRoot->m_pKeelObjFactory->getObj( objId ) )
			HM_LOADER_FAIL( false );
		pNewKeelObj = pHMUIRoot->m_pKeelObjFactory->createObj< hm_keel_obj >( objId );	
		pNewKeelObj->_setId( objId );

		// switchWndMsgSource
		valTmp = keelobjVal["WndMsgSource"];
		if ( !valTmp.isObject() )
			return false;
		pWndMsgPublisher = NULL;
		if ( !_GetWndMsgSource( pHMUIRoot, valTmp, &pWndMsgPublisher ) ) {
			assert( FALSE );
			return false;
		}
		if ( !pWndMsgPublisher ) {
			assert( FALSE );
			return false;
		}
		pNewKeelObj->switchWndMsgSource( pWndMsgPublisher );
		
		// parent.
		valTmp = keelobjVal["ParentKeelObjId"];
		if ( valTmp.isInt() ) {
			pKeelObjParent = pHMUIRoot->m_pKeelObjFactory->getObj( valTmp.asInt() );
			if ( pKeelObjParent ) {
				pNewKeelObj->setParent( pKeelObjParent );
			}
		}

		// clip children ( optional, scroll-viewport semantics: this subtree
		// never draws outside my rect - draw-time property, no side effects ).
		valTmp = keelobjVal["ClipChildren"];
		if ( valTmp.isBool() && valTmp.asBool() ) {
			pNewKeelObj->setClipChildren( TRUE );
		}

		// LayOutObj Coordinate System
		valLayOutObj = keelobjVal["LayoutObj"];
		if ( valLayOutObj.isNull() )
			return false;
		if ( !_CreateLayoutObj( pHMUIRoot, valLayOutObj, &pLayOutObj ) ) {
			assert( FALSE );
			return false;
		}
		pNewKeelObj->setLayoutObj( pLayOutObj );
		
		//  window message processor
		aryWMPVal = keelobjVal["WMP"];
		if ( !aryWMPVal.isArray() )
			continue;
		uCountWMP = aryWMPVal.size();
		for ( uIndexWMP = 0; uIndexWMP<uCountWMP; ++uIndexWMP ) {
			valWMP = aryWMPVal[ uIndexWMP ];
			if ( !valWMP.isObject() )
				break;
			valTmp = valWMP["id"];
			if ( !valTmp.isInt() )
				break;
			idWMP = valTmp.asInt();
			pWMP = pHMUIRoot->m_pWMPFactory->getObj( idWMP );
			if ( !pWMP ) {
				assert( FALSE );
				break;
			}
			pNewKeelObj->pushbackWMP( pWMP );
			//
			aryRegEvts = valWMP["RegEvts"];
			if ( !aryRegEvts.isArray() )
				break;
			uCountRegEvt = aryRegEvts.size();
			for ( uIndexRegEvt = 0; uIndexRegEvt<uCountRegEvt; ++uIndexRegEvt ) {
				valRegEvt = aryRegEvts[ uIndexRegEvt ];
				if ( !valRegEvt.isInt() )
					break;
				uRegEvtId = valRegEvt.asInt();
				//
				pNewKeelObj->Register( pWMP, uRegEvtId );
			}
		}
	}

	return true;
}

// bRequired: a missing required WMP is a load failure breadcrumb; the
// surface of a bare container is simply absent
static void _AttachWMP( hm_uiroot* pHMUIRoot, hm_keel_obj* pKeelObj, unsigned int uWMPId, bool bRequired ) {
	hm_wndmsgprocessor_i* pWMP = pHMUIRoot->m_pWMPFactory->getObj( uWMPId );
	if ( !pWMP ) {
		if ( bRequired )
			HM_LOADER_SKIP();
		return;
	}
	pKeelObj->pushbackWMP( pWMP );
	if ( dynamic_cast< hm_wmp_display* >( pWMP ) )
		pKeelObj->Register( pWMP, HM_EVENT_DRAWSELF );   // = RegEvts [ 6 ]
}

// the engine objects of an element that left the tree: the keelobj first,
// it still refers to its surface
static void _ReleasePageNode( hm_uiroot* pHMUIRoot, unsigned int uNodeId ) {
	pHMUIRoot->m_pKeelObjFactory->destroyObj( uNodeId );
	pHMUIRoot->m_pWMPFactory->destroyObj( hm_wcmp_surface_id( uNodeId ) );
}

// a keelobj of the page whose element is gone ( nothing hands its number
// over: a whole subtree replaced behind the document's back )
struct _OrphanScan {
	hm_wcmp_doc* m_pDoc;
	std::vector< unsigned int > m_ids;
};

static void __cdecl _OnPageKeelObjScan( hm_keel_obj* pKeelObj, void* pParam ) {
	_OrphanScan* pScan = ( _OrphanScan* )pParam;
	unsigned int uId = pKeelObj->getId();
	if ( pScan->m_pDoc->isNodeId( uId ) && !pScan->m_pDoc->findNode( uId ) )
		pScan->m_ids.push_back( uId );
}

// one element's layout obj: on the page's coordinate system, no decoder of
// its own ( the page root's css decoder lays the whole tree out ) - the node
// keeps the way back to it ( hm_css_node::m_pUser )
BOOL hm_loader_keelobj::_CreateLayoutObj( hm_uiroot* pHMUIRoot, hm_css_node* pNode, hm_layout_obj** ppLayoutObj ) {
	if ( !pHMUIRoot || !pNode || !ppLayoutObj )
		return FALSE;
	coordinate_system_hwnd* pCoordSys = pHMUIRoot->m_pCoordSysFactory->getObj( HM_WCMP_CSID );
	if ( !pCoordSys ) {
		assert( FALSE );
		return FALSE;
	}
	hm_layout_obj* pLayoutObjNew = new hm_layout_obj();
	pLayoutObjNew->setCoordinateSystem( pCoordSys );
	pNode->m_pUser = pLayoutObjNew;
	*ppLayoutObj = pLayoutObjNew;
	return TRUE;
}

// the page root's decoder: ONE css decoder lays the whole tree out. it owns
// the document from here - the manifest dies as soon as the load returned
// the page root's decoder: ONE css decoder per page lays its whole tree out.
// it owns the document from here - the manifest dies as soon as the load
// returned - and the program knows it as the page's ( doc/WCMP.md section 10 )
BOOL hm_loader_keelobj::_CreateLayoutDecoderCSS( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot, hm_layout_obj* pLayoutOutObj,
                                                 hm_layoutdecoder_i** ppLayoutDecoder ) {
	if ( !pManifestData || !pLayoutOutObj || !ppLayoutDecoder )
		return FALSE;
	hm_layoutdecoder_css* pLayoutDecoderNew = new hm_layoutdecoder_css( pLayoutOutObj );
	CFuncPack fpkDelLayoutDecoder( gfnDelAnyObj< hm_layoutdecoder_i >, pLayoutDecoderNew );
	pLayoutDecoderNew->m_pDoc = pManifestData->detachDocument();
	pLayoutDecoderNew->m_pMetrics = new hm_css_metrics_dwrite();
	if ( !pLayoutDecoderNew->m_pDoc ) {
		assert( FALSE );
		return FALSE;
	}
	if ( pHMUIRoot ) {
		hm_wcmp_program::Page* pPage = hm_wcmp_program::of( pHMUIRoot ).at( pLayoutDecoderNew->m_pDoc->pageIndex() );
		if ( pPage )
			pPage->m_pDecoder = pLayoutDecoderNew;
	}
	//
	fpkDelLayoutDecoder.Cancel();
	*ppLayoutDecoder = pLayoutDecoderNew;
	return TRUE;
}

// one page element's keelobj: on the page's message sink, parented to the box
// above. FALSE = the number is taken ( a doubled id would make the factory
// throw, uncaught ) or the page has no coordinate system yet
BOOL hm_loader_keelobj::_CreatePageKeelObj( hm_uiroot* pHMUIRoot, hm_css_node* pNode, hm_keel_obj* pParentKeelObj, hm_keel_obj** ppKeelObj ) {
	if ( !pHMUIRoot || !pNode || !pNode->m_uId || !ppKeelObj )
		return FALSE;
	if ( pHMUIRoot->m_pKeelObjFactory->getObj( pNode->m_uId ) ) {
		assert( FALSE );
		return FALSE;
	}
	hm_keel_obj* pNewKeelObj = pHMUIRoot->m_pKeelObjFactory->createObj< hm_keel_obj >( pNode->m_uId );
	pNewKeelObj->_setId( pNode->m_uId );
	pNewKeelObj->switchWndMsgSource( pHMUIRoot->m_pMsgSinkFactory->getObj( HM_WCMP_MSGSINKID ) );
	if ( pParentKeelObj )
		pNewKeelObj->setParent( pParentKeelObj );
	hm_layout_obj* pLayOutObj = NULL;
	if ( !_CreateLayoutObj( pHMUIRoot, pNode, &pLayOutObj ) ) {
		assert( FALSE );
		return FALSE;
	}
	pNewKeelObj->setLayoutObj( pLayOutObj );
	*ppKeelObj = pNewKeelObj;
	return TRUE;
}

// the keelobj a page element's hangs under: that of the nearest box above it
// in the document - except a fixed element's: it lies against the viewport,
// so it is its page's root ( off any scroll-view's clip ). a page root has
// nobody above it: the pages are the roots of the tree, the one in front
// visible ( doc/WCMP.md section 10 ). the order among the children is css
// paint order - _StackKeelObjs below
static hm_keel_obj* _WantedKeelObjParent( hm_uiroot* pHMUIRoot, hm_css_node* pNode, hm_wcmp_doc* pDoc ) {
	if ( pNode == pDoc->getRoot() )
		return NULL;
	if ( pNode->m_style.m_ePosition == HM_CSS_POSITION_FIXED )
		return pHMUIRoot->m_pKeelObjFactory->getObj( pDoc->rootId() );
	for ( hm_css_node* pUp = pNode->m_pParent; pUp; pUp = pUp->m_pParent ) {
		if ( pUp->m_uId )
			return pHMUIRoot->m_pKeelObjFactory->getObj( pUp->m_uId );
	}
	return NULL;
}

// a page skin: one keelobj per element, parents first ( the document's
// pre-order ), so the parent of the next one always exists; a <block> and a
// loop template carry no number - no box, their children hang on the nearest
// box above. the same load() runs again after every re-render: the engine
// objects follow the tree - released for the elements that left it, built
// for those that joined, shown or hidden as the page is bound now
bool hm_loader_keelobj::load( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot ) {
	if ( !pManifestData || !pHMUIRoot ) return false;
	hm_wcmp_doc* pDoc = pManifestData->getDocument();
	if ( !pDoc ) return false;
	// gone first: elements that left the tree take their engine objects with them
	std::vector< unsigned int > idsGone;
	pDoc->takeGoneIds( idsGone );
	for ( size_t i = 0; i < idsGone.size(); ++i )
		_ReleasePageNode( pHMUIRoot, idsGone[ i ] );
	for ( size_t i = 0; i < pDoc->getNodeCount(); ++i ) {
		hm_css_node* pNode = pDoc->getNode( i );
		if ( !pNode->m_uId )
			continue;
		hm_keel_obj* pNewKeelObj = pHMUIRoot->m_pKeelObjFactory->getObj( pNode->m_uId );
		hm_keel_obj* pParentKeelObj = _WantedKeelObjParent( pHMUIRoot, pNode, pDoc );
		if ( !pNewKeelObj ) {
			if ( !_CreatePageKeelObj( pHMUIRoot, pNode, pParentKeelObj, &pNewKeelObj ) )
				HM_LOADER_FAIL( false );
			// its surface WMP: the wmp loader's, it runs before this one
			hm_wcmp_attach_surface( pHMUIRoot, pNewKeelObj, pNode->m_uId );
		} else if ( pParentKeelObj != pNewKeelObj->getParent() ) {
			pNewKeelObj->setParent( pParentKeelObj );   // the data turned it fixed, or back
		}
		if ( pNode == pDoc->getRoot() ) {
			// a page root shows what the program says: the page in front, or one behind it
			// ( css visibility is its elements' matter )
			hm_wcmp_program* pProgram = hm_wcmp_program::find( pHMUIRoot );
			pNewKeelObj->setVisible( ( !pProgram || pProgram->currentIndex() == pDoc->pageIndex() ) ? TRUE : FALSE );
		} else {
			pNewKeelObj->setVisible( ( hm_wcmp_node_shown( pNode ) && !pNode->m_bNoPaint ) ? TRUE : FALSE );   // css opacity 0 / visibility hidden: not painted, the layout kept
		}
		// a scroll-view is a viewport ( scroll-y may be bound ); so is any box
		// that hides its overflow - and then its children stop at its corners too
		const bool bClip = pNode->m_bScrollY || pNode->m_style.m_eOverflowX == HM_CSS_OVERFLOW_HIDDEN
		                  || pNode->m_style.m_eOverflowY == HM_CSS_OVERFLOW_HIDDEN;
		pNewKeelObj->setClipChildren( bClip ? TRUE : FALSE );
		pNewKeelObj->setClipRadius( bClip ? hm_wcmp_radius_of( pNode->m_style ) : hm_box_radius() );
		if ( pNode == pDoc->getRoot() ) {
			// the page root also re-lays the tree out, paints it and owns the
			// page controller ( the re-render after setData ) - built once
			hm_layout_obj* pLayOutObj = pNewKeelObj->getLayoutObj();
			hm_layoutdecoder_i* pLayOutDecoder = NULL;
			if ( pLayOutObj && !pLayOutObj->hasLayoutDecoder() ) {
				if ( !_CreateLayoutDecoderCSS( pManifestData, pHMUIRoot, pLayOutObj, &pLayOutDecoder ) )
					HM_LOADER_FAIL( false );
				pLayOutObj->setLayoutDecoder( pLayOutDecoder );
				_AttachWMP( pHMUIRoot, pNewKeelObj, hm_wcmp_page_wmp_id( pDoc->pageIndex(), HM_WCMP_PAGE_WMP_LAYOUTTRIGGER ), true );
				_AttachWMP( pHMUIRoot, pNewKeelObj, hm_wcmp_page_wmp_id( pDoc->pageIndex(), HM_WCMP_PAGE_WMP_DRAWTRIGGER ), true );
				_AttachWMP( pHMUIRoot, pNewKeelObj, hm_wcmp_page_wmp_id( pDoc->pageIndex(), HM_WCMP_PAGE_WMP_CONTROLLER ), true );
			}
		}
	}
	_StackKeelObjs( pHMUIRoot, pDoc );
	// the safety net: a keelobj of the page whose element is gone
	_OrphanScan scan;
	scan.m_pDoc = pDoc;
	pHMUIRoot->m_pKeelObjFactory->enumObjs( _OnPageKeelObjScan, &scan );
	for ( size_t i = 0; i < scan.m_ids.size(); ++i )
		_ReleasePageNode( pHMUIRoot, scan.m_ids[ i ] );
	return true;
}

// the boxes under every keelobj in css paint order ( hm_wcmp_stacked_kids ):
// the tree's child order is the paint order. load() runs again after every
// re-render, so a list is re-hung only when it no longer matches - off and on
// again, setParent alone does not move a child. a keelobj not in the list ( an
// element gone, a box whose wx:if is not taken ) stays where it is: invisible,
// or the orphan scan's
BOOL hm_loader_keelobj::_StackKeelObjs( hm_uiroot* pHMUIRoot, hm_wcmp_doc* pDoc ) {
	std::vector< hm_css_node* > kids;
	std::vector< hm_keel_obj* > want, have;
	for ( size_t i = 0; i < pDoc->getNodeCount(); ++i ) {
		hm_css_node* pNode = pDoc->getNode( i );
		if ( !pNode->m_uId )
			continue;
		hm_keel_obj* pParentKeelObj = pHMUIRoot->m_pKeelObjFactory->getObj( pNode->m_uId );
		kids.clear();
		if ( !pParentKeelObj || !hm_wcmp_stacked_kids( pNode, kids ) )
			continue;
		want.clear();
		for ( size_t k = 0; k < kids.size(); ++k ) {
			hm_keel_obj* pKid = kids[ k ]->m_uId ? pHMUIRoot->m_pKeelObjFactory->getObj( kids[ k ]->m_uId ) : NULL;
			if ( pKid && pKid->getParent() == pParentKeelObj )
				want.push_back( pKid );
		}
		have.clear();
		for ( size_t k = 0; k < pParentKeelObj->m_containerKeelObjs.size(); ++k ) {
			if ( std::find( want.begin(), want.end(), pParentKeelObj->m_containerKeelObjs[ k ] ) != want.end() )
				have.push_back( pParentKeelObj->m_containerKeelObjs[ k ] );
		}
		if ( have == want )
			continue;
		for ( size_t k = 0; k < want.size(); ++k ) {
			want[ k ]->setParent( NULL );
			want[ k ]->setParent( pParentKeelObj );
		}
	}
	return TRUE;
}


BOOL hm_loader_keelobj::_CreateLayoutObj( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutObj, hm_layout_obj** ppLayoutObj ) {
	if ( !ppLayoutObj )
		return FALSE;
	hm_layout_obj* pLayoutObjNew = NULL;
	hm_layoutdecoder_i* pLayoutDecoder = NULL;
	Json::Value valCSId;
	Json::Value valLayoutDecoder;
	int idCoordSys;
	coordinate_system_hwnd* pCoordSys = NULL;

	pLayoutObjNew = new hm_layout_obj();
	CFuncPack fpkDelLayoutObj( gfnDelAnyObj< hm_layout_obj >, pLayoutObjNew );
	valCSId = valLayoutObj[ "CSId" ];
	if ( !valCSId.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	idCoordSys = valCSId.asInt();
	pCoordSys = pHMUIRoot->m_pCoordSysFactory->getObj( idCoordSys );
	if ( !pCoordSys ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutObjNew->setCoordinateSystem( pCoordSys );
	//
	valLayoutDecoder = valLayoutObj[ "LayoutDecoder" ];
	if ( valLayoutDecoder.isNull() ) {
		pLayoutDecoder = NULL;
	} else {
		if ( !_CreateLayoutDecoder( pHMUIRoot, valLayoutDecoder, pLayoutObjNew, &pLayoutDecoder ) ) {
			assert( FALSE );
			return FALSE;
		}
	}
	if ( !pLayoutDecoder ) {
		assert( FALSE );
		return FALSE;
	}
	CFuncPack fpkDelLayoutDecoder( gfnDelAnyObj< hm_layoutdecoder_i >, pLayoutDecoder );
	pLayoutObjNew->setLayoutDecoder( pLayoutDecoder );

	//
	if ( !ppLayoutObj ) {
		assert( FALSE );
		return FALSE;
	}
	//
	fpkDelLayoutObj.Cancel();
	fpkDelLayoutDecoder.Cancel();
	*ppLayoutObj = pLayoutObjNew;
	return TRUE;
}

BOOL hm_loader_keelobj::_CreateLayoutDecoder( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder ) {
	if ( _CreateLayoutDecoderClientArea( pHMUIRoot, valLayoutDecoder, pLayoutOutObj, ppLayoutDecoder ) ) {
		return TRUE;
	} else if ( _CreateLayoutDecoderWndArea( pHMUIRoot, valLayoutDecoder, pLayoutOutObj, ppLayoutDecoder ) ) {
		return TRUE;
	} else if ( _CreateLayoutDecoderCorner( pHMUIRoot, valLayoutDecoder, pLayoutOutObj, ppLayoutDecoder ) ) {
		return TRUE;
	} else if ( _CreateLayoutDecoderDock( pHMUIRoot, valLayoutDecoder, pLayoutOutObj, ppLayoutDecoder ) ) {
		return TRUE;
	} else if ( _CreateLayoutDecoderOffset( pHMUIRoot, valLayoutDecoder, pLayoutOutObj, ppLayoutDecoder ) ) {
		return TRUE;
	}

	return FALSE;
}

BOOL hm_loader_keelobj::_CreateLayoutDecoderClientArea( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder ) {
	if ( !ppLayoutDecoder )
		return FALSE;
	std::string strDecoderClsName;
	Json::Value valDecoderType;

	valDecoderType = valLayoutDecoder[ "DecoderType" ];
	if ( !valDecoderType.isString() )
		return FALSE;
	strDecoderClsName = valDecoderType.asString();
	//
	if ( 0 != strcmp( "hm_layoutdecoder_clientarea", strDecoderClsName.c_str() ) ) 
		return FALSE;
	//
	*ppLayoutDecoder = new hm_layoutdecoder_clientarea( pLayoutOutObj );

	return TRUE;
}

BOOL hm_loader_keelobj::_CreateLayoutDecoderWndArea( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder ) {
	if ( !ppLayoutDecoder )
		return FALSE;
	std::string strDecoderClsName;
	Json::Value valDecoderType;
	hm_layoutdecoder_wndarea* pLayoutDecoderNew = NULL;

	valDecoderType = valLayoutDecoder[ "DecoderType" ];
	if ( !valDecoderType.isString() )
		return FALSE;
	strDecoderClsName = valDecoderType.asString();
	//
	if ( 0 != strcmp( "hm_layoutdecoder_wndarea", strDecoderClsName.c_str() ) ) 
		return FALSE;

	//
	pLayoutDecoderNew = new hm_layoutdecoder_wndarea( pLayoutOutObj );
	*ppLayoutDecoder = pLayoutDecoderNew;

	return TRUE;
}

BOOL hm_loader_keelobj::_CreateLayoutDecoderCorner( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder ) {
	if ( !ppLayoutDecoder )
		return FALSE;
	std::string strDecoderClsName;
	Json::Value valDecoderType;
	Json::Value valTmp;
	hm_layoutdecoder_corner* pLayoutDecoderNew = NULL;
	std::string strVal;
	hm_layoutdecoder_corner::ENUMCORNERTYPE eCornerType;
	hm_keel_obj_factory::obj_id_type objIdKeelObjRef;
	hm_keel_obj* pKeelObjRef = NULL;

	valDecoderType = valLayoutDecoder[ "DecoderType" ];
	if ( !valDecoderType.isString() )
		return FALSE;
	strDecoderClsName = valDecoderType.asString();
	//
	if ( 0 != strcmp( "hm_layoutdecoder_corner", strDecoderClsName.c_str() ) ) 
		return FALSE;
	//
	pLayoutDecoderNew = new hm_layoutdecoder_corner( pLayoutOutObj );
	CFuncPack fpkDelLayoutDecoder( gfnDelAnyObj< hm_layoutdecoder_i >, pLayoutDecoderNew );
	// get m_eCornerType.
	valTmp = valLayoutDecoder[ "m_eCornerType" ];
	if ( !valTmp.isString() ){
		assert( FALSE );
		return FALSE;
	}
	strVal = valTmp.asString();
	if ( strcmp( "CORNER_LT", strVal.c_str() ) == 0 ) {
		eCornerType = hm_layoutdecoder_corner::CORNER_LT;
	} else if ( strcmp( "CORNER_LB", strVal.c_str() ) == 0 ) {
		eCornerType = hm_layoutdecoder_corner::CORNER_LB;
	} else if ( strcmp( "CORNER_RB", strVal.c_str() ) == 0 ) {
		eCornerType = hm_layoutdecoder_corner::CORNER_RB;
	} else if ( strcmp( "CORNER_RT", strVal.c_str() ) == 0 ) {
		eCornerType = hm_layoutdecoder_corner::CORNER_RT;
	} else {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_eCornerType = eCornerType;
	// get m_space1.
	valTmp = valLayoutDecoder[ "m_space1" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_space1 = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get m_space2.
	valTmp = valLayoutDecoder[ "m_space2" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_space2 = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get m_width
	valTmp = valLayoutDecoder[ "m_width" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_width = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get m_height.
	valTmp = valLayoutDecoder[ "m_height" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_height = _ScalePx( pHMUIRoot, valTmp.asInt() );
	//
	valTmp = valLayoutDecoder[ "RefKeelObjId" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	//
	objIdKeelObjRef = valTmp.asInt();
	pKeelObjRef = pHMUIRoot->m_pKeelObjFactory->getObj( objIdKeelObjRef );
	if ( !pKeelObjRef ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->setLayoutRefObj( pKeelObjRef->getLayoutObj() );
	
	//
	fpkDelLayoutDecoder.Cancel();
	*ppLayoutDecoder = pLayoutDecoderNew;
	return TRUE;
}

BOOL hm_loader_keelobj::_CreateLayoutDecoderDock( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder ) {
	if ( !ppLayoutDecoder )
		return FALSE;
	std::string strDecoderClsName;
	Json::Value valDecoderType;
	hm_layoutdecoder_dock* pLayoutDecoderNew = NULL;
	Json::Value valTmp;
	std::string strDockType;
	int objIdKeelObjRef;
	hm_keel_obj* pKeelObjRef = NULL;

	valDecoderType = valLayoutDecoder[ "DecoderType" ];
	if ( !valDecoderType.isString() )
		return FALSE;
	strDecoderClsName = valDecoderType.asString();
	//
	if ( 0 != strcmp( "hm_layoutdecoder_dock", strDecoderClsName.c_str() ) ) 
		return FALSE;
	pLayoutDecoderNew = new hm_layoutdecoder_dock( pLayoutOutObj );
	CFuncPack fpkDelLayoutDecoderNew( gfnDelAnyObj< hm_layoutdecoder_dock >, pLayoutDecoderNew );
	// get strDockType.
	valTmp = valLayoutDecoder[ "m_eDockType" ];
	if ( !valTmp.isString() ) {
		assert( FALSE );
		return FALSE;
	}
	strDockType = valTmp.asString();
	//
	if ( strDockType == "DOCK_TOP" ) 
		pLayoutDecoderNew->m_eDockType = hm_layoutdecoder_dock::DOCK_TOP;
	else if ( strDockType == "DOCK_BOTTOM" )
		pLayoutDecoderNew->m_eDockType = hm_layoutdecoder_dock::DOCK_BOTTOM;
	else if ( strDockType == "DOCK_LEFT" )
		pLayoutDecoderNew->m_eDockType = hm_layoutdecoder_dock::DOCK_LEFT;
	else if ( strDockType == "DOCK_RIGHT" )
		pLayoutDecoderNew->m_eDockType = hm_layoutdecoder_dock::DOCK_RIGHT;
	else {
		assert( FALSE );
		return FALSE;
	}
	// get m_space1
	valTmp = valLayoutDecoder["m_space1"];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_space1 = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get m_space2
	valTmp = valLayoutDecoder["m_space2"];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_space2 = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get m_space3
	valTmp = valLayoutDecoder["m_space3"];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_space3 = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get m_thickness
	valTmp = valLayoutDecoder["m_thickness"];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	pLayoutDecoderNew->m_thickness = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get objIdKeelObjRef
	valTmp = valLayoutDecoder[ "RefKeelObjId" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	// get pKeelObjRef
	objIdKeelObjRef = valTmp.asInt();
	pKeelObjRef = pHMUIRoot->m_pKeelObjFactory->getObj( objIdKeelObjRef );
	if ( !pKeelObjRef ) {
		assert( FALSE );
		return FALSE;
	}
	// set layout reference object.
	pLayoutDecoderNew->setLayoutRefObj( pKeelObjRef->getLayoutObj() );

	//
	fpkDelLayoutDecoderNew.Cancel();
	*ppLayoutDecoder = pLayoutDecoderNew;
	return TRUE;
}

BOOL hm_loader_keelobj::_CreateLayoutDecoderOffset( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder ) {
	if ( !pLayoutOutObj || !ppLayoutDecoder ) {
		assert( FALSE );
		return FALSE;
	}
	std::string strDecoderClsName;
	Json::Value valDecoderType;
	hm_layoutdecoder_offset* pLayoutDecoderNew = NULL;
	Json::Value valTmp;
	int objIdKeelObjRef;
	hm_keel_obj* pKeelObjRef = NULL;
	int nOffsetL; 
	int nOffsetT;
	int nOffsetR;
	int nOffsetB;

	valDecoderType = valLayoutDecoder[ "DecoderType" ];
	if ( !valDecoderType.isString() )
		return FALSE;
	strDecoderClsName = valDecoderType.asString();
	//
	if ( 0 != strcmp( "hm_layoutdecoder_offset", strDecoderClsName.c_str() ) ) 
		return FALSE;
	// get objIdKeelObjRef
	valTmp = valLayoutDecoder[ "RefKeelObjId" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	objIdKeelObjRef = valTmp.asInt();
	// get pKeelObjRef
	pKeelObjRef = pHMUIRoot->m_pKeelObjFactory->getObj( objIdKeelObjRef );
	if ( !pKeelObjRef ) {
		assert( FALSE );
		return FALSE;
	}
	// get nOffsetL
	valTmp = valLayoutDecoder[ "m_nOffsetL" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	nOffsetL = _ScalePx( pHMUIRoot, valTmp.asInt() );
	// get nOffsetR
	valTmp = valLayoutDecoder[ "m_nOffsetR" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	nOffsetR = _ScalePx( pHMUIRoot, valTmp.asInt() );
	//
	valTmp = valLayoutDecoder[ "m_nOffsetT" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	nOffsetT = _ScalePx( pHMUIRoot, valTmp.asInt() );
	//
	valTmp = valLayoutDecoder[ "m_nOffsetB" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	nOffsetB = _ScalePx( pHMUIRoot, valTmp.asInt() );
	
	//
	pLayoutDecoderNew = new hm_layoutdecoder_offset( pLayoutOutObj );
	pLayoutDecoderNew->setLayoutRefObj( pKeelObjRef->getLayoutObj() );
	pLayoutDecoderNew->m_nOffsetL = nOffsetL;
	pLayoutDecoderNew->m_nOffsetR = nOffsetR;
	pLayoutDecoderNew->m_nOffsetT = nOffsetT;
	pLayoutDecoderNew->m_nOffsetB = nOffsetB;
	*ppLayoutDecoder = pLayoutDecoderNew;

	return TRUE;
}

BOOL hm_loader_keelobj::_GetWndMsgSource( hm_uiroot* pHMUIRoot, const Json::Value& valWndMsgSource, hm_wndmsg_publisher** ppWndMsgPublisher ) {
	if ( _GetWndMsgSource_MsgSink( pHMUIRoot, valWndMsgSource, ppWndMsgPublisher ) ) {
		return TRUE;
	} else if ( _GetWndMsgSource_KeelObj( pHMUIRoot, valWndMsgSource, ppWndMsgPublisher ) ) {
		return TRUE;
	} else {
		return FALSE;
	}

	assert( FALSE );
	return FALSE;
}

BOOL hm_loader_keelobj::_GetWndMsgSource_MsgSink( hm_uiroot* pHMUIRoot, const Json::Value& valWndMsgSource, hm_wndmsg_publisher** ppWndMsgPublisher ) {
	if ( !valWndMsgSource.isObject() || !ppWndMsgPublisher ) {
		assert( FALSE );
		return FALSE;
	}
	Json::Value valTmp;
	std::string strType;

	valTmp = valWndMsgSource[ "Type" ];
	if ( !valTmp.isString() ) {
		assert( FALSE );
		return FALSE;
	}
	strType = valTmp.asString();
	if ( 0 != strcmp( strType.c_str(), "MsgSink" ) )
		return FALSE;
	//
	int nMsgSinkId;
	msg_sink_i* pMsgSink = NULL;

	valTmp = valWndMsgSource[ "MsgSinkId" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	nMsgSinkId = valTmp.asInt();
	pMsgSink = pHMUIRoot->m_pMsgSinkFactory->getObj( nMsgSinkId );
	if ( !pMsgSink ) {
		assert( FALSE );
		return FALSE;
	}
	
	//
	*ppWndMsgPublisher = pMsgSink;
	return TRUE;
}

BOOL hm_loader_keelobj::_GetWndMsgSource_KeelObj( hm_uiroot* pHMUIRoot, const Json::Value& valWndMsgSource, hm_wndmsg_publisher** ppWndMsgPublisher ) {
	if ( !valWndMsgSource.isObject() || !ppWndMsgPublisher ) {
		assert( FALSE );
		return FALSE;
	}
	Json::Value valTmp;
	std::string strType;

	valTmp = valWndMsgSource[ "Type" ];
	if ( !valTmp.isString() ) {
		assert( FALSE );
		return FALSE;
	}
	strType = valTmp.asString();
	if ( 0 != strcmp( strType.c_str(), "KeelObj" ) )
		return FALSE;
	//
	hm_keel_obj* pKeelObjMsgSource = NULL;
	hm_keel_obj_factory::obj_id_type idKeelObjMsgSource;
	//
	valTmp = valWndMsgSource["KeelObjId"];
	if ( !valTmp.isInt() )
		return false;
	idKeelObjMsgSource = valTmp.asInt();
	pKeelObjMsgSource = pHMUIRoot->m_pKeelObjFactory->getObj( idKeelObjMsgSource );
	if ( !pKeelObjMsgSource ) {
		assert( FALSE );
		return FALSE;
	}

	//
	*ppWndMsgPublisher = pKeelObjMsgSource;
	return TRUE;
}
