#include "StandardLib/ClassDefines.h"
#include "SupportLib/ImageDraw.h"
#include "ShapeKeyDraw.h"


#define SHAPE_KEY_SIZE		0.32	//Of the shape's width and height, as a fraction of the key face's smaller side.
#define SHAPE_KEY_LINE		1.5		//Pixels wide.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeKeyDraw::Init(EKeyShape eShape)
{
	PreInit();

	CKeyDraw::Init();
	meShape = eShape;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeKeyDraw::Class(void)
{
	CKeyDraw::Class();
	U_Enum(meShape);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeKeyDraw::Free(void)
{
	CKeyDraw::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The lines are inside the shape's size.  The triangle points up with its
// middle height on the face's middle.  A chevron is the shape's size
// across and half of it deep, centred on the face's middle.
//
//////////////////////////////////////////////////////////////////////////
void CShapeKeyDraw::Draw(CImageDraw* pcDraw, CKeyboardCanvasDraw* pcKeyboardDraw, float64 fLeft, float64 fTop, float64 fRight, float64 fBottom)
{
	float64			x;
	float64			y;
	float64			fHalf;
	float64			fTriangleHalf;
	SFloat64Vec2	asPoints[4];
	CVectorPath		cPath;

	x = (fLeft + fRight) / 2;
	y = (fTop + fBottom) / 2;
	fHalf = fRight - fLeft;
	if (fBottom - fTop < fHalf)
	{
		fHalf = fBottom - fTop;
	}
	fHalf = (fHalf * SHAPE_KEY_SIZE - SHAPE_KEY_LINE) / 2;

	//Each shape's lines are one path, round capped and joined, so they're blended once where they meet.
	switch (meShape)
	{
	case KS_Circle:
		pcDraw->DrawRing(x, y, fHalf + SHAPE_KEY_LINE / 2, fHalf - SHAPE_KEY_LINE / 2, 0, 360);
		break;
	case KS_Triangle:
		fTriangleHalf = fHalf * 1.1547;  //An equilateral triangle as tall as the other shapes is 2/sqrt(3) as wide.
		asPoints[0].Init(x, y - fHalf);
		asPoints[1].Init(x + fTriangleHalf, y + fHalf);
		asPoints[2].Init(x - fTriangleHalf, y + fHalf);
		pcDraw->DrawPolyline(asPoints, 3, true, SHAPE_KEY_LINE, VC_Round, VJ_Round);
		break;
	case KS_Square:
		asPoints[0].Init(x - fHalf, y - fHalf);
		asPoints[1].Init(x + fHalf, y - fHalf);
		asPoints[2].Init(x + fHalf, y + fHalf);
		asPoints[3].Init(x - fHalf, y + fHalf);
		pcDraw->DrawPolyline(asPoints, 4, true, SHAPE_KEY_LINE, VC_Round, VJ_Round);
		break;
	case KS_Cross:
		asPoints[0].Init(x - fHalf, y - fHalf);
		asPoints[1].Init(x + fHalf, y + fHalf);
		asPoints[2].Init(x + fHalf, y - fHalf);
		asPoints[3].Init(x - fHalf, y + fHalf);
		cPath.Init();
		AddVectorStroke(&cPath, &asPoints[0], &asPoints[1], SHAPE_KEY_LINE / 2);
		AddVectorStroke(&cPath, &asPoints[2], &asPoints[3], SHAPE_KEY_LINE / 2);
		pcDraw->DrawPath(&cPath);
		cPath.Kill();
		break;
	case KS_Up:
		asPoints[0].Init(x - fHalf, y + fHalf / 2);
		asPoints[1].Init(x, y - fHalf / 2);
		asPoints[2].Init(x + fHalf, y + fHalf / 2);
		pcDraw->DrawPolyline(asPoints, 3, false, SHAPE_KEY_LINE, VC_Round, VJ_Round);
		break;
	case KS_Down:
		asPoints[0].Init(x - fHalf, y - fHalf / 2);
		asPoints[1].Init(x, y + fHalf / 2);
		asPoints[2].Init(x + fHalf, y - fHalf / 2);
		pcDraw->DrawPolyline(asPoints, 3, false, SHAPE_KEY_LINE, VC_Round, VJ_Round);
		break;
	case KS_Left:
		asPoints[0].Init(x + fHalf / 2, y - fHalf);
		asPoints[1].Init(x - fHalf / 2, y);
		asPoints[2].Init(x + fHalf / 2, y + fHalf);
		pcDraw->DrawPolyline(asPoints, 3, false, SHAPE_KEY_LINE, VC_Round, VJ_Round);
		break;
	case KS_Right:
		asPoints[0].Init(x - fHalf / 2, y - fHalf);
		asPoints[1].Init(x + fHalf / 2, y);
		asPoints[2].Init(x - fHalf / 2, y + fHalf);
		pcDraw->DrawPolyline(asPoints, 3, false, SHAPE_KEY_LINE, VC_Round, VJ_Round);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EKeyShape CShapeKeyDraw::GetShape(void) { return meShape; }
