#ifndef __TAB_NAME_LISTENER_H__
#define __TAB_NAME_LISTENER_H__
#include "BaseLib/Chars.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/TabbedContainer.h"


//Double clicking a tab other than the Input tab asks for its new name with AskTabName.  OK renames it.  The double
//click (TabDoubleClicked, on the tabbed container's double click event) only asks for the dialog, posting ShowDialog
//to the window.
class CTabNameListener : public CObject
{
CONSTRUCTABLE(CTabNameListener);
DESTRUCTABLE(CTabNameListener);
protected:
	Ptr<CWindow>		mpOwner;
	SDialogLook*		mpsLook;
	Ptr<CTabbedContainer>	mpTabbed;
	Ptr<CTabComponent>	mpRenameTab;  //The tab ShowDialog, posted, asks the name of, NULL for none.

public:
	void	Init(Ptr<CWindow> pOwner, SDialogLook* psLook, Ptr<CTabbedContainer> pTabbed);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	void	TabDoubleClicked(CTabComponent* pcTab);
	void	ShowDialog(void);
};


bool AskTabName(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle, const char* szName, CChars* pszName);


#endif // __TAB_NAME_LISTENER_H__

