#ifndef __WINDOW_INPUT_TESTER_TICK_H__
#define __WINDOW_INPUT_TESTER_TICK_H__
#include "WindowLib/WindowTick.h"


class CWindowInputTesterTick : public CWindowTick
{
CONSTRUCTABLE(CWindowInputTesterTick);
DESTRUCTABLE(CWindowInputTesterTick);
protected:
	int							miSnapshotTicks;  //Ticks until the snapshot is saved, -1 once it has been.
	bool						mbPaintEveryTick;  //WINDOW_INPUT_TESTER_SLOW_PAINT_MS: the window is drawn again every tick.
	int64						miLongWorkAfter;  //WINDOW_INPUT_TESTER_LONG_WORK: when a tick works without coming back, -1 for never.
	int64						miLongWorkFor;  //And for how long, in milliseconds.

public:
	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;

protected:
	void	ReadMeasures(void);
	void	Measures(Ptr<CWindow> pWindow, int64 iTotalTimeInMillieconds);
};


#endif // __WINDOW_INPUT_TESTER_TICK_H__
