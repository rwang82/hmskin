#ifndef __HM_WCMP_PROGRAM_H__
#define __HM_WCMP_PROGRAM_H__
#include <windows.h>
#include <string>
#include <vector>
#include "win\hm_export_defs.h"
#include "win\wcmp\hm_wxss.h"
#include "win\wcmp\hm_wxss_expr.h"

class hm_uiroot;
class hm_layoutdecoder_css;

// the PROGRAM the pages of a page skin belong to ( doc/WCMP.md section 10 ):
// the mini program's app.json and the pages that are alive. a page is built
// the first time it is shown and stays - WeChat's tab pages do - so showing
// it again only brings it to the front: its data, its scroll and its focus
// are as they were. the host decides what to show when ( switchTab is a page
// event like any other ), the engine keeps the pages: each in its own slot
// of the number space ( hm_wcmp_ids.h ), at most HM_WCMP_MAX_PAGES of them.
// one program per uiroot - the single session
class HMLIB_API hm_wcmp_program {
public:
	struct Page {
		hm_wxss_string m_strPath;              // "pages/mine/mine": no leading separator, no .wxml
		unsigned int m_uIndex;                 // the page's slot of the number space
		hm_layoutdecoder_css* m_pDecoder;      // owns the document; set once the page root got its decoder
		Page() : m_uIndex( 0 ), m_pDecoder( NULL ) {}
	};
	hm_wcmp_program();

	// a mini program's app.json: an object with a non-empty "pages" array ( the
	// JSON skin manifest probes first otherwise - it takes any JSON )
	static bool isAppJson( const TCHAR* szAppJson );
	// app.json: its directory is the root, pages[0] the entry page, tabBar.custom
	// says whether tab pages get the developer's bar. false = not a mini
	// program's app.json ( no pages )
	bool readApp( const TCHAR* szAppJson );
	// a one-page program: the startup named a page file ( the root is found
	// upwards from it, as the page loader does )
	void setSinglePage( const TCHAR* szPagePath );
	// "pages/mine/mine" however it was written ( "/pages/mine/mine",
	// "\\pages\\mine\\mine.wxml" )
	static hm_wxss_string normalize( const TCHAR* szPagePath );
	// the page's file on disk
	hm_wxss_string pageFile( const hm_wxss_string& strPath ) const;

	const hm_wxss_string& root() const { return m_strRoot; }            // trailing separator
	const hm_wxss_string& entryPage() const { return m_strEntry; }
	bool hasCustomTabBar() const { return m_bCustomTabBar; }
	size_t pageCount() const { return m_pages.size(); }
	// the alive pages by slot; NULL = none there
	Page* at( unsigned int uIndex );
	// the alive page of that path; NULL = not built yet
	Page* find( const hm_wxss_string& strPath );
	Page* current() { return at( m_uCurrent ); }
	unsigned int currentIndex() const { return m_uCurrent; }
	// brings a page to the front ( the one in front goes behind it )
	void setCurrent( unsigned int uIndex );
	// the next free slot for a page about to be built; false = the program is full
	bool add( const hm_wxss_string& strPath, unsigned int& uIndex );
	// the page whose first load failed ( the last one added ): its slot is free again
	void removeLast();
	void reset();

	// the host's formatter functions ( hm_page_set_formatter ): one table for
	// the whole program, every page's bindings see it
	hm_page_formatter_map& formatters() { return m_formatters; }

	// the program of a session ( one uiroot per process ): a static table,
	// the entry goes at shutdown. NULL = none
	static hm_wcmp_program* find( hm_uiroot* pUIRoot );
	static hm_wcmp_program& of( hm_uiroot* pUIRoot );
	static void release( hm_uiroot* pUIRoot );

private:
	std::vector< Page > m_pages;
	hm_page_formatter_map m_formatters;
	unsigned int m_uCurrent;
	hm_wxss_string m_strRoot;                // trailing separator
	hm_wxss_string m_strEntry;               // app.json's pages[0], or the single page
	bool m_bCustomTabBar;
};

#endif //__HM_WCMP_PROGRAM_H__
