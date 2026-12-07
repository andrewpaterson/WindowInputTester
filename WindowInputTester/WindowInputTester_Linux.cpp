#ifdef LINUX_GNU
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "X11Lib/X11WindowFactory.h"
#include "X11Lib/X11Input.h"
#include "VulkanWindowLib/VulkanX11WindowFactory.h"
#include "WindowInputTesterApp.h"


//////////////////////////////////////////////////////////////////////////
//
// The window input tester on Linux.  Run from the WindowInputTester
// directory, the resources and WinInputLib's XML are found relative to it.
// -vulkan draws the window's canvases with Vulkan and presents through a
// swapchain (CommonLibraries' WindowLib/Vulkan.txt step 6), if there's a
// device that can; otherwise X11Lib's.
//
//////////////////////////////////////////////////////////////////////////
int main(int argc, char* argv[])
{
	bool	bResult;
	bool	bVulkan;
	int		i;

	InitWindowInputTesterGlobals();
	bVulkan = false;
	for (i = 1; i < argc; i++)
	{
		if (StringCompare(argv[i], "-vulkan") == 0)
		{
			bVulkan = true;
		}
	}

	{
		Ptr<CX11WindowFactory>	pNativeFactory;
		CX11Input				cX11Input;

		//Rooted while the tester runs.  Its windows hold it too, so it's freed after the last of them.
		pNativeFactory = CreateVulkanOrX11WindowFactory(bVulkan, &gcMemoryAllocator, (const char*)NULL);
		ORoot()->Add(pNativeFactory);
		bResult = pNativeFactory->IsOpen();
		if (bResult)
		{
			cX11Input.Init();
			pNativeFactory->SetInput(&cX11Input);

			bResult = RunWindowInputTesterApp(&pNativeFactory, &cX11Input, "../../CommonLibraries/Libraries/WinInputLib/xml");

			pNativeFactory->SetInput(NULL);
			cX11Input.Kill();
		}
		ORoot()->Remove(pNativeFactory);
		pNativeFactory = NULL;
	}

	KillWindowInputTesterGlobals();
	return bResult ? 0 : 1;
}


#endif // LINUX_GNU

