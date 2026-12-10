#ifndef __HM_MANIFEST_WCMP_H__
#define __HM_MANIFEST_WCMP_H__
#include <windows.h>
#include <string>
#include <vector>
#include "hm_manifest_base.h"
#include "win\wcmp\hm_wxss.h"
//
class hm_uiroot;
//
// a WeChat mini-program PAGE as the skin ( doc/WCMP.md ). the counterpart
// of hm_manifest_json: only the DOCUMENT - the parsed page ( wxml + wxss ->
// a css tree, parents first ). it knows no section: every loader reads
// what its own section needs from the tree in load( hm_manifest_wcmp*,
// hm_uiroot* ); ids a page file does not carry are derived, see
// hm_wcmp_ids.h.

class hm_manifest_wcmp : public hm_manifest_base {
public:
	hm_manifest_wcmp( const TCHAR* szManifestFilePath );
	virtual ~hm_manifest_wcmp();

	// interface of hm_manifest_base
public:
	virtual bool isAvailable();
	virtual bool visit( hm_loader_base* pLoader, hm_uiroot* pHMUIRoot );

	// the document ( valid once visit() ran )
public:
	size_t getNodeCount() const { return m_nodes.size(); }
	// pre-order: the page root first, every parent before its children
	hm_css_node* getNode( size_t nIndex ) const { return ( nIndex < m_nodes.size() ) ? m_nodes[ nIndex ] : NULL; }
	// "/x/y.png" is relative to the project root, else to the page directory
	hm_wxss_string resolvePath( const hm_wxss_string& strSrc ) const;

	// the page root's layout decoder takes the tree over ( this object dies
	// as soon as the load returned )
	hm_css_node* detachCssRoot();
	// the styles the tree was computed with: a loader recomputes one node
	// with extra classes ( a button's pressed / disabled look )
	const hm_wxss_sheet& getSheet() const { return m_sheet; }
	hm_css_node* getCssRoot() const { return m_pCssRoot; }
	double getDesignWidth() const { return m_dDesignWidth; }
	double getDesignHeight() const { return m_dDesignHeight; }

private:
	bool _prepare();
	void _indexNodes( hm_css_node* pNode );

private:
	std::basic_string< TCHAR > m_strPagePath;
	bool m_bAvailable;
	bool m_bPrepared;
	bool m_bPreparedOk;
	// the parsed page
	hm_wxss_string m_strPageDir;
	hm_wxss_string m_strRoot;
	hm_css_node* m_pCssRoot;
	std::vector< hm_css_node* > m_nodes;
	hm_wxss_sheet m_sheet;
	double m_dDesignWidth;
	double m_dDesignHeight;
};

#endif //__HM_MANIFEST_WCMP_H__
