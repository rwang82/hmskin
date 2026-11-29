#ifndef __HM_WMP_STATIC_H__
#define __HM_WMP_STATIC_H__
#include "win\wmp\hm_wndmsgprocessor_i.h"
#include "win\wmp\hm_wmp_display.h"
#include "win\hm_export_defs.h"
//
// static surface that carries text ( the Win32 STATIC role ): one district
// holding the optional background ( color / 9-patch ) plus the text showobjs;
// the host refreshes the text through hm_wmp_set_text / _at. sibling of
// hm_wmp_bkgnd ( pure surface ) - same district draw today, free to evolve.
class HMLIB_API hm_wmp_static: public hm_wmp_display
{
public:
	enum ENUMDISTRICTID {
		EDISTRICTID_STATIC = 0
	};
public:
	hm_wmp_static( hmskin_event_listener_base* pEventListener );
	virtual ~hm_wmp_static();

	// interface of hm_wndmsgprocessor_i
public:
	DECLARE_MSGBIND()

private:
	virtual void _getAllDistrictId( district_id_container_type& containerIds );

	// interface of hm_wmp_display
protected:
	virtual void _createDistrictObjs();
	// district draw as the _render body: with a buffering strategy set
	// ( manifest "BufStrategy" ), _drawWithStrategy wraps this in the
	// framework buffer/pixel-cache semantics
	virtual void _render( HDC hDC, const RECT& rcCanvas );

	// interface of hm_cmn_observer_i
public:
	virtual void update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _doDrawSkin( HDC hDC, const RECT& rcCanvas );
};

#endif //__HM_WMP_STATIC_H__
