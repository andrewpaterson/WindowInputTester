#ifdef _WIN32
#include <windows.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Objects.h"
#include "WinGdiLib/WinGDIWindowFactory.h"
#include "VulkanWindowLib/VulkanWinGDIWindowFactory.h"
#include "WinInputLib/WinInput.h"
#include "WindowInputTesterApp.h"


//////////////////////////////////////////////////////////////////////////
//
// The window's canvases are drawn with Vulkan and presented through a
// swapchain (CommonLibraries' WindowLib/Vulkan.txt), if there's a device
// that can; otherwise, and with -gdi, GDI.
//
//////////////////////////////////////////////////////////////////////////
int PASCAL WinMain(HINSTANCE hInstance,	HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
	bool	bResult;

	BreakOnAllocation(0);
	InitWindowInputTesterGlobals();

	{
		Ptr<CWinGDIWindowFactory>	pNativeFactory;
		CWinInput					cWinInput;
		CChars						szCommandLine;

		//Rooted while the tester runs.  Its windows hold it too, so it's freed after the last of them.
		szCommandLine.Init(lpCmdLine);
		pNativeFactory = CreateVulkanOrGDIWindowFactory(!szCommandLine.Contains("-gdi"), &gcMemoryAllocator, hInstance, hPrevInstance, nCmdShow, "WindowInputTester");
		szCommandLine.Kill();
		ORoot()->Add(pNativeFactory);

		//The app's input reads the devices from the XML, then adds these.
		cWinInput.Init(NULL, false);
		pNativeFactory->SetRawInput(WinRawInputCallback, cWinInput.GetRaw());

		bResult = RunWindowInputTesterApp(&pNativeFactory, &cWinInput, "../../CommonLibraries/Libraries/WinInputLib/xml");

		pNativeFactory->SetRawInput(NULL, NULL);
		cWinInput.Kill();
		ORoot()->Remove(pNativeFactory);
		pNativeFactory = NULL;
	}

	KillWindowInputTesterGlobals();
	LeakDetection();
	return bResult ? 0 : 1;
}


#endif // _WIN32

