#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/Window.h"
#include "ScenePage.h"




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours)
{
	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);

	mpStatus = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Text)), "No scene read.");
	mpStatus->SetAlignment(CSH_Left, CSV_Center);
	mpHelp = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Icon)), "Click picks a mesh, drag turns, middle or right drag pans, wheel zooms.  Space pauses, R renderer, C and Shift+C change camera, Home view.");
	mpHelp->SetAlignment(CSH_Left, CSV_Center);

	mpView = OTMalloc<CSceneView>(pWindow, psLook->pcTheme, &mpStatus, SVB_LeftTurns);
	mpView->AddInputAction(IAF_KeyDown, "Space", this, &CScenePage::SpaceAction);
	mpView->AddInputAction(IAF_KeyDown, "C", this, &CScenePage::CameraAction);
	mpView->GetClickEvent()->Add(this, &CScenePage::ViewClicked);

	OTMallocHeld<CModifierStackPanel>(mpPanel, pWindow, psLook);
	mpPanel->GetChangeEvent()->Add(this, &CScenePage::PanelChanged);

	AddComponent(mpStatus, 0, 0, 3, 1, 1, 0);
	AddComponent(mpHelp, 0, 1, 3, 1, 1, 0);
	AddComponent(mpView, 0, 2, 1, 1, 1, 1);
	AddGap(1, 2, psLook->pcTheme->GetMetric(TM_DialogRowGap), 1);
	AddComponent(mpPanel, 2, 2, 1, 1, 0, 1);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpStatus);
	M_Pointer(mpHelp);
	M_Pointer(mpView);
	M_Pointer(mpPanel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::Free(void)
{
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// False if it can't be read as a scene file.
//
//////////////////////////////////////////////////////////////////////////
bool CScenePage::ReadScene(const char* szFilename)
{
	if (!mpView->GetDraw()->ReadScene(szFilename))
	{
		return false;
	}
	SetPanelEditors(NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The panel acts on the picked editor, or on every one in the scene when
// none is picked.
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::SetPanelEditors(Ptr<CMeshEditor> pPicked)
{
	Ptr<CSceneCanvasDraw>		pDraw;
	Ptr<CArray<CMeshEditor>>	pEditors;

	pDraw = mpView->GetDraw();
	pEditors = OTMalloc<CArray<CMeshEditor>>();
	if (pPicked.IsNotNull())
	{
		pEditors->Add(pPicked);
	}
	else
	{
		pDraw->GetScene()->GetMeshEditors(&pEditors);
	}
	mpPanel->SetEditors(&pEditors, pDraw->GetRadius());
}


//////////////////////////////////////////////////////////////////////////
//
// Once the page is in its tab, so the view's mouse, wheel and keys work
// without clicking it first.
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::FocusView(void)
{
	mpView->FocusView();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::SpaceAction(SComponentInputEvent* psEvent)
{
	mpView->GetDraw()->SwitchPlaying();
}


//////////////////////////////////////////////////////////////////////////
//
// Shift+C isn't a chord, so it's C with Shift down.
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::CameraAction(SComponentInputEvent* psEvent)
{
	CComponentInput*	pcInput;

	pcInput = GetWindow()->GetComponentInput();
	mpView->GetDraw()->StepView((pcInput == NULL) || !pcInput->IsShift());
}


//////////////////////////////////////////////////////////////////////////
//
// The panel changed the meshes' stacks: they're drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::PanelChanged(CModifierStackPanel* pcPanel)
{
	mpView->GetDraw()->SceneChanged(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A click, not a drag: the mesh under it is picked.
//
//////////////////////////////////////////////////////////////////////////
void CScenePage::ViewClicked(CSceneView* pcView)
{
	Ptr<CInstanceMesh>	pPicked;
	SInt32Vec2			sWhere;

	sWhere = pcView->GetClick();
	pPicked = pcView->GetDraw()->PickAt(sWhere.x, sWhere.y);
	SetPanelEditors(pPicked.IsNotNull() ? pPicked->mpEditor : Ptr<CMeshEditor>());
}
