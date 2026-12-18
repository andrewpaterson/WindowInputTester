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

	mpStatus = OMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Text)), "No scene read.");
	mpStatus->SetAlignment(CSH_Left, CSV_Center);
	mpHelp = OMalloc<CLabel>(pWindow, pFontColours->GetFont(psLook->pcTheme->GetColour(TC_Icon)), "Drag to turn, middle or right drag to pan, wheel to zoom.  Space pauses, R renderer, C and Shift+C change camera, Home view.");
	mpHelp->SetAlignment(CSH_Left, CSV_Center);

	mpView = OMalloc<CSceneView>(pWindow, psLook->pcTheme, &mpStatus, SVB_LeftTurns);
	mpView->AddInputAction(IAF_KeyDown, "Space", this, &CScenePage::SpaceAction);
	mpView->AddInputAction(IAF_KeyDown, "C", this, &CScenePage::CameraAction);

	OMallocHeld<CModifierStackPanel>(mpPanel, pWindow, psLook);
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
	Ptr<CSceneCanvasDraw>		pDraw;
	Ptr<CArray<CMeshEditor>>	pEditors;

	pDraw = mpView->GetDraw();
	if (!pDraw->ReadScene(szFilename))
	{
		return false;
	}

	pEditors = OMalloc<CArray<CMeshEditor>>();
	pDraw->GetScene()->GetMeshEditors(&pEditors);
	mpPanel->SetEditors(&pEditors, pDraw->GetRadius());
	return true;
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
