#ifndef __SLOW_CANVAS_DRAW_H__
#define __SLOW_CANVAS_DRAW_H__
#include "WindowLib/ClearCanvasDraw.h"


//The window's background, cleared as CClearCanvasDraw clears it after the CPU is kept busy for a time: a paint made
//slow on purpose, for CommonLibraries' WindowThreads.txt's measures (scene S3, WINDOW_INPUT_TESTER_SLOW_PAINT_MS).
class CSlowCanvasDraw : public CClearCanvasDraw
{
CONSTRUCTABLE(CSlowCanvasDraw);
DESTRUCTABLE(CSlowCanvasDraw);
protected:
	uint32	muiMilliseconds;

public:
	void	Init(ARGB32 sColour, uint32 uiMilliseconds);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
};


#endif // __SLOW_CANVAS_DRAW_H__
