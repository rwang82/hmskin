#ifndef __HM_MANIFEST_WCMP_H__
#define __HM_MANIFEST_WCMP_H__
#include <windows.h>
#include <string>
#include "hm_manifest_base.h"

class hm_uiroot;
class hm_wcmp_doc;
//
// a WeChat mini-program page as the skin ( doc/WCMP.md ). the counterpart
// of hm_manifest_json: only the DOCUMENT - hm_wcmp_doc, the page as a css
// tree with its stylesheet and its data. it knows no section: every loader
// reads what its own section needs from the document in
// load( hm_manifest_wcmp*, hm_uiroot* ); ids a page file does not carry are
// derived, see hm_wcmp_ids.h. three entries ( doc/WCMP.md section 10 ): the
// program's app.json - the entry page, pages[0], is built as page 0; a page
// file - a one-page program; a page a program adds while it runs, by its slot.

class hm_manifest_wcmp : public hm_manifest_base {
public:
	// a page file, or app.json: read on the first visit
	hm_manifest_wcmp( const TCHAR* szManifestFilePath );
	// a page the program adds while it runs: uPageIndex is its slot of the
	// number space ( the caller booked it in the program )
	hm_manifest_wcmp( const TCHAR* szPageFilePath, unsigned int uPageIndex );
	// a document that is loaded already ( a page skin re-rendering ): the
	// manifest BORROWS it, nothing is read and nothing is owned
	explicit hm_manifest_wcmp( hm_wcmp_doc* pLoadedDoc );
	virtual ~hm_manifest_wcmp();

	// interface of hm_manifest_base
public:
	virtual bool isAvailable();
	virtual bool visit( hm_loader_base* pLoader, hm_uiroot* pHMUIRoot );

	// the document ( valid once visit() ran ): the elements in pre-order,
	// the stylesheet, path resolution
	hm_wcmp_doc* getDocument() const { return m_pDoc; }
	// the page root's layout decoder takes the document over ( this object
	// dies as soon as the load returned ). NULL for a borrowed document
	hm_wcmp_doc* detachDocument();

private:
	bool _prepare( hm_uiroot* pHMUIRoot );

private:
	std::basic_string< TCHAR > m_strPagePath;
	bool m_bAvailable;
	bool m_bProgram;    // app.json: the entry page is read on the first visit
	unsigned int m_uPageIndex;
	bool m_bPrepared;
	bool m_bPreparedOk;
	bool m_bBorrowed;   // the document is not this object's to delete or hand over
	hm_wcmp_doc* m_pDoc;
};

#endif //__HM_MANIFEST_WCMP_H__
