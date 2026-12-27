#ifndef __HM_LOADER_KEELOBJ_H__
#define __HM_LOADER_KEELOBJ_H__
#include "win\loader\hm_loader_base.h"
//
class hm_css_node;
class hm_wcmp_doc;
class hm_keel_obj;
class hm_layout_obj;
class hm_layoutdecoder_i;
class hm_wndmsg_publisher;
//
class hm_loader_keelobj : public hm_loader_base {
public:
	hm_loader_keelobj();
	virtual ~hm_loader_keelobj();

	// interface of hm_loader_base
public:
	virtual bool load( hm_manifest_json* pManifestData, hm_uiroot* pHMUIRoot );
	// a page skin ( doc/WCMP.md ): one keelobj per element. the same load()
	// runs again after every re-render - the engine objects follow the tree
	virtual bool load( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot );

private:
	BOOL _CreateLayoutObj( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutObj, hm_layout_obj** ppLayoutObj );
	BOOL _CreateLayoutDecoder( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder );
	BOOL _CreateLayoutDecoderClientArea( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder );
	BOOL _CreateLayoutDecoderWndArea( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder );
	BOOL _CreateLayoutDecoderCorner( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder );
	BOOL _CreateLayoutDecoderDock( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder );
	BOOL _CreateLayoutDecoderOffset( hm_uiroot* pHMUIRoot, const Json::Value& valLayoutDecoder, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder );
	// the page skin's counterparts: the css decoder lives on the page root
	// alone and takes the document over from the manifest ( it has no
	// Json::Value to read, so it is not in the DecoderType chain above )
	BOOL _CreateLayoutObj( hm_uiroot* pHMUIRoot, hm_css_node* pNode, hm_layout_obj** ppLayoutObj );
	BOOL _CreateLayoutDecoderCSS( hm_manifest_wcmp* pManifestData, hm_uiroot* pHMUIRoot, hm_layout_obj* pLayoutOutObj, hm_layoutdecoder_i** ppLayoutDecoder );
	BOOL _CreatePageKeelObj( hm_uiroot* pHMUIRoot, hm_css_node* pNode, hm_keel_obj* pParentKeelObj, hm_keel_obj** ppKeelObj );
	BOOL _StackKeelObjs( hm_uiroot* pHMUIRoot, hm_wcmp_doc* pDoc );

	//
private:
	BOOL _GetWndMsgSource( hm_uiroot* pHMUIRoot, const Json::Value& valWndMsgSource, hm_wndmsg_publisher** ppWndMsgPublisher );
	BOOL _GetWndMsgSource_MsgSink( hm_uiroot* pHMUIRoot, const Json::Value& valWndMsgSource, hm_wndmsg_publisher** ppWndMsgPublisher );
	BOOL _GetWndMsgSource_KeelObj( hm_uiroot* pHMUIRoot, const Json::Value& valWndMsgSource, hm_wndmsg_publisher** ppWndMsgPublisher );

};



#endif //__HM_LOADER_KEELOBJ_H__