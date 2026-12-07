#ifdef _WIN32
#include <windows.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Objects.h"
#include "WinGdiLib/WinGDIWindowFactory.h"
#include "VulkanWindowLib/VulkanWinGDIWindowFactory.h"
#include "WinInputLib/WinInput.h"
#include "WindowInputTesterApp.h"


//////////////////////////////////////////////////////////////////////////
//
// -vulkan draws the window's canvases with Vulkan and presents through a
// swapchain (CommonLibraries' Vulkan.txt step 4c), if there's a device
// that can; otherwise GDI.
//
//////////////////////////////////////////////////////////////////////////
int PASCAL WinMain(HINSTANCE hInstance,	HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
	bool	bResult;

	BreakOnAllocation(0);
	InitWindowInputTesterGlobals();

	{
		Ptr<CWinGDIWindowFactory>		pNativeFactory;
		Ptr<CVulkanWinGDIWindowFactory>	pVulkanFactory;
		CWinInput						cWinInput;
		CChars							szCommandLine;

		//Rooted while the tester runs.  Its windows hold it too, so it's freed after the last of them.
		szCommandLine.Init(lpCmdLine);
		if (szCommandLine.Contains("-vulkan"))
		{
			pVulkanFactory = OMalloc<CVulkanWinGDIWindowFactory>(&gcMemoryAllocator, hInstance, hPrevInstance, nCmdShow, "WindowInputTester");
			if (pVulkanFactory->IsReady())
			{
				pNativeFactory = pVulkanFactory;
			}
			pVulkanFactory = NULL;
		}
		if (pNativeFactory.IsNull())
		{
			pNativeFactory = OMalloc<CWinGDIWindowFactory>(&gcMemoryAllocator, hInstance, hPrevInstance, nCmdShow, "WindowInputTester");
		}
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

