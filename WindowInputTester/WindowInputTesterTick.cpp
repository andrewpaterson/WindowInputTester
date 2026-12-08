#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Window.h"
#include "FileMenuListener.h"
#include "TabNameListener.h"
#include "WindowInputTesterTick.h"


#define WINDOW_INPUT_TESTER_SNAPSHOT_TICKS		10
#define WINDOW_INPUT_TESTER_SNAPSHOT_FILENAME	"Output" _FS_ "Snapshot.png"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterTick::Init(SWindowInputTesterDialogs* psDialogs)
{
	PreInit();

	CWindowTick::Init();
	miSnapshotTicks = WINDOW_INPUT_TESTER_SNAPSHOT_TICKS;
	mpsDialogs = psDialogs;
	ReadMeasures();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterTick::Class(void)
{
	CWindowTick::Class();
	U_Int32(miSnapshotTicks);
	U_Bool(mbPaintEveryTick);
	U_Int64(miLongWorkAfter);
	U_Int64(miLongWorkFor);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterTick::Free(void)
{
	CWindowTick::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Saves the window as a PNG once it has been drawn a few times, to check
// how it draws without looking at the screen.  The window stays open.
// Then shows any dialog asked for since the last tick.
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterTick::Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds)
{
	CFileUtil	cFileUtil;

	if (miSnapshotTicks >= 0)
	{
		if (miSnapshotTicks == 0)
		{
			cFileUtil.TouchDir(WINDOW_INPUT_TESTER_SNAPSHOT_FILENAME, true);
			SavePNG(pWindow->GetCanvas()->ReadPixels(), WINDOW_INPUT_TESTER_SNAPSHOT_FILENAME);
		}
		else
		{
			//The window would otherwise wait for input before the next tick.
			pWindow->Invalidate();
			pWindow->RequestTick(0);
		}
		miSnapshotTicks--;
	}

	Measures(pWindow, iTotalTimeInMillieconds);

	if (mpsDialogs->pcFileMenu)
	{
		mpsDialogs->pcFileMenu->ShowDialog();
	}
	if (mpsDialogs->pcTabNames)
	{
		mpsDialogs->pcTabNames->ShowDialog();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For CommonLibraries' WindowThreads.txt's measures:
// WINDOW_INPUT_TESTER_SLOW_PAINT_MS=n paints every tick, each paint kept
// busy n ms by the background (scene S3); WINDOW_INPUT_TESTER_LONG_WORK=
// after,for has one tick, after milliseconds, busy for milliseconds
// without coming back to the loop (scene S6).
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterTick::ReadMeasures(void)
{
	const char*	szSlow;
	const char*	szLong;
	long long	lliAfter;
	long long	lliFor;

	szSlow = getenv("WINDOW_INPUT_TESTER_SLOW_PAINT_MS");
	mbPaintEveryTick = (szSlow != NULL) && (atoi(szSlow) > 0);
	miLongWorkAfter = -1;
	miLongWorkFor = 0;
	szLong = getenv("WINDOW_INPUT_TESTER_LONG_WORK");
	if (szLong && (sscanf(szLong, "%lld,%lld", &lliAfter, &lliFor) == 2) && (lliAfter >= 0) && (lliFor > 0))
	{
		miLongWorkAfter = lliAfter;
		miLongWorkFor = lliFor;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowInputTesterTick::Measures(Ptr<CWindow> pWindow, int64 iTotalTimeInMillieconds)
{
	int64	iUntil;

	if (mbPaintEveryTick)
	{
		//Painted again at the window's next frame, and ticked after it.
		pWindow->Invalidate();
	}
	if (miLongWorkAfter >= 0)
	{
		if (iTotalTimeInMillieconds >= miLongWorkAfter)
		{
			iUntil = GetDebugMicroseconds() + miLongWorkFor * 1000;
			while (GetDebugMicroseconds() < iUntil)
			{
			}
			miLongWorkAfter = -1;
		}
		else
		{
			pWindow->RequestTick((uint32)(miLongWorkAfter - iTotalTimeInMillieconds));
		}
	}
}
