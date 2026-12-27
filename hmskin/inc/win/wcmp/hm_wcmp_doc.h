#ifndef __HM_WCMP_DOC_H__
#define __HM_WCMP_DOC_H__
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_wxss.h"
#include "win\wcmp\hm_wxss_expr.h"
#include "win\wcmp\hm_wcmp_device.h"

// a mini-program PAGE as a living document ( step 3 of the wcmp skin source ):
// the element tree, the stylesheet it was computed with and the page data.
// bind() is one render pass: every binding of the tree is evaluated against
// the data ( text / class / style / src / hidden / disabled / a component's
// props ), then the cascade and the control states run again - a class or an
// inline style may itself be bound. the page root's layout decoder owns the
// document, so it dies first at shutdown.

#pragma warning(push)
#pragma warning(disable:4251)
class HMLIB_API hm_wcmp_doc {
public:
	hm_wcmp_doc();
	~hm_wcmp_doc();

	// reads the page ( wxml + wxss -> the tree, bound without data ). false =
	// the page's own wxml cannot be read. uPageIndex: the page's slot of the
	// number space ( doc/WCMP.md section 10 ) - the entry page is 0
	bool load( const TCHAR* szPagePath, unsigned int uPageIndex = 0 );
	// where this page's numbers start ( the page root's keelobj id ) and which page it is
	unsigned int rootId() const { return m_uIdBase; }
	unsigned int pageIndex() const { return m_uPageIndex; }
	// the next number of a loop instance cloned into this page ( never reused )
	unsigned int nextLoopId() { return m_uNextLoopId++; }

	// one render pass over the whole tree ( see the class comment )
	void bind();
	// a setData payload: a JSON object whose keys may be data paths
	// ( "parkingList[0].price" ). only the data changes - the caller decides
	// when bind() runs
	bool setData( const TCHAR* szJson, hm_wxss_string* pstrError );
	// the page data
	hm_js_value& getData() { return m_data; }
	// the data of the custom tab bar component a tab page carries ( step 4-3 ):
	// what WeChat's getTabBar().setData takes - a JSON object merged the setData
	// way. the host hands it over where the page script's onShow would; untouched
	// = no item is highlighted. only the data changes - the caller decides when
	// bind() runs
	bool setTabBarData( const TCHAR* szJson, hm_wxss_string* pstrError );
	// the device the page believes it runs on ( step 4 ): the JSON object
	// hm_page_set_device takes, NULL / empty = the desktop default. only the
	// profile changes - the caller decides when bind() runs
	bool setDevice( const TCHAR* szJson, hm_wxss_string* pstrError );
	const hm_wcmp_device& getDevice() const { return m_device; }
	// the host's formatter functions ( hm_page_set_formatter ): the program's
	// table, shared - the bind hands it to every binding's scope
	void setFormatters( const hm_page_formatter_map* pMap ) { m_pFormatters = pMap; }
	const hm_page_formatter_map* getFormatters() const { return m_pFormatters; }

	// the viewport the page is laid out for ( logical px ): rpx and vw are of
	// its width, vh of its height. until the page's window has a size it is
	// the device's window ( a phone profile ), else 375 x 667. false = nothing
	// to re-bind ( a bad size, the same size, or a device after the window spoke )
	bool setViewport( double dblW, double dblH, bool bFromWindow );
	double getViewportWidth() const { return m_dViewportW; }
	double getViewportHeight() const { return m_dViewportH; }
	bool isViewportFromWindow() const { return m_bViewportFromWindow; }

	hm_css_node* getRoot() const { return m_pRoot; }
	const hm_wxss_sheet& getSheet() const { return m_sheet; }
	// "/x/y.png" is relative to the project root, else to the page directory
	hm_wxss_string resolvePath( const hm_wxss_string& strSrc ) const;

	// the elements in pre-order, the page root first, loop instances where
	// they sit. reindex once the tree changed ( bind() does )
	void reindex();
	size_t getNodeCount() const { return m_nodes.size(); }
	hm_css_node* getNode( size_t nIndex ) const { return ( nIndex < m_nodes.size() ) ? m_nodes[ nIndex ] : NULL; }
	// every element the engine keeps objects for carries a number ( static
	// ones: their document order at the load, loop instances: handed out as
	// they are cloned ) - this is how the engine objects follow the tree
	hm_css_node* findNode( unsigned int uId ) const;
	bool isNodeId( unsigned int uId ) const;
	// the numbers of the elements that left the tree since the last take (
	// a loop that got shorter ): the owner releases their engine objects
	void takeGoneIds( std::vector< unsigned int >& ids );

private:
	hm_css_node* m_pRoot;
	hm_wxss_sheet m_sheet;
	hm_js_value m_data;
	hm_js_value m_tabBarData;
	hm_wcmp_device m_device;
	const hm_page_formatter_map* m_pFormatters;
	std::vector< hm_css_node* > m_nodes;
	std::map< unsigned int, hm_css_node* > m_mapIds;
	std::vector< unsigned int > m_idsGone;
	size_t m_nStaticIds;
	unsigned int m_uPageIndex;             // the page's slot of the number space
	unsigned int m_uIdBase;                // HM_WCMP_KEELOBJID_BASE + the slot: the page root's own number
	unsigned int m_uLoopBase;              // HM_WCMP_ID_LOOP_BASE + the slot
	unsigned int m_uNextLoopId;            // the next loop instance's number
	hm_wxss_string m_strPageDir;           // trailing separator
	hm_wxss_string m_strRoot;              // the directory holding app.json
	double m_dViewportW;
	double m_dViewportH;
	bool m_bViewportFromWindow;            // the window has had a size: it decides from now on
};
#pragma warning(pop)

// the render pass of any tree: wx:if chains, hidden, text, class, style, src,
// placeholder, disabled and a component's props ( a host's attributes are
// evaluated in the enclosing scope and become the frame of its subtree; slot
// content stays in the page's scope ). pSheet given: the cascade and the
// control states run afterwards. pData NULL = no data. pDevice: the safe-area
// insets of env() ( NULL = none )
bool HMLIB_API hm_wcmp_bind_tree( hm_css_node* pRoot, const hm_wxss_sheet* pSheet, const hm_js_value* pData,
                                  double dblDesignWidth, double dblViewportH, const hm_wcmp_device* pDevice = NULL );

// the node renders: its own wx:if was taken, it is not hidden, and neither
// is any ancestor
bool HMLIB_API hm_wcmp_node_shown( const hm_css_node* pNode );

// the boxes under one keelobj in the order css paints them ( Appendix E as
// far as the tree model goes ): a negative z-index first ( under the in-flow
// content ), then what is not positioned in document order, then the
// positioned ones by z-index ( auto = 0 ) ascending, ties in
// document order. a <block> passes its children through; a hidden subtree and
// a loop template are not there. a fixed box belongs to the page root's list
// wherever it is written, so the root's list runs over the whole tree. the
// keelobj loader hangs the boxes in this order and the hit test walks it
// backwards - one order for paint and for taps. APPENDS to kids ( a caller
// walking levels keeps its own base ); false: no box of its own
bool HMLIB_API hm_wcmp_stacked_kids( hm_css_node* pParent, std::vector< hm_css_node* >& kids );

#endif //__HM_WCMP_DOC_H__
