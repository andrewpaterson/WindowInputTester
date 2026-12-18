#ifndef __SCENE_PAGE_H__
#define __SCENE_PAGE_H__
#include "SupportLib/FontColours.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "SceneViewLib/ModifierStackPanel.h"
#include "SceneViewLib/SceneView.h"


//A scene tab's page, which File's Open makes from a scene file: what's drawn and how, and its keys, along the top, over a view of the scene
//(SceneViewLib's CSceneView, drawn by Vulkan or the rasteriser).  The left button's drag turns the view about what it
//looks at, the middle or right button's drag pans, the wheel zooms, R switches between Vulkan and the rasteriser and Home
//puts the view back where its camera started it: those are the view's.  The page adds Space, which pauses and plays the
//animations, and C and Shift+C, which go to the scene's next and last camera, and the whole scene after its last.
//
//On the right of the view is a modifier stack panel (SceneViewLib's CModifierStackPanel) on every mesh in the scene, a
//distance a share of the scene's radius; each change it makes is drawn.  A click in the view picks the mesh drawn there,
//which the status names, and the panel acts on its editor alone; a click on nothing gives the panel every mesh again.
class CScenePage : public CGridContainer
{
CONSTRUCTABLE(CScenePage);
DESTRUCTABLE(CScenePage);
protected:
	Ptr<CLabel>					mpStatus;
	Ptr<CLabel>					mpHelp;
	Ptr<CSceneView>				mpView;
	Ptr<CModifierStackPanel>	mpPanel;

public:
	void	Init(Ptr<CWindow> pWindow, SDialogLook* psLook, Ptr<CFontColours> pFontColours);
	void	Class(void) override;
	void	Free(void) override;

	bool	ReadScene(const char* szFilename);
	void	FocusView(void);

	void	SpaceAction(SComponentInputEvent* psEvent);
	void	CameraAction(SComponentInputEvent* psEvent);
	void	PanelChanged(CModifierStackPanel* pcPanel);
	void	ViewClicked(CSceneView* pcView);

protected:
	void	SetPanelEditors(Ptr<CMeshEditor> pPicked);
};


#endif // __SCENE_PAGE_H__

