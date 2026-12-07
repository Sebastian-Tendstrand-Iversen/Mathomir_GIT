/*****************************************  The MIT License ***********************************************

Copyright  2017, Danijel Gorupec

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and 
associated documentation files (the "Software"), to deal in the Software without restriction, including 
without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the
following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial
portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT 
LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN 
NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, 
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE 
OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

*********************************************************************************************************/

#pragma once
//declarations shared by the files that implement CExpression

#include "StdAfx.h"
#include "Mathomir.h"
#include "mainfrm.h"
#include "popupmenu.h"
#include "math.h"
#include "float.h"
#include "toolbox.h"
#include ".\expression.h"
#include "drawing.h"
#include "MathomirDoc.h"
#include "MathomirView.h"
extern CToolbox *Toolbox;
extern char XMLFileVersion; //defines XML file version when loading/saving files
extern char IsWindowOutOfFocus;
extern CElement *SelectedTab;
extern char QuickTypeUsed;
extern CMathomirView *pMainView;
extern int NumSelectedObjects;
extern int RepaintViewTimer;
extern int GuidlinesFirstPass;
bool CheckForGuidlines(int i,int AbsoluteX, int AbsoluteY, int show_range);
void PaintGuidlines(CDC *DC, int AbsoluteY);
void CheckForExtendedGuidlines(int AbsoluteY);
extern int EasycastListStart;
extern char TextControlboxMode;
extern unsigned char is_call_from_ploter;
extern int SelectedGuidelineType;
extern int GuidlineElement;
extern int GuidlineClearTimer;
extern int SizeNerbyList;
int IsCharacterHigh(char ch, char font);
int IsCharacterLow(char ch, char font);
extern int KeyboardIndexMode;
extern int KeyboardExponentMode;
extern CExpression *AutocompleteSource;
extern int AutocompletePoints;
extern int AutocompleteTriggered;
extern char TouchMouseMode;
extern char DisableMultitouch;
extern int CalcStructuralChecksumOnly;
extern const char *FunctionListString;
struct LIST_OF_KNOWN_FUNCTIONS
{
	char type;
	char oper;
	char name[10];
};
extern const struct LIST_OF_KNOWN_FUNCTIONS ListOfKnownFunctions[];

const char *GetCommandFromCreationCode(short CreationCode);
extern unsigned char CursorBlinkState;
extern unsigned char OperatorLevelTable[256];
#define GetOperatorLevel(x) ((int)OperatorLevelTable[(unsigned char)(x)])
extern CExpression *TheKeyboardClipboard;
#ifdef PROFILE_ON

	typedef struct
	{
		unsigned int cnt;
		unsigned int time;
		int atime;
		unsigned int from[20];
	} tProfiler;

	struct PROFILER_DATA
	{
		tProfiler OVERALL;
		tProfiler Compute;
		tProfiler FactorizeExpression;
		tProfiler Polynomize;
		tProfiler ExecuteComputation;
		tProfiler MultiplyElements;
		tProfiler CompareExpressions;
		tProfiler ComputeFraction;
		tProfiler ComputeRoot;
		tProfiler ComputeExponent;
		tProfiler ComputeLog;
		tProfiler DividePolynome;
		tProfiler ExtractVariables;
		tProfiler StrikeoutCommonFactors;		
		tProfiler StrikeoutRemove;
	};
	extern PROFILER_DATA PROFILER;

	extern tProfiler *profiler_last_timed;
#define PROFILE_CNT(x) tProfiler *profilerid=NULL;((x)->cnt)++;
#define PROFILE_TIME(x) tProfiler *profilerid=x;DWORD profiler_start=GetTickCount();\
	if (profiler_last_timed) ((x)->from)[(((char*)profiler_last_timed-(char*)&PROFILER)/sizeof(tProfiler))]++;\
	((x)->cnt)++;\
	tProfiler *profiler_caller=profiler_last_timed;\
	profiler_last_timed=x;
#define xreturn(x) {tProfiler *tp=(tProfiler*)&PROFILER;int profilerretval=(x);\
	if (profilerid)\
	{\
		int delta=GetTickCount()-profiler_start;\
		profilerid->time+=delta;profilerid->atime+=delta;\
		if (profiler_caller) profiler_caller->atime-=delta;\
		profiler_last_timed=profiler_caller;\
	}\
	return profilerretval;}

#else
#define PROFILE_CNT(x)
#define PROFILE_TIME(x)
#define xreturn(x) return x
#endif
extern short CElementInitType; //passed through global variable for speed
extern CObject *CElementInitPaternalExpression; //passed through global variable for speed
extern CExpression* ClipboardExpression;
extern CExpression* prevClipboardExpression;
extern int PrintRendering;
extern PopupMenu *Popup;
extern RECT TheClientRect; 
