#include <stdlib.h>
#include "BaseLib/Logger.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/Clipboard.h"
#include "SlowCanvasDraw.h"
#include "WindowInputTesterApp.h"


//////////////////////////////////////////////////////////////////////////
//
// Before it is set up.
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterApp::Init(void)
{
	PreInit();

	memset(&msDialogLook, 0, sizeof(SDialogLook));
	mbValid = false;
	mbInputs = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The window, its tabs, menu and listeners.  The devices are described by
// the XML in szInputDirectory; pcNativeInput (the platform's keyboard and
// mouse) is added to them.  Run fails if anything here did.
// Call it once the app is in the root, so that what is made here is
// built under the root rather than as an unrooted graph.
//
//////////////////////////////////////////////////////////////////////////
bool CWindowInputTesterApp::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory)
{
	Ptr<CFont>				pWhite;
	Ptr<CGridContainer>		pMain;
	Ptr<CMenuContainer>		pFileMenu;
	Ptr<CClearCanvasDraw>	pBackground;
	const char*				szSlow;
	const char*				szOpen;
	CFileUtil				cFileUtil;

	//Coloured once there is a theme.  WINDOW_INPUT_TESTER_SLOW_PAINT_MS makes every paint slow, for WindowThreads.txt's measures.
	szSlow = getenv("WINDOW_INPUT_TESTER_SLOW_PAINT_MS");
	if (szSlow && (atoi(szSlow) > 0))
	{
		pBackground = OTMalloc<CSlowCanvasDraw>(0, (uint32)atoi(szSlow));
	}
	else
	{
		pBackground = OTMalloc<CClearCanvasDraw>(0);
	}
	mpWindow = OTMalloc<CWindow>("Window Input Tester", pcNativeFactory, OTMalloc<CWindowInputTesterTick>(), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);

	//Only what changed is drawn.  WINDOW_INPUT_TESTER_VERIFY_REDRAW checks every partial paint against drawing all of the
	//window and logs where they differ.
	mpWindow->SetPartialRedraw(true);
	mpWindow->SetVerifyRedraw(getenv("WINDOW_INPUT_TESTER_VERIFY_REDRAW") != NULL);

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont(LT_Transient, "Resources/InterVariable.ttf", "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull();
	if (mbValid)
	{
		mpFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));
		msDialogLook.pcTheme = &mpTheme;
		msDialogLook.pcDimFont = &mpFontColours->GetFont(mpTheme->GetColour(TC_Icon));
		mpPasteHistory = OTMalloc<CPasteHistoryDialog>(mpWindow, &msDialogLook, mpTheme->GetFont());
		mpWindow->GetClipboard()->GetHistory()->SetChooser(&mpPasteHistory);
		mpTabbed = OTMalloc<CTabbedContainer>(mpWindow, mpTheme);
		mpTabbed->SetAlignment(CSH_Stretch, CSV_Stretch);

		//The menu bar along the top over the tabs.
		mpMenuBar = OTMalloc<CMenuBar>(mpWindow, mpTheme);
		mpMenuBar->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFileMenu = OTMalloc<CMenuContainer>(mpWindow, mpTheme);
		mpMenuBar->AddMenu("File", pFileMenu);
		pMain = OTMalloc<CGridContainer>(mpWindow);
		pMain->AddComponent(mpMenuBar, 0, 0, 1, 1, 1, 0);
		pMain->AddComponent(mpTabbed, 0, 1, 1, 1, 1, 1);
		mpWindow->SetContainer(pMain);

		//No tab is open to start with: File's Input Tester, New and Open make them.
		mpFileMenuListener = OTMalloc<CFileMenuListener>(mpWindow, &msDialogLook, mpFontColours, mpTabbed, pFileMenu);
		mpMenuBar->GetItemClickEvent()->Add(&mpFileMenuListener, &CFileMenuListener::MenuItemClicked);

		//Double clicking a tab other than Input renames it.
		mpTabNameListener = OTMalloc<CTabNameListener>(mpWindow, &msDialogLook, mpTabbed);
		mpTabbed->GetDoubleClickEvent()->Add(&mpTabNameListener, &CTabNameListener::TabDoubleClicked);

		mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)szInputDirectory);
		mpInput->AddNativeInput(pcNativeInput);
		mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		mpWindow->SetComponentInput(&mcComponentInput);

		mpWindow->SetWindowSize(1280, 800);

		//WINDOW_INPUT_TESTER_OPEN=file opens it as File, Open does (a scene for WindowThreads.txt's measures), and
		//WINDOW_INPUT_TESTER_OPEN=none nothing (the measures of the Input page).  Otherwise the full Goober is opened,
		//from CommonLibraries beside this repository, if it's there.
		szOpen = getenv("WINDOW_INPUT_TESTER_OPEN");
		if (szOpen == NULL)
		{
			if (cFileUtil.Exists(WINDOW_INPUT_TESTER_DEFAULT_SCENE))
			{
				mpFileMenuListener->OpenNamedFile(WINDOW_INPUT_TESTER_DEFAULT_SCENE);
			}
		}
		else if (StringCompare(szOpen, "none") != 0)
		{
			mpFileMenuListener->OpenNamedFile(szOpen);
		}
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterApp::Class(void)
{
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpPasteHistory);
	M_Pointer(mpTheme);
	M_Pointer(mpTabbed);
	M_Pointer(mpMenuBar);
	M_Pointer(mpFileMenuListener);
	M_Pointer(mpTabNameListener);
	U_Data(SDialogLook, msDialogLook);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Bool(mbValid);
	U_Bool(mbInputs);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window, the listeners and the input
// may already be freed.
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterApp::Free(void)
{
	if (mbInputs)
	{
		mcComponentInput.Kill();
	}
	if (mpPasteHistory.IsNotNull() && mpWindow.IsNotNull())
	{
		mpWindow->GetClipboard()->GetHistory()->SetChooser(NULL);
	}
	msDialogLook.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindowInputTesterApp::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindowInputTesterApp::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Init worked), then takes the
// listeners and the component input out of the window.
//
//////////////////////////////////////////////////////////////////////////
bool CWindowInputTesterApp::Run(void)
{
	if (mbValid)
	{
		mpWindow->Show();
	}

	if (mbInputs)
	{
		mpWindow->CancelPosted(&mpFileMenuListener);
		mpWindow->CancelPosted(&mpTabNameListener);
		mpTabbed->GetDoubleClickEvent()->Remove(&mpTabNameListener);
		mpMenuBar->GetItemClickEvent()->Remove(&mpFileMenuListener);
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// What every Codaphela program sets up before it makes objects, and
// takes down after.
//
//////////////////////////////////////////////////////////////////////////
void InitWindowInputTesterGlobals(void)
{
	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillWindowInputTesterGlobals(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The app (its window, listeners and input) is held by the root while it
// runs on the host's window factory and input.  szInputDirectory has
// WinInputLib's XML device descriptions.
//
//////////////////////////////////////////////////////////////////////////
bool RunWindowInputTesterApp(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory)
{
	Ptr<CWindowInputTesterApp>	pApp;
	bool						bResult;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pApp = OTMalloc<CWindowInputTesterApp>();
	ORoot()->Add(pApp);
	bResult = pApp->Setup(pcNativeFactory, pcNativeInput, szInputDirectory) && pApp->Run();
	ORoot()->Remove(pApp);
	pApp = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}
