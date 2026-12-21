#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "InputPage.h"
#include "TabNameListener.h"


#define TAB_NAME_DIALOG_WIDTH	360


//////////////////////////////////////////////////////////////////////////
//
// Asks for a tab's name in a dialog titled szTitle, with a Name text field
// starting with szName selected so typing replaces it.  Returns true, the
// name in pszName (which must be initialised), if OK closed the dialog
// with a name.
//
//////////////////////////////////////////////////////////////////////////
bool AskTabName(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle, const char* szName, CChars* pszName)
{
	Ptr<CDialog>		pDialog;
	Ptr<CTextField>		pName;
	bool				bResult;

	//Nothing else holds the dialog so it's in the root while it's shown.
	pDialog = OTMalloc<CDialog>(pOwner, psLook, szTitle);
	ORoot()->Add(pDialog);
	pName = pDialog->AddTextField("Name", szName);
	bResult = pDialog->Show(TAB_NAME_DIALOG_WIDTH) && (pName->GetText()[0] != '\0');
	if (bResult)
	{
		pszName->Set(pName->GetText());
	}

	pName = NULL;
	ORoot()->Remove(pDialog);
	pDialog = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTabNameListener::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, Ptr<CTabbedContainer> pTabbed)
{
	PreInit();

	mpOwner = pOwner;
	mpsLook = psLook;
	mpTabbed = pTabbed;
	mpRenameTab = NULL;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTabNameListener::Class(void)
{
	M_Pointer(mpOwner);
	U_Pointer(mpsLook);
	M_Pointer(mpTabbed);
	M_Pointer(mpRenameTab);
}


//////////////////////////////////////////////////////////////////////////
//
// A listener isn't saved.
//
//////////////////////////////////////////////////////////////////////////
bool CTabNameListener::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTabNameListener::Load(CObjectReader* pcFile)
{
	return false;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTabNameListener::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// pcSource is the tab double clicked.  The Input tab keeps its name.
//
//////////////////////////////////////////////////////////////////////////
void CTabNameListener::TabDoubleClicked(CTabComponent* pcTab)
{
	size	uiIndex;

	uiIndex = mpTabbed->IndexOf(pcTab);
	if ((uiIndex != ARRAY_ELEMENT_NOT_FOUND) && !IsInputPage(mpTabbed->GetPage(uiIndex)))
	{
		mpRenameTab = pcTab;
		mpOwner->Post(this, &CTabNameListener::ShowDialog);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Posted by TabDoubleClicked.  Asks for the new name of the tab double
// clicked, if any and it hasn't been closed since.
//
//////////////////////////////////////////////////////////////////////////
void CTabNameListener::ShowDialog(void)
{
	Ptr<CTabComponent>	pTab;
	CChars				szName;

	pTab = mpRenameTab;
	mpRenameTab = NULL;
	if (pTab.IsNull() || pTab->GetParent().IsNull())
	{
		return;
	}

	szName.Init();
	if (AskTabName(mpOwner, mpsLook, "Rename Tab", pTab->GetText(), &szName))
	{
		pTab->SetText(szName.Text());
	}
	szName.Kill();
}

