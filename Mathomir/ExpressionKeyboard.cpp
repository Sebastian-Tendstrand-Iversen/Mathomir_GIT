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

#include "StdAfx.h"
#include "ExpressionInternal.h"

//extern int DisableAutocomplete;
char lastkeystrokes[12];
int lastkeystrokeselm[12];
char prevEmptyBoxType=-1;
CExpression *previouslyEditedExpression;
//called when it is needed to start keyboard entry
#pragma optimize("s",on)
int CExpression::KeyboardStart(CDC* DC, short zoom)
{
	if (DC==NULL) return 0;
	if (zoom<5) zoom=5;
	if (zoom>5000) zoom=5000;
	//m_Selection tels us where to start keyboard entry
	prevEmptyBoxType=-1;

	if (((m_IsRowInsertion) || (m_IsColumnInsertion)) && (m_Selection==0))
	{
		if ((m_IsColumnInsertion) && (m_RowSelection<=m_MaxNumRows) && (m_ColumnSelection<=m_MaxNumColumns) && (m_MaxNumColumns<50))
		{
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("insert column",20300);
			InsertMatrixColumn(m_ColumnSelection);
			AdjustMatrix();
			m_Selection=FindMatrixElement(m_RowSelection,m_ColumnSelection,1)+1;
		}
		if ((m_IsRowInsertion) && (m_RowSelection<=m_MaxNumRows) && (m_ColumnSelection<=m_MaxNumColumns) && (m_MaxNumRows<50))
		{
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("row spacer",20301);
			InsertMatrixRow(m_RowSelection);
			AdjustMatrix();
			m_Selection=FindMatrixElement(m_RowSelection,m_ColumnSelection,1)+1;
		}
	}

	//unselect any selection
	int found_selection=0;
	tDocumentStruct *ds=TheDocument;
	for (int i=0;i<NumDocumentElements;i++,ds++)
		if (ds->MovingDotState==3) 
		{
			ds->MovingDotState=0;found_selection=1;
			if (ds->Object)
			{
				if (ds->Type==1) ((CExpression*)ds->Object)->DeselectExpression();
				if (ds->Type==2) ((CDrawing*)ds->Object)->SelectDrawing(0);
			}
		}
	if (found_selection) {NumSelectedObjects=0;pMainView->InvalidateRect(NULL,0);pMainView->UpdateWindow();}
	


	CElement *elm=this->DecodeInternalInsertionPoint();
	if (elm)
	{
		m_IsKeyboardEntry=elm->GetPaternalPosition()+1;
		int i;
		int t=this->GetActualFontSize(zoom)/16;
		int tt=m_InternalInsertionPoint;
		if (tt==1) tt=0;
		for (i=0;i<(int)strlen(elm->Data1);i++)
			if (elm->Data3[i]+t>=tt) break;
		m_KeyboardCursorPos=i;
		short l,a,b;
		CalculateSize(DC,zoom,&l,&a,&b);
		previouslyEditedExpression=NULL;
	}
	else
	{
		if (m_Selection<0) return 0;
		if (m_Selection==0x7FFF) return 0;
		if (m_Selection>m_NumElements+1) return 0;

		int start_pos=m_Selection;
		if (start_pos==0) start_pos=1;
		//We are going to create an empty variable
		if (!InsertEmptyElement(start_pos-1,1,0)) return 0;
		//recalculate
		short l,a,b;
		CalculateSize(DC,zoom,&l,&a,&b);
		m_IsKeyboardEntry=start_pos;
		m_KeyboardCursorPos=0;
		previouslyEditedExpression=NULL;
	}

	m_ModeDefinedAt=0;

	//deleting clipboard
	if (ClipboardExpression)
	{
		delete ClipboardExpression;
		ClipboardExpression=0;
	}

	if (KeyboardEntryObject)
	{
		HCURSOR hc=theApp.LoadCursor(IDC_CURSOR_TEXT);
		SetCursor(hc);
	
	}	
	if ((UseToolbar) && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

	AutocompleteSource=NULL;
	Autocomplete(0);

	return 1;
}

/*
void CExpression::StoreBackspaceStorage()
{
	//call this function when temporary backspace storage needs to be transfered to the stack-clipboard

	if (BackspaceStorage)
	{
		int N1=BackspaceStorage->m_NumElements-this->m_NumElements;
		int any_deleted=0;

		for (int i=0;i<m_IsKeyboardEntry-1;i++,any_deleted=1)
			BackspaceStorage->DeleteElement(0);

		int N2=BackspaceStorage->m_NumElements-N1-1;
		for (int i=0;i<N2;i++,any_deleted=1)
			BackspaceStorage->DeleteElement(N1+1);

		for (int i=0;i<BackspaceStorage->m_NumElements;i++)
			if (((BackspaceStorage->m_pElementList+i)->Type==1) && ((BackspaceStorage->m_pElementList+i)->pElementObject->Data1[0]==0))
			{
				BackspaceStorage->DeleteElement(i);
				i--;
			}
		if (any_deleted)
			BackspaceStorage->m_ParenthesesFlags=0;

		BackspaceStorage->AddToStackClipboard(0);
		delete BackspaceStorage;
		BackspaceStorage=NULL;
		BackspaceStorageOriginal=NULL;
	}
}
*/

#pragma optimize("s",on)
int CExpression::KeyboardStop(void)
{
	static char is_inside;
	if (KeyboardEntryBaseObject)
	if (KeyboardEntryBaseObject-TheDocument<NumDocumentElements)
	if (KeyboardEntryBaseObject->Type==1)
	{
		//if ((KeyboardEntryObject) && (BackspaceStorage)) ((CExpression*)KeyboardEntryObject)->StoreBackspaceStorage();

		CExpression *e=((CExpression*)KeyboardEntryBaseObject->Object);
		if ((e->m_NumElements>1) && 
			((e->m_pElementList+e->m_NumElements-1)->Type==2) && 
			(((e->m_pElementList+e->m_NumElements-1)->pElementObject->Data1[0]==(char)0xFF)))
				e->DeleteElement(e->m_NumElements-1); //remove the last element if it is the newline element
	}

	//m_IsKeyboardEntry contains ordinal number (with offset +1) of the element that 
	//is being edited. The edited element can only be variable (type==1)
	if ((m_IsKeyboardEntry<=0) || (m_IsKeyboardEntry>m_NumElements)) {AdjustMatrix();return 0;}

	if (this==(CExpression*)KeyboardEntryObject)
	{
		//we cannot call DeselectExpression because we only need to deselect the keyboard selections
		for (int i=0;i<m_NumElements;i++) 
			if ((m_pElementList+i)->IsSelected==2)
				(m_pElementList+i)->IsSelected=0;
	}

	tElementStruct *theElement;
	theElement=m_pElementList+m_IsKeyboardEntry-1;

	if (theElement->pElementObject==NULL) {m_IsKeyboardEntry=0;return 0;} //element not defined
	if (theElement->Type!=1) {m_IsKeyboardEntry=0;return 0;} //not variable

	if (!is_inside)
	if ((KeyboardEntryBaseObject) && (KeyboardEntryObject) &&(theElement->pElementObject) && (theElement->pElementObject->m_Text==0) && ((theElement->pElementObject->Data1[0]=='\'') || (theElement->pElementObject->Data1[0]=='\\')))
	{
		if ((m_KeyboardCursorPos==strlen(theElement->pElementObject->Data1)) && (m_KeyboardCursorPos>1))
		{
			//resolving multiletter variables (start with apostrophe) and commands (start with backslash)
			CDC *DC=pMainView->GetDC();
			this->ResolveKnownFunctions(DC,ViewZoom,' ',0,0,0,theElement);
			pMainView->ReleaseDC(DC);
			is_inside=1;
			int rval=((CExpression*)KeyboardEntryObject)->KeyboardStop();
			is_inside=0;
			return rval;
		}
	}

	CElement *EditedVariable=theElement->pElementObject;
	bool IsEditedVariableEmpty=(strlen(EditedVariable->Data1)==0)?1:0;

	if (IsEditedVariableEmpty)
	{
		DeleteElement(m_IsKeyboardEntry-1);
		if (m_Selection>m_IsKeyboardEntry)  m_Selection--;
	}

	m_IsKeyboardEntry=0;
	m_KeyboardCursorPos=0;
	AdjustMatrix();


	if ((KeyboardEntryBaseObject) && (KeyboardEntryBaseObject-TheDocument<NumDocumentElements))
	{
		if (KeyboardEntryBaseObject->Type==1)
		{
			
			short l,a,b;
			CDC *DC=pMainView->GetDC();
			((CExpression*)KeyboardEntryBaseObject->Object)->CalculateSize(DC,ViewZoom,&l,&a,&b);
			pMainView->ReleaseDC(DC);
		}
	}
	return 1;
}

extern int IsALTDown;
extern int IsSHIFTALTDown;
extern int IsSHIFTDown;
//extern char IsSHIFTJustPressed;

CExpression *TempPopupExpression;
#pragma optimize("s",on)
int CExpression::KeyboardPopupClosed(int user_param,int exit_code)
{
	if (TempPopupExpression==NULL) return 0;

	if (user_param==0) // the ?? sequence was used to open popup menu
	{
		int pos=m_IsKeyboardEntry-1;
		if ((pos) && (exit_code))
		{
			if (TempPopupExpression->m_pElementList->Type)
			for (int ii=0;ii<TempPopupExpression->m_NumElements;ii++)
				InsertElement(TempPopupExpression->m_pElementList+ii,pos++);
		}
		if (((m_pElementList+pos)->Type!=1) || ((m_pElementList+pos)->pElementObject->Data1[0]))
			InsertEmptyElement(pos,1,0,Toolbox->GetFormattingColor());
		m_IsKeyboardEntry=pos+1;
		short l,a,b;
		CDC *DC=pMainView->GetDC();
		this->CalculateSize(DC,ViewZoom,&l,&a,&b);
		pMainView->ReleaseDC(DC);
		pMainView->ScrollCursorIntoView();
	}
	else //enter after keyboard selection was used to open popup menu
	{
		if (TempPopupExpression->m_pElementList->Type)
		{
			int tmp=m_NumElements; 
			for (int ii=0;ii<tmp;ii++)
				DeleteElement(0);
			for (int ii=0;ii<TempPopupExpression->m_NumElements;ii++)
				InsertElement(TempPopupExpression->m_pElementList+ii,ii);

			tmp=user_param;
			if (tmp>0)
			{
				this->InsertEmptyElement(tmp-1,1,0,Toolbox->GetFormattingColor());
				m_IsKeyboardEntry=tmp;
			}
			else if (tmp<0)
			{
				tmp=-tmp;			
				tmp=m_NumElements-tmp+1;
				if ((tmp>=0) && (tmp<=this->m_NumElements))
				{
					this->InsertEmptyElement(tmp,1,0,Toolbox->GetFormattingColor());
					m_IsKeyboardEntry=tmp+1;
				}
			}
			m_KeyboardCursorPos=0;
		}
	}
	delete TempPopupExpression;
	TempPopupExpression=NULL;
	return 1;
}

//removes variable if empty or replaces it with the dummy
int CExpression::RemoveEmptyVariable(CDC *DC, tElementStruct *theElement, char no_recomputation)
{
	if (theElement->pElementObject->Data1[0]==0) 
	{
		CExpression *parent=NULL;
		if (theElement->pElementObject) parent= (CExpression*)theElement->pElementObject->m_pPaternalExpression;

		int prev_type=11;
		int aft_type=11;
		if (m_IsKeyboardEntry>1) prev_type=(m_pElementList+m_IsKeyboardEntry-2)->Type;
		if (m_IsKeyboardEntry<m_NumElements) aft_type=(m_pElementList+m_IsKeyboardEntry)->Type;
		if (((prev_type==11) || (prev_type==12)) && ((aft_type==11) || (aft_type==12)))
		{
			DeleteElement(m_IsKeyboardEntry-1);
			InsertEmptyElement(m_IsKeyboardEntry-1,0,0);  //turn it into dummy object

			if (parent)
			{
				short l,a,b;
				parent->CalculateSize(DC,ViewZoom,&l,&a,&b);
			}
			return 0;
		}
		else
		{
			DeleteElement(m_IsKeyboardEntry-1);
			if (!no_recomputation)
			if (parent)
			{
				short l,a,b;
				if (parent->m_pPaternalExpression) parent=parent->m_pPaternalExpression;
				parent->CalculateSize(DC,ViewZoom,&l,&a,&b);
			}
			return 1;
		}
	}
	return 0;
}

char InhibitAllKeyHandling=0;

//this function searches above and suggest the length of the TAB spacer (to make it aligned with the tab spacer in the previous row)
//returns the number of tabs inserted
int CExpression::InsertTabSpacer(int position, char stop_on_equality)
{
	if (position<0) return 0;
	if (position>m_NumElements) return 0;

	int orig_position=position;

	if (InhibitAllKeyHandling)
	{
		InsertEmptyElement(position,2,9);
		return 1;
	}
	//if the tab is not at the beginning of a line, then we suggest a standard tab len=0
	if ((position!=0) &&
		((m_pElementList+position-1)->Type!=11) &&
		((m_pElementList+position-1)->Type!=12) &&
		(((m_pElementList+position-1)->Type!=2) || ((m_pElementList+position-1)->pElementObject->Data1[0]!=(char)0xFF)))
	{
		InsertEmptyElement(position,2,9);
		return 1;
	}

	CExpression *exp=this;

	if (position) 
		position--;
	else if ((this->m_MaxNumColumns==1) && (this->m_MaxNumRows==1) && (KeyboardEntryBaseObject) && (KeyboardEntryBaseObject->Type==1))
	{
		//we are at the beginning of an object - check if there is another object just above us
		int mindelta=0x7FFFFFFF;
		int ffound=-1;
		for (int i=0;i<NumDocumentElements;i++)
			if (KeyboardEntryBaseObject!=TheDocument+i)
			{
				if (TheDocument[i].absolute_X==KeyboardEntryBaseObject->absolute_X)
				{
					int delta=KeyboardEntryBaseObject->absolute_Y-KeyboardEntryBaseObject->Above-(TheDocument[i].absolute_Y+TheDocument[i].Below);
					if ((delta>0) && (delta<mindelta)) {mindelta=delta;ffound=i;}
				}
			}
			if ((ffound!=-1) && (mindelta<this->m_FontSize/3))
		{
			//we found an object just above our own object
			exp=(CExpression*)TheDocument[ffound].Object;
			position=exp->m_NumElements;
			
		}

	}

	//the tab is going to be placed at the beginning of a line, search line above it and determine the tab length
	int found_equality=0;
	while ((position>0) &&
		((exp->m_pElementList+position-1)->Type!=11) &&
		((exp->m_pElementList+position-1)->Type!=12) &&
		(((exp->m_pElementList+position-1)->Type!=2) || ((exp->m_pElementList+position-1)->pElementObject->Data1[0]!=(char)0xFF)))
	{
		if (((exp->m_pElementList+position)->Type==2) && ((position<orig_position-2) || (exp!=this)))
		{
			char cc=(exp->m_pElementList+position)->pElementObject->Data1[0];
			if ((cc=='=') || (cc=='<') || (cc=='>') || (cc==(char)0xB9) || (cc==(char)0xA3) || (cc==(char)0xB3) || (cc==1) || (cc==2)) found_equality=position+1;
		}
		position--;
	}

	if ((exp->m_pElementList+position)->Type==2)
	{
		//if the very first operator in the line is equality, then we are not aligning to equality (no tab insertion)
		char cc=(exp->m_pElementList+position)->pElementObject->Data1[0];
		if ((cc=='=') || (cc=='<') || (cc=='>') || (cc==(char)0xB9) || (cc==(char)0xA3) || (cc==(char)0xB3) || (cc==1) || (cc==2)) found_equality=0;
	}

	int cnt=0;
	while (((exp->m_pElementList+position)->Type==2) && ((exp->m_pElementList+position)->pElementObject->Data1[0]==9))
	{
		InsertEmptyElement(position,1,0,Toolbox->GetFormattingColor());DeleteElement(position); //dirty trick to prevent memory re-reservation during next instruction
		InsertElement(exp->m_pElementList+position,orig_position);
		position++;
		orig_position++;
		cnt++;
		
	}
	if ((cnt==0) && (stop_on_equality) && (found_equality))
	{
		found_equality--;
		int ActualSize=this->GetActualFontSize(ViewZoom);
		int x=(exp->m_pElementList+found_equality)->X_pos*10/ActualSize-4;
		if (x<2) x=2;
	
		while (x>0)
		{
			int tt=x;
			if (tt>255) tt=255;
			InsertEmptyElement(orig_position,2,9);
			(this->m_pElementList+orig_position)->pElementObject->Data1[3]=(char)tt;
			orig_position++;
			x-=tt;
			x-=3;
			cnt++;
		}
		
	}
	if ((cnt==0) && (stop_on_equality==0))
	{
		//inserting standard tab
		InsertEmptyElement(orig_position,2,9);
		return 1;
	}
	return cnt;
}


char InhibitParentheseMerging=0;
extern char IsSpacebarOnlyHit;

#pragma optimize("s",on)
int CExpression::ResolveKnownFunctions(CDC* DC, short zoom, UINT nChar, UINT nRptCnt, UINT nFlags,int fcolor, tElementStruct *theElement)
{
	char IsText=0;
	if (theElement->pElementObject) IsText=theElement->pElementObject->m_Text;

	if (theElement->Type!=1) return 0; //crashes without this line - strange
	if (InhibitAllKeyHandling) return 0;

	if ((theElement->pElementObject->Data1[0]=='\'')  &&
		(theElement->pElementObject->Data1[1]>'\'') &&
		(IsText==0))
	{	
		//special handling - if a variable begins with the ' then, the ' is deleted
		//this is used in simple and very simple variable mode to write down long variable names
		int meas=0;
		if (theElement->pElementObject->IsMeasurementUnit()) meas=1;
		memmove(theElement->pElementObject->Data1,theElement->pElementObject->Data1+1,23);
		memmove(theElement->pElementObject->Data2,theElement->pElementObject->Data2+1,23);
		if (meas) theElement->pElementObject->m_VMods=0x10;
		m_KeyboardCursorPos--;
		return 1;
	}




	//predefined commands
	if (strnicmp(theElement->pElementObject->Data1,"\\big",5)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		this->ChangeFontSize((float)(1.2));
		return 2;
	}
	if (strnicmp(theElement->pElementObject->Data1,"\\bbig",6)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		this->ChangeFontSize((float)(1.2*1.2*1.2));
		return 2;
	}
	if (strnicmp(theElement->pElementObject->Data1,"\\small",7)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		if (m_FontSize>50) this->ChangeFontSize((float)(1/1.2));
		return 2;
	}

	//headlines \h1, \h2, \h3
	if ((strnicmp(theElement->pElementObject->Data1,"\\h",2)==0) &&
		(theElement->pElementObject->Data1[2]>='1') &&
		(theElement->pElementObject->Data1[2]<='3') &&
		(theElement->pElementObject->Data1[3]==0))
	{
		theElement->pElementObject->Data1[0]=0;
		float fontsize=(float)(250.0/(float)this->m_FontSize);
		int size=theElement->pElementObject->Data1[2];
		if (size=='2') fontsize=(float)(207.4/(float)this->m_FontSize);
		if (size=='3') fontsize=(float)(144.0/(float)this->m_FontSize);
		fontsize=fontsize*(float)DefaultFontSize/(float)100.0;
		this->m_KeyboardCursorPos=0;
		this->ChangeFontSize(fontsize);
		theElement->pElementObject->m_Text=1;
		this->m_ModeDefinedAt=0x4001;
		this->m_IsHeadline=size-'0';
		Toolbox->InvalidateRect(NULL,0);
		return 2;
	}
	
	if (strnicmp(theElement->pElementObject->Data1,"\\red",5)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		this->m_Color=1;
		return 2;
	}
	if (strnicmp(theElement->pElementObject->Data1,"\\green",7)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		this->m_Color=2;
		return 2;
	}
	if (strnicmp(theElement->pElementObject->Data1,"\\blue",6)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		this->m_Color=3;
		return 2;
	}
	if (strnicmp(theElement->pElementObject->Data1,"\\gray",6)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		this->m_Color=4;
		return 2;
	}
	if (strnicmp(theElement->pElementObject->Data1,"\\black",7)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		this->m_Color=0;
		return 2;
	}
	if (strnicmp(theElement->pElementObject->Data1,"\\vert",5)==0)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		CExpression *parent=this;
		while (parent->m_pPaternalExpression) parent=parent->m_pPaternalExpression;
		parent->m_IsVertical=(parent->m_IsVertical)?0:1;
		return 2;
	}
	/*if ((strnicmp(theElement->pElementObject->Data1,"\\text",5)==0)
		&& (this->m_NumElements==1) && (this->m_pPaternalExpression==NULL)) //this is special handling for empty only (otherwise from table)
	{
		theElement->pElementObject->Data1[0]=0;
		this->m_KeyboardCursorPos=0;
		theElement->pElementObject->m_Text=1;
		Toolbox->InvalidateRect(NULL,0);
		this->m_ModeDefinedAt=0x4001;
		return 2;
	}*/

	if ((strcmp(theElement->pElementObject->Data1,"\\dx")==0) ||
		(strcmp(theElement->pElementObject->Data1,"\\dy")==0) ||
		(strcmp(theElement->pElementObject->Data1,"\\dz")==0) ||
		(strcmp(theElement->pElementObject->Data1,"\\dt")==0))
	{
		char t=theElement->pElementObject->Data1[2];
		char f;
		if (Toolbox->m_FontModeSelection==0) f=Toolbox->GetUniformFormatting(); else f=Toolbox->GetMixedFormatting(t,0);
		DeleteElement(m_IsKeyboardEntry-1);
		InsertEmptyElement(m_IsKeyboardEntry-1,6,23,fcolor);
		CExpression *b=(CExpression*)((m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression1);
		b->InsertEmptyElement(0,1,t,fcolor);
		b->m_pElementList->pElementObject->Data2[0]=f;
		InsertEmptyElement(m_IsKeyboardEntry,1,0,fcolor);
		m_IsKeyboardEntry++;
		m_KeyboardCursorPos=0;
		return 1;
	}
	if ((strcmp(theElement->pElementObject->Data1,"\\ddx")==0) ||
		(strcmp(theElement->pElementObject->Data1,"\\ddy")==0) ||
		(strcmp(theElement->pElementObject->Data1,"\\ddz")==0) ||
		(strcmp(theElement->pElementObject->Data1,"\\ddt")==0))
	{
		char t=theElement->pElementObject->Data1[3];
		char f;
		if (Toolbox->m_FontModeSelection==0) f=Toolbox->GetUniformFormatting(); else f=Toolbox->GetMixedFormatting(t,0);

		DeleteElement(m_IsKeyboardEntry-1);
		InsertEmptyElement(m_IsKeyboardEntry-1,4,'d',fcolor);
		CExpression *b=(CExpression*)((m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression2);
		b=(CExpression*)b->m_pElementList->pElementObject->Expression1;
		b->InsertEmptyElement(0,1,t,fcolor);
		b->m_pElementList->pElementObject->Data2[0]=f;
		b=(CExpression*)((m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression1);
		b=(CExpression*)b->m_pElementList->pElementObject->Expression1;
		KeyboardRefocus(b,0);
		return 2;
	}
	if ((strnicmp(theElement->pElementObject->Data1,"\\func",5)==0) &&
		(strnicmp(theElement->pElementObject->Data1,"\\function",9)!=0))
	{
		char tmp[25];
		memcpy(tmp,theElement->pElementObject->Data1,24);
		tmp[23]=0;
		char greek=0;if ((theElement->pElementObject->Data2[5]&0xE0)==0x60) greek=1;

		{
			//check if the command is in form \funcGreek['] (examples: \funcEpsilon, \funcpi'')
			int jj=(int)strlen(tmp)-1;
			while ((jj>0) && (tmp[jj]=='\'')) jj--;
			jj-=4;
			int ii=0;

			if (jj>1)
			while (ListOfKnownFunctions[ii].type)
			{
				if ((strnicmp(ListOfKnownFunctions[ii].name,tmp+5,jj)==0) && (ListOfKnownFunctions[ii].type==1))
				{
					int x=(int)strlen(tmp)-jj-5;
					if (tmp[5]<='Z') tmp[5]=ListOfKnownFunctions[ii].oper-32; else tmp[5]=ListOfKnownFunctions[ii].oper;
					memset(tmp+6,0,24-6);
					memset(tmp+6,'\'',x);
					greek=1;
					break;
				}
				ii++;
			}
		}
		CExpression *b=((CExpression*)theElement->pElementObject->m_pPaternalExpression);
		int i;
		for (i=0;i<b->m_NumElements;i++)
			if ((b->m_pElementList+i)==theElement) break;
		b->DeleteElement(i);
		b->InsertEmptyElement(i,6,'f',fcolor);
		if ((tmp[5]==0) || (tmp[5]=='\''))
		{
			memmove(tmp+5,tmp+1,8);tmp[13]=0;
		}
		else if (greek) (b->m_pElementList+i)->pElementObject->Data2[0]=0x60;
		strcpy((b->m_pElementList+i)->pElementObject->Data1,tmp+5);
		CExpression *arg=(CExpression*)(b->m_pElementList+i)->pElementObject->Expression1;
		if ((nChar!='(') && (nChar!='[') && (nChar!='{'))
			if (strlen((b->m_pElementList+i)->pElementObject->Data1)<=1) 
			{
				arg->m_ParenthesesFlags=1;
			}
		KeyboardRefocus(arg,0);
		arg->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
		return 2;
		
	}


	if (strnicmp(theElement->pElementObject->Data1,"\\unit",5)==0)
	{
		char tmp[25];
		memcpy(tmp,theElement->pElementObject->Data1,24);
		tmp[23]=0;
		CExpression *b=((CExpression*)theElement->pElementObject->m_pPaternalExpression);
		int i;
		for (i=0;i<b->m_NumElements;i++)
			if ((b->m_pElementList+i)==theElement) break;
		b->DeleteElement(i);
		b->InsertEmptyElement(i,1,'u',fcolor);
		if (tmp[5]==0)
		{
			memmove(tmp+5,tmp+1,8);tmp[13]=0;
		}
		strcpy((b->m_pElementList+i)->pElementObject->Data1,tmp+5);
		//((b->m_pElementList+i)->pElementObject->Data2[0])&=0xE3;
		((b->m_pElementList+i)->pElementObject->m_VMods)=0x10;

		i++;
		InsertEmptyElement(i,1,0,fcolor);
		this->m_IsKeyboardEntry=i+1;
		this->m_KeyboardCursorPos=0;
		this->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
		return 2;
	}

	//comands from list
	int ii=0;
	if (theElement->pElementObject->Data1[0]=='\\')
	if ((theElement->pElementObject->Data2[1]&0xE0)!=0x60)
	while (ListOfKnownFunctions[ii].type)
	{
		char cch=theElement->pElementObject->Data1[1];
		char tmpdata[24];
		memcpy(tmpdata,theElement->pElementObject->Data1+1,23);		
		int num_markings=0;
		int ll=(int)strlen(tmpdata)-1;
		if (tmpdata[0]!='\'')
		{
			while ((ll>0)  && (tmpdata[ll]=='\'')) {ll--;num_markings++;}
			tmpdata[ll+1]=0;
		}

		if (((stricmp(ListOfKnownFunctions[ii].name,tmpdata)==0) && (ListOfKnownFunctions[ii].type==1) && (ll>1)) ||
			(strcmp(ListOfKnownFunctions[ii].name,theElement->pElementObject->Data1+1)==0) ||
			((strcmp(ListOfKnownFunctions[ii].name,theElement->pElementObject->Data1+1)==0) && (ListOfKnownFunctions[ii].type>=100)) ||
			((stricmp(ListOfKnownFunctions[ii].name,theElement->pElementObject->Data1+1)==0) && (ListOfKnownFunctions[ii].type<100) && (ll>1)) ||
			((strcmp(ListOfKnownFunctions[ii].name,theElement->pElementObject->Data1+2)==0) &&
				(ListOfKnownFunctions[ii].type==100) &&
				((cch=='p') || (cch=='n') || (cch=='u') || (cch=='m') || (cch=='c') || (cch=='d') ||
				((cch=='h') || (cch=='k') || (cch=='M') || (cch=='G') || (cch=='T')))))
		{
			if ((ListOfKnownFunctions[ii].type==100) || 
				(ListOfKnownFunctions[ii].type==101))
			{
				if (nChar=='(') goto resolve_known_functions_nounit;
				if (nChar=='_') goto resolve_known_functions_nounit;
			}
			if (ListOfKnownFunctions[ii].type==100)
			{
				//we don't allow all prefiexes in all cases
				if ((strcmp(ListOfKnownFunctions[ii].name,"t")==0) && //tonne (never with smaller prefixes)
					((cch=='p') || (cch=='n') || (cch=='u') || (cch=='m') || (cch=='c') || (cch=='d')))
					goto resolve_known_functions_nounit;
				if (((strcmp(ListOfKnownFunctions[ii].name,"m")) && (strcmp(ListOfKnownFunctions[ii].name,"g"))) &&
					((cch=='c') || (cch=='d')))
					goto resolve_known_functions_nounit;
			}

			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("command entry",20302);
			//we found known function

			DeleteElement(m_IsKeyboardEntry-1);

			if ((ListOfKnownFunctions[ii].type==100) || 
				(ListOfKnownFunctions[ii].type==101))
			{
				//physical units
				InsertEmptyElement(m_IsKeyboardEntry-1,1,'u',fcolor);
				tElementStruct *tsss=m_pElementList+m_IsKeyboardEntry-1;
				if (strcmp(tmpdata+strlen(tmpdata)-3,"ohm")==0)
				{
					tmpdata[strlen(tmpdata)-3]=1;
					tmpdata[strlen(tmpdata)-2]=0;
				}
				if ((strcmp(tmpdata,"deg")==0) || (strcmp(tmpdata,"\'\'\'")==0))
				{
					tmpdata[0]=(char)0xB0;
					tmpdata[1]=0;
				}
				if ((strcmp(tmpdata,"degC")==0) || (strcmp(tmpdata,"\'\'\'C")==0) || (strcmp(tmpdata,"\'C")==0)) //degree celsius
				{
					tmpdata[0]=(char)0xB0;
					tmpdata[1]='C';
					tmpdata[2]=0;
				}

				if (strcmp(tmpdata,"mn")==0) //minute
				{
					strcpy(tmpdata,"min");
				}

				if (strcmp(tmpdata,"Nm")==0) // Nm
				{
					strcpy(tsss->pElementObject->Data1,"N");
					tsss->pElementObject->m_VMods=0x10;
					InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
					tsss=m_pElementList+m_IsKeyboardEntry-1;
					strcpy(tmpdata,"m");
				}
				if (strcmp(tmpdata,"Ns")==0) // Ns
				{
					strcpy(tsss->pElementObject->Data1,"N");
					tsss->pElementObject->m_VMods=0x10;
					InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
					tsss=m_pElementList+m_IsKeyboardEntry-1;
					strcpy(tmpdata,"s");
				}
				{
					for (int iii=0;iii<(int)strlen(tmpdata)+1;iii++)
					{
						char chc=tmpdata[iii];
						unsigned char fnt=0x00;
						if (chc==1) {chc='W';fnt=0x60;} //ohm->omega
						if (chc==0xB0) {chc=(char)0xB0;fnt=(unsigned char)0x70;} //degree

						if ((ListOfKnownFunctions[ii].type==100) && (iii==0))
						{
							if (chc=='u') {chc='m';fnt=(unsigned char)0x70;} //greek micro
						}
						tsss->pElementObject->Data1[iii]=chc;
						tsss->pElementObject->Data2[iii]=fnt;
					}
					tsss->pElementObject->m_VMods=0x10;
				}
				m_IsKeyboardEntry++;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
			}
			else
			{
				InsertEmptyElement(m_IsKeyboardEntry-1,ListOfKnownFunctions[ii].type,ListOfKnownFunctions[ii].oper,fcolor);
				theElement=m_pElementList+m_IsKeyboardEntry-1;
				if ((ListOfKnownFunctions[ii].type==1) && (tmpdata[1]))
				{
					//greek symbols
					if ((cch>='A') && (cch<='Z') && (ListOfKnownFunctions[ii].oper>0)) theElement->pElementObject->Data1[0]-=32; //greek symbols upercase and lowercase handling
					if ((cch=='U') && (ListOfKnownFunctions[ii].oper=='u')) theElement->pElementObject->Data1[0]=(char)0xA1;//special handling for uppercase upsilon (varinant of Y)
					UINT rv=0;
					if (ListOfKnownFunctions[ii].oper&0x80) rv=0x60; //special characters like aleph0, N, R, emptyset, infinity, approx
					else if (Toolbox->m_FontModeSelection==1) rv=(Toolbox->GetMixedFormatting(theElement->pElementObject->Data1[0],1)&0xFFFFFF1F)|0x60;
					else rv=(Toolbox->GetUniformFormatting()&0xFFFFFF1F)|0x60;
					theElement->pElementObject->Data2[0]=rv&0xFF;
					theElement->pElementObject->m_VMods=(rv>>16)&0xFF;
					for (int jj=0;jj<num_markings;jj++)
					{
						theElement->pElementObject->Data1[jj+1]='\'';
						theElement->pElementObject->Data2[jj+1]=0;
					}
					theElement->pElementObject->Data1[num_markings+1]=0;
				}
			}
			if (ListOfKnownFunctions[ii].type==2) //an operator
			{
				InsertEmptyElement(m_IsKeyboardEntry,1,0,fcolor);
				(m_pElementList+m_IsKeyboardEntry)->pElementObject->m_Text=IsText;
				m_IsKeyboardEntry++;
				m_KeyboardCursorPos=0;
			}
			if ((ListOfKnownFunctions[ii].type==7) || //symbol (integral, sum, pi)
				(ListOfKnownFunctions[ii].type==6) || //functon
				(ListOfKnownFunctions[ii].type==8) || //root
				(ListOfKnownFunctions[ii].type==10) || //condition list
				(ListOfKnownFunctions[ii].type==9) || //hyperlink, label, condition list
				(ListOfKnownFunctions[ii].type==5) || //parentheses
				(ListOfKnownFunctions[ii].type==4))   //fraction
			{
				//m_IsKeyboardEntry=0;
				CExpression *NextObject=((CExpression*)(theElement->pElementObject->Expression1));
				if ((NextObject->m_pElementList->Type==6) && (ListOfKnownFunctions[ii].type==4))
					NextObject=((CExpression*)(NextObject->m_pElementList->pElementObject->Expression1));
				if ((theElement->Type==8) && (theElement->pElementObject->Expression2) && (((CExpression*)theElement->pElementObject->Expression2)->m_pElementList->Type==0))
					NextObject=((CExpression*)(theElement->pElementObject->Expression2)); //for \root we jump into expression2

				KeyboardRefocus(NextObject,0);
				/*NextObject->InsertEmptyElement(0,1,0,fcolor);
				NextObject->m_IsKeyboardEntry=1;
				NextObject->m_KeyboardCursorPos=0;
				KeyboardEntryObject=(CObject*)NextObject;*/
				((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
				return 2;
			}
			KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
			return 2;
		}
		ii++;
	}
resolve_known_functions_nounit:
	if (theElement->pElementObject->Data1[0]=='\\')
	{
		
		unsigned char ccc=theElement->pElementObject->Data1[1];
		
		if ((ccc>='@') && (ccc!='{') && (ccc!='}') && (ccc!='[') && (ccc!=']') && (ccc!='_') && (ccc!='|'))
		{
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("command entry",20302);
			char tmpdata[24];
			memcpy(tmpdata,theElement->pElementObject->Data1+1,23);
			int greek=0;if ((theElement->pElementObject->Data2[1]&0xE0)==0x60) greek=1;
			DeleteElement(m_IsKeyboardEntry-1);
			if (strcmp(tmpdata,"lim")==0)
				InsertEmptyElement(m_IsKeyboardEntry-1,6,25,fcolor);
			else
			{
				InsertEmptyElement(m_IsKeyboardEntry-1,6,'X',fcolor);	
				if (greek) ((m_pElementList+m_IsKeyboardEntry-1))->pElementObject->Data2[0]=0x60;
			}
			theElement=m_pElementList+m_IsKeyboardEntry-1;

			memcpy(theElement->pElementObject->Data1,tmpdata,23);
			KeyboardRefocus((CExpression*)theElement->pElementObject->Expression1,0);
			if ((tmpdata[1]==0) || ((tmpdata[strlen(tmpdata)-1]<='9')))
			{
				//adding parentheses over single-letter functions or those whose name ends with a number ;
				((CExpression*)theElement->pElementObject->Expression1)->m_ParenthesesFlags=1;
				if ((nChar=='(') || (nChar=='[') || (nChar=='{'))
				{
					((CExpression*)theElement->pElementObject->Expression1)->m_ParentheseShape=nChar;
					nChar=6; //don't allow adding another parenthese
				}
			}

			((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
			return 2;
		}
	}
	return 0;
}

//changes keyboard input focus to new object
#pragma optimize("s",on)
int CExpression::KeyboardRefocus(CExpression* new_focus, int position)
{
	if (new_focus==NULL) return 0;
	if (new_focus->m_pPaternalElement==0)
			KeyboardIndexMode=0;	
	else
	{
		if ((new_focus->m_pPaternalElement->m_Type==1) && ((CObject*)new_focus->m_pPaternalExpression==new_focus->m_pPaternalElement->Expression1)) KeyboardIndexMode=0;
		if (((new_focus->m_pPaternalElement->m_Type==5) || (new_focus->m_pPaternalElement->m_Type==6)) && ((CObject*)new_focus->m_pPaternalExpression==new_focus->m_pPaternalElement->Expression2)) KeyboardIndexMode=0;
	}
	if ((new_focus->m_pPaternalElement==0) || (new_focus->m_pPaternalElement->m_Type!=3))
			KeyboardExponentMode=0;

	m_IsKeyboardEntry=0;
	m_KeyboardCursorPos=0;
	if (position>new_focus->m_NumElements) position=new_focus->m_NumElements;
	if ((position>0) && ((new_focus->m_pElementList+position-1)->Type==0)) position--;
	new_focus->InsertEmptyElement(position,1,0,Toolbox->GetFormattingColor());
	new_focus->m_IsKeyboardEntry=position+1;
	new_focus->m_KeyboardCursorPos=0;
	KeyboardEntryObject=(CObject*)new_focus;
	CDC *mdc=Toolbox->GetDC();
	if ((!IsDrawingMode) && (KeyboardEntryBaseObject)) Toolbox->PaintTextcontrolbox(mdc);
	Toolbox->ReleaseDC(mdc);

	return 1;
}

/*int CExpression::FuseDifferentials() //BABA2
{
	//check if there is any differential opperator and fuse it with its argument

	tElementStruct *ts=this->m_pElementList;
	for (int i=0;i<this->m_NumElements-1;i++,ts++)
	if (ts->Type==6)
	{
		CElement *elm=ts->pElementObject;
		if (elm->Expression1==NULL)
		if (elm->IsDifferential())
		{
			//now add the next element into the function argument
			CExpression *arg=new CExpression(elm,this,elm->FontSizeForType(1));
			elm->Expression1=(CObject*)arg;
			arg->InsertElement(ts+1,0);
			this->DeleteElement(i+1);
			if ((KeyboardEntryObject==(CObject*)this) && (m_IsKeyboardEntry>i))
				m_IsKeyboardEntry--;
		}
	}

	//now fuse cases of d^2
	if ((this->m_NumElements==1) && (this->m_pElementList->Type==6) && (this->m_pElementList->pElementObject) &&
		(this->m_pElementList->pElementObject->Expression1==NULL) &&
		(this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==3) && (this->m_pPaternalElement->Expression1==(CObject*)this))
	{
		CElement *elm=this->m_pElementList->pElementObject;
		if (elm->IsDifferential())
		{
			CExpression *p=this->m_pPaternalExpression;
			for (int i=0;i<p->m_NumElements;i++)
			if ((p->m_pElementList+i)->pElementObject==this->m_pPaternalElement)
			{
				//now add the next element into the function argument
				CExpression *arg=new CExpression(elm,this,elm->FontSizeForType(1));
				elm->Expression1=(CObject*)arg;
				arg->InsertElement(p->m_pElementList+i+1,0);
				p->DeleteElement(i+1);
				if ((KeyboardEntryObject==(CObject*)p) && (p->m_IsKeyboardEntry>i))
					p->m_IsKeyboardEntry--;				
			}
		}
	}

	//now fuse cases of d/d
	if ((this->m_NumElements==1) && (this->m_pElementList->Type==6) && (this->m_pElementList->pElementObject) &&
		(this->m_pElementList->pElementObject->Expression1==NULL) &&
		(this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==4) && (this->m_pPaternalElement->Expression1==(CObject*)this))
	{
		CElement *elm=this->m_pElementList->pElementObject;
		if (elm->IsDifferential())
		{
			CExpression *p=this->m_pPaternalExpression;
			for (int i=0;i<p->m_NumElements;i++)
			if ((p->m_pElementList+i)->pElementObject==this->m_pPaternalElement)
			{
				//now add the next element into the function argument
				CExpression *arg=new CExpression(elm,this,elm->FontSizeForType(1));
				elm->Expression1=(CObject*)arg;
				arg->InsertElement(p->m_pElementList+i+1,0);
				p->DeleteElement(i+1);
				if ((KeyboardEntryObject==(CObject*)p) && (p->m_IsKeyboardEntry>i))
					p->m_IsKeyboardEntry--;				
			}
		}
	}

	ts=this->m_pElementList;
	for (int i=0;i<this->m_NumElements-1;i++,ts++)
	{
		CElement *elm=ts->pElementObject;
		if (elm)
		{
			if (elm->Expression1) ((CExpression*)elm->Expression1)->FuseDifferentials();
			if (elm->Expression2) ((CExpression*)elm->Expression2)->FuseDifferentials();
			if (elm->Expression3) ((CExpression*)elm->Expression3)->FuseDifferentials();
		}
	}
	return 1;
}*/

extern struct TOOLBOX_FONT_FORMATING ToolboxFontFormating;


CExpression *LastEditedExpression;

//char prevtypingmode=-1;
//char prevtypingmodetimer=0;
//char ExponentAcceleratorUsed=0;
//char IndexAcceleratorUsed=0;
char KeyboardEntryString[32];
int KeyboardEntryStringLen=0;
//int DisableAutocomplete=0;
DWORD KeyboardEntryStringTime;


//int IndexModeWasUsed=0;
//int ExponentModeWasUsed=0;
int KeyboardCursorWasAttached=0;
int KeyboardCursorIsAttached=0;
unsigned int lastkeystroketime;
unsigned int prevkeystroketime;
int DotAutomaticallyAdded=0;
extern char SpacebarPressedRecently;

CExpression *LastCursorPositionExpression;
int LastCursorPositionPosition;
int LastCursorPositionCursorPos;
tDocumentStruct *LastCursorPositionBaseObject;
char LastCursorPositionKey;

char IsDoubleStrokeConversionUsed;
//this function receives messages when a key is hit (handling of keyboard)
#pragma optimize("s",on)
int CExpression::KeyboardKeyHit(CDC* DC, short zoom, UINT nChar, UINT nRptCnt, UINT nFlags,int fcolor,char is_external)
{
	//******************************************************************************
	//this function receives already prepared key codes (in 'nChar')
	//Key codes are prepared in CMathomirView and are assembled from WM_CHAR, WM_KEYDOWN, WM_SYSKEYDOWN and WM_TIMER
	//Some virtual key codes ( 1<nChar<9 ... 14<nChar<29 ) can also be received - see CMathomirView for details
	//******************************************************************************

	//error handling
	if (!m_IsKeyboardEntry) return 0;
	if (m_IsKeyboardEntry==0x7FFF) {m_IsKeyboardEntry=0;return 0;}
	if (m_IsKeyboardEntry<0) {m_IsKeyboardEntry=0;return 0;}
	if (m_IsKeyboardEntry>m_NumElements) {m_IsKeyboardEntry=0;return 0;}
	if (m_KeyboardCursorPos<0) {m_IsKeyboardEntry=0;return 0;}
	if (m_KeyboardCursorPos>23) m_KeyboardCursorPos=23;
	

	//m_IsKeyboardEntry contains ordinal number (with offset +1) of the element that 
	//is being edited. The edited element can only be variable (type==1)
	tElementStruct *theElement;
	theElement=m_pElementList+m_IsKeyboardEntry-1;	

	//some more error handling
	if (theElement->pElementObject==NULL) {m_IsKeyboardEntry=0;return 0;} //element not defined
	if ((theElement->Type!=1) && (theElement->Type!=6)) {m_IsKeyboardEntry=0;return 0;} //not variable

	//determining the keyboard mode: math (for editing formulas) or text (for editing plain text)
	char IsText=0;
	if ((theElement->Type==1) && ((theElement->pElementObject->m_Text) || ((SpacebarPressedRecently) && (is_external==2)))) IsText=1;

	//if pure number has its double IEEE value coded inside, just delete it
	if ((theElement->pElementObject->Data1[14]==0) && ((theElement->pElementObject->Data1[15]&0x7F)==126)) theElement->pElementObject->Data1[15]=0;

	//prepare some frequently used data
	CElement *EditedVariable=theElement->pElementObject;
	bool IsEditedVariableEmpty=(strlen(EditedVariable->Data1)==0)?1:0;

	//int fcolor=Toolbox->GetFormattingColor();

	//int IsALTDown=((GetKeyState(VK_MENU)&0xFFFE))?1:0;

	if (((GetKeyState(VK_SPACE)&0xFFFE)==0) && (KeyboardIndexMode)) //ending the index mode (space is released)
	{
		KeyboardIndexMode=0;
		unsigned char c1=lastkeystrokes[0];
		if ((c1!=' ') && (c1!='+') && (c1!='-') && (c1!='/') && (c1!='*') && (c1!='\\'))
		if ((m_pPaternalElement) && 
			(((m_pPaternalElement->m_Type==1) && (m_pPaternalElement->Expression1==(CObject*)this)) ||
			(((m_pPaternalElement->m_Type==6) || (m_pPaternalElement->m_Type==5)) && (m_pPaternalElement->Expression2==(CObject*)this))))
		{
			int is=IsSHIFTDown;IsSHIFTDown=0;
			int ia=IsALTDown;IsALTDown=0;
			this->KeyboardKeyHit(DC,zoom,0x0D,nRptCnt,0,0,1);
			IsSHIFTDown=is;
			IsALTDown=ia;
			//IndexAcceleratorUsed=1;
		}
		//IndexModeWasUsed=1;
		
		((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,1);
		((CExpression*)KeyboardEntryObject)->Autocomplete(0);
		return (AutocompleteSource)?2:1;
	}

	if (((GetKeyState(VK_MENU)&0xFFFE)==0) && (KeyboardExponentMode)) //ending the exponent mode (ALT is released)
	{
		KeyboardExponentMode=0;

		unsigned char c1=lastkeystrokes[0];
		if ((c1!=' ') && (c1!='+') && (c1!='-') && (c1!='/') && (c1!='*') && (c1!='\\'))
		if ((m_pPaternalElement) && 
			((m_pPaternalElement->m_Type==3) && (m_pPaternalElement->Expression2==(CObject*)this)))
		{
			int is=IsSHIFTDown;IsSHIFTDown=0;
			int ia=IsALTDown;IsALTDown=0;
			this->KeyboardKeyHit(DC,zoom,0x0D,nRptCnt,0,0,1);
			IsSHIFTDown=is;
			IsALTDown=ia;
			//ExponentAcceleratorUsed=1;

		}
		//ExponentModeWasUsed=1;
		((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,1);
		((CExpression*)KeyboardEntryObject)->Autocomplete(0);
		return (AutocompleteSource)?2:1;
	}

	if (((KeyboardExponentMode) && (this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==3) && (this->m_pPaternalElement->Expression2==(CObject*)this)))
	{
		//to make typing of the '+' sign easier with the Alt key (no need to hold the shift on some keyboards)
		unsigned char ch=(nChar)&0xFF;
		if (ch=='=') nChar='+';
	}

	if ((theElement->Type==1) && (theElement->pElementObject) && (theElement->pElementObject->Data1[0]==0) && (theElement->pElementObject->m_Text>1))
		theElement->pElementObject->m_Text=1; //if the variable is empty, then force normal text (no splicing left or right)

	if ((nChar&0xFF)==6) //WM_TIMER message (sent as character code 6)
	{
		//periodically check if there is anything in the clipboard to be inserted at the keyboard cursor positon
		if ((ClipboardExpression) && (ClipboardExpression->m_NumElements>0) && (m_IsKeyboardEntry) && ((GetKeyState(VK_LBUTTON)&0xFFFE)==0))
		{
			//we are going to copy the clipboard at the current cursor position

			LastCursorPositionExpression=NULL;

			//first resolve known function, if users used any
			if (ResolveKnownFunctions(DC,zoom,nChar,nRptCnt,nFlags,fcolor,theElement))
			{
				IsSpacebarOnlyHit=0;
				if (!m_IsKeyboardEntry) return 1;
				theElement=m_pElementList+m_IsKeyboardEntry-1;
				EditedVariable=theElement->pElementObject;
				IsEditedVariableEmpty=(strlen(EditedVariable->Data1)==0)?1:0;
			}

			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("insert into",20303);

			theElement=KeyboardSplitVariable();
			if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;

			//special handling for tekst mode
			if ((this->m_pPaternalExpression==NULL) && (this->m_NumElements==1) &&
				(this->m_pElementList->Type==1) && (m_IsKeyboardEntry==1) && (m_KeyboardCursorPos==0))
			{
				if ((ClipboardExpression->m_NumElements==1) &&
					(ClipboardExpression->m_pElementList->Type==5) &&
					(((CExpression*)(ClipboardExpression->m_pElementList->pElementObject->Expression1))->m_StartAsText))
				{
					m_StartAsText=1; //convert the expression in text mode
					m_Alignment=1;
					m_pElementList->pElementObject->m_Text=1;

					//clears clipboard
					delete ClipboardExpression;
					ClipboardExpression=NULL;
					return 1;
				}
			}

			if (IsEditedVariableEmpty)
				DeleteElement(m_IsKeyboardEntry-1);
			else
				m_IsKeyboardEntry++;

			
			if (!ClipboardExpression) return 1;
			//just check if there is an empty variable at the end - delete it (we don't want empty variables to propagate)
			tElementStruct *tss=ClipboardExpression->m_pElementList+ClipboardExpression->m_NumElements-1;
			if ((tss->Type==1) && ((tss->pElementObject->Data1[0]==0) || (tss->pElementObject->Data1[0]==32)))
				ClipboardExpression->DeleteElement(ClipboardExpression->m_NumElements-1);
			

			//now we check if there is a keyboard selection that can be inserted
			//into clipboard element before pasting (implanting)
			if ((ClipboardExpression->m_NumElements==1) && 
				(ClipboardExpression->m_pElementList->pElementObject))
			{
				CExpression *ex=(CExpression*)ClipboardExpression->m_pElementList->pElementObject->Expression1;
				if ((ex) && (ex->m_NumElements==1) && (ex->m_pElementList->Type==0))
				{
					for (int jj=0;jj<m_NumElements;jj++)
					{
						if ((m_pElementList+jj)->IsSelected==2)
						{
							ex->InsertElement(m_pElementList+jj,ex->m_NumElements);
							DeleteElement(jj);
							if (m_IsKeyboardEntry-1>jj) m_IsKeyboardEntry--;
							jj--;
						}
					}		
				}
			}


			int NumAdded=0;
			if ((KeyboardEntryBaseObject) && (KeyboardEntryBaseObject->Type==1))
				((CExpression*)(KeyboardEntryBaseObject->Object))->DeselectExpression();

			m_Selection=m_IsKeyboardEntry;
			m_IsRowInsertion=0;
			m_IsColumnInsertion=0;

			int tmp=m_NumElements; 
			if ((tmp==1) && (m_pElementList->Type==0)) tmp=0;
			CopyAtPoint(NULL,ViewZoom,-1,-1,ClipboardExpression);
			if (ClipboardExpression) ClipboardExpression->AddToStackClipboard(0);
			m_Selection=0;
			int newtmp=m_NumElements;
			if ((newtmp==1) && (m_pElementList->Type==0)) newtmp=0;

			m_IsKeyboardEntry+=newtmp-tmp;
			NumAdded=newtmp-tmp;
 
			for (int oo=0;oo<NumAdded;oo++)
			{
				int trt=m_IsKeyboardEntry-NumAdded-1+oo;
				if ((trt<0) || (trt>m_NumElements)) break;

				theElement=m_pElementList+trt;

				if ((theElement->pElementObject) && (theElement->pElementObject->m_Color==-1))
					theElement->pElementObject->m_Color=fcolor;
				
				if ((ClipboardExpression->m_pElementList+oo)->Type!=1)
				{
					if ((theElement->pElementObject) && (theElement->pElementObject->Expression1))
					{
						CExpression *e=(CExpression*)(theElement->pElementObject->Expression1);

						if ((theElement->Type==8) && (theElement->pElementObject->Expression2) &&
							(((CExpression*)theElement->pElementObject->Expression2)->m_pElementList->Type==0))
							e=(CExpression*)(theElement->pElementObject->Expression2); //special handling for root symbol
						
						if ((e->m_pElementList->Type==0) ||
							((e->m_pElementList->Type==5) && (((CExpression*)e->m_pElementList->pElementObject->Expression1)->m_pElementList->Type==0)) ||
							((e->m_pElementList->pElementObject->IsDifferential()) &&
							(((CExpression*)e->m_pElementList->pElementObject->Expression1)->m_NumElements==1) && 
							(((CExpression*)e->m_pElementList->pElementObject->Expression1)->m_pElementList->Type==0)))
						{
							//the inserted object has expresson 1 empty (only dummy elemnt inside, or and empty 'd' element)
							//we will continue keyboard input on that expression
							CExpression *newone=e;
							if ((e->m_pElementList->Type==6) && (e->m_pPaternalElement) && (e->m_pPaternalElement->m_Type==4))
								newone=(CExpression*)(e->m_pElementList->pElementObject->Expression1);
							if (e->m_pElementList->Type==5)
								newone=(CExpression*)(e->m_pElementList->pElementObject->Expression1);

							m_Selection=0;
							KeyboardRefocus(newone,0);
							
							delete ClipboardExpression; //clears clipboard
							ClipboardExpression=NULL;
							return 1;
						}
				
					}
				}
			}

			//opens new variable for editing

			InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
			if (m_IsKeyboardEntry<=m_NumElements)
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;
			m_KeyboardCursorPos=0;
			IsEditedVariableEmpty=1;

			//clears clipboard
			delete ClipboardExpression;
			ClipboardExpression=NULL;
		}


		//we are changing cursor state (the message is received approx every 300ms)
		if ((CursorBlinkState) && (GetTickCount()-lastkeystroketime>750))
			CursorBlinkState=0;
		else
			CursorBlinkState=1;
		return 1;
	}

	if ((IsEditedVariableEmpty) && (theElement->Type==1))
	{
		theElement->pElementObject->m_Color=fcolor;
	}
	
	if (is_external)
	{ 
		CursorBlinkState=1;
	}

	if ((is_external) && (nChar==10)) //changing to the uppercase
	{
		if (IsEditedVariableEmpty) return 1;
		if (theElement->Type!=1) return 1;
		int len=(int)m_KeyboardCursorPos-1;//(int)strlen(theElement->pElementObject->Data1)-1;
		if (len<0) return 1;
		if (lastkeystrokes[0]==theElement->pElementObject->Data1[len]) 
		{
			lastkeystrokes[0]=toupper(lastkeystrokes[0]);
		}
		if (KeyboardEntryStringLen>0)
			if (KeyboardEntryString[KeyboardEntryStringLen-1]==theElement->pElementObject->Data1[len]) 
				KeyboardEntryString[KeyboardEntryStringLen-1]=toupper(KeyboardEntryString[KeyboardEntryStringLen-1]);

		theElement->pElementObject->Data1[len]=toupper(theElement->pElementObject->Data1[len]);

		nFlags=Toolbox->GetUppercaseFormatting(theElement->pElementObject->Data1[len],theElement->pElementObject->Data2[len]);
		theElement->pElementObject->Data2[len]=nFlags&0xFF;
		theElement->pElementObject->m_VMods=(nFlags>>16)&0xFF;

		return 1;
	}

	//
	//heuristicly determine if we are typing text into the math box (if yes, we will convert the math box into text box)
	//
	if ((!IsText) && (is_external) && (KeyboardEntryBaseObject))
	{
		//detect if we are typing into index (typing into index is normaly used in Very Simple Variable Mode)
	
		CExpression *exp=this;

		{
			//all keypresses are stored into the KeyboardEntryString array
			if (LastEditedExpression!=exp)
			{
				KeyboardEntryString[0]=0;
				KeyboardEntryStringLen=-1;
			}
			
			if ((IsEditedVariableEmpty) && (this->m_NumElements==1) && 
				(this->m_pPaternalExpression==NULL) && (KeyboardEntryBaseObject->Object==(CObject*)this))
			{
				KeyboardEntryStringLen=0;
				KeyboardEntryStringTime=GetTickCount();
			}
			LastEditedExpression=exp;



			if ((KeyboardEntryStringLen>=0) && (KeyboardEntryStringLen<31))
			{
				if ((KeyboardEntryStringLen) && (nChar==8))
					KeyboardEntryStringLen--; //backspace support
				else 
				{
					if ((KeyboardEntryStringLen==0)  || (KeyboardEntryString[KeyboardEntryStringLen-1]!=' ') || (nChar!=' '))
					{
						KeyboardEntryString[KeyboardEntryStringLen++]=nChar;
						if (KeyboardExponentMode) KeyboardEntryString[KeyboardEntryStringLen++]=0; //this will disable transformation
					}
				}
			}

			if ((KeyboardEntryStringLen>0) && (KeyboardEntryStringLen<30))
			{
				int is_text=1;
				int has_space=0;
				int has_nonspace=0;
				for (int i=0;i<KeyboardEntryStringLen;i++)
				{
					unsigned char ch=(unsigned char)KeyboardEntryString[i];

					if ((ch=='\'') && (i==0)) is_text=0;
					if (ch<32) is_text=0;
					if ((ch=='_') || (ch=='^') || (ch=='\\')) is_text=0;
					if (ch==32) has_space++;
					if (i>0)
					{
						unsigned char ch2=(unsigned char)KeyboardEntryString[i-1];
						if ((ch=='\'') && (ch2==' ')) is_text=0;
						if ((ch!=32) && (ch2!=32) && ((ch<'0') || (ch>'9'))) has_nonspace++;
						if ((ch=='x') && ((ch2=='y') || (ch2=='z'))) is_text=0;
						if ((ch=='y') && ((ch2=='x') || (ch2=='z'))) is_text=0;
						if ((ch=='z') && ((ch2=='x') || (ch2=='y'))) is_text=0;
					}
				}

				for (int i=0;i<exp->m_IsKeyboardEntry;i++)
					if ((exp->m_pElementList+i)->Type!=1) 
					{
						if ((exp->m_pElementList+i)->Type==2)
						{
							char cch=(exp->m_pElementList+i)->pElementObject->Data1[0];
							if ((cch=='-') && (i==0)) continue; //dash is allowed at the beginning
							if ((cch==',') && (i!=0)) continue; //coma is allowd inside
						}
						is_text=0;
						break;
					}
					else
					{
						if (((exp->m_pElementList+i)->pElementObject->m_VMods)==0x10) {is_text=0;break;} //a measurement unit
					}
		
				int isOK=0;
				if ((KeyboardEntryStringLen==2) && (KeyboardEntryString[1]==' ') && (KeyboardEntryString[0]=='-')) isOK=1;
				if ((KeyboardEntryStringLen==1) && (KeyboardEntryString[0]=='\"')) isOK=1;
			
				if (IsSimpleVariableMode)
						if (((has_space) || (has_nonspace>5)) && (has_nonspace>2) && (has_nonspace/2+1>has_space) && (KeyboardEntryStringLen>3)) isOK=1;
				if (!IsSimpleVariableMode)
						if ((has_space>1) && (has_nonspace>2) && (has_nonspace/2+1>has_space) && (KeyboardEntryStringLen>3)) isOK=1;

				int typerate=(GetTickCount()-KeyboardEntryStringTime)/KeyboardEntryStringLen;
				if ((is_text) && (isOK)&& (typerate<300) && (nChar!='.'))
				{
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("text conversion",20314);

					tDocumentStruct *bo=KeyboardEntryBaseObject;
					while (exp->m_pElementList->Type) exp->DeleteElement(0);
					KeyboardEntryBaseObject=bo;

					exp->InsertEmptyElement(0,1,0,fcolor);
					exp->m_pElementList->pElementObject->m_Text=1;
					

					for (int i=0;i<KeyboardEntryStringLen;i++)
					{
						char ch=KeyboardEntryString[i];
						if (ch==' ') 
						{
							exp->InsertEmptyElement(exp->m_NumElements,1,0,fcolor);
							(exp->m_pElementList+exp->m_NumElements-1)->pElementObject->m_Text=1;
							continue;
						}
						int l=(int)strlen((exp->m_pElementList+exp->m_NumElements-1)->pElementObject->Data1);
						(exp->m_pElementList+exp->m_NumElements-1)->pElementObject->Data1[l]=ch;
						(exp->m_pElementList+exp->m_NumElements-1)->pElementObject->Data1[l+1]=0;
						(exp->m_pElementList+exp->m_NumElements-1)->pElementObject->Data2[l]=//KeyboardEntryFonts[i];
							Toolbox->GetUniformFormatting();
					}
					exp->m_IsKeyboardEntry=exp->m_NumElements;
					exp->m_KeyboardCursorPos=(int)strlen((exp->m_pElementList+exp->m_NumElements-1)->pElementObject->Data1);
					KeyboardEntryStringLen=-1;
					KeyboardEntryObject=(CObject*)exp;

					IsText=1;
					m_StartAsText=1;
					m_ModeDefinedAt=1;
					if (IsText) m_ModeDefinedAt|=0x4000;
					Toolbox->KeyboardHit(6,0); //just to make the toolbox aware that the text mode is activated
					fcolor=Toolbox->GetFormattingColor();
					for (int i=0;i<exp->m_NumElements;i++)
						if ((exp->m_pElementList+i)->pElementObject) (exp->m_pElementList+i)->pElementObject->m_Color=fcolor;

					
					//m_ModeDefinedAt=0;

					IsSpacebarOnlyHit=0;
					goto show_keymode_label;

					
					return 1;
				}
			}
		}
	}


	/*if (BackspaceStorage)
	{
		if (this!=BackspaceStorageOriginal)
		{
			delete BackspaceStorage;
			BackspaceStorage=NULL;
		}
		else if (((nChar&0xFF)!=0x08) && ((nChar&0xFF)!=0x07))
		{
			StoreBackspaceStorage();
		}
			
	}*/

	//if ((nChar&0xFF)!=0x08) {ExponentAcceleratorUsed=0;IndexAcceleratorUsed=0;}

	if (is_external==1) //when quick-typing then is_external==2 (we don't want to destroy the lastkeystrokes with quick typing)
	{ 
		if (previouslyEditedExpression!=this)
		{
			//memset(lastkeystrokes,0,10);
			memmove(lastkeystrokes+1,lastkeystrokes,10);
			lastkeystrokes[0]=(char)0xFF; //special flag that the focus was changed to another expression
			KeyboardCursorWasAttached=0;
			KeyboardCursorIsAttached=0;
		}
		previouslyEditedExpression=this;
	}
	if (is_external)
	{
		lastkeystroketime=prevkeystroketime;
		prevkeystroketime=GetTickCount();
		if ((nChar&0xFF)==0x08)
		{
			if (!IsSHIFTDown)
			{
				memmove(lastkeystrokes,lastkeystrokes+1,10);
				memmove(lastkeystrokeselm,lastkeystrokeselm+1,10*sizeof(int));
			}
		}
		else if (((nChar&0xFF)!=' ') || (lastkeystrokes[0]!=' '))
		{
			memmove(lastkeystrokes+1,lastkeystrokes,10);
			memmove(lastkeystrokeselm+1,lastkeystrokeselm,10*sizeof(int));
			/*for (int ii=10;ii>=0;ii--) 
			{
				lastkeystrokes[ii+1]=lastkeystrokes[ii];
				lastkeystrokeselm[ii+1]=lastkeystrokeselm[ii];
			}*/

			lastkeystrokes[0]=(nChar&0xFF);
			lastkeystrokeselm[0]=(int)(theElement-m_pElementList);
		}
	}

	//starting the index mode (Space+letter)
	//if (!IsText)
	{
		char cc=nChar&0xFF;

		if ((GetKeyState(VK_SPACE)&0xFFFE) && (cc!=' ') && (cc!='^') && (cc!='_') && (cc!=4) && (cc!=5) && (cc!=2) && (cc!=3) && (cc!=0x0D) && (KeyboardIndexMode==0))
		{
			//the spacebar shuld be held for some time because we don't want accidental triggering
			for (int ii=0;ii<12;ii++)
			{
				Sleep(10);
				if ((GetAsyncKeyState(VK_SPACE)&0xFFFE)==0) break;
				if ((!IsText) && (ii>5)) break;
			}

			if ((GetAsyncKeyState(VK_SPACE)&0xFFFE))
			{
				KeyboardIndexMode=1;
				if (lastkeystrokes[1]==' ') 
				{
					lastkeystrokes[1]='_';
				}

				this->KeyboardKeyHit(DC,zoom,'_',nRptCnt,0,0,0);
				nFlags=Toolbox->KeyboardHit(nChar,nFlags);
				previouslyEditedExpression=(CExpression*)KeyboardEntryObject;
				return ((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
			}
		}
	}
	
	//starting the exponent mode (ALT+letter)
	if ((IsALTDown)  && ((nChar&0xFF)!='^') && ((nChar&0xFF)!='_') && ((nChar&0xFF)!=' ') && ((nChar&0xFF)!=0x0D) && ((nChar&0xFF)!=',') && ((nChar&0xFF)!='.') && ((nChar&0xFF)>=32) && (KeyboardExponentMode==0))
	{
		KeyboardExponentMode=1;
		if (lastkeystrokes[1]==' ') 
		{
			lastkeystrokes[1]='^';
		}

		//special handling for the 'e' base (changing the format to italic, serif)
		int prev=0;
		if ((m_KeyboardCursorPos==0) && (m_IsKeyboardEntry>1) && (theElement->Type==1) && (theElement->pElementObject->Data1[0]==0)) {theElement--;prev=1;}
		if ((m_KeyboardCursorPos==1-prev) && (theElement->Type==1) && (theElement->pElementObject->Data1[1]==0) && (theElement->pElementObject->Data1[0]=='e') && ((theElement->pElementObject->Data2[0]&0xE0)!=0x60))
		{
			theElement->pElementObject->Data2[0]=0x22;
		}
		
		this->KeyboardKeyHit(DC,zoom,'^',nRptCnt,0,0,0);
		previouslyEditedExpression=(CExpression*)KeyboardEntryObject;
		return ((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
	}

/*
	if (IndexModeWasUsed==1)
	{
		IndexModeWasUsed=2;
	}
	else
		IndexModeWasUsed=0;

	if (ExponentModeWasUsed==1)
	{
		ExponentModeWasUsed=2;
	}
	else
		ExponentModeWasUsed=0;
*/


	if (is_external)
	{
	if (!IsText)
	{
		KeyboardCursorWasAttached=KeyboardCursorIsAttached;
		if ((theElement->Type==1) && (theElement->pElementObject->Data1[0]) && ((nChar&0xFF)!=0x08) &&
			(theElement->pElementObject) &&
			(theElement->pElementObject->Data1[m_KeyboardCursorPos]==0) && (m_KeyboardCursorPos) &&
			((this->m_pPaternalElement==0) || (this->m_pPaternalElement->m_Type!=1)))
		{
			KeyboardCursorIsAttached=1; //the keyboard cursor is on the rightmost position of the variable and we are typing another letter
		}
		else 
			KeyboardCursorIsAttached=0;
	}
	else
		KeyboardCursorWasAttached=KeyboardCursorIsAttached=0;
	}

	//removes autocomplete selection if the spacebar is pressed (two times usually) to enable creating triple-dot symbols and .number entries
	/*if (((nChar&0xFF)==' ') && (m_KeyboardCursorPos==0) && (theElement->Type==1) && 
		(theElement->pElementObject->Data1[0]==0) && (!DisableAutocomplete) && (is_external))
	{
		AutocompleteSource=NULL;
		DisableAutocomplete=1;
	}
	else 
		DisableAutocomplete=0;*/

	if ((nChar&0xFF)==27) //ESC key - immediately exits the keyboard-entry mode
	{
		//Deletes the edited variable if empty
		if (IsEditedVariableEmpty) 
		{
			DeleteElement(m_IsKeyboardEntry-1);
		}
		m_IsKeyboardEntry=0; 
		DeselectExpression();
		return 0;
	}


	//if not clicked at any of cursor moving keys, then we delete prevEmptyBoxType 
	if (((nChar!=0x05) && (nChar!=0x04) && (nChar!=0x03) && (nChar!=0x02) && (is_external)) /*|| (m_NumElements>1) || (m_KeyboardCursorPos>0)*/) 
		prevEmptyBoxType=-1;


	static char SaveObjectMoving;
	if ((KeyboardEntryBaseObject) && ((GetKeyState(VK_SPACE)&0xFFFE)))
	{
		//using SpaceBar+ArrowKey moves the edited equation in very fine steps
		int cc=nChar&0xFF;
		if ((cc>=2) && (cc<=5))
		{
			if (SaveObjectMoving) {((CMainFrame*)theApp.m_pMainWnd)->UndoSave("move",20402);}
			if (cc==0x04) KeyboardEntryBaseObject->absolute_X-=4;
			if (cc==0x05) KeyboardEntryBaseObject->absolute_X+=4;
			if (cc==0x02) KeyboardEntryBaseObject->absolute_Y+=4;
			if (cc==0x03) KeyboardEntryBaseObject->absolute_Y-=4;
			SaveObjectMoving=0;
			pMainView->InvalidateRect(NULL,0);
			pMainView->UpdateWindow();
			return 1;
		
		}
	}
	SaveObjectMoving=1;



	//handling cursor movement - specifically the situation when the oposite arrow key is pressed
	//and then the cursor must be returned exactly where it was before
	{
		char c=nChar&0x0FF;
		if (((c==0x04) || (c==0x05) || (c==0x02) || (c==0x03)) && //left,right,down,up arrow key
			 (!IsALTDown) && 
			 (!IsSHIFTDown) && 
			 (!IsSHIFTALTDown) && 
			 ((GetKeyState(VK_SPACE)&0xFFFE)==0) &&
			 (KeyboardEntryBaseObject) && (KeyboardEntryBaseObject->Type==1))
			 
		{
			if ((LastCursorPositionExpression) && (LastCursorPositionBaseObject) && (LastCursorPositionPosition))
			if (((c==0x04) && (LastCursorPositionKey==0x05)) ||
				((c==0x05) && (LastCursorPositionKey==0x04)) ||
				((c==0x02) && (LastCursorPositionKey==0x03)) ||
				((c==0x03) && (LastCursorPositionKey==0x02)))
			{
				if (IsEditedVariableEmpty)
					RemoveEmptyVariable(DC,theElement);
				m_IsKeyboardEntry=0;
				m_KeyboardCursorPos=0;
				if (LastCursorPositionPosition>LastCursorPositionExpression->m_NumElements+11) LastCursorPositionPosition=LastCursorPositionExpression->m_NumElements+1;
				if ((LastCursorPositionPosition>1) && ((LastCursorPositionExpression->m_pElementList+LastCursorPositionPosition-2)->Type==0)) LastCursorPositionPosition--;
				if (LastCursorPositionCursorPos>=0)
				{
					LastCursorPositionExpression->m_IsKeyboardEntry=LastCursorPositionPosition;
					LastCursorPositionExpression->m_KeyboardCursorPos=LastCursorPositionCursorPos;
				}
				else
				{
					LastCursorPositionExpression->InsertEmptyElement(LastCursorPositionPosition-1,1,0,Toolbox->GetFormattingColor());
					LastCursorPositionExpression->m_IsKeyboardEntry=LastCursorPositionPosition;
					LastCursorPositionExpression->m_KeyboardCursorPos=0;
				}
				KeyboardEntryObject=(CObject*)LastCursorPositionExpression;
				KeyboardEntryBaseObject=LastCursorPositionBaseObject;
				LastCursorPositionExpression=NULL;
				CDC *mdc=Toolbox->GetDC();
				if ((!IsDrawingMode) && (KeyboardEntryBaseObject)) Toolbox->PaintTextcontrolbox(mdc);
				Toolbox->ReleaseDC(mdc);
				return 2;
			}

			if ((m_NumElements>1) || (m_pElementList->Type>1) || (m_pPaternalExpression) || 
				((m_pElementList->Type==1) && (m_pElementList->pElementObject->Data1[0]!=0)))
			{
				if (IsEditedVariableEmpty)
					LastCursorPositionCursorPos=-1;
				else
					LastCursorPositionCursorPos=this->m_KeyboardCursorPos;
				LastCursorPositionExpression=this;
				LastCursorPositionPosition=m_IsKeyboardEntry;
				LastCursorPositionBaseObject=KeyboardEntryBaseObject;
				LastCursorPositionKey=c;
			}
			else
				LastCursorPositionExpression=NULL;
		}
		else
			LastCursorPositionExpression=NULL;
	}



	
	if (!IsALTDown)
	if ((nChar&0xFF)==0x04)  //LEFT cursor arrow key - moves cursor to the left
	{
		DotAutomaticallyAdded=0;
		m_ModeDefinedAt=0;

		if (IsSHIFTDown)
		{
			//select to the left			
			if (m_KeyboardCursorPos) 
			{
				InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
				m_KeyboardCursorPos=0;
				IsEditedVariableEmpty=1;
			}
			theElement=KeyboardSplitVariable();			
			
			this->DeselectExpressionExceptKeyboardSelection();


			//now, determine matrix rows and columns of selection
			int row=0,column=0;
			int minc=0x7FFF,minr=0x7FFF,maxc=0,maxr=0;
			int cursor_row=0,cursor_column=0;
			int is_matrix=0;
			for (int i=0;i<m_NumElements;i++)
			{
				tElementStruct *ts=m_pElementList+i;
				if (ts->Type==11) column++;
				else if (ts->Type==12) {column=0;row++;}
				else if ((ts->IsSelected==2) || (i==m_IsKeyboardEntry-1))
				{
					if (column<minc) minc=column;
					if (column>maxc) maxc=column;
					if (row<minr) minr=row;
					if (row>maxr) maxr=row;
				}
				if (i==m_IsKeyboardEntry-1) {cursor_row=row;cursor_column=column;}
			}
			if ((maxr>minr) || (maxc>minc)) is_matrix=1;


			if (!is_matrix)
			{
				int ii=m_IsKeyboardEntry;
				if ((m_IsKeyboardEntry==1) || ((m_pElementList+m_IsKeyboardEntry-2)->IsSelected!=2))
					for (;ii<m_NumElements;ii++)
					{
						if ((m_pElementList+ii)->IsSelected!=2) 
						{
							break;
						}
					}
				if (ii==m_IsKeyboardEntry)
				{
					int has_columns=0;
					for (ii=m_IsKeyboardEntry-2;ii>=0;ii--)
					{
						tElementStruct *ts=m_pElementList+ii;
						if (ts->Type==12) /*if (m_IsText) continue; else*/ break;
						if (ts->Type==11) {has_columns=1;continue;}
						if (ts->IsSelected!=2) break;
					}
					if (ii>=0) if ((m_pElementList+ii)->Type!=12) SelectElement(2,ii);
					if (has_columns) SelectElement(2,m_IsKeyboardEntry-1);

					AdjustSelection(2);
					if (m_IsMatrixElementSelected)
					{
						int ii;
						for (ii=m_IsKeyboardEntry-1;ii<m_NumElements;ii++)
						{
							if (((m_pElementList+ii)->Type==11) ||((m_pElementList+ii)->Type==12))
								break;
						}
						ii--;
						DeleteElement(m_IsKeyboardEntry-1);
						InsertEmptyElement(ii,1,0,fcolor);
						m_IsKeyboardEntry=ii+1;
					}
				}
				else
				{
					SelectElement(0,ii-1);
				}
			}
			else
			{
				if ((cursor_column==minc) && (minc<maxc))
				{
					for (int ii=0;ii<m_MaxNumRows;ii++)
					{
						int k=FindMatrixElement(ii,maxc,0);
						if (k>=0)
						for (int jj=k;jj<m_NumElements;jj++)
						{
							SelectElement(0,jj);
							if ((m_pElementList+jj)->Type==11) break;
							if ((m_pElementList+jj)->Type==12) break;
						}
					}
				}
				else
				{
					minc--;if (minc<0) minc=0;
					int k=FindMatrixElement(minr,minc,0);
					if (k<0) k=0;
					SelectElement(2,k);
					AdjustSelection(2);
				}
			}
			if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

			return 1;
		}

		if (m_KeyboardCursorPos>0)
		{

			m_KeyboardCursorPos--;
			DeselectExpression();
			if ((m_KeyboardCursorPos==0) && (theElement->Type==1) && ((theElement->pElementObject->m_Text==2) || (theElement->pElementObject->m_Text==3)))
			{
				//for variables that are left-spliced continue
			}
			else
				return 1;
		}


		//cursor fall out of the edited variable. If it was empty, delete it
		RemoveEmptyVariable(DC,theElement);

		DeselectExpression();

		if ((m_IsKeyboardEntry==2) && (m_NumElements==1) && (m_pElementList->Type!=5) &&
			(m_pPaternalElement) && (m_pPaternalElement->m_Type==3) && (m_pPaternalElement->Expression1==(CObject*)this) &&
			((this->m_ParenthesesFlags&0x81)==0))
		{
			//jumping over the first insertion point in an exponent base - //BABA
			m_IsKeyboardEntry=0;

		}
		
		if ((m_IsKeyboardEntry<=1) || (/*(IsText==0) && */(m_pPaternalExpression==NULL) && ((m_pElementList+m_IsKeyboardEntry-2)->Type==12)))
		{
			
			if (m_pPaternalExpression==NULL)
			{
				if (KeyboardEntryBaseObject==NULL) return 1;
				if (KeyboardEntryBaseObject->Type==2) return 1; //hand-drawing, plotter

				//we were editing the main line (bottom level expression);

				int candidate=-1;
				int candidate_x=-100000;
				int absX=KeyboardEntryBaseObject->absolute_X;
				int absY=KeyboardEntryBaseObject->absolute_Y+(m_pElementList+m_IsKeyboardEntry-1)->Y_pos*100/ViewZoom;
				int dist=3*GRID;
				if ((m_NumElements==0) || (m_pElementList->Type==0)) dist=2*GRID;

				tDocumentStruct *ds=TheDocument;
				for (int i=0;i<NumDocumentElements;i++,ds++)
					if ((ds->Type==1) && (ds->Object) && 
						(ds->absolute_Y-ds->Above<absY) &&
						(ds->absolute_Y+ds->Below>absY) &&
						(ds->absolute_X+ds->Length<absX) &&
						(ds->absolute_X+ds->Length>candidate_x) && 
						(ds->absolute_X+ds->Length+dist>absX))
					{
						candidate_x=ds->absolute_X+ds->Length;
						candidate=i;
					}
				if (candidate>=0)
				{
					//found a new equation - set the cursor to it
					CExpression *c;
					c=(CExpression*)TheDocument[candidate].Object;
					if ((c->m_MaxNumRows<=1) ||
						(c->KeyboardStartAt(TheDocument[candidate].Length*ViewZoom/100,(absY-TheDocument[candidate].absolute_Y)*ViewZoom/100,-2)==0))
						KeyboardRefocus(c,c->m_NumElements);
					else
						m_IsKeyboardEntry=0;
					KeyboardEntryBaseObject=TheDocument+candidate;
					return 2; //this forces repaint
				}

				//we are going to create new object
				{
					int y_pos=absY;//KeyboardEntryBaseObject->absolute_Y;
					int x_pos=((KeyboardEntryBaseObject->absolute_X+3-GRID*(((m_NumElements==0) || (m_pElementList->Type==0))?1:2))/GRID)*GRID-3;

					GuidlinesFirstPass=1;
					GuidlineElement=-1;SizeNerbyList=0;
					int range=KeyboardEntryBaseObject->absolute_X-x_pos+1;
					for (int i=0;i<NumDocumentElements;i++)
					{
						tDocumentStruct *ds=TheDocument+i;
						if (ds!=KeyboardEntryBaseObject)
							if (CheckForGuidlines(i,x_pos+range/2,y_pos,range/2+1))
								GuidlineElement=i;
					}
					int make_text=0;
					//if ((this->m_NumElements==1) && (this->m_pElementList->Type==0))
					{
						if (prevEmptyBoxType==-1)
							make_text=IsText; //if we are 'moving' and empty box, then we will inherit its math/text type
						else
							make_text=prevEmptyBoxType;
					}
					prevEmptyBoxType=make_text;
					if (GuidlineElement>=0)
					{
						if ((TheDocument[GuidlineElement].absolute_X>=x_pos) &&
							(TheDocument[GuidlineElement].absolute_X<KeyboardEntryBaseObject->absolute_X))
						{
							x_pos=TheDocument[GuidlineElement].absolute_X;
							CheckForExtendedGuidlines(y_pos);
							PaintGuidlines(DC,y_pos);
							if (TheDocument[GuidlineElement].absolute_Y<-100) make_text=SelectedGuidelineType;

							GuidlineClearTimer=2;
						}
						else
							GuidlineElement=-1;
					}


					if (x_pos<10)
					{
						if (m_pElementList->Type!=1) {InsertEmptyElement(0,1,0,fcolor);m_KeyboardCursorPos=0;}
						return 1;
					}
					AddDocumentObject(1,x_pos,y_pos);
					TheDocument[NumDocumentElements-1].Object=(CObject*)new CExpression(NULL,NULL,DefaultFontSize);
					((CExpression*)(TheDocument[NumDocumentElements-1].Object))->m_StartAsText=make_text;
					if (make_text) ((CExpression*)(TheDocument[NumDocumentElements-1].Object))->m_Alignment=1;
					KeyboardEntryBaseObject=TheDocument+NumDocumentElements-1;
					KeyboardRefocus((CExpression*)TheDocument[NumDocumentElements-1].Object,0);
					return 2;
				}
				return 1;
			}

			//we fall out of the expression, we will try to move cursor at some other expression (to the left)
			CExpression *NextEditedObject=NULL;
			CElement *EL=m_pPaternalElement;
			int d1=EL->E1_posX+EL->E1_length*5/6;
			int d2=EL->E2_posX+EL->E2_length*5/6;
			int d3=EL->E3_posX+EL->E3_length*5/6;

			if ((m_pPaternalElement->Expression1==(CObject*)this) && (m_pPaternalElement->m_Type==1))
			{
				//index of a variable - moving the cursor at the end of the variable
				tElementStruct *ts=m_pPaternalExpression->GetElementStruct(m_pPaternalElement);
				if (ts)
				{
					m_pPaternalExpression->m_IsKeyboardEntry=(int)(ts-m_pPaternalExpression->m_pElementList)+1;
					m_pPaternalExpression->m_KeyboardCursorPos=(int)strlen(m_pPaternalElement->Data1);
					m_IsKeyboardEntry=0; 
					KeyboardEntryObject=(CObject*)m_pPaternalExpression;
					return 2;
				}
			}

			if (m_pPaternalElement->Expression2==(CObject*)this)
			{
				d1=EL->E2_posX-d1;
				d3=EL->E2_posX-d3;
				if (EL->Expression1) if ((d1>=0) && (abs(EL->E2_posY-EL->E1_posY)<=d1)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression1;
				if (EL->Expression3) if ((d3>=0) && (abs(EL->E2_posY-EL->E3_posY)<=d3)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression3;
			}
			if (m_pPaternalElement->Expression3==(CObject*)this)
			{
				d2=EL->E3_posX-d2;
				d1=EL->E3_posX-d1;
				if (EL->Expression2) if ((d2>=0) && (abs(EL->E3_posY-EL->E2_posY)<=d2)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression2;
				if (EL->Expression1) if ((d1>=0) && (abs(EL->E3_posY-EL->E1_posY)<=d1)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression1;
			}

			if (NextEditedObject)
			{
				//we found an expression inside the same object that is positioned to left
				KeyboardRefocus(NextEditedObject,NextEditedObject->m_NumElements);
				return 1;				
			}
			else
			{
				//we will continue at lower level expression
				//first find the currently edited object in its parent object list
				int ii;
				CExpression *parent=m_pPaternalExpression;
				CElement *pelement=m_pPaternalElement;
				if ((parent) && (pelement) && ((pelement->m_Type==6) || (pelement->m_Type==5)) && (pelement->Expression1==(CObject*)this) &&
					(parent->m_pPaternalElement) && (parent->m_pPaternalElement->m_Type==3) && (parent->m_NumElements==1) &&
					(parent->m_pPaternalElement->Expression1==(CObject*)parent))
				{
					//exponent over function! - we are jumping all the way out of the exponent element -//BABA
					pelement=parent->m_pPaternalElement;
					parent=parent->m_pPaternalExpression;
				}
				for (ii=0;ii<parent->m_NumElements;ii++)
					if ((parent->m_pElementList+ii)->pElementObject==pelement) break;
				if (ii==parent->m_NumElements) return 0;
				KeyboardRefocus(parent,ii);
				return 1;				
			}
		}

		m_IsKeyboardEntry--;
		theElement=m_pElementList+m_IsKeyboardEntry-1;
		if (theElement->Type==1)
		{
			//if this is another variable then go into EDIT mode
			m_KeyboardCursorPos=(short)strlen(theElement->pElementObject->Data1);
			if ((!IsText) || 
				(theElement->pElementObject->m_Text==4))
				m_KeyboardCursorPos--;
			return 1;
		}
		else if (theElement->Type==11)
		{
			//if this is just spacer (tab) then jump over it
			int tmp=m_NumElements;
			InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
			if (tmp==m_NumElements) m_IsKeyboardEntry--;
			m_KeyboardCursorPos=0;
			return 1;
		}
		else if (theElement->Type==4)
		{
			CExpression *newpos;
			if (theElement->pElementObject->E1_length+2*this->m_MarginX>=theElement->pElementObject->E2_length)
				newpos=(CExpression*)theElement->pElementObject->Expression1;
			else
				newpos=(CExpression*)theElement->pElementObject->Expression2;
			KeyboardRefocus(newpos,newpos->m_NumElements);
			return 1;
		}
		else
		{
			// first find X and Y position of the cursor (in the topmost expression)
			int X;
			int Y;
			X=theElement->X_pos+theElement->Length;
			Y=theElement->Y_pos;
			if ((theElement->Type==12) && (m_IsKeyboardEntry<m_NumElements))
			{
				X=(theElement+1)->X_pos;
				Y=(theElement+1)->Y_pos;
			}
			
			//then find our best candidate
			if (IsText==0)
			{
				if (KeyboardStartAt(X-1,Y,-2)==0)
				{
					m_IsKeyboardEntry++;
					if (m_IsKeyboardEntry<m_NumElements) if ((theElement+1)->Type==0) m_IsKeyboardEntry++;
					InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				}			
				return 1;
			}
			else
			{
				//this is the text box, but
				//the element to the left is not variable, we will check if it has 
				//Expression1 defined. If yes we will edit it. (Expression2 and 3 will not be tested)
				if ((theElement->pElementObject) && (theElement->pElementObject->Expression1))
				{
					CExpression *NextEditedObject=(CExpression*)theElement->pElementObject->Expression1;
					KeyboardRefocus(NextEditedObject,NextEditedObject->m_NumElements);
					return 1;				
				}

				//Nothing, jump over this one and create new empty variable
				int tmp=m_NumElements;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				if (tmp==m_NumElements) m_IsKeyboardEntry--;
				m_KeyboardCursorPos=0;
				if (m_MaxNumColumns==1) AdjustMatrix();
			
				return 1;
			}
		}
	}

 
	if (!IsALTDown)
	if ((nChar&0xFF)==0x05)  //RIGHT cursor arrow key - moves cursor to the right
	{
		DotAutomaticallyAdded=0;
		m_ModeDefinedAt=0;
		if (IsSHIFTDown)
		{
			//select to the left
						
			if (m_KeyboardCursorPos)
			{
				if (m_KeyboardCursorPos==(int)strlen(theElement->pElementObject->Data1)) m_IsKeyboardEntry++;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				IsEditedVariableEmpty=1;
			}			
			theElement=KeyboardSplitVariable();

			this->DeselectExpressionExceptKeyboardSelection();

			//now, determine matrix rows and columns of selection
			int row=0,column=0;
			int minc=0x7FFF,minr=0x7FFF,maxc=0,maxr=0;
			int cursor_row=0,cursor_column=0;
			int is_matrix=0;
			for (int i=0;i<m_NumElements;i++)
			{
				tElementStruct *ts=m_pElementList+i;
				if (ts->Type==11) column++;
				else if (ts->Type==12) {column=0;row++;}
				else if ((ts->IsSelected==2) || (i==m_IsKeyboardEntry-1))
				{
					if (column<minc) minc=column;
					if (column>maxc) maxc=column;
					if (row<minr) minr=row;
					if (row>maxr) maxr=row;
				}
				if (i==m_IsKeyboardEntry-1) {cursor_row=row;cursor_column=column;}
			}
			if ((maxr>minr) || (maxc>minc)) is_matrix=1;

			if ((!is_matrix))
			{
				int ii=m_IsKeyboardEntry-2;			
				if ((m_IsKeyboardEntry==m_NumElements) || ((m_pElementList+m_IsKeyboardEntry)->IsSelected!=2))
					for (ii;ii>=0;ii--)
					{
						if ((m_pElementList+ii)->IsSelected!=2) break;
					}

				if (ii==m_IsKeyboardEntry-2)
				{
					int has_columns=0;
					for (ii=m_IsKeyboardEntry;ii<this->m_NumElements;ii++)
					{
						tElementStruct *ts=m_pElementList+ii;
						if (ts->Type==12) /*if (m_IsText) continue; else*/ break;
						if (ts->Type==11) {has_columns=1;continue;}
						if (ts->IsSelected!=2) break;
					}
					if (ii<this->m_NumElements) if ((m_pElementList+ii)->Type!=12) SelectElement(2,ii);
					if (has_columns) SelectElement(2,m_IsKeyboardEntry-1);

					AdjustSelection(2);
					if (m_IsMatrixElementSelected)
					{
						int ii;
						for (ii=m_IsKeyboardEntry-1;ii>=0;ii--)
						{
							if (((m_pElementList+ii)->Type==11) ||((m_pElementList+ii)->Type==12))
								break;
						}
						ii++;
						DeleteElement(m_IsKeyboardEntry-1);
						InsertEmptyElement(ii,1,0,fcolor);
						m_IsKeyboardEntry=ii+1;
					}
				}
				else
				{
					SelectElement(0,ii+1);
				}
			}
			else			
			{
				if ((cursor_column==maxc) && (maxc>minc))
				{
					for (int ii=0;ii<m_MaxNumRows;ii++)
					{
						int k=FindMatrixElement(ii,minc,0);
						if (k>=0)
						for (int jj=k;jj<m_NumElements;jj++)
						{
							SelectElement(0,jj);
							if ((m_pElementList+jj)->Type==11) break;
							if ((m_pElementList+jj)->Type==12) break;
						}
					}
				}
				else
				{
					maxc++;if (maxc>=m_MaxNumColumns) maxc=m_MaxNumColumns-1;
					int k=FindMatrixElement(minr,maxc,0);
					if (k<0) k=0;
					SelectElement(2,k);
					AdjustSelection(2);
				}
			}
			if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

			return 1;
		}
		if (theElement->Type==6) //if we are editing function name
		{
			m_KeyboardCursorPos=0;
			m_IsKeyboardEntry++;
			InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
			return 1;
		}
		if (m_KeyboardCursorPos<(short)strlen(theElement->pElementObject->Data1))
		{
			m_KeyboardCursorPos++;
			DeselectExpression();
			if ((m_KeyboardCursorPos==(short)strlen(theElement->pElementObject->Data1)) && (theElement->Type==1) && (theElement->pElementObject->m_Text==4))
			{
				//for variables that are right-spliced continue
			}
			else
				return 1;
		}

		int tmpret=ResolveKnownFunctions(DC,zoom,nChar,nRptCnt,nFlags,fcolor,theElement);
		if (tmpret) IsSpacebarOnlyHit=0;
		if (tmpret==2) return 1; //editing is continued at other expression
		if (tmpret==1) 
		{
			theElement=m_pElementList+m_IsKeyboardEntry-1;
			EditedVariable=theElement->pElementObject;
			IsEditedVariableEmpty=(strlen(EditedVariable->Data1)==0)?1:0;
		}

		//delete this variable if empty
		int tmp=m_NumElements;
		if (IsEditedVariableEmpty) 
		{
			if (RemoveEmptyVariable(DC,theElement)) tmp--; else m_IsKeyboardEntry++;
		}
		else
			m_IsKeyboardEntry++;

		DeselectExpression();


		

		if ((m_IsKeyboardEntry>tmp) || (/*(IsText==0) &&*/ (m_pPaternalExpression==NULL) && ((m_pElementList+m_IsKeyboardEntry-1)->Type==12)))
		{
			m_IsKeyboardEntry--;

			if (m_pPaternalExpression==NULL)
			{
				//we were editing the main line (bottom level expression)
				//int X=(parent->m_pElementList+parent->m_NumElements-1)->X_pos+(parent->m_pElementList+parent->m_NumElements-1)->Length;
				//int Y=0;
				if (KeyboardEntryBaseObject->Type==2) return 1;

				int candidate=-1;
				int candidate_x=100000;
				int absX=KeyboardEntryBaseObject->Length+KeyboardEntryBaseObject->absolute_X;
				int absY=KeyboardEntryBaseObject->absolute_Y+(m_pElementList+m_IsKeyboardEntry-1)->Y_pos*100/ViewZoom;
				int dist=3*GRID;
				if ((m_NumElements==0) || (m_pElementList->Type==0)) dist=2*GRID;

				tDocumentStruct *ds=TheDocument;
				for (int i=0;i<NumDocumentElements;i++,ds++)
					if ((ds->Type==1) && (ds->Object) && 
						(ds->absolute_Y-ds->Above<absY) &&
						(ds->absolute_Y+ds->Below>absY) &&
						(ds->absolute_X>absX) &&
						(ds->absolute_X<candidate_x) && 
						(ds->absolute_X-dist<absX))
					{
						candidate_x=ds->absolute_X;
						candidate=i;
					}
				if (candidate>=0)
				{
					//found a new equation - try to set the cursor to it
					CExpression *c;
					c=(CExpression*)TheDocument[candidate].Object;
					if ((c->m_MaxNumRows<=1) ||
						(c->KeyboardStartAt(0,(absY-TheDocument[candidate].absolute_Y)*ViewZoom/100,2)==0))
						KeyboardRefocus(c,0);
					else
						m_IsKeyboardEntry=0;
					KeyboardEntryBaseObject=TheDocument+candidate;
					return 2; //this forces repaint
				}

				//we are going to create new object
				{
					int prev_x_pos=KeyboardEntryBaseObject->absolute_X;
					if (m_pElementList->Type) 
						prev_x_pos+=KeyboardEntryBaseObject->Length;

					int y_pos=absY;
					int x_pos=((KeyboardEntryBaseObject->absolute_X+KeyboardEntryBaseObject->Length+GRID*(((m_NumElements==0) || (m_pElementList->Type==0))?1:2))/GRID)*GRID-3;


					GuidlinesFirstPass=1;
					GuidlineElement=-1;SizeNerbyList=0;
					int range=x_pos-prev_x_pos+1;

					for (int i=0;i<NumDocumentElements;i++)
					{
						tDocumentStruct *ds=TheDocument+i;
						if (ds!=KeyboardEntryBaseObject)
							if (CheckForGuidlines(i,(x_pos+prev_x_pos)/2,y_pos,range/2))
								GuidlineElement=i;
					}
					int make_text=0;
					//if ((this->m_NumElements==1) && (this->m_pElementList->Type==0))
					{
						if (prevEmptyBoxType==-1)
							make_text=IsText; //if we are 'moving' and empty box, then we will inherit its math/text type
						else
							make_text=prevEmptyBoxType;
					}
					prevEmptyBoxType=make_text;
					if (GuidlineElement>=0)
					{
						if ((TheDocument[GuidlineElement].absolute_X<=x_pos) &&
							(TheDocument[GuidlineElement].absolute_X>KeyboardEntryBaseObject->absolute_X))
						{
							x_pos=TheDocument[GuidlineElement].absolute_X;
							CheckForExtendedGuidlines(y_pos);
							PaintGuidlines(DC,y_pos);
							if (TheDocument[GuidlineElement].absolute_Y<-100) make_text=SelectedGuidelineType;
							GuidlineClearTimer=2;
						}
						else
							GuidlineElement=-1;
					}

					AddDocumentObject(1,x_pos,y_pos);
					TheDocument[NumDocumentElements-1].Object=(CObject*)new CExpression(NULL,NULL,DefaultFontSize);
					((CExpression*)TheDocument[NumDocumentElements-1].Object)->m_StartAsText=make_text;
					if (make_text) ((CExpression*)(TheDocument[NumDocumentElements-1].Object))->m_Alignment=1;

					KeyboardEntryBaseObject=TheDocument+NumDocumentElements-1;
					KeyboardRefocus((CExpression*)TheDocument[NumDocumentElements-1].Object,0);
					return 2;
				}
				return 1;
			}

			//we fall out of the expression, we will try to move cursor at some other expression (to the right)
			CExpression *NextEditedObject=NULL;
			CElement *EL=m_pPaternalElement;

			if (m_pPaternalElement->Expression2==(CObject*)this)
			{
				if (EL->Expression1) if ((EL->E1_posX)>(EL->E2_posX+EL->E2_length)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression1;
				if (EL->Expression3) if ((EL->E3_posX)>(EL->E2_posX+EL->E2_length)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression3;
			}
			if (m_pPaternalElement->Expression3==(CObject*)this)
			{
				if (EL->Expression2) if ((EL->E2_posX)>(EL->E3_posX+EL->E3_length)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression2;
				if (EL->Expression1) if ((EL->E1_posX)>(EL->E3_posX+EL->E3_length)) NextEditedObject=(CExpression*)m_pPaternalElement->Expression1;
			}

			if (NextEditedObject)
			{
				//we found an expression inside the same object that is positioned to left
				KeyboardRefocus(NextEditedObject,0);
				return 1;				
			}
			else
			{
				//we will continue at lower level expression
				CExpression *parent=m_pPaternalExpression;
				CElement *pelement=m_pPaternalElement;

				if ((pelement->m_Type==6) && (pelement->Expression1==(CObject*)this) &&
					(parent->m_pPaternalElement) && (parent->m_pPaternalElement->m_Type==3) && (parent->m_NumElements==1) &&
					(parent->m_pPaternalElement->Expression1==(CObject*)parent))
				{
					//function with exponent!!! - special handling as we don't want to jump over insertion point of the exponent function //BABA
					pelement=parent->m_pPaternalElement;
					parent=parent->m_pPaternalExpression;
				}

				//first find the currently edited object in its parent object list
				int ii;
				
				for (ii=0;ii<parent->m_NumElements;ii++)
					if ((parent->m_pElementList+ii)->pElementObject==pelement) break;
				if (ii==parent->m_NumElements) return 0;

				KeyboardRefocus(parent,ii+1);
				return 1;				
			}
		}

		theElement=m_pElementList+m_IsKeyboardEntry-1;
		if (theElement->Type==1)
		{
			//if this is another variable then go into EDIT mode
			if ((IsText==0) || 
				(theElement->pElementObject->m_Text==2) || (theElement->pElementObject->m_Text==3))
				m_KeyboardCursorPos=1; else m_KeyboardCursorPos=0;
			return 1;
		}
		else if (theElement->Type==11)
		{
			//if the next element is spacer (tab) jump over it
			m_IsKeyboardEntry++;
			InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
			m_KeyboardCursorPos=0;
			return 1;
		}
		else if (theElement->Type==4) //fractions - we are always entering the numerator or the denominator
		{
			CExpression *newpos;
			if (theElement->pElementObject->E1_length+2*this->m_MarginX>=theElement->pElementObject->E2_length)
				newpos=(CExpression*)theElement->pElementObject->Expression1;
			else
				newpos=(CExpression*)theElement->pElementObject->Expression2;
			KeyboardRefocus(newpos,0);
			return 1;
				
		}
		else
		{
			// first find X and Y position of the cursor (in the topmost expression)
			int X;
			int Y;
			X=theElement->X_pos;
			Y=theElement->Y_pos;

			//then find our best candidate
			if (IsText==0)
			{
				if (KeyboardStartAt(X+1,Y,2)==0)
				{
					if (m_IsKeyboardEntry>1) if ((theElement-1)->Type==0) m_IsKeyboardEntry--;
					InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				}

				return 1;
			}
			else
			{
				//the element to the right is not variable, we will check if it has 
				//Expression1 defined. If yes we will edit it. (Expression2 and 3 will not be tested)
				if ((theElement->pElementObject) && (theElement->pElementObject->Expression1))
				{
					CExpression *NextEditedObject=(CExpression*)theElement->pElementObject->Expression1;
					int pos=0;
					if ((theElement->Type==3) && (NextEditedObject->m_pElementList->Type) &&
						(theElement->pElementObject->Expression1) && ((((CExpression*)theElement->pElementObject->Expression1)->m_ParenthesesFlags&0x81)==0)) pos=1; //jumping over the frist insertion point in an exponent - //BABA
					KeyboardRefocus(NextEditedObject,pos);
					return 1;				
				}

				//jump over this one and create new empty variable
				m_IsKeyboardEntry++;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				return 1;
			}
		}

	}


	if ((((nChar&0xFF)==3) || ((nChar&0xFF)==2)) && (IsSHIFTDown)) //SHIFT+UP/DOWN key
	{
		DotAutomaticallyAdded=0;
		if (m_NumElements==1)
		{
			//togles vertical/horizontal orientattion of equation
			CExpression *parent=this;
			while (parent->m_pPaternalExpression) parent=parent->m_pPaternalExpression;
			if (parent)
			{
				parent->m_IsVertical=(parent->m_IsVertical)?0:1; // change the orientation by the up or down key
			}
			if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();
			return 1;
		}
		else
		{
			//check if there is a line wraper in front or below somewhwre
			int wraper_found=0;
			if (nChar==3)
				for (int i=m_IsKeyboardEntry-1;i>=0;i--)
				{
					if (((m_pElementList+i)->Type==2) && ((m_pElementList+i)->pElementObject->Data1[0]==(char)0xFF)) {wraper_found=1; break;}
					if (((m_pElementList+i)->Type==11) || ((m_pElementList+i)->Type==12)) break;
				}
			else
				for (int i=m_IsKeyboardEntry;i<m_NumElements;i++)
				{
					if (((m_pElementList+i)->Type==2) && ((m_pElementList+i)->pElementObject->Data1[0]==(char)0xFF)) {wraper_found=1; break;}
					if (((m_pElementList+i)->Type==11) || ((m_pElementList+i)->Type==12)) break;
				}

			if (wraper_found)
			{
				if (m_KeyboardCursorPos==0) KeyboardSplitVariable();
				int X,Y;
				int dir=1;
				short l,a,b;
				this->CalculateSize(DC,zoom,&l,&a,&b);
				GetKeyboardCursorPos(&X,&Y);
					if (nChar==2) Y++; else {Y--;dir=-1;}
				int oldpos=m_IsKeyboardEntry;
				int oldnum=m_NumElements;
				if (this->KeyboardStartAt(X,Y,dir,1))
				{
					if (m_IsKeyboardEntry>oldpos)
					{
						for (int i=oldpos;i<=m_IsKeyboardEntry;i++)
							this->SelectElement(2,i-1);
						if ((m_pElementList+oldpos-1)->pElementObject->Data1[0]==0)
						{DeleteElement(oldpos-1);m_IsKeyboardEntry--;}
					}
					if (m_IsKeyboardEntry<oldpos)
					{
						if (m_NumElements>oldnum) oldpos++;
						for (int i=m_IsKeyboardEntry;i<=oldpos;i++)
							this->SelectElement(2,i-1);
						if ((m_pElementList+oldpos-1)->pElementObject->Data1[0]==0)
							DeleteElement(oldpos-1);
					}
				}
				if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

				return 1;
			}

			if (m_KeyboardCursorPos)
			{
				if (m_KeyboardCursorPos==(int)strlen(theElement->pElementObject->Data1)) m_IsKeyboardEntry++;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				IsEditedVariableEmpty=1;
			}			
			theElement=KeyboardSplitVariable();

			DeselectExpressionExceptKeyboardSelection();
			
			int row=0,column=0;
			int minc=0x7FFF,minr=0x7FFF,maxc=0,maxr=0;
			int cursor_row=0,cursor_column=0;
			for (int i=0;i<m_NumElements;i++)
			{
				tElementStruct *ts=m_pElementList+i;
				if (ts->Type==11) column++;
				else if (ts->Type==12) {column=0;row++;}
				else if ((ts->IsSelected==2) || (i==m_IsKeyboardEntry-1))
				{
					if (column<minc) minc=column;
					if (column>maxc) maxc=column;
					if (row<minr) minr=row;
					if (row>maxr) maxr=row;
				}
				if (i==m_IsKeyboardEntry-1) {cursor_row=row;cursor_column=column;}
			}
			if ((minc>maxc) || (minr>maxr)) 
			{
				SelectMatrixElement(cursor_row,cursor_column,2);
				if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

				return 1;
			}

			if ((cursor_row==minr) && (maxr>cursor_row) && ((nChar&0xFF)==3)) //up key
			{
				//removes from selection
				int k=FindMatrixElement(maxr,0,0);
				if (k>=0)
				while (k<m_NumElements)
					SelectElement(0,k++);
				if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

				return 1;
			}
			if ((cursor_row==maxr) && (minr<cursor_row) && ((nChar&0xFF)==2)) //down key
			{
				//removes from selection
				int k=FindMatrixElement(minr+1,0,0);
				k--;
				while (k>=0)
					SelectElement(0,k--);
				if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

				return 1;
			}
			if ((nChar&0xFF)==3) minr--; //up key
			if ((nChar&0xFF)==2) maxr++; //down key
			
			if (minr<0) minr=0;
			if (maxr>m_MaxNumRows-1) maxr=m_MaxNumRows-1;

			if ((minr!=maxr))
			{
				int k=FindMatrixElement(minr,minc,0);
				if (k<0) k=0;
				SelectElement(2,k);
				k=FindMatrixElement(maxr,maxc,0);
				if (k<0) k=0;
				SelectElement(2,k);
				AdjustSelection(2);
			}
			if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();
			
			return 1;
		}
	}

	//WORKING WITH KEYBOARD SELECTIONS  (keyboard implanting and others)

	{
		int mi,mx;
		int found=0;
		for (mi=0;mi<=m_IsKeyboardEntry-2;mi++)
			if ((this->m_pElementList+mi)->IsSelected==2) {found=1;break;}
		if (!found) mi=m_IsKeyboardEntry;

		for (mx=m_NumElements-1;mx>=m_IsKeyboardEntry;mx--)
			if ((this->m_pElementList+mx)->IsSelected==2) {found=2;break;}
		if (found!=2) mx=m_IsKeyboardEntry-2;
				
		if (found)
		{			
			char ch=toupper(nChar&0xFF);

			if (ch==13)
			{
				//the ENTER key opens pop-up menu
				TempPopupExpression=new CExpression(NULL,NULL,100);
				TempPopupExpression->CopyExpression(this,0);
				TempPopupExpression->m_IsMatrixElementSelected=0;
				TempPopupExpression->m_Selection=0;

				for (int ii=mi;ii<=mx;ii++)
					TempPopupExpression->SelectElement(1,ii);
				TempPopupExpression->DeleteElement(m_IsKeyboardEntry-1);
				short l,a,b;
				TempPopupExpression->CalculateSize(DC,ViewZoom,&l,&a,&b);

				EasycastListStart=0;
				if ((mi<mx) || 
					((mi==mx) && ((TempPopupExpression->m_pElementList+mi)->Type!=0) && ((TempPopupExpression->m_pElementList+mi)->Type!=11) && ((TempPopupExpression->m_pElementList+mi)->Type!=12)))
				{
					if (m_IsKeyboardEntry-1<mx) Popup->ShowPopupMenu(TempPopupExpression,theApp.m_pMainWnd,3,m_IsKeyboardEntry);
					if (m_IsKeyboardEntry-1>mi) Popup->ShowPopupMenu(TempPopupExpression,theApp.m_pMainWnd,3,m_IsKeyboardEntry-m_NumElements-1);				
				}
				return 1;
			}
			
			if ((ch==0x07) || (ch==0x08))
			{
				//backspace and DEL will delete the contents
				if (ch==0x07)
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("del key",20304);
				else
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);

				/*if (BackspaceStorage==NULL) 
				{
					BackspaceStorage=new CExpression(NULL,NULL,100);
					BackspaceStorage->CopyExpression(this,0,0,0);
					BackspaceStorageOriginal=this;
				}*/

				if (IsEditedVariableEmpty)
					DeleteElement(m_IsKeyboardEntry-1);

				mi=0;
				for (int i=0;i<m_NumElements;i++)
				{
					if ((m_pElementList+i)->IsSelected==2) {mi=i;break;}
				}
				if (mi>=m_NumElements) mi=m_NumElements-1;
				DeleteSelection(2);
				if (mi) if ((m_pElementList+mi-1)->Type==0) mi--;
				if (mi>m_NumElements) mi=m_NumElements;
				m_IsKeyboardEntry=mi+1;				
				InsertEmptyElement(mi,1,0,fcolor);
				m_KeyboardCursorPos=0;		
				if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();
				return 1;
			}

			if ((ch=='B') || (ch=='I') || //bold, italic
				(ch=='U') || (ch=='S') || (ch=='O') || //underline, strikeout, overline
				(ch=='R') || (ch=='G') || // red, green
				(ch=='N')) //normalization
			{
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("font formatting",20218);			
				for (int ii=mi;ii<=mx;ii++)
				{
					tElementStruct *ts=m_pElementList+ii;
					if (ts->pElementObject)
					{
						if ((ts->Type==1) && (ts->pElementObject))
						{
							for (int jj=0;jj<24;jj++)
							{
								if (ch=='B') ts->pElementObject->Data2[jj]|=0x01;
								if (ch=='I') ts->pElementObject->Data2[jj]|=0x02;
								if (ch=='N') ts->pElementObject->Data2[jj]&=0xFC;
							}
						}
						if (ch=='R') ts->pElementObject->m_Color=1;
						if (ch=='G') ts->pElementObject->m_Color=2;
						if (ch=='N') ts->pElementObject->m_Color=-1;
					}
					if (ch=='O') ts->Decoration=4;
					if (ch=='U') ts->Decoration=3;
					if (ch=='S') ts->Decoration=1;
					if (ch=='N') ts->Decoration=0;
				}				
				this->DeselectExpression();
				if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();
				return 1;
			}

			if ((ch=='/') || (ch=='C') || (ch=='#') || (ch=='`') || ((ch>='0') && (ch<='9')) || (ch=='\\') ||
				(ch=='(') || (ch=='[') || (ch=='{') || (ch=='|') || (ch=='}'))
			{
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("keyboard implanting",20306);			
				if (IsEditedVariableEmpty)
				{
					DeleteElement(m_IsKeyboardEntry-1);
					if (m_IsKeyboardEntry-1<=mx) mx--;
					if (m_IsKeyboardEntry-1<=mi) mi--;
				}

				if (ch=='C')
				{
					InsertEmptyElement(mx+1,9,0,fcolor);
					CExpression *base=(CExpression*)((m_pElementList+mx+1)->pElementObject->Expression1);
					CExpression *low=(CExpression*)((m_pElementList+mx+1)->pElementObject->Expression3);
					for (int ii=mi;ii<=mx;ii++)
					{
						if ((m_pElementList+mi)->pElementObject)
							(m_pElementList+mi)->pElementObject->m_Text=0;
						base->InsertElement(m_pElementList+mi,base->m_NumElements);
						DeleteElement(mi);
					}
					KeyboardRefocus(low,0);
					if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();
					return 2;
				}
				if ((ch=='/') || (ch=='#') || (ch=='`'))
				{
					InsertEmptyElement(mx+1,4,0,fcolor);
					CExpression *num=(CExpression*)((m_pElementList+mx+1)->pElementObject->Expression1);
					CExpression *denom=(CExpression*)((m_pElementList+mx+1)->pElementObject->Expression2);
					for (int ii=mi;ii<=mx;ii++)
					{
						if ((m_pElementList+mi)->pElementObject)
							(m_pElementList+mi)->pElementObject->m_Text=0;
						num->InsertElement(m_pElementList+mi,num->m_NumElements);
						DeleteElement(mi);
					}
					KeyboardRefocus(denom,0);
					if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

					return 2;
				}
				if ((ch>='0') && (ch<='9'))
				{
					InsertEmptyElement(mx+1,3,ch,fcolor);
					CExpression *num=(CExpression*)((m_pElementList+mx+1)->pElementObject->Expression1);
					for (int ii=mi;ii<=mx;ii++)
					{
						if ((m_pElementList+mi)->pElementObject)
							(m_pElementList+mi)->pElementObject->m_Text=0;
						num->InsertElement(m_pElementList+mi,num->m_NumElements);
						DeleteElement(mi);
					}
					m_IsKeyboardEntry=mi+2;
					InsertEmptyElement(mi+1,1,0,fcolor);
					m_KeyboardCursorPos=0;
					if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

					return 1;
				}
				
				if ((ch=='\\'))
				{
					InsertEmptyElement(mx+1,6,36,fcolor);
					CExpression *num=(CExpression*)((m_pElementList+mx+1)->pElementObject->Expression1);
					for (int ii=mi;ii<=mx;ii++)
					{
						if ((m_pElementList+mi)->pElementObject)
							(m_pElementList+mi)->pElementObject->m_Text=0;
						num->InsertElement(m_pElementList+mi,num->m_NumElements);
						DeleteElement(mi);
					}
					m_IsKeyboardEntry=mi+1;
					m_KeyboardCursorPos=0;
					if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

					return 1;
				}
				if ((ch=='(') || (ch=='[') || (ch=='{') || (ch=='|') || (ch=='}'))
				{
					InsertEmptyElement(mx+1,5,(ch=='}')?'{':ch,fcolor);
					CExpression *num=(CExpression*)((m_pElementList+mx+1)->pElementObject->Expression1);
					for (int ii=mi;ii<=mx;ii++)
					{
						if ((m_pElementList+mi)->pElementObject)
							(m_pElementList+mi)->pElementObject->m_Text=0;
						num->InsertElement(m_pElementList+mi,num->m_NumElements);
						DeleteElement(mi);
					}
					if (ch=='}')
					{
						num->m_Alignment=2;
						num->m_ParenthesesFlags|=0x08;
					}

					m_IsKeyboardEntry=mi+2;
					InsertEmptyElement(mi+1,1,0,fcolor);
					m_KeyboardCursorPos=0;
					if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

					return 1;
				}
			}
		}
	}

	if (((nChar&0xFF)==0x0D) && (!IsSHIFTDown)) //ENTER key - continues edit at different expression 
	{		
		if ((GetKeyState(VK_SPACE)&0xFFFE) && (is_external))
		{
			//Spacebar + Enter changes the typing mode (math/text)
			goto toggle_keymode;
		}

		DotAutomaticallyAdded=0;
		if (ResolveKnownFunctions(DC,zoom,' ',nRptCnt,nFlags,fcolor,theElement))
		{
			IsSpacebarOnlyHit=0;
			return 1;
		}

		if (((IsTextContained(m_IsKeyboardEntry-1,0)) && (this->m_pPaternalElement==NULL) && (this->m_MaxNumColumns==1) && (this->m_MaxNumRows==1))
			|| ((IsALTDown) && (!KeyboardExponentMode) && (!KeyboardIndexMode)))
		{
			//inserting line-wrap 

			//special handling for text boxes - if two consecutive enter keys, it will
			//split textbox (or create new one just below)
			if (((m_pElementList+m_IsKeyboardEntry-1)->Type==1) && (m_KeyboardCursorPos==0) /*&& (m_MaxNumColumns==1) && (m_MaxNumRows==1)*/ &&
				((m_IsKeyboardEntry==1) || 
				(((m_pElementList+m_IsKeyboardEntry-2)->Type==2) && ((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]==(char)0xFF)) ||
				((m_pElementList+m_IsKeyboardEntry-2)->Type==11) ||
				((m_pElementList+m_IsKeyboardEntry-2)->Type==12)))
			{
				//if the cursor is at the beginning of a paragraph

				if ((this->m_pPaternalExpression) || (m_MaxNumColumns>1) || (m_MaxNumRows>1))
				{
					//if this text box is nested into an equation, handle it differently
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("Enter key",20307);
					theElement=KeyboardSplitVariable();

					//deletes the last line wraper if it is found at the end of expression
					if ((m_IsKeyboardEntry==m_NumElements) && (m_NumElements>2))
						if (((m_pElementList+m_NumElements-2)->Type==2) && ((m_pElementList+m_NumElements-2)->pElementObject->Data1[0]==(char)0xFF))
						{
							DeleteElement(m_NumElements-2);
							m_IsKeyboardEntry--;
						}
				}
				else
				{
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("Enter key",20307); //text checked in the backspace handling
					theElement=KeyboardSplitVariable();
					if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;
					if (KeyboardEntryBaseObject==NULL) return 2;
					if (KeyboardEntryBaseObject->Type==2) return 2;

					if (m_IsKeyboardEntry==1)
					{
						KeyboardEntryBaseObject->absolute_Y+=m_FontSize/5;
						KeyboardEntryBaseObject->MovingDotState|=0x80;
						((CMainFrame*)(theApp.m_pMainWnd))->RearangeObjects(m_FontSize/5);			
						return 2;
					}
					else if (m_IsKeyboardEntry>2)
					{
						CExpression *tmp=new CExpression(NULL,NULL,100);
						for (int i=m_IsKeyboardEntry;i<m_NumElements;i++)
							tmp->InsertElement(this->m_pElementList+i,i-m_IsKeyboardEntry);
						//while ((tmp->m_pElementList->Type==2) && (tmp->m_pElementList->pElementObject->Data1[0]==(char)0xFF)) tmp->DeleteElement(0);

						while (m_NumElements>m_IsKeyboardEntry-2)
							DeleteElement(m_IsKeyboardEntry-2);
						m_IsKeyboardEntry=0;
						this->KeyboardInsertNewEquation(DC,zoom,nChar,(tmp->m_pElementList->Type)?tmp:NULL,IsText);
						delete tmp;
					}
					return 1;
				}
			}
			else 
			{
				//if the cursor is not at the beginning of a paragraph 

				if (IsEditedVariableEmpty) 
					{RemoveEmptyVariable(DC,theElement);m_IsKeyboardEntry--;}
				else if ((m_IsKeyboardEntry>1) || (m_KeyboardCursorPos>0))
				{
					if ((m_KeyboardCursorPos>0) && (m_KeyboardCursorPos<(int)strlen(theElement->pElementObject->Data1)))
					{
						this->KeyboardSplitVariable();
					}

					if (m_IsKeyboardEntry>0)
					{
						theElement=m_pElementList+m_IsKeyboardEntry-1;
						if (theElement->Type==1)
						if ((int)strlen(theElement->pElementObject->Data1)>m_KeyboardCursorPos) m_IsKeyboardEntry--;
					}
				}
				int found_break=0;
				for (int i=0;i<m_NumElements;i++)
					if (((m_pElementList+i)->Type==11) || ((m_pElementList+i)->Type==12) || 
						(((m_pElementList+i)->Type==2) && ((m_pElementList+i)->pElementObject->Data1[0]==(char)0xFF)))
						found_break=1;
				if (!found_break) m_Alignment=1;
				if ((!found_break) && (IsTextContained(-1))) {m_Alignment=1;m_StartAsText=1;}
				InsertEmptyElement(m_IsKeyboardEntry,2,(char)0xFF,fcolor);
				InsertEmptyElement(m_IsKeyboardEntry+1,1,0,fcolor);
				m_IsKeyboardEntry+=2;
				m_KeyboardCursorPos=0;
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;
				return 1;
			}
		}

		if (IsEditedVariableEmpty)
			{RemoveEmptyVariable(DC,theElement);m_IsKeyboardEntry--;}
	
		DeselectExpression();
		
		

		if ((m_MaxNumColumns>1) || (m_MaxNumRows>1))
		{
			//jump into the next column/row
			for (int i=m_IsKeyboardEntry;i<m_NumElements;i++)
			{
				tElementStruct *ts=m_pElementList+i;
				if ((ts->Type==11) || ((ts->Type==12) && (i<m_NumElements-1)))
				{
					//first delete the newline if there is nothing in the last line of text
					if (m_IsKeyboardEntry)
					{
						tElementStruct *ts=m_pElementList+m_IsKeyboardEntry-1;
						if ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF) && 
							(((ts+1)->Type==11) || ((ts+1)->Type==12)))
						{
							DeleteElement(m_IsKeyboardEntry-1);
							i--;
						}
					}

					InsertEmptyElement(i+1,1,0,fcolor);
					m_IsKeyboardEntry=i+2;
					m_KeyboardCursorPos=0;
					return 1;
				}
			}
		}
		
		//exit if we were editing the main line (bottom level expression)
		if ((m_pPaternalElement==NULL) || (m_pPaternalExpression==NULL)) 
		{
			if ((KeyboardEntryObject) && (KeyboardEntryBaseObject))
			{
				InsertEmptyElement(m_NumElements,1,0,fcolor);
				m_IsKeyboardEntry=m_NumElements;
				m_KeyboardCursorPos=0;
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("Enter key",20307); //text checked in the backspace handling
				DeleteElement(m_NumElements-1);
				if ((this->m_MaxNumColumns>1) || (this->m_MaxNumRows>1)) this->AdjustMatrix();

				m_IsKeyboardEntry=0;
				this->KeyboardInsertNewEquation(DC,zoom,nChar,0,IsText);
				return 1;
			}
			
			return 0;
		}

		int prevkeyboardentry=m_IsKeyboardEntry;
		m_IsKeyboardEntry=0;

		CExpression *NextEditedObject=NULL;
		if (m_pPaternalElement->m_Type==4) //fractions
		{
			if ((m_pPaternalElement->Expression1==(CObject*)this) && (((CExpression*)(m_pPaternalElement->Expression1))->m_pElementList->Type))
			{
				CExpression *e2=((CExpression*)m_pPaternalElement->Expression2);
				if (e2->m_NumElements==1)
				{
					if (e2->m_pElementList->Type==0) NextEditedObject=(CExpression*)m_pPaternalElement->Expression2;
					else if (e2->m_pElementList->Type==6)
					{
						CElement *el=e2->m_pElementList->pElementObject;
						if ((el->Expression1) && (((CExpression*)el->Expression1)->m_pElementList->Type==0))
							if (el->IsDifferential())
								NextEditedObject=(CExpression*)el->Expression1;
					}
				}
			}
			if ((m_pPaternalElement->Expression2==(CObject*)this) &&
				(((CExpression*)(m_pPaternalElement->Expression2))->m_pElementList->Type) &&
				(((CExpression*)(m_pPaternalElement->Expression1))->m_pElementList->Type==0))
					NextEditedObject=(CExpression*)m_pPaternalElement->Expression1;
		}
		if (m_pPaternalElement->m_Type==3) //exponent
		{
			if (m_pPaternalElement->Expression2==(CObject*)this)
				if ((((CExpression*)(m_pPaternalElement->Expression1))->m_pElementList->Type==6) &&
					(((CExpression*)(m_pPaternalElement->Expression1))->m_NumElements==1))
				{
					CExpression *tmp=(CExpression*)(((CExpression*)(m_pPaternalElement->Expression1))->m_pElementList->pElementObject->Expression1);
					if ((tmp) && (tmp->m_pElementList->Type==0))
						NextEditedObject=tmp;
				}
		}
		if ((m_pPaternalElement->m_Type==6) || //functions
			(m_pPaternalElement->m_Type==8)) //root
		{
			if (m_pPaternalElement->Expression1)
			{
				if (m_pPaternalElement->Expression2==(CObject*)this)
					if (((CExpression*)(m_pPaternalElement->Expression1))->m_pElementList->Type==0)
						NextEditedObject=(CExpression*)m_pPaternalElement->Expression1;
			}
		}

		if  (m_pPaternalElement->m_Type==9) //condition
		{
			if (m_pPaternalElement->Expression2==(CObject*)this)
				NextEditedObject=(CExpression*)m_pPaternalElement->Expression3;
		}
		if (m_pPaternalElement->m_Type==7) //sigma, pi , integral
		{
			if ((m_pPaternalElement->Expression3==(CObject*)this) &&
				(((CExpression*)(m_pPaternalElement->Expression3))->m_pElementList->Type) &&
				//(((CExpression*)(m_pPaternalElement->Expression3))->m_NumElements>1) &&
				(((CExpression*)(m_pPaternalElement->Expression2))->m_pElementList->Type==0))
				NextEditedObject=(CExpression*)m_pPaternalElement->Expression2;  //from upper to lower limit (if lower limit not defined)
			if ((m_pPaternalElement->Expression2==(CObject*)this) &&
				(((CExpression*)(m_pPaternalElement->Expression2))->m_pElementList->Type) &&
				(((CExpression*)(m_pPaternalElement->Expression3))->m_pElementList->Type==0))
				NextEditedObject=(CExpression*)m_pPaternalElement->Expression3; //from lower to upper limit (if upper limit not defined)
			if ((NextEditedObject==0) && (m_pPaternalElement->Expression1!=(CObject*)this))
			{
				//from any limit into the function argument, if the argument is empty (or contains 'd' or 'partial' empty function)
				CExpression *e=(CExpression*)m_pPaternalElement->Expression1;
				char is_empty=0;
				if (e->m_NumElements)
				{
					if (e->m_pElementList->Type==0) 
						is_empty=1;
					else if (e->m_pElementList->Type==6)
					{

					if (e->m_pElementList->pElementObject->IsDifferential())
						if ((((CExpression*)e->m_pElementList->pElementObject->Expression1)->m_NumElements==1) && 
							(((CExpression*)e->m_pElementList->pElementObject->Expression1)->m_pElementList->Type==0))
							is_empty=1;
					}
				}
					
				if (is_empty) NextEditedObject=e;
			}
			if (NextEditedObject==0)
			{
				//we will put the cursor into the 'd' element if it is empty
				CExpression *e=(CExpression*)m_pPaternalElement->Expression1;
				if ((e->m_NumElements) && ((e->m_pElementList+e->m_NumElements-1)->Type==6) && (prevkeyboardentry<e->m_NumElements))
				{
					CElement *el=(e->m_pElementList+e->m_NumElements-1)->pElementObject;
					if (el)
					{
						CExpression *e2=(CExpression*)el->Expression1;
						if (el->IsDifferential())
							if ((e2->m_NumElements==1) && (e2->m_pElementList->Type==0))
								NextEditedObject=e2;
					}
				}
			}
		}
		if (m_pPaternalElement->m_Type==10) //conditions
		{
			if (m_pPaternalElement->Expression1==(CObject*)this)
			{
				NextEditedObject=(CExpression*)m_pPaternalElement->Expression2;
				if (NextEditedObject==NULL) NextEditedObject=(CExpression*)m_pPaternalElement->Expression3;
			}
			if (m_pPaternalElement->Expression2==(CObject*)this)
				NextEditedObject=(CExpression*)m_pPaternalElement->Expression3;
		}

		if (NextEditedObject)
		{
			//we will continue editing next expression of the same element
			int delete_var_index=0;
			if ((this->m_pElementList->Type==0) && (this->m_NumElements<2) && 
				 ((m_pPaternalElement->m_Type==6) && ((CObject*)this==m_pPaternalElement->Expression2)))
			{
				delete_var_index=2;
			}

			KeyboardRefocus(NextEditedObject,0);
			if ((delete_var_index) && (NextEditedObject==(CExpression*)this->m_pPaternalElement->Expression1))
			{
				CExpression *exp=(CExpression*)this->m_pPaternalElement->Expression2;
				this->m_pPaternalElement->Expression2=NULL;
				delete exp;
			}

			return 1;				
		}
		else 
		{
			//there are no other expressions in the same element,
			//so we are continuing at the parent expression, just behind this element.

			//first find the currently edited object in its parent object list
			int ii;
			CExpression *parent=m_pPaternalExpression;
			CElement *pelement=m_pPaternalElement;

			int jump_one_step_further=0;
			
			if ((is_external) && (pelement->IsDifferential(2))) 
			{
				jump_one_step_further=1; //BABA2
			}
			else if ((is_external) && (pelement->m_Type==1) && (parent->m_pPaternalElement) && (parent->m_pPaternalElement->IsDifferential(2)))
			{
				//we were editing index or exponent of a variable inside a differential
				jump_one_step_further=1;
			}


			if ((pelement->m_Type==6) && (pelement->Expression1==(CObject*)this) &&
				(parent->m_pPaternalElement) && (parent->m_pPaternalElement->m_Type==3) && (parent->m_NumElements==1) &&
				(parent->m_pPaternalElement->Expression1==(CObject*)parent))
			{
				//exponent over function! - we are jumping all the way out of the exponent element -//BABA
				pelement=parent->m_pPaternalElement;
				parent=parent->m_pPaternalExpression;
			}


			ii=pelement->GetPaternalPosition();
			/*for (ii=0;ii<parent->m_NumElements;ii++)
				if ((parent->m_pElementList+ii)->pElementObject==pelement) break;
			if (ii==parent->m_NumElements) return 0;*/


			if ((pelement->m_Type==3) && (this==(CExpression*)(pelement->Expression2)) && (this->m_NumElements==1) && (this->m_pElementList->Type==0))
			{
				//we are removing exponent because it is empty
				CExpression *base=(CExpression*)pelement->Expression1;
				if ((base->m_NumElements>1) || (base->m_MaxNumRows>1) || (base->m_MaxNumColumns>1))
				{
					parent->InsertEmptyElement(ii,5,'(',fcolor);
					((CExpression*)((parent->m_pElementList+ii)->pElementObject->Expression1))->CopyExpression(base,0,0,0);
					KeyboardRefocus(parent,ii+1);
					parent->DeleteElement(ii+2);
					return 1;
				}
				else if ((base->m_NumElements==1) && (base->m_pElementList->Type))
				{
					parent->InsertElement(base->m_pElementList,ii);
					KeyboardRefocus(parent,ii+1);
					parent->DeleteElement(ii+2);
					return 1;
				}
			}

			int delete_var_index=0;
			if ((this->m_pElementList->Type==0) && (this->m_NumElements<2) && 
				(((m_pPaternalElement->m_Type==1) && ((CObject*)this==m_pPaternalElement->Expression1)) ||
				 ((m_pPaternalElement->m_Type==6) && ((CObject*)this==m_pPaternalElement->Expression2)) ||
				 ((m_pPaternalElement->m_Type==6) && ((CObject*)this==m_pPaternalElement->Expression1)) ||
				 ((m_pPaternalElement->m_Type==5) && ((CObject*)this==m_pPaternalElement->Expression2))))
			{
				if ((m_pPaternalExpression->m_pPaternalElement) && (m_pPaternalExpression->m_pPaternalElement->m_Type==4) &&
					(m_pPaternalExpression->m_pPaternalElement->Data1[0]=='d'))
					delete_var_index=0;
				else
					delete_var_index=((CObject*)this==m_pPaternalElement->Expression1)?1:2;
			}

			KeyboardRefocus(parent,ii+1);
			if ((delete_var_index) && (parent->m_IsKeyboardEntry>1))
			{
				pelement=m_pPaternalElement;
				if (delete_var_index==1)
				{
					delete (CExpression*)(pelement->Expression1);
					pelement->Expression1=NULL;
				}
				else
				{
					delete (CExpression*)(pelement->Expression2);
					pelement->Expression2=NULL;
				}

			}
			if (jump_one_step_further) ((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);

			return 1;				
		}	
	}
	
	if ((nChar&0xFF)==14) //home key
	{
		DotAutomaticallyAdded=0;
		m_ModeDefinedAt=0;
		if (IsSHIFTDown)
		{
			//selecting elements from the beginning
			theElement=KeyboardSplitVariable();
			if ((m_KeyboardCursorPos>0) && (m_KeyboardCursorPos==strlen(theElement->pElementObject->Data1)))
			{
				InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
				m_KeyboardCursorPos=0;
				IsEditedVariableEmpty=1;
			}
			this->DeselectExpression();
			int ii;
			for (ii=m_IsKeyboardEntry-1;ii>=0;ii--)
			{
				if (((m_pElementList+ii)->Type==11) ||
					((m_pElementList+ii)->Type==12) ||
					(((m_pElementList+ii)->Type==2) && ((m_pElementList+ii)->pElementObject->Data1[0]==(char)0xFF)))
					break;
				SelectElement(2,ii);
			}
			if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();
			return 1;
		}

		if (ResolveKnownFunctions(DC,ViewZoom,nChar,nRptCnt,nFlags,fcolor,theElement)==2) 
		{
			IsSpacebarOnlyHit=0;
			return 1;
		}
		RemoveEmptyVariable(DC,theElement);

		CExpression *e=this;
		int startpos=m_IsKeyboardEntry-2;
		while (e)
		{
			for (int i=startpos;i>0;i--)
			{
				tElementStruct *ts=e->m_pElementList+i;
				if ((ts->Type==12) || (ts->Type==11) || ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF)))
				{
					KeyboardRefocus(e,i+1);
					return 1;
				}
			}
			if (e->m_pPaternalElement) startpos=((CElement*)e->m_pPaternalElement)->GetPaternalPosition();
			if (e->m_pPaternalExpression) 
				e=e->m_pPaternalExpression;
			else
			{
				KeyboardRefocus(e,0);
				e=NULL;
			}
		}
		return 1;
	}

	if ((nChar&0xFF)==15) //end key
	{
		DotAutomaticallyAdded=0;
		m_ModeDefinedAt=0;
		if (IsSHIFTDown)
		{
			//selecting elements to the end
			theElement=KeyboardSplitVariable();
			if ((m_KeyboardCursorPos>0) && (m_KeyboardCursorPos==strlen(theElement->pElementObject->Data1)))
			{
				InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
				m_KeyboardCursorPos=0;
				IsEditedVariableEmpty=1;
			}
			this->DeselectExpression();
			int ii;
			for (ii=m_IsKeyboardEntry;ii<m_NumElements;ii++)
			{
				if (((m_pElementList+ii)->Type==11) ||
					((m_pElementList+ii)->Type==12) ||
					(((m_pElementList+ii)->Type==2) && ((m_pElementList+ii)->pElementObject->Data1[0]==(char)0xFF)))
					break;
				SelectElement(2,ii);
			}
			if ((UseToolbar)  && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();
			return 1;
		}
		if (ResolveKnownFunctions(DC,ViewZoom,nChar,nRptCnt,nFlags,fcolor,theElement)==2) 
		{
			IsSpacebarOnlyHit=0;
			return 1;
		}
		RemoveEmptyVariable(DC,theElement);


		CExpression *e=this;
		int startpos=m_IsKeyboardEntry-1;
		while (e)
		{
			for (int i=startpos;i<e->m_NumElements;i++)
			{
				tElementStruct *ts=e->m_pElementList+i;
				if ((ts->Type==12) || (ts->Type==11) || ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF)))
				{
					KeyboardRefocus(e,i);
					return 1;
				}
			}
			if (e->m_pPaternalElement) startpos=((CElement*)e->m_pPaternalElement)->GetPaternalPosition()+1;
			if (e->m_pPaternalExpression) 
				e=e->m_pPaternalExpression;
			else
			{
				KeyboardRefocus(e,e->m_NumElements);
				e=NULL;
			}
		}
		return 1;
	}

	if ((nChar&0xFF)==0x08) //BACKSPACE - delete the previous character or object
	{
		//special handling - will execute the Undo operation if the backspace is used after the Enter key that creates a new object
		if ((m_IsKeyboardEntry==1) && (m_pElementList->Type==1) && 
			((m_NumElements==1)) && (m_pPaternalExpression==NULL) &&
			(m_KeyboardCursorPos==0) && ((m_ParenthesesFlags&0x01)==0))
		{
			//if the Enter key was last used, then we execute the undo (return 88)
			if (((CMainFrame*)(theApp.m_pMainWnd))->UndoCheckText("Enter key",20307)) return 88;
		}
		
		//splicing of variables when the Shift+Backspace is used
		if ((m_KeyboardCursorPos>0) && (IsSHIFTDown)) 
		{
			if ((m_IsKeyboardEntry>1) && (m_pElementList[m_IsKeyboardEntry-2].Type==1) && 
				(m_pElementList[m_IsKeyboardEntry-2].pElementObject->Expression1==NULL))
			{
				CElement *el=m_pElementList[m_IsKeyboardEntry-2].pElementObject;
				int l=(int)strlen(theElement->pElementObject->Data1);
				int x=(int)strlen(el->Data1);
				if ((x>0) && (l+x<24))
				{
					char c1=el->Data1[0];
					char c2=el->Data1[l-1];
					if (((c1<'0') || (c1>'9')) && ((c2<'0') || (c2>'9')))
					{
						memmove(theElement->pElementObject->Data1+x,theElement->pElementObject->Data1,l);
						memcpy(theElement->pElementObject->Data1,el->Data1,x);
						memmove(theElement->pElementObject->Data2+x,theElement->pElementObject->Data2,l);
						memcpy(theElement->pElementObject->Data2,el->Data2,x);
						el->Data1[l+x]=0;

						m_IsKeyboardEntry--;
						m_KeyboardCursorPos+=x;
						DeleteElement(m_IsKeyboardEntry-1);
					}
				}
			}
			return 1;
		}

		/*if (BackspaceStorage==NULL) 
		{
			BackspaceStorage=new CExpression(NULL,NULL,100);
			BackspaceStorage->CopyExpression(this,0,0,0);
			BackspaceStorageOriginal=this;
		}*/

		//deleting characters if the cursor is not at the very first position in the variable
		if (m_KeyboardCursorPos>0)
		{
			if ((lastkeystrokes[1]!=0x08) && (KeyboardEntryBaseObject))
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);

			memmove(theElement->pElementObject->Data1+m_KeyboardCursorPos-1,theElement->pElementObject->Data1+m_KeyboardCursorPos,24-m_KeyboardCursorPos);
			if (theElement->Type==1)
				memmove(theElement->pElementObject->Data2+m_KeyboardCursorPos-1,theElement->pElementObject->Data2+m_KeyboardCursorPos,24-m_KeyboardCursorPos);
			m_KeyboardCursorPos--;

			//check some additional handlings if the variable name is completely erased
			if ((m_KeyboardCursorPos==0) && (theElement->pElementObject->Data1[0]==0))
			{
				//delete the index of the variable if it exists
				if (((this->m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression1) &&
					((this->m_pElementList+m_IsKeyboardEntry-1)->Type==1))
				{
					delete (CExpression*)((this->m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression1);
					(this->m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression1=NULL;
				}

				//deletes the multiplying dot if it was automatically added in front of a number  
				if ((DotAutomaticallyAdded) && (m_IsKeyboardEntry>2))
				{
					CElement *el=(this->m_pElementList+m_IsKeyboardEntry-2)->pElementObject;
					if ((el->m_Type==2) && (el->Data1[0]==(char)0xD7))
					{
						this->DeleteElement(m_IsKeyboardEntry-2);
						m_IsKeyboardEntry--;
						theElement=m_pElementList+m_IsKeyboardEntry-1;
						DotAutomaticallyAdded=0;
					}
				}
				
				//deletes the decoration, if it existed over the variable
				theElement->Decoration=0;
				theElement->pElementObject->m_VMods=0;
			}

			//special handling - if we typed one variable then immediately deleting it (by backspace), the following lines
			//will ensure that the cursor is placed at the end of the previous variable (not in an empty variable)
			//(this is if we accidentaly typed a letter, after backspace everything is as it was before we typed the accidental letter)
			if ((m_KeyboardCursorPos==0) && (KeyboardCursorWasAttached) && (m_IsKeyboardEntry>1) && ((theElement-1)->Type==1))
			{
				m_KeyboardCursorPos=(int)strlen((theElement-1)->pElementObject->Data1);
				m_IsKeyboardEntry--;
				DeleteElement(m_IsKeyboardEntry);
				return 1;
			}

			if ((m_KeyboardCursorPos==0) && ((theElement->pElementObject->m_Text==2) || (theElement->pElementObject->m_Text==3)))
			{
				//for left-spliced elements we continue.
			}
			else //for others we return
				return 1; 
		}

		DotAutomaticallyAdded=0;

		//the cursor fall out of variable, delete the variable if empty
		if ((IsEditedVariableEmpty) && (m_IsKeyboardEntry>1) && (IsText==0))
			DeleteElement(m_IsKeyboardEntry-1);

		//if the cursor fall out of expression, we do nothing - we never go beyound the current expression
		//the only exeption is that we delete element of some types (function , sigma...) from Expresson1
		if (m_IsKeyboardEntry<=1) 
		{
			//if not empty do nothing
			if ((m_NumElements>1) || (m_pElementList->Type!=1) || (m_pElementList->pElementObject->Data1[0])) return 1;

			//deleting of parentheses from the root object, if parentheses exist
			if (m_pPaternalElement==NULL) 
			{
				if (this->m_Selection==0x7FFF)
				{
					this->m_ParenthesesFlags=0;
					this->m_ParentheseShape=0;
					this->DeselectExpression();
				}
				else
					this->SelectExpression(1);
				return 1;
			}

			//this is an empty non-root expression (sbexpression of an element)
			int i=m_pPaternalElement->GetPaternalPosition();
			int type=m_pPaternalElement->m_Type;
			
			//check if this is an index expression of variable/function/parenheses - if yes, we delete the index expression
			if (((type==1) && (m_pPaternalElement->Expression1==(CObject*)this)) || 
				(((type==5) || (type==6)) && (m_pPaternalElement->Expression2==(CObject*)this)))
			{
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);

				CExpression *NextEditedObject=m_pPaternalExpression;
				m_IsKeyboardEntry=0;
				if (type==1)
				{
					NextEditedObject->m_IsKeyboardEntry=i+1;
					NextEditedObject->m_KeyboardCursorPos=(short)strlen(m_pPaternalElement->Data1);							
				}
				else
				{
					NextEditedObject->m_IsKeyboardEntry=i+2;
					NextEditedObject->InsertEmptyElement(i+1,1,0,fcolor);
					NextEditedObject->m_KeyboardCursorPos=0;
				}
				KeyboardEntryObject=(CObject*)NextEditedObject;
				CExpression *tmp;
				if (type==1)
				{
					tmp=((CExpression*)(m_pPaternalElement->Expression1));
					m_pPaternalElement->Expression1=NULL;
				}
				else
				{
					tmp=((CExpression*)(m_pPaternalElement->Expression2));
					m_pPaternalElement->Expression2=NULL;
				}
				delete tmp; //deleting it as the last operation!
				if (lastkeystrokes[0]=='_')
				{
					memmove(lastkeystrokes,lastkeystrokes+1,10);
					previouslyEditedExpression=(CExpression*)KeyboardEntryObject;
				}
				return 1;
			}

			//we will undo if the last operation was conversion to a function (this is used
			//when we accidently convert to a function to return everything back to the original state)
			if ((type==3) || (type==6))
			if (((CMainFrame*)(theApp.m_pMainWnd))->UndoCheckText("convert to function",20315))
			{
				return 88;
			}
				

			//if this is exponent expression, then we will delete the exponent
			if ((type==3) && (m_pPaternalElement->Expression2==(CObject*)this)) 
			{
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);

				CExpression *Base=(CExpression*)m_pPaternalElement->Expression1;
				CExpression *NextEditedObject=m_pPaternalExpression;
				tDocumentStruct *tmp=KeyboardEntryBaseObject;
				if (Base->m_ParenthesesFlags&0x80)
				{
					NextEditedObject->InsertEmptyElement(i+1,5,Base->m_ParentheseShape,fcolor);
					for (int jj=0;jj<Base->m_NumElements;jj++)
						((CExpression*)((NextEditedObject->m_pElementList+i+1)->pElementObject->Expression1))->InsertElement(Base->m_pElementList+jj,jj);
					NextEditedObject->InsertEmptyElement(i+2,1,0,fcolor);
					NextEditedObject->DeleteElement(i);
					NextEditedObject->m_IsKeyboardEntry=i+2;
				}
				else
				{
					int jj;
					for (jj=0;jj<Base->m_NumElements;jj++)
						NextEditedObject->InsertElement(Base->m_pElementList+jj,i+jj+1);
					NextEditedObject->InsertEmptyElement(i+jj+1,1,0,fcolor);
					NextEditedObject->DeleteElement(i);
					NextEditedObject->m_IsKeyboardEntry=i+jj+1;
				}
				NextEditedObject->m_KeyboardCursorPos=0;
				KeyboardEntryObject=(CObject*)NextEditedObject;
				KeyboardEntryBaseObject=tmp;
				return 2; //this will repaint
			}

			//we can delete elements from inside (two-step) for functions, sigma/integral, root, exponents and parentheses
			if ((type!=6) && (type!=7) && (type!=8) && (type!=3) && (type!=5)) return 1;
			if (m_pPaternalElement->Expression1!=(CObject*)this) return 1;
			if ((m_pPaternalExpression->m_pElementList+i)->IsSelected)
			{
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);

				CExpression *NextEditedObject=m_pPaternalExpression;
				KeyboardRefocus(NextEditedObject,i);
				NextEditedObject->DeleteElement(i+1);
				return 1;
			}
			else
			{
				m_pPaternalExpression->DeselectExpressionExceptKeyboardSelection();
				m_pPaternalExpression->SelectElement(2,i);
				return 1;
			}
				
			return 1;
		}

		//okay, we deleted an element in the middle of expression,
		//now we will have to check the element just before
		m_IsKeyboardEntry--;
		theElement=m_pElementList+m_IsKeyboardEntry-1;
		if (theElement->Type==1)
		{
			//if the variable has a very simple index then delete it, if the
			//index is more complex, then move the cursor into it
			CExpression *index=(CExpression*)theElement->pElementObject->Expression1;
			if (index) 
			{
				if ((index->m_NumElements==1) && (index->m_pElementList->Type==1) && (strlen(index->m_pElementList->pElementObject->Data1)<=2))
				{
					delete index;
					theElement->pElementObject->Expression1=NULL;
					m_KeyboardCursorPos=(int)strlen(theElement->pElementObject->Data1);
				}
				else
				{
					KeyboardRefocus(index,index->m_NumElements);
				}
				return 1;
			}

			//text variables can be spliced and so we have special handling
			if (IsText)
			{
				m_IsKeyboardEntry++; //to save proper undo state
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);

				int len=(int)strlen((theElement+1)->pElementObject->Data1);
				int firsts=23-len;
				if ((int)strlen(theElement->pElementObject->Data1)<=firsts) 
					firsts=(int)strlen(theElement->pElementObject->Data1);
				else if (((theElement+1)->Type==1) && (theElement->Type==1) && (theElement->pElementObject->m_Text))
				{
					(theElement+1)->pElementObject->m_Text=2;
					m_IsKeyboardEntry--;
					m_KeyboardCursorPos=(int)strlen(theElement->pElementObject->Data1);
					return 1;
				}


				if ((theElement->pElementObject->m_Text==4) && (firsts>0)) firsts--;
				memcpy(theElement->pElementObject->Data1+firsts,(theElement+1)->pElementObject->Data1,len);
				if (theElement->Type==1)
					memcpy(theElement->pElementObject->Data2+firsts,(theElement+1)->pElementObject->Data2,len);
				theElement->pElementObject->Data1[firsts+len]=0;
				DeleteElement(m_IsKeyboardEntry-1);
				m_IsKeyboardEntry--;
				m_KeyboardCursorPos=firsts;
				return 1;
			}

			//finally, we will delete the last character of the variable
			m_KeyboardCursorPos=(short)strlen(theElement->pElementObject->Data1);
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);
			if (IsSHIFTDown) return 1; //if Shift+Backspace, just move the cursor at the end of the previous variable
			if ((m_KeyboardCursorPos>0) && (m_KeyboardCursorPos<24))
				theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=0;
			if (m_KeyboardCursorPos>0) m_KeyboardCursorPos--;
			if (m_KeyboardCursorPos==0)	{theElement->Decoration=0;theElement->pElementObject->m_VMods=0;}
			return 1;
		}
		else
		{
			//this another element (not a variable) - we generally use two-step deletion (first select, then delete).

			//special handling for simple exponents - a simple exponent is immediately deleted (no two-step deletion)
			if (theElement->Type==3)
			{
				CExpression *exp=(CExpression*)(theElement->pElementObject->Expression2);
				if (((exp) && (exp->m_NumElements==1) && (exp->m_pElementList->Type<=2)) ||
					((exp) && (exp->m_NumElements==2) && (exp->m_pElementList->Type<=2) && ((exp->m_pElementList+1)->Type<=2)))
				{
					int i=m_IsKeyboardEntry;
					CExpression *exp=(CExpression*)theElement->pElementObject->Expression2;
					CExpression *Base=(CExpression*)theElement->pElementObject->Expression1;
					if (Base->m_NumElements==1)
					{
						InsertElement(Base->m_pElementList,i);
						InsertEmptyElement(i+1,1,0,fcolor);
						if (Base->m_pElementList->Type==1)
							(m_pElementList+i+1)->pElementObject->m_Text=IsText;
						DeleteElement(i-1);
						m_IsKeyboardEntry=i+1;
						m_KeyboardCursorPos=0;
						return 1; //this will repaint
					}
				}
			}

			//special handling for math operators - math operators are immediately deleted (no two-step deletion)
			if ((theElement->Type==2) || 
				(KeyboardEntryBaseObject==NULL) || (KeyboardEntryBaseObject->Type==2)) //for the quick-type
			{
				if (IsText)
				{
					m_IsKeyboardEntry++; 
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);
					{
						if ((theElement->pElementObject->Data1[0]==(char)0xFF) && 
							(lastkeystrokes[0]!=' ') && (m_IsKeyboardEntry>2) &&
							((this->m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data1[0]==0))
						{
							//if the last entry was newline, then delete the newline and move the cursor
							//at the end of the previous row
							DeleteElement(m_IsKeyboardEntry-1);
							m_IsKeyboardEntry--;
							DeleteElement(m_IsKeyboardEntry-1);
							m_IsKeyboardEntry--;
							m_KeyboardCursorPos=(short)strlen((this->m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data1);
						}
						else
						{
							m_IsKeyboardEntry--;
							DeleteElement(m_IsKeyboardEntry-1);
						}
					}
					return 1;
				}

				m_IsKeyboardEntry++; //temprarily return to previous situation in order to save Undo
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("backspace key",20305);
				DeleteElement(m_IsKeyboardEntry-1);
				m_IsKeyboardEntry--;

				DeleteElement(m_IsKeyboardEntry-1);

				if ((m_IsKeyboardEntry>=2) && ((m_pElementList+m_IsKeyboardEntry-2)->Type==0)) m_IsKeyboardEntry--; //what????

				if ((KeyboardCursorWasAttached) && (m_IsKeyboardEntry>1) && ((theElement-1)->Type==1))
				{
					//this part of code ensures to return everyting to the previous situation if we accidentally typed an operator and then 
					//corrected it with the backspace
					m_KeyboardCursorPos=(int)strlen((theElement-1)->pElementObject->Data1);
					m_IsKeyboardEntry--;
					return 1;
				}
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;
				m_KeyboardCursorPos=0;
				return 1;
			}
			else
			{
				DeselectExpressionExceptKeyboardSelection();
				if (((theElement->Type!=11) && (theElement->Type!=12)) || (this->m_MaxNumRows==1)) SelectElement(2,m_IsKeyboardEntry-1);
				m_IsKeyboardEntry++;
				if (IsText==0)
				{
					InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
					m_KeyboardCursorPos=0;
				}
				return 1;
			}
		}
	}

	DotAutomaticallyAdded=0;

	if ((nChar&0xFF)==0x07) //DEL key - delete the character just after
	{
		/*if (BackspaceStorage==NULL) 
		{
			BackspaceStorage=new CExpression(NULL,NULL,100);
			BackspaceStorage->CopyExpression(this,0,0,0);
			BackspaceStorageOriginal=this;
		}*/

		//if we are in the empty function argument then we delete the function argument box (as if we hit the Enter key)
		if ((IsEditedVariableEmpty) && (this->m_NumElements==1) && 
			(this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==6) && (this->m_pPaternalElement->Expression1==(CObject*)this))
		{
			int pos=this->m_pPaternalElement->GetPaternalPosition();
			this->m_pPaternalExpression->InsertEmptyElement(pos+1,1,0,-1);
			KeyboardRefocus(this->m_pPaternalExpression,pos+1);

			this->m_pPaternalElement->Expression1=NULL;
			delete ((CExpression*)(this->m_pPaternalElement->Expression1));
			return 1;
		}

		//delete the character to the right of cursor, if there is one
		if (m_KeyboardCursorPos<(short)strlen(theElement->pElementObject->Data1))
		{			
			if ((lastkeystrokes[1]!=0x07) && (KeyboardEntryBaseObject))
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("del key",20304);
			memmove(theElement->pElementObject->Data1+m_KeyboardCursorPos,theElement->pElementObject->Data1+m_KeyboardCursorPos+1,23-m_KeyboardCursorPos);
			if (theElement->Type==1)
			{
				memmove(theElement->pElementObject->Data2+m_KeyboardCursorPos,theElement->pElementObject->Data2+m_KeyboardCursorPos+1,23-m_KeyboardCursorPos);
				//we will delete index of variable if needed			
				if ((theElement->pElementObject->Data1[0]==0) && 
					(theElement->pElementObject->Expression1))
				{
					delete (CExpression*)(theElement->pElementObject->Expression1);
					theElement->pElementObject->Expression1=NULL;
				}
				if (theElement->pElementObject->Data1[0]==0)
					theElement->Decoration=0;
			}
			return 1;
		}


		//delete this variable if empty
		if ((IsEditedVariableEmpty) && (m_IsKeyboardEntry<m_NumElements) && (IsText==0))
			DeleteElement(m_IsKeyboardEntry-1);
		else
			m_IsKeyboardEntry++;

		if (m_IsKeyboardEntry>m_NumElements) 
		{
			//nothing else to delete in this expression...
			//check if the expression is completely empty, and if we can delete its paternal element
			m_IsKeyboardEntry=m_NumElements;
			if (m_NumElements==1)
			if ((m_pElementList->Type==0) ||
				((m_pElementList->Type==1) && (m_pElementList->pElementObject->Data1[0]==0)))
			{
				if ((this->m_pPaternalElement) && 
					(this->m_pPaternalElement->Expression1==(CObject*)this) &&
					(this->m_pPaternalElement->m_Type!=4) && (this->m_pPaternalElement->m_Type!=1))
				{
					CExpression *parent=this->m_pPaternalExpression;
					int i;
					for (i=0;i<parent->m_NumElements;i++)
					{
						tElementStruct *ts=parent->m_pElementList+i;
						if (ts->pElementObject==this->m_pPaternalElement)
						{							
							if (ts->IsSelected==2)
							{	
								((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("del key",20304);
								m_IsKeyboardEntry=0;
								KeyboardEntryObject=(CObject*)parent;							
								parent->InsertEmptyElement(i,1,0,fcolor);
								parent->m_IsKeyboardEntry=i+1;
								parent->m_KeyboardCursorPos=0;
								parent->DeleteElement(i+1);
							}
							else
								this->m_pPaternalExpression->SelectElement(2,i);
							return 1;
						}
					}
				}
			}
			return 1;
		}


		//okay, there are elements to the right, check them
		theElement=m_pElementList+m_IsKeyboardEntry-1;
		if (theElement->Type==1)
		{
			//if this is another variable then go into EDIT mode
			//and delete the first character

			if (IsText)
			{
				//in the case of text box, join two words
				m_IsKeyboardEntry--;
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("del key",20304);
				int len=(int)strlen(theElement->pElementObject->Data1);
				int lasts=23-m_KeyboardCursorPos;
				if (len<lasts) 
					lasts=len;
				else if ((theElement->Type==1) && (theElement->pElementObject->m_Text))
				{
					theElement->pElementObject->m_Text=2;
					m_IsKeyboardEntry++;
					m_KeyboardCursorPos=0;
					return 1;
				}
				if ((lasts>0) && ((theElement->pElementObject->m_Text==2) || (theElement->pElementObject->m_Text==3))) lasts--;
				theElement--;
				memcpy(theElement->pElementObject->Data1+m_KeyboardCursorPos,(theElement+1)->pElementObject->Data1+len-lasts,lasts);
				if (theElement->Type==1)
					memcpy(theElement->pElementObject->Data2+m_KeyboardCursorPos,(theElement+1)->pElementObject->Data2+len-lasts,lasts);
				theElement->pElementObject->Data1[m_KeyboardCursorPos+lasts]=0;
				DeleteElement(m_IsKeyboardEntry);
				return 1;
			}
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("del key",20304);
			m_KeyboardCursorPos=0;
			return KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
		}
		else
		{
			//this is another type (not variable) of element. 
			//Select it.
			if ((theElement->Type==2) ||
				(KeyboardEntryBaseObject==NULL) || (KeyboardEntryBaseObject->Type==2))  //for the quick type
			{
				if (IsText)
				{
					m_IsKeyboardEntry--;
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("del key",20304);
					DeleteElement(m_IsKeyboardEntry);
					return 1;
				}
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("del key",20304);
				DeleteElement(m_IsKeyboardEntry-1);

				DeleteElement(m_IsKeyboardEntry-1);
				if ((m_IsKeyboardEntry>=2) && ((m_pElementList+m_IsKeyboardEntry-2)->Type==0))	
					m_IsKeyboardEntry--;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				return 1;
			}
			else
			{
				DeselectExpressionExceptKeyboardSelection();
				if (((theElement->Type!=11) && (theElement->Type!=12)) || (this->m_MaxNumRows==1)) SelectElement(2,m_IsKeyboardEntry-1);
				if (IsText==0)
				{
					InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
					m_KeyboardCursorPos=0;
				}
				else
				{
					m_IsKeyboardEntry--;
				}
				return 1;
			}
		}
	}

	
	if (this->m_pPaternalExpression)
		this->m_pPaternalExpression->DeselectExpression();
	else
		DeselectExpression(); // we have to delete everything because of the DEL and BACKSPACE keys (these keys delete selected objects)


	{
		// by adequate keystroke it is possible to create equation elements by keyboard input
		// these keystrokes are handled here

		char ch=nChar&0xFF;

		char ch_number=0;
		if (((ch>='0') && (ch<='9')) || (ch=='.') || 
			((ch==',') && (UseCommaAsDecimal) && (m_KeyboardCursorPos==strlen(theElement->pElementObject->Data1)) && (m_KeyboardCursorPos))) ch_number=1;
		//check if user entered the name of any known function (sin cos...)
		//if yes, accept that function
		if ((ch<'A') || (ch>'z') || ((ch<'a') && (ch>'Z'))) //not a letter	
		if (ch!='\'')
		if ((ch&0x80)==0)
		if (((ch<'0') || (ch>'9')) || (KeyboardExponentMode))  //not a number
		{
			//in the case we are entering non-letter and non-number
			//then check if we are entering in the variable index, exit it
			if ((!UseComplexIndexes) && (ch!=3) && (ch!=2) && (ch!='@') && (ch!='.') && (ch!='_') && ((ch!=',') || (!UseCommaAsDecimal)) && (ch!='\\'))
			if ((m_IsKeyboardEntry>1) || (m_KeyboardCursorPos>0) || (ch==' '))
			if (!KeyboardIndexMode)
			if ((this->m_pPaternalElement) && 
				(((this->m_pPaternalElement->m_Type==1) && (this->m_pPaternalElement->Expression1==(CObject*)this)) ||
					((this->m_pPaternalElement->m_Type==5) && (this->m_pPaternalElement->Expression2==(CObject*)this)) ||
					((this->m_pPaternalElement->m_Type==6) && (this->m_pPaternalElement->Expression2==(CObject*)this) && (strcmp(this->m_pPaternalElement->Data1,"lim")) )))
			{
				int iii;
				for (iii=0;iii<this->m_pPaternalExpression->m_NumElements;iii++)
				{
					tElementStruct *theElement2=this->m_pPaternalExpression->m_pElementList+iii;
					if (theElement2->pElementObject==this->m_pPaternalElement)
						break;
				}
				if ((iii<this->m_pPaternalExpression->m_NumElements))
				{
					if ((IsEditedVariableEmpty) && (m_NumElements==1))
					{
						//we are deleting the index
						DeleteElement(0);
					}

					int tmpret=ResolveKnownFunctions(DC,zoom,nChar,nRptCnt,nFlags,fcolor,theElement);
					/*if (tmpret) */IsSpacebarOnlyHit=0;
					if (tmpret==2) return 1; //editing is continued at other expression
					theElement=m_pElementList+m_IsKeyboardEntry-1;
					if ((theElement->Type==1) && (theElement->pElementObject->Data1[0]==0))
						DeleteElement(m_IsKeyboardEntry-1);
					iii++;
					m_IsKeyboardEntry=0;
					if (lastkeystrokes[0]==32) lastkeystrokes[0]=0x0D; //just because the spacebar would prevent 'mighty dot' operation
					if ((this->m_pPaternalElement->m_Type==6) &&
						(((CExpression*)(this->m_pPaternalElement->Expression1))->m_pElementList->Type==0))
					{
						CExpression *arg=(CExpression*)((this->m_pPaternalElement)->Expression1);
						KeyboardRefocus(arg,0);
						((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
						return 1;
					}
					((CExpression*)(this->m_pPaternalExpression))->InsertEmptyElement(iii,1,0,fcolor);
					((CExpression*)(this->m_pPaternalExpression))->m_IsKeyboardEntry=iii+1;
					((CExpression*)(this->m_pPaternalExpression))->m_KeyboardCursorPos=0;
					KeyboardEntryObject=(CObject*)(this->m_pPaternalExpression);
					((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
					
					return 1;
				}
			}

			//check the variable we are currently editing. if it is one of known functions then make it so.
			int tmpret=ResolveKnownFunctions(DC,zoom,(nChar==13)?32:nChar,nRptCnt,nFlags,fcolor,theElement);
			if (tmpret) IsSpacebarOnlyHit=0;
			if (tmpret==2) return 1; //editing is continued at other expression
			if (tmpret==1) 
			{
				theElement=m_pElementList+m_IsKeyboardEntry-1;
				EditedVariable=theElement->pElementObject;
				IsEditedVariableEmpty=(strlen(EditedVariable->Data1)==0)?1:0;
			}
		}
		

		if ((ch=='\\')) //special handling for the backslash
		{
			theElement=KeyboardSplitVariable();
			if (m_KeyboardCursorPos==0)
				IsEditedVariableEmpty=1;
			else if ((m_KeyboardCursorPos==1) && (theElement->pElementObject->Data1[0]=='\\'))
			{
				if (m_KeyboardCursorPos==1) 
				{
					DeleteElement(m_IsKeyboardEntry-1);
					m_IsKeyboardEntry--;
				}
				else 
					theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=0;
				m_IsKeyboardEntry++;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				IsEditedVariableEmpty=1;
				goto toggle_keymode;
				
				IsText=(IsText)?0:1;
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;
				goto show_keymode_label;

				//doube backslash - we are starting the new equation just below
				/*DeleteElement(m_IsKeyboardEntry-1);
				m_IsKeyboardEntry=0;
				this->KeyboardInsertNewEquation(DC,zoom,nChar,0,IsText);
				return 1;*/
			}
			else
			{
				m_IsKeyboardEntry++;
				m_KeyboardCursorPos=0;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				theElement=m_pElementList+m_IsKeyboardEntry-1;
				IsEditedVariableEmpty=1;
			}
		}
		if (/*(IsText==0) &&*/ (m_KeyboardCursorPos==1) && (theElement->pElementObject->Data1[0]=='\\') &&
			((ch=='@') || (ch=='*') || (ch=='#') || (ch=='\"')))
		{
				//special handling of express commands
				DeleteElement(m_IsKeyboardEntry-1);				
				if (ch=='@') InsertEmptyElement(m_IsKeyboardEntry-1,1,'@',fcolor);
				if (ch=='*') InsertEmptyElement(m_IsKeyboardEntry-1,2,'*',fcolor);
				if (ch=='#') InsertEmptyElement(m_IsKeyboardEntry-1,2,'#',fcolor);
				if (ch=='\"') InsertEmptyElement(m_IsKeyboardEntry-1,1,'\"',fcolor);
				m_IsKeyboardEntry++;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				return 1;
		}

		if (IsText==0)
		if ((ch==')') || (ch==']') || (ch=='}') || (ch=='>')) //exits the parentheses element
		{
			if ((m_KeyboardCursorPos==1) && (theElement->pElementObject->Data1[0]=='\\'))
			{
				//handling \} command (inserting right curly bracked)
				DeleteElement(m_IsKeyboardEntry-1);				
				char chx=')';if (ch!='(') chx=ch-2;
				InsertEmptyElement(m_IsKeyboardEntry-1,5,chx,fcolor);
				CExpression *e=(CExpression*)(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression1;
				e->m_ParenthesesFlags|=0x08; //no right bracket
				e->m_Alignment=2;

				for (int i=0;i<m_IsKeyboardEntry-1;i++)
					e->InsertElement(m_pElementList+i,e->m_NumElements);
				for (int i=0;i<m_IsKeyboardEntry-1;i++)
					DeleteElement(0);

				m_IsKeyboardEntry=2;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				return 1;
			}

		
			if ((ch==']') && (lastkeystrokes[1]=='<') && (m_IsKeyboardEntry>1) && ((theElement-1)->Type==2) && ((theElement-1)->pElementObject->Data1[0]=='<'))
			{
				//support for < | parentheses (bra)
				DeleteElement(m_IsKeyboardEntry-2);
				InsertEmptyElement(m_IsKeyboardEntry-2,5,'a',fcolor);
				CExpression *e=(CExpression*)((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Expression1);
				KeyboardRefocus(e,0);
				return 1;

			}
			if ((this->m_DrawParentheses) && (lastkeystrokes[2]==this->m_ParentheseShape) && (lastkeystrokes[1]==-1))
			{
				if ((this->m_ParentheseShape=='(') && (ch==']'))
				{
					this->m_ParentheseShape='l'; //support for ( ] parentheses
					return 1;
				}

				if ((this->m_ParentheseShape=='[') && (ch==')'))
				{
					this->m_ParentheseShape='r'; //support for [  ) parentheses
					return 1;
				}
				if ((this->m_ParentheseShape=='|') && (ch=='>'))
				{
					this->m_ParentheseShape='k'; //support for | > parentheses
					return 1;
				}
				if ((this->m_ParentheseShape=='[') && (ch=='>'))
				{
					this->m_ParentheseShape='k'; //support for | > parentheses
					return 1;
				}
			}

			if (ch!='>')
			{
				if ((m_pPaternalElement) && (m_pPaternalExpression))
				{

					//check if this expression has parentheses
					CExpression *exp=this;
					do
					{
						if (((exp->m_DrawParentheses=='(') && (ch==')')) ||
							((exp->m_DrawParentheses=='[') && (ch==']')) ||
							((exp->m_DrawParentheses=='{') && (ch=='}')))
						{
							break;
						}
						exp=exp->m_pPaternalExpression;
					} while (exp);//(exp->m_pPaternalExpression);

					//finding the paternal element in its paternal expression
					
					if (exp==NULL) exp=this;
					if (exp->m_pPaternalExpression==NULL) exp=this;
					CExpression *parent=exp->m_pPaternalExpression;
					CElement *pelement=exp->m_pPaternalElement;
					if ((pelement->m_Type==6) && (pelement->Expression1==(CObject*)this) &&
						(parent->m_pPaternalElement) && (parent->m_pPaternalElement->m_Type==3) && (parent->m_NumElements==1) &&
						(parent->m_pPaternalElement->Expression1==(CObject*)parent))
					{
						//exponent over function! - we are jumping all the way out of the exponent element -//BABA
						pelement=parent->m_pPaternalElement;
						parent=parent->m_pPaternalExpression;
					}
					for (int ii=0;ii<parent->m_NumElements;ii++)
					{
						tElementStruct *ts=parent->m_pElementList+ii;
					
						if (ts->pElementObject==pelement)
						//if ((ts->pElementObject) && 
						//	((ts->pElementObject->Expression1==(CObject*)exp) ||
						//	(ts->pElementObject->Expression2==(CObject*)exp) ||
						//	(ts->pElementObject->Expression3==(CObject*)exp)))
						{			
							if (IsEditedVariableEmpty) 	DeleteElement(m_IsKeyboardEntry-1);
							KeyboardRefocus(parent,ii+1);
							return 1;
						}
					}
				}
				else if ((m_KeyboardCursorPos==1) && (ch==')') && (theElement->pElementObject->Data1[0]>32))
				{
					//handling entries like: a), b).... 
					theElement->pElementObject->Data1[1]=ch;
					theElement->pElementObject->Data1[2]=0;
					InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
					m_KeyboardCursorPos=0;

				}
				return 1;
				
			}
		}

		if (IsText==0)
		if ((ch=='(') || (ch=='[') || (ch=='{') || (ch=='|') || (ch=='<')) //inserts the parentheses element (type=5)
		{
			//spliting the current variable if neccessary - the new element will be placed in between
			int single_side=0;
			if ((m_KeyboardCursorPos==1) && (theElement->pElementObject->Data1[0]=='\\'))
			{
				single_side=1; //commands like \{  \[   \<  (adding left side parenthese only)
			}
			if ((ch!='<') || (single_side))
			{
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("parentheses entry",20308);
			
				if (!single_side)
				{
					if (theElement->Type==6)
					{
						//if we were editing function name (keyboard implanting)
						CExpression *arg=(CExpression*)(theElement->pElementObject->Expression1);
						arg->m_ParenthesesFlags|=0x01;
						arg->m_ParentheseShape=ch;
						//arg->m_ParentheseHeightFactor=1;
						
						m_IsKeyboardEntry++;
						InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
						m_KeyboardCursorPos=0;
						return 1;				
					}
					if (((CExpression*)(KeyboardEntryObject))->m_pPaternalElement)
					{
						CElement *elm=((CExpression*)(KeyboardEntryObject))->m_pPaternalElement;
						if ((elm->m_Type==6) && ((CObject*)this==elm->Expression1))
						{
							//we are in the argument of function
							if (!InhibitParentheseMerging)
							if ((m_NumElements==1) && (IsEditedVariableEmpty) && (lastkeystrokes[1]!=' ') &&
								(((m_ParenthesesFlags&0x01)==0) || (m_ParentheseShape<ch)))
							{
								//if the first key pressed inside function argument is open parenthese
								//then enable parentheses for this function
								m_ParenthesesFlags|=0x01;
								m_ParentheseShape=ch;
								//m_ParentheseHeightFactor=1;
								return 1;
							}					
						}
						if ((elm->m_Type==5) && ((CObject*)this==elm->Expression1) && 
							(((CExpression*)elm->Expression1)->m_ParentheseShape=='|') &&
							(lastkeystrokes[2]=='|') && (lastkeystrokes[1]==-1) && (ch=='|'))
						{
							((CExpression*)elm->Expression1)->m_ParentheseShape='\\'; //double-bar
							return 1;
						}
					}
					if ((m_IsKeyboardEntry>1) && ((theElement-1)->Type==6) && ((theElement-1)->pElementObject->Expression1==NULL) && (ch=='('))
					{
						//there is a function without argument in front of cursor, we are generating argument now and make parentheses visible
						if (IsEditedVariableEmpty) DeleteElement(m_IsKeyboardEntry-1);
						CExpression *e;
						e=new CExpression((theElement-1)->pElementObject,this,this->m_FontSize);
						(theElement-1)->pElementObject->Expression1=(CObject*)e;
						e->m_ParenthesesFlags|=0x01;
						e->m_ParentheseShape=ch;
						//e->m_ParentheseHeightFactor=1;
						KeyboardRefocus(e,0);
						return 1;
					}
				}

				if (single_side) 
					IsEditedVariableEmpty=1;
				else
				{
					theElement=KeyboardSplitVariable();
					if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;
				}

				if (IsEditedVariableEmpty) 
					DeleteElement(m_IsKeyboardEntry-1);
				else
					m_IsKeyboardEntry++;

				InsertEmptyElement(m_IsKeyboardEntry-1,5,ch,fcolor);
				theElement=m_pElementList+m_IsKeyboardEntry-1;
				if (single_side)
				{
					CExpression *e=(CExpression*)theElement->pElementObject->Expression1;
					e->m_ParenthesesFlags|=0x10; //no right bracket
					e->m_Alignment=1;
				}

				KeyboardRefocus(((CExpression*)(theElement->pElementObject->Expression1)),0);
				return 1;
			}
			
		}


		//handling ALT+, (adds vector, dot and dash over a variable)
		if ((IsALTDown) && ((ch==',') || (ch=='.')) && (!KeyboardExponentMode))
		{
			int addnew=1;
			if (theElement->pElementObject->Data1[0]==0)  
				if (m_IsKeyboardEntry>1) {theElement--;addnew=0;} else return 1;
			if (theElement->Type==1)
			{
				unsigned char *f=&(theElement->pElementObject->m_VMods);
				unsigned char format=*f;
				if (ch==',')
				{
					if (format==0x04) *f=0x0C;  //hat
					else if (format==0x08) *f=0x04;  //dash
					else *f=0x08;	 //vector	
				}
				else
				{
					if (format==0x18) *f=0x20; //triple double dot
					else if (format==0x14) *f=0x18; //double dot
					else *f=0x14;  //dot
				}

				if (addnew)
				{
					InsertEmptyElement(m_IsKeyboardEntry,1,0,fcolor);
					m_IsKeyboardEntry++;
					m_KeyboardCursorPos=0;
				}
				return 1;
			}
		}

		//handling cases where user enters sequences like ^* , ^^  (to write variables like: x* or x^)
		if ((ch=='*')  || (ch=='\"') || (ch==94) || (ch=='~'))
		{
			CElement* pelem=(CElement*)this->m_pPaternalElement;
			if ((this->m_NumElements==1) && (m_KeyboardCursorPos==0) && (IsEditedVariableEmpty))
			if ((pelem) && (pelem->m_Type==3) && (pelem->Expression2==(CObject*)this))
			if (( ((CExpression*)pelem->Expression1)->m_NumElements==1) && 
				(((CExpression*)pelem->Expression1)->m_pElementList->Type==1))
			{
				//this handles sequence ^*	(putting the star)
				int i;
				CExpression *baseline=(CExpression*)pelem->m_pPaternalExpression;
				for (i=0;i<baseline->m_NumElements;i++)
				{
					if ((baseline->m_pElementList+i)->pElementObject==pelem)
					{						
						baseline->InsertElement(((CExpression*)pelem->Expression1)->m_pElementList,i);

						int len=(int)strlen((baseline->m_pElementList+i)->pElementObject->Data1);
						char tx=baseline->DetermineInsertionPointType(i);
						if (len>22) len=22;
						if ((ch=='*') || (ch=='\"'))
						{
							(baseline->m_pElementList+i)->pElementObject->Data1[len]=nChar&0xFF;
							(baseline->m_pElementList+i)->pElementObject->Data2[len]=0;
							len++;
							(baseline->m_pElementList+i)->pElementObject->Data1[len]=0;
						}
						else 
						{
							if (ch==94) 
								(baseline->m_pElementList+i)->pElementObject->m_VMods=0x0C; //hat
							else
								(baseline->m_pElementList+i)->pElementObject->m_VMods=0x24; //tilde
						}
						i++;
						KeyboardRefocus(baseline,i);
						(baseline->m_pElementList+i)->pElementObject->m_Text=tx;
						baseline->DeleteElement(i+1);
						return 1;
					}
				}						
			}
		}


		//ALT+something - placing into exponent (or index)		
		
		/*if (IsALTDown)
		{			
			if (1)//((ch_number) || (ch==',') || (ch=='+') || (ch=='-'))
			{
				theElement=KeyboardSplitVariable();
				if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;
				if (IsEditedVariableEmpty) 
				{
					DeleteElement(m_IsKeyboardEntry-1);
					m_IsKeyboardEntry--;
					theElement=m_pElementList+m_IsKeyboardEntry-1;
				}

				CExpression *ToAdd=NULL;
				if ((m_IsKeyboardEntry>0) && ((theElement)->Type==2) &&  
					((m_IsKeyboardEntry==0) || ((theElement-1)->Type!=2)))
				{
					//there is an operator just before (remember it and delete it)
					ToAdd=new CExpression(NULL,NULL,100);
					ToAdd->InsertElement(theElement,0);
					DeleteElement(m_IsKeyboardEntry-1);
					m_IsKeyboardEntry--;
				}

				CExpression *exp=NULL;
				if (m_IsKeyboardEntry<=0)
				{
					if ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==6) &&
						(((CObject*)this==this->m_pPaternalElement->Expression1) || (IsSimpleVariableMode)))
					{
						//we are in function argument - powering the function
						int ii;
						for (ii=0;ii<this->m_pPaternalExpression->m_NumElements;ii++)
							if ((this->m_pPaternalExpression->m_pElementList+ii)->pElementObject==this->m_pPaternalElement) break;
						CExpression *base=this->m_pPaternalExpression;						
						if ((ii!=0) || (base->m_NumElements!=1) || (base->m_pPaternalElement==0) ||
							(base->m_pPaternalElement->m_Type!=3))
						{

							tElementStruct ts;
							ts=*(base->m_pElementList+ii);
							
							CElementInitPaternalExpression=(CObject*)this->m_pPaternalExpression;
							CElementInitType=3;
							CElement *exp=new CElement();
							exp->Empty(0);

							(base->m_pElementList+ii)->pElementObject=exp;
							(base->m_pElementList+ii)->Type=3;

							CExpression *newbase=(CExpression*)((base->m_pElementList+ii)->pElementObject->Expression1);
							if (IsSHIFTALTDown)
							{
								CExpression *newexp=(CExpression*)((base->m_pElementList+ii)->pElementObject->Expression2);
								newexp->InsertEmptyElement(0,2,'-',fcolor);
							}
							*(newbase->m_pElementList)=ts;
						
							this->m_pPaternalExpression=newbase;
							this->m_pPaternalElement->m_pPaternalExpression=(CObject*)newbase;
						}
						exp=(CExpression*)this->m_pPaternalExpression;
						if (exp)
						{
							exp=(CExpression*)exp->m_pPaternalElement->Expression2;
							m_IsKeyboardEntry=0;
							goto keyboardkeyhit_addtoexponent;
						}
						InsertEmptyElement(0,1,0,fcolor);
						m_IsKeyboardEntry=1;
						m_KeyboardCursorPos=0;
						if (ToAdd) delete ToAdd;
						return 1;
					}
					m_IsKeyboardEntry=1;
					m_KeyboardCursorPos=0;
					InsertEmptyElement(0,1,0,fcolor);
					if (ToAdd) delete ToAdd;
					return 1;
				}

				theElement=m_pElementList+m_IsKeyboardEntry-1;

				if (theElement->Type!=2)
				{
					if (theElement->Type!=3)
					{
						//we are going to add an 'exponent' element here
						tElementStruct* theElement2;
						InsertEmptyElement(m_IsKeyboardEntry-1,3,0,fcolor); //insert power element
						theElement2=m_pElementList+m_IsKeyboardEntry-1; //power element
						theElement=m_pElementList+m_IsKeyboardEntry; //non-operator element
						if (theElement2->pElementObject->Expression1)
						{
							if (theElement->pElementObject) theElement->pElementObject->m_Text=0;
							((CExpression*)(theElement2->pElementObject->Expression1))->InsertElement(theElement,0);
							this->DeleteElement(m_IsKeyboardEntry);
							if ((IsSHIFTALTDown) && (ch_number))
							{
								((CExpression*)(theElement2->pElementObject->Expression2))->InsertEmptyElement(0,2,'-',fcolor);
							}
							ExponentAcceleratorUsed=1;
						}
					}

					tElementStruct* theElement2;
					theElement2=m_pElementList+m_IsKeyboardEntry-1; //power element
					exp=((CExpression*)theElement2->pElementObject->Expression2);

keyboardkeyhit_addtoexponent:
					if (ToAdd) exp->InsertElement(ToAdd->m_pElementList,exp->m_NumElements);
					char palt=IsALTDown;IsALTDown=0;
					KeyboardEntryObject=(CObject*)exp;
					if ((exp->m_pElementList+exp->m_NumElements-1)->Type==1)
					{
						exp->m_IsKeyboardEntry=exp->m_NumElements;
						exp->m_KeyboardCursorPos=(int)strlen((exp->m_pElementList+exp->m_NumElements-1)->pElementObject->Data1);
					}
					else
					{
						exp->InsertEmptyElement(exp->m_NumElements,1,0,fcolor);
						exp->m_KeyboardCursorPos=0;
						exp->m_IsKeyboardEntry=exp->m_NumElements;
					}
					int tmpeau=ExponentAcceleratorUsed;
					exp->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags);
					ExponentAcceleratorUsed=tmpeau;
					IsALTDown=palt;
					exp->KeyboardStop();

					exp->m_IsKeyboardEntry=0;
					KeyboardEntryObject=(CObject*)this;
				}
				if (ToAdd) delete ToAdd;
				m_IsKeyboardEntry++;
				m_KeyboardCursorPos=0;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				return 1;
			}
		}*/

		//inserting Greek symbols - by using double-stroke combination
		char cnvOk=1;
		char isdelta=0;
		if ((theElement->pElementObject->Data1[0]=='D') && 
			((theElement->pElementObject->Data2[0]&0xE0)==0x60) && 
			(m_KeyboardCursorPos==2))
			isdelta=1;

		if (InhibitAllKeyHandling) cnvOk=0;
		if (lastkeystrokes[1]!=(nChar&0xFF)) cnvOk=0;
		if ((m_KeyboardCursorPos!=1) && (!isdelta)) cnvOk=0;
		if ((m_KeyboardCursorPos!=2) && (isdelta)) cnvOk=0;
		if (theElement->Type!=1) cnvOk=0;
		if (theElement->pElementObject->Data1[m_KeyboardCursorPos]!=0) cnvOk=0;
		if (((theElement->pElementObject->m_VMods)==0x10) && (nChar!='u')) cnvOk=0; //if it is a measurement unit


		if (cnvOk)
		{
			unsigned char ch=nChar&0xFF;
			int now=GetTickCount();
			unsigned int ttt=750; 
			if (IsHighQualityRendering) ttt+=70;
			if (IsHalftoneRendering) ttt+=70;
			if (ViewZoom>280) ttt+=(ttt-200)/3;

			char is_in_index=0;
			if ((this->m_pPaternalElement) && 
				(((this->m_pPaternalElement->m_Type==1) && (this==(CExpression*)this->m_pPaternalElement->Expression1)) ||
				((this->m_pPaternalElement->m_Type==6) && (this==(CExpression*)this->m_pPaternalElement->Expression2)) ||
				((this->m_pPaternalElement->m_Type==5) && (this==(CExpression*)this->m_pPaternalElement->Expression2))))
				is_in_index=1;

			if (ch!='o')
			if (((ch>='A') && (ch<='Z')) || ((ch>='a') && (ch<='z')))
			if (((theElement->pElementObject->Data1[m_KeyboardCursorPos-1]==ch)) ||
				((ch=='u') && (theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=='m') && (IsDoubleStrokeConversionUsed==2)))
			{
					if ((ch=='R') || (ch=='N') || (ch=='C') || (ch=='Z') || (ch=='K'))
					{
						if (!is_in_index)
						if (theElement->pElementObject->Data2[0]!=0x21)
						{
							if (((now-lastkeystroketime)<ttt) ) 
							{
								IsDoubleStrokeConversionUsed=1;
								theElement->pElementObject->Data2[0]=0x21;
								if (ch=='K') {theElement->pElementObject->Data1[0]='Q';}
								return 1;
							}
						}
						else if ((IsSimpleVariableMode==0) || ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==1)))
						{
							//we will revert back to latin if the key is hit the third time (only in indexes or in general variable mode
							lastkeystrokes[0]=0;
							int rv=Toolbox->KeyboardHit(nChar,(IsSHIFTDown)?0x02:0x00);
							theElement->pElementObject->Data2[0]=rv&0xFF;
							theElement->pElementObject->m_VMods=(rv>>16)&&0xFF;
							//continuing
						}
					}
					else if ((ch=='A') || (ch=='E') || (ch=='I') || (ch=='T') || (ch=='O') || (ch=='U') || (ch=='M') || (ch=='B') || (ch=='H'))
					{
						if (!is_in_index)
						if (!IsText)
						if (((now-lastkeystroketime)<ttt))
						{
							unsigned char oper=0;
							if (!is_in_index)
							{
								if (ch=='H') oper=0xD1; //nabla
								if (ch=='B') oper=0xB7; //bullet
								if (ch=='U') oper=0xC8; //union
								if (ch=='M') oper='|'; //mid
							}
							if (ch=='A') oper=0x22; //for all
							if (ch=='E') oper=0x24; //exists
							if (ch=='I') oper='P'; //parralel
							if (ch=='T') oper='p'; //parepndicular
							if (ch=='O') oper=0x03; //circle (composition)
							
							if (oper)
							{
								IsDoubleStrokeConversionUsed=1;
								DeleteElement(m_IsKeyboardEntry-1);
								InsertEmptyElement(m_IsKeyboardEntry-1,2,oper,fcolor);
								m_IsKeyboardEntry++;
								m_KeyboardCursorPos=0;
								InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
								return 1;
							}
							
						}
					}
					else if ((theElement->pElementObject->Data2[m_KeyboardCursorPos-1]&0xE0)!=0x60)
					{
						if ((now-lastkeystroketime)<ttt)
						{
							IsDoubleStrokeConversionUsed=1;
							if (nChar=='u') {nChar='m';theElement->pElementObject->Data1[m_KeyboardCursorPos-1]='m';IsDoubleStrokeConversionUsed=2;}
							int rv=Toolbox->KeyboardHit(nChar,(IsSHIFTDown)?0x12:0x10);
							if ((theElement->pElementObject->m_VMods)==0x10) rv=(0x10<<16)|0x60;
							theElement->pElementObject->Data2[m_KeyboardCursorPos-1]=rv&0xFF;
							theElement->pElementObject->m_VMods=(rv>>16)&0xFF;
							return 1;
						}
					}
					else  if ((IsSimpleVariableMode==0) || (IsText) || ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==1)))
					{
						//we will revert back to latin if the key is hit the third time (only in indexes or in general variable mode
						lastkeystrokes[0]=0;
						int rv=Toolbox->KeyboardHit(nChar,(IsSHIFTDown)?0x02:0x00);
						theElement->pElementObject->Data2[0]=rv&0xFF;
						theElement->pElementObject->m_VMods=(rv>>16)&0xFF;
						if ((IsDoubleStrokeConversionUsed==2) && (nChar=='u')) theElement->pElementObject->Data1[0]='u';
						//continuing
					}
					
			}
		}

		if ((ch==',') && ((KeyboardExponentMode) || (KeyboardIndexMode)))
			Autocomplete(0);

		if ((AutocompleteSource) && (ch==',') && (m_KeyboardCursorPos==0))
		{

			//ACTIVATES autocompletion 
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("autocomplete",20316);

			lastkeystrokes[0]=0;
			while ((this->m_pElementList->Type) || (this->m_NumElements>1)) this->DeleteElement(0);
			for (int i=0;i<AutocompleteSource->m_NumElements;i++)
				this->InsertElement(AutocompleteSource->m_pElementList+i,this->m_NumElements);

			this->InsertEmptyElement(m_NumElements,1,0,fcolor);
			this->m_IsKeyboardEntry=m_NumElements;
			this->m_KeyboardCursorPos=0;

			IsSHIFTDown=0;
			return KeyboardKeyHit(DC,zoom,0x0D,0,0,0,0);
		}


		unsigned short unicode;
		unsigned char chh=(nChar)&0xFF;
		//if (!MultiByteToWideChar(CP_THREAD_ACP,0,(LPCSTR)&chh,1,(LPWSTR)&unicode,1)) unicode=0;
		if (!MultiByteToWideChar(GetACP(),0,(LPCSTR)&chh,1,(LPWSTR)&unicode,1)) unicode=0;

		if (IsText==0)
		if (((ch=='+') || (ch=='-') || (ch=='=')) && (lastkeystrokes[1]==ch) && (m_IsKeyboardEntry>1) && ((this->m_pElementList+m_IsKeyboardEntry-2)->Type==2) && ((this->m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]==ch))
		{
			//handling ++ and -- and == sequences
			if (m_pPaternalElement==NULL)
			{
				//inserting new line
				int found_break=0;
				if ((this->m_MaxNumColumns==1) && (this->m_MaxNumRows==1))
				for (int i=0;i<m_NumElements;i++)
				{
					if (((m_pElementList+i)->Type==2) && ((m_pElementList+i)->pElementObject->Data1[0]==(char)0xFF))
					{
						found_break=1;
					}
				}
				if (!found_break) m_Alignment=1;

				int is_newline=0;
				if ((m_IsKeyboardEntry>1) && ((m_pElementList+m_IsKeyboardEntry-2)->Type==2) &&
					((m_IsKeyboardEntry==2) || (((m_pElementList+m_IsKeyboardEntry-3)->Type==2) && 
					((m_pElementList+m_IsKeyboardEntry-3)->pElementObject->Data1[0]==(char)0xFF))))
				{
					char c=(m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0];
					if (((c=='=') || (c=='+') || (c=='-')) && (c==ch))
						is_newline=1;
				}

				if (is_newline)
				{
					//if we are at the line beginning, then we are not generating new line - just add a tab spacer
					DeleteElement(m_IsKeyboardEntry-2);
					m_IsKeyboardEntry--;
				}
				else
				{
					//we are generating the newline
					InsertEmptyElement(m_IsKeyboardEntry-1,2,(char)0xFF,fcolor);
					m_IsKeyboardEntry++;
				}

				if ((this->m_MaxNumColumns==1) && (this->m_MaxNumRows==1))
					m_IsKeyboardEntry+=this->InsertTabSpacer(m_IsKeyboardEntry-1,1);
			}
			else
			{
				//existing the element
				DeleteElement(m_IsKeyboardEntry-2);
				m_IsKeyboardEntry--;
				int sh=IsSHIFTDown;
				int sa=IsSHIFTALTDown;
				int al=IsALTDown;
				IsSHIFTDown=IsSHIFTALTDown=IsALTDown=0;
				KeyboardKeyHit(DC,zoom,0x0D,nRptCnt,0,0,0);
				IsSHIFTDown=sh;
				IsALTDown=al;
				IsSHIFTALTDown=sa;
				((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,ch,nRptCnt,nFlags,fcolor,0);
				return 1;
			}
		}

		/*if ((ch==',') && (lastkeystrokes[1]==ch))
		{
			//double comma stroke changes the text/math typing mode
			if ((this->m_KeyboardCursorPos>0) && (theElement->pElementObject->Data1[m_KeyboardCursorPos-1]==','))
			{
				if (m_KeyboardCursorPos==1) 
				{
					DeleteElement(m_IsKeyboardEntry-1);
					m_IsKeyboardEntry--;
				}
				else 
					theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=0;
				m_IsKeyboardEntry++;
				InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				m_KeyboardCursorPos=0;
				IsEditedVariableEmpty=1;
				goto toggle_keymode;
				
				IsText=(IsText)?0:1;
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;
				goto show_keymode_label;
			}
			else if ((m_IsKeyboardEntry>1) && ((theElement-1)->Type==2) && ((theElement-1)->pElementObject->Data1[0]==',') && (IsEditedVariableEmpty))
			{
				DeleteElement(m_IsKeyboardEntry-2);
				m_IsKeyboardEntry--;
				goto toggle_keymode;
				IsText=(IsText)?0:1;
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;
				goto show_keymode_label;
				
			}
		}*/

		if (((m_IsKeyboardEntry>1) || (m_KeyboardCursorPos>1)) && (ch=='?') && (IsText==0) && 
			(KeyboardEntryBaseObject) && (KeyboardEntryBaseObject->Type==1)) //to prevent opening when drawing box command line or function plotter line
		{
			//opening the popup menu and starting the computation

			//if '?' character is entered, we will check for two successive '?'

			char prev=lastkeystrokes[1];
			if ((ch=='?') && (prev=='?'))
			{
				if ((m_KeyboardCursorPos>0) && (theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=='?'))
					theElement->pElementObject->Data1[--m_KeyboardCursorPos]=0;

				if (m_KeyboardCursorPos)
				{
					m_IsKeyboardEntry++;
					m_KeyboardCursorPos=0;
					InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				}

				//adding the '=' operator
				if ((m_IsKeyboardEntry==1) ||
					((m_pElementList+m_IsKeyboardEntry-2)->Type!=2) ||
					((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]!='='))
				{
					InsertEmptyElement(m_IsKeyboardEntry-1,2,'=',fcolor);
					m_IsKeyboardEntry++;
					theElement=m_pElementList+m_IsKeyboardEntry-1;
				}

				//InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
				TempPopupExpression=new CExpression(NULL,NULL,100);
				int ii=m_IsKeyboardEntry-3;
				while (ii>=0)
				{
					tElementStruct *ts=m_pElementList+ii;
					if (ts->Type==2)
					{
						char ch2=ts->pElementObject->Data1[0];
						if (GetOperatorLevel(ch2)<=GetOperatorLevel('=')) break;
					}
					if ((ts->Type==11) || (ts->Type==12)) break;
					TempPopupExpression->InsertElement(ts,0);
					ii--;
				}
				if (TempPopupExpression->m_pElementList->Type)
				{
					short l,a,b;
					TempPopupExpression->CalculateSize(DC,ViewZoom,&l,&a,&b);						
					Popup->ShowPopupMenu(TempPopupExpression,theApp.m_pMainWnd,3,0);
				}
				else
				{
					delete TempPopupExpression;
					TempPopupExpression=NULL;
				}									
				return 1;																	
			}
		}

		
		//handling operator entry (including space bar)
		if ((InhibitAllKeyHandling==0) || (ch==' '))
		if ((IsText==0) || (ch==' ') || (ch=='*'))
		if ((ch=='+') || (ch=='-') || (ch=='*') || ((ch==',') && (!ch_number)) || (ch==';') ||
			(ch=='/') || (ch=='<') || (ch=='>') || (ch=='=') || (ch==':') || (ch=='`') || 
			(ch=='&') || (ch=='|') || (ch==' ') || (unicode==(unsigned char)'÷') || (unicode==(unsigned char)'×') || (unicode==(unsigned char)0xAC) || (ch=='!') ||
			(ch=='~') || (ch=='#') || 
			((ch>=2) && (ch<=5) && (IsALTDown))  //arrows
			)
		{			

			int first=0;
			int was_spacebaronlyhit=IsSpacebarOnlyHit;
			if (m_IsKeyboardEntry<=1) first=1;
			else if ((m_pElementList+m_IsKeyboardEntry-2)->Type!=0) 
			{
				CElement *elm=(m_pElementList+m_IsKeyboardEntry-2)->pElementObject;
				if ((elm) && ((elm->m_Type==11) || (elm->m_Type==12)))
					first=1;
			}
			if ((ch==' ') && (IsEditedVariableEmpty==0)) IsSpacebarOnlyHit=0;
			if ((!IsALTDown) && (!IsSHIFTALTDown) && (nChar==' ') && (first==0)  && (IsEditedVariableEmpty) && (IsSpacebarOnlyHit==10) /* && (lastkeystrokes[1]==' ')*/)  //space adds small spacing
			{
				//inserting small spacer
				InsertEmptyElement(m_IsKeyboardEntry-1,2,9,fcolor);
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data1[3]=1;
				m_IsKeyboardEntry++;
				return 1;
			}

			if ((m_pPaternalElement) && (m_pPaternalElement->IsDifferential(1)))
			{
				//inside differentials, any operator automatically exits the differential argument //BABA2
				int ii=0;
				for (ii=0;ii<m_NumElements;ii++) 
					if (((m_pElementList+ii)->Type!=2) && ((ii!=m_IsKeyboardEntry-1) || (m_KeyboardCursorPos>0))) break;
				if (ii<m_NumElements)
				if ((m_IsKeyboardEntry==m_NumElements) && (m_KeyboardCursorPos==strlen(theElement->pElementObject->Data1)))
				if ((m_NumElements>1) || (m_KeyboardCursorPos>0))
				{
					int prevsh=IsSHIFTDown;IsSHIFTDown=0;
					int preval=IsALTDown;IsALTDown=0;
					KeyboardKeyHit(DC,zoom,0x0D,0,0,0,0);
					IsSHIFTDown=prevsh;
					IsALTDown=preval;
					((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
					return 1;
				}
				
			}
			if (theElement->Type==6)
			{
			
				//DA LI SE OVO IKAD KORISTI???
				//if we are editing function name, any operator will jump into the 
				//function argument
				if (((CExpression*)theElement->pElementObject->Expression1))
				if (((CExpression*)theElement->pElementObject->Expression1)->m_pElementList->Type==0)
				{
					KeyboardRefocus((CExpression*)theElement->pElementObject->Expression1,0);
					/*this->m_IsKeyboardEntry=0;
					KeyboardEntryObject=theElement->pElementObject->Expression1;
					((CExpression*)KeyboardEntryObject)->InsertEmptyElement(0,1,0,fcolor);
					((CExpression*)KeyboardEntryObject)->m_IsKeyboardEntry=1;
					((CExpression*)KeyboardEntryObject)->m_KeyboardCursorPos=0;*/
					return ((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0);
				}
			}


			//spliting the current variable if neccessary - the new element will be placed in between
			if (ch!=' ')
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("operator entry",20309);

			if (ch==3) ch=(char)0xAD; //up arrow
			if (ch==2) ch=(char)0xAF; //down arrow
			if (ch==4) ch=(char)0xAC; //left arrow
			if (ch==5) ch=(char)0xAE; //right arrow

			//if the ' ' is typed after comma - turn the comma into operator (when comma is allowed as decimal separator)
			if ((ch==' ') && (theElement->Type==1) && (!IsText))
			{
				int len=(int)strlen(theElement->pElementObject->Data1);
				if ((len>0) && (theElement->pElementObject->Data1[len-1]==','))
				{
					(theElement)->pElementObject->Data1[len-1]=0;
					ch=',';
				}
			}


			theElement=KeyboardSplitVariable();
			if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;

			if (IsEditedVariableEmpty) 
				DeleteElement(m_IsKeyboardEntry-1);
			else
			{
				m_IsKeyboardEntry++;
			}

			if ((ch=='`') || (ch=='#')) //grave accent or hash sign (inserting simple fraction)
			{
				//check if the cursor is in the empty denominator
				int paternal_pos=0;
				if ((m_pPaternalExpression) && (this->m_NumElements==1) && (this->m_pElementList->Type==0))
					for (paternal_pos=0;paternal_pos<m_pPaternalExpression->m_NumElements;paternal_pos++)
						if ((m_pPaternalExpression->m_pElementList+paternal_pos)->pElementObject==m_pPaternalElement)
							break;
				if (paternal_pos>0)
				if ((m_pPaternalElement) && (m_pPaternalElement->m_Type==4) && (m_pPaternalElement->Data1[0]==0)  && (m_pPaternalElement->Expression2==(CObject*)this))
				{
					//suck-in the object into the numerator
					
					tElementStruct *ts1=m_pPaternalExpression->m_pElementList+paternal_pos-1;
					CExpression *num=(CExpression*)m_pPaternalElement->Expression1;
					if ((ts1->Type!=11) && (ts1->Type!=12))
					{
						num->InsertElement(ts1,0);
						m_pPaternalExpression->DeleteElement(paternal_pos-1);
						
						InsertEmptyElement(0,1,0,fcolor);
						m_KeyboardCursorPos=0;
						m_IsKeyboardEntry=1;
					}
					else 
						InsertEmptyElement(0,1,0,fcolor);
					return 1;
				}
				if ((lastkeystrokes[1]=='`') || (lastkeystrokes[1]=='#'))
				{
					InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
					m_KeyboardCursorPos=0;
					return 1;
				}

				InsertEmptyElement(m_IsKeyboardEntry-1,4,0,fcolor);
				CExpression *nom=((CExpression*)(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression1);
				if ((m_IsKeyboardEntry>1) && ((m_pElementList+m_IsKeyboardEntry-2)->Type!=2) && ((m_pElementList+m_IsKeyboardEntry-2)->Type!=12) && ((m_pElementList+m_IsKeyboardEntry-2)->Type!=11))
				{
					CExpression *denom=((CExpression*)(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Expression2);
					nom->InsertElement(m_pElementList+m_IsKeyboardEntry-2,0);
					DeleteElement(m_IsKeyboardEntry-2);
					KeyboardRefocus(denom,0);
				}
				else
					KeyboardRefocus(nom,0);
				return 1;
			}


			if (ch!=' ')
			{
				if (m_IsKeyboardEntry>1)
				{
					tElementStruct *ts=m_pElementList+m_IsKeyboardEntry-2;
					if (ts->Type==2)
					{
						char *prev=ts->pElementObject->Data1;
						if ((*prev==(char)0xDE) && (ch==(char)0xAE))
						{
							*prev=(char)0xE2; //this converts double right arrow to |--> arrow after third ALT+right keypress
							ch=-1;
						}
						char pprev=*prev;
						if (pprev==(char)0xAD) pprev=3; //up arrow
						if (pprev==(char)0xAF) pprev=2; //down arrow
						if (pprev==(char)0xAC) pprev=4; //left arrow
						if (pprev==(char)0xAE) pprev=5; //right arrow
						if (pprev==lastkeystrokes[1])
						{
							
							if ((ch==(char)0xAD) || (ch==(char)0xAF) || (ch==(char)0xAC) || (ch==(char)0xAE))
							{
								//if arrow character is entered, we will check for two successive arrows, and change this to one double arrow

								if (*prev==ch) {*prev+=0x30;ch=-1;}						
							}
							
							if (ch==(char)'/') 
							{
								//if '/' character is entered, we will check for two successive '/'
								//two successive slashes, //, produce true fraction
								if (*prev=='/')
								{
									DeleteElement(m_IsKeyboardEntry-2);
									InsertEmptyElement(m_IsKeyboardEntry-2,4,0,fcolor);
									//ts=(m_pElementList+m_IsKeyboardEntry-2);
									KeyboardRefocus((CExpression*)ts->pElementObject->Expression1,0);
									/*m_IsKeyboardEntry=0;
									((CExpression*)(ts->pElementObject->Expression1))->InsertEmptyElement(0,1,0,fcolor);
									KeyboardEntryObject=ts->pElementObject->Expression1;
									((CExpression*)(ts->pElementObject->Expression1))->m_IsKeyboardEntry=1;
									((CExpression*)(ts->pElementObject->Expression1))->m_KeyboardCursorPos=0;*/
									return 1;							
								}
							}
							
							if ((ch=='=') || (ch=='<') || (ch=='>') || (ch=='+') || (ch=='-') || (ch==':') || (ch=='~'))
							{
								//if equals '=' sign, check operators before, if this is '<' or '>' then...						
								if ((ch=='=') && (*prev=='<')) {*prev=(char)0xA3;ch=-1;}    //<=
								else if ((ch=='=') && (*prev=='>'))	{*prev=(char)0xB3;ch=-1;} //>=
								else if ((ch=='<') && (*prev=='<'))	{*prev=(char)0x01;ch=-1;} // <<
								else if ((ch=='>') && (*prev=='>'))	{*prev=(char)0x02;ch=-1;} // >>
								else if ((ch=='>') && (*prev=='-'))	{*prev=(char)0xAE;ch=-1;} // ->
								else if ((ch=='>') && (*prev=='+'))	{*prev=(char)0xE2;ch=-1;} // |->
								else if ((ch=='+') && (*prev=='-'))	{*prev=(char)0xB2;ch=-1;} // -+
								else if ((ch=='-') && (*prev=='+'))	{*prev=(char)0xB1;ch=-1;} // +-
								else if ((ch=='~') && (*prev=='~'))	{*prev=(char)0xBB;ch=-1;} // ~~ (approx equal)
								else if ((ch=='=') && (*prev==':'))	{*prev=(char)'1';ch=-1;} // :=	
								else if ((ch==':') && (*prev=='='))	{*prev=(char)'2';ch=-1;} // =:		
								else if ((ch=='>') && (*prev=='='))	{*prev=(char)0xDE;ch=-1;} // =>		
								else if ((ch=='=') && (*prev=='/'))	{*prev=(char)0xB9;ch=-1;} // not equal
								else if ((ch=='=') && (*prev=='~')) {*prev=(char)0x40;ch=-1;} //approx equal 
								else if ((ch=='=') && (*prev=='-')) {*prev=(char)0xBA;ch=-1;} //(triple equal) - equivalent

								else if ((ch=='>') && (*prev=='<'))
								{
									DeleteElement(m_IsKeyboardEntry-1);
									DeleteElement(m_IsKeyboardEntry-2);
									InsertEmptyElement(m_IsKeyboardEntry-2,5,'<',fcolor);
									CExpression *a=(CExpression*)(this->m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Expression1;
									KeyboardRefocus(a,0);
									return 1;
								}

							}
						}
					}
				}
				
				if (unicode==(unsigned char)0xD7) ch=(char)0xB4; //cross multiplying sign
				if (unicode==(unsigned char)0xF7) ch=(char)0xB8; //division sign (dash with two dots)
				if (unicode==(unsigned char)0xAC) ch=(char)0xD8; //not sign

				if (ch=='*') 
				{
					if ((lastkeystrokes[1]=='*') && (lastkeystrokes[2]=='*') && (m_IsKeyboardEntry>2))
					{
						//triple dot ***
						DeleteElement(m_IsKeyboardEntry-2);
						DeleteElement(m_IsKeyboardEntry-3);
						m_IsKeyboardEntry-=1;
						InsertEmptyElement(m_IsKeyboardEntry-2,1,6,fcolor);
						InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
						m_KeyboardCursorPos=0;
						return 1;
					}

					short t=0;
					if (m_IsKeyboardEntry>1) t=(m_pElementList+m_IsKeyboardEntry-2)->Type;
					if (((m_IsKeyboardEntry==1) && (m_NumElements==1)) ||
						((IsText) && 
						((m_IsKeyboardEntry==1) || (t==12) || (t==11) || 
						((t==2) && (m_IsKeyboardEntry>1) && ((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]==9)) ||
						((t==2) && (m_IsKeyboardEntry>1) && ((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]==(char)0xFF)) )))
					{
						if ((!m_pPaternalElement) || (m_pPaternalElement->m_Type!=3))
						{
							if (!IsText)
							{
								IsText=1;
								if (m_pElementList->Type==1) m_pElementList->pElementObject->m_Text=1;
								m_ModeDefinedAt=1;
								m_StartAsText=1;
								m_ModeDefinedAt|=0x4000;
								InsertEmptyElement(m_IsKeyboardEntry-1,2,(char)0xB7,fcolor);
								m_IsKeyboardEntry++;
								InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
								(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=1;
								m_KeyboardCursorPos=0;
								goto show_keymode_label;
								
							}
							ch=(char)0xB7; //the big dot (for bulleted lists)
						}
					}
					else
						ch=(char)0xD7; //the star character will be changed to small dot (multiply)
				}

				//if (ch=='#') ch=(char)0xB9; //non-equal
				if (ch!=-1)
				{
					if ((ch==',') && (m_IsKeyboardEntry>1) && ((m_pElementList+m_IsKeyboardEntry-2)->Type==1) && ((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->m_Text))
					{
						//special handling for coma - convert it to text if it is typed just after a text
						InsertEmptyElement(m_IsKeyboardEntry-1,1,',',fcolor);
						m_IsKeyboardEntry++;

					}
					else
					{
						InsertEmptyElement(m_IsKeyboardEntry-1,2,ch,fcolor);
						m_IsKeyboardEntry++;
					}
				}
			}


			InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
			(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;

			m_KeyboardCursorPos=0;
			int is_section_start=0;
			int is_section_end=0;
			int is_element_empty=0;
			tElementStruct *te=m_pElementList+m_IsKeyboardEntry-1;
			
			if (m_pPaternalExpression==NULL)
			{
				if ((m_IsKeyboardEntry==1) || ((m_IsKeyboardEntry>1) &&
					(((te-1)->Type==11) || ((te-1)->Type==12))))  is_section_start=1;
				if ((m_IsKeyboardEntry==m_NumElements) || ((m_IsKeyboardEntry<m_NumElements) &&
					(((te+1)->Type==11) || ((te+1)->Type==12)))) is_section_end=1;
				if ((te->pElementObject) && (te->pElementObject->Data1[0]==0)) is_element_empty=1;
			}

			if (is_external)
			if (ch==' ')
			if (((IsALTDown) && (!KeyboardExponentMode)) ||  //Alt+Space
				((is_element_empty) && (is_section_start) && (is_section_end) && (IsSpacebarOnlyHit==10)))
			{
toggle_keymode:
				if ((KeyboardEntryBaseObject) && (KeyboardEntryBaseObject->Object) && (KeyboardEntryBaseObject->Type==1))
				{
					(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText=(IsText)?0:1;
					if (m_NumElements==1) m_StartAsText=IsText;

					m_ModeDefinedAt=(m_IsKeyboardEntry&0x3FFF);
					if (IsText) m_ModeDefinedAt|=0x4000;
				}

show_keymode_label:
				
				if ((KeyboardEntryBaseObject) && (KeyboardEntryBaseObject->Object) && (KeyboardEntryBaseObject->Type==1))
				{
					CExpression *parent=(CExpression*)KeyboardEntryBaseObject->Object;
					int x,y;
					short l,a,b;
					parent->CalculateSize(DC,ViewZoom,&l,&a,&b);
					parent->GetKeyboardCursorPos(&x,&y);
					int ycord=(KeyboardEntryBaseObject->absolute_Y+KeyboardEntryBaseObject->Below-ViewY+2)*ViewZoom/100+1;
					
					CDC *mdc=Toolbox->GetDC();
					Toolbox->PaintTextcontrolbox(mdc);
					Toolbox->ReleaseDC(mdc);
					DisplayShortText(
						(IsText)?"T":"S",
						(KeyboardEntryBaseObject->absolute_X-ViewX)*ViewZoom/100+x-8,
						ycord,7999,(IsText)?3:2);
					
				}
			}
			return 1;
		}

		if ((!IsText) && (ch=='.') && (lastkeystrokes[1]!=' ') && (m_KeyboardCursorPos==0) && (theElement->pElementObject->Data1[0]==0))
		{
			//IndexModeWasUsed=0;
			if ((m_IsKeyboardEntry>1) && ((m_pElementList+m_IsKeyboardEntry-2)->Type==1) && ((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]>='A'))
			{
				DeleteElement(m_IsKeyboardEntry-1);
				m_IsKeyboardEntry--;
				theElement=this->m_pElementList+m_IsKeyboardEntry-1;
				m_KeyboardCursorPos=(int)(strlen(theElement->pElementObject->Data1));
			}
		}
		if ((!IsText) && (ch=='.') && (lastkeystrokes[1]!=' ') && (theElement->pElementObject->Data1[m_KeyboardCursorPos]==0) && 
			(m_KeyboardCursorPos>0) && ((theElement->pElementObject->m_VMods)!=0x10) &&
			((theElement->pElementObject->Data1[0]>='A') || ((theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=='.') &&
			(this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==1))))
		{ 
		
			CExpression *base_exp=this;
			tElementStruct *base_elm=theElement;

			if (theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=='.') {m_KeyboardCursorPos--;theElement->pElementObject->Data1[m_KeyboardCursorPos]=0;}

			//first check if we are in variable index
			if ((this->m_pPaternalElement) && 
				(m_pPaternalElement->m_Type==1) && 
				(m_pPaternalElement->Expression1==(CObject*)this))
			{
				base_exp=this->m_pPaternalExpression;
				int ii;
				for (ii=0;ii<base_exp->m_NumElements;ii++)
					if ((base_exp->m_pElementList+ii)->pElementObject==this->m_pPaternalElement) break;
				if (ii==base_exp->m_NumElements) return 1;
				base_elm=base_exp->m_pElementList+ii;
			}
		
			{
				
				int start_ord;
				int end_ord;
				
				int func_type=0;
				char funcname[32];
				unsigned char funcfont[32];
				CExpression *index=NULL;
				funcname[0]=0;

			
				start_ord=(int)(base_elm-base_exp->m_pElementList);
				end_ord=start_ord;
				strcpy(funcname,base_elm->pElementObject->Data1);
				for (int ii=0;ii<(int)strlen(funcname);ii++)
				{
					unsigned char ff=base_elm->pElementObject->Data2[ii];
					if ((ff&0xE0)!=0x60) ff=0x20; else ff=ff&0xFC;
					funcfont[ii]=ff;
				}
				index=(CExpression*)base_elm->pElementObject->Expression1;

				if (IsSimpleVariableMode)
				{
					int ok=0;
					//examine keys last used
					int xx=1;
					if (lastkeystrokes[2]=='_') xx=3;
					if (lastkeystrokes[3]=='_') xx=4;
					if (lastkeystrokes[4]=='_') xx=5;

					int pos1=0;
					int pos2=0;

					while (FunctionListString[pos1])
					{
						if (FunctionListString[pos1]==',')
						{
							char tmpbuff[20];
							int jj=0;
							for (int ii=pos1-1;ii>=pos2;ii--)
								tmpbuff[jj++]=FunctionListString[ii];

							if (strncmp(lastkeystrokes+xx,tmpbuff,jj)==0) 
							{
								start_ord=lastkeystrokeselm[jj+xx-2];
								memcpy(funcname,&FunctionListString[pos2],jj);
								funcname[jj]=0;
								memset(funcfont,0x20,jj);
								ok=1;
								
								break;
							}
							pos2=pos1+1;
						}
						pos1++;
					}
				}

				if (strcmp(funcname,"lim")==0) func_type=2;
				if (strcmp(funcname,"par")==0) {funcname[0]=(char)0xB6;funcname[1]=0;funcfont[0]=0x60;}
				if ((strcmp(funcname,"e")==0) && ((funcfont[0]&0xE0)!=0x60) && (index==NULL)) func_type=1;
				if ((strcmp(funcname,"i")==0) && ((funcfont[0]&0xE0)!=0x60) && (index==NULL)) func_type=4;
				if ((strcmp(funcname,"j")==0) && ((funcfont[0]&0xE0)!=0x60) && (index==NULL)) func_type=4;

				if ((strcmp(funcname,"sum")==0) && (index==NULL)) {func_type=3;}
				if ((strcmp(funcname,"int")==0) && (index==NULL)) {func_type=3;}
				
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("convert to function",20315); //text checked in the backspace handling

				if (func_type==1) //an exponent function e^
					base_exp->InsertEmptyElement(start_ord,3,4,fcolor);
				else if (func_type==2) //the limes 
					base_exp->InsertEmptyElement(start_ord,6,25,fcolor);
				else if (func_type==3) //sumation sign (sigma)
					base_exp->InsertEmptyElement(start_ord,7,funcname[0],fcolor);
				else if (func_type==4) //imaginary units i and j
				{
					if ((base_exp->m_pElementList+start_ord)->pElementObject->Data2[0]==0x22)
					{
						base_exp->InsertEmptyElement(start_ord,6,0,fcolor);
						func_type=0;
						
					}
					else
					{
						(base_exp->m_pElementList+start_ord)->pElementObject->Data2[0]=0x22; //seriph, italc
						end_ord--;
						//lastkeystrokes[0]=' ';
					}
				}
				else
				{
					base_exp->InsertEmptyElement(start_ord,6,0,fcolor);
				}
				CElement *elm=(base_exp->m_pElementList+start_ord)->pElementObject;

				if (func_type==0)
				{
					strcpy(elm->Data1,funcname);
					memcpy(elm->Data2,funcfont,strlen(funcname));
					char add_parentheses=0;
					if (funcname[1]==0) add_parentheses=1;
					if (funcname[1]=='\'') add_parentheses=1;
					if ((funcname[1]==0) && (funcname[0]=='d') && ((elm->Data2[0]&0xE0)!=0x60)) add_parentheses=0;
					if ((funcname[1]==0) && (funcname[0]==(char)0xB6) && ((elm->Data2[0]&0xE0)==0x60)) add_parentheses=0;
					if (add_parentheses)
					{
						if (elm->Expression1)
						{
							//automatically adds parentheses to single-letter functions
							((CExpression*)elm->Expression1)->m_ParenthesesFlags|=0x01;
							((CExpression*)elm->Expression1)->m_ParentheseShape='(';
							//((CExpression*)elm->Expression1)->m_ParentheseHeightFactor=1;//DefaultParentheseType;
						}
					}
				}
				if (index)
				{
					if (elm->Expression2==NULL)
						elm->Expression2=(CObject*)new CExpression(elm,base_exp,elm->FontSizeForType(2));
					((CExpression*)elm->Expression2)->CopyExpression(index,0);
				}

				if (IsSimpleVariableMode)
				if (base_exp->m_NumElements>start_ord+1)
				if (((base_exp->m_pElementList+start_ord+1)->Type==6) && (base_exp->m_pElementList+start_ord+1)->pElementObject->IsDifferential(1))
				{
					//handling differentials and then functions, for example: d<dot>sin<dot>
					//without this handling it would not be recognized that this is a differential of sinus functon
					CExpression *e=(CExpression*)(base_exp->m_pElementList+start_ord+1)->pElementObject->Expression1;
					if (e)
					{
						e->DeleteElement(0);
						e->InsertElement(base_exp->m_pElementList+start_ord,0);
						elm=e->m_pElementList->pElementObject;
						base_exp->DeleteElement(start_ord);
						end_ord--;
					}
				}

				{

					if (func_type==4)
					{
						//KeyboardRefocus(this,m_IsKeyboardEntry);
					}
					else if ((func_type==0) || (func_type>2))
						KeyboardRefocus((CExpression*)elm->Expression1,0);
					else
						KeyboardRefocus((CExpression*)elm->Expression2,0);
				}

				for (int i=start_ord;i<=end_ord;i++)
				{
					base_exp->DeleteElement(start_ord+1);
				}
				return 1;
			}
			
			
		}
		


		//if ((GetKeyState(VK_SPACE)&0xFFFE)==0)
		if (ch_number) //entering numbers
		{
			if (FixFontForNumbers)
			{
				if (m_KeyboardCursorPos<=0) 
					nFlags=0;
				else
					nFlags=theElement->pElementObject->Data2[m_KeyboardCursorPos-1]&0x07;
			}

			if ((!IsText) && (ch=='.') && (m_KeyboardCursorPos>=2) &&
				(theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=='.') &&
				(theElement->pElementObject->Data1[m_KeyboardCursorPos-2]=='.'))
			{
				//handling triple dot entry
				theElement=KeyboardSplitVariable();
				
				if (m_KeyboardCursorPos<=2) 
					DeleteElement(--m_IsKeyboardEntry);
				else
					theElement->pElementObject->Data1[m_KeyboardCursorPos-2]=0;
				m_KeyboardCursorPos=0;
				InsertEmptyElement(m_IsKeyboardEntry++,2,(char)0xBC,fcolor);
				(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data2[0]=0x60;
				InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
				return 1;				
			}

			if ((!IsText) && (ch!=',') && (ch!='.') && (m_KeyboardCursorPos==1) && (theElement->pElementObject->Data1[0]=='.'))
			{
				//if the number begins with dot '.', then add leading zero
				memmove(theElement->pElementObject->Data1+1,theElement->pElementObject->Data1,23);
				memmove(theElement->pElementObject->Data2+1,theElement->pElementObject->Data2,23);
				theElement->pElementObject->Data1[0]='0';
				theElement->pElementObject->Data2[0]=(nFlags)&0xFF;
				theElement->pElementObject->m_VMods=(nFlags>>16)&0xFF;
				m_KeyboardCursorPos++;
				
				if ((nChar!=',') || ((UseCommaAsDecimal) && (lastkeystrokes[1]!=' ')))
					goto keyboardkeyhit_add_dot;
			}
			if ((!IsText) && ((nChar!=',') || ((UseCommaAsDecimal) && (lastkeystrokes[1]!=' '))) && (m_KeyboardCursorPos==0))
			{
				//new number is started, check if the previous element is also a number, then 
				//add a multiplying dot in between
keyboardkeyhit_add_dot:
				//the command line of the drawing box is excluded
				if ((KeyboardEntryBaseObject==NULL) || (KeyboardEntryBaseObject->Type!=2) || 
					(((CDrawing*)(KeyboardEntryBaseObject->Object))->IsSpecialDrawing!=50)) 
				if (m_IsKeyboardEntry>1)
				{
					theElement=m_pElementList+m_IsKeyboardEntry-2;
					int is_number=1;
					if (theElement->Type==2) is_number=0; 
					if ((theElement->Type==11) || (theElement->Type==12)) is_number=0;
					if ((theElement->Type==1) && (theElement->pElementObject))
					{
						int ln=(int)strlen(theElement->pElementObject->Data1);
						char ch=theElement->pElementObject->Data1[ln-1];
						if (((theElement->pElementObject->Data2[ln-1])&0xE3)==0xE3) is_number=0; //triple-dots (special characters)
						if (ch<'0') is_number=0; //care is taken that 10\deg 20\' 30'' can be written without dots inside
						if ((ch>'9') && (ch<'@')) is_number=0;
						if (theElement->pElementObject->m_Text) is_number=0;
					}
					if (is_number)
					{					
						if (((lastkeystrokes[1]==' ') || (m_KeyboardCursorPos>0) || (theElement->pElementObject->Expression1)) && (nChar!='.'))
						{
							//adding a multiplying dot between previous number and this number
							DotAutomaticallyAdded=1;
							InsertEmptyElement(m_IsKeyboardEntry-1,2,(char)0xD7,fcolor); //multiplying dot
							m_IsKeyboardEntry++;
						}
						else if ((lastkeystrokes[1]!=' ') && (theElement->Type==1))
						{
							//splicing this number to the previous number
							if (strlen((theElement+1)->pElementObject->Data1)==0)
								DeleteElement(m_IsKeyboardEntry-1);

							m_IsKeyboardEntry--;
							m_KeyboardCursorPos=(short)strlen(theElement->pElementObject->Data1);
						}
						
					}
					theElement=m_pElementList+m_IsKeyboardEntry-1;
				}
			}
		}

		

		
		if (ch==3) //up cursor key
		{

			m_ModeDefinedAt=0;

			// first find X and Y position of the cursor 
			int at_beginning=0;
			if (((m_IsKeyboardEntry==1) || ((m_pElementList+m_IsKeyboardEntry-2)->Type==12)) &&
				(m_KeyboardCursorPos==0) &&
				(this->m_pPaternalExpression==NULL)) at_beginning=1;

			CExpression *parent=this;
			while (parent->m_pPaternalExpression) parent=parent->m_pPaternalExpression;

			int X,Y;
			parent->GetKeyboardCursorPos(&X,&Y);

			//then find our best candidate
			short tmp_entry=m_IsKeyboardEntry;
			RemoveEmptyVariable(DC,theElement,1);

			if ((m_IsKeyboardEntry>1) && ((m_pElementList+m_IsKeyboardEntry-2)->Type==3) && (m_KeyboardCursorPos==0))
			{
				//special handling if there is an exponent before
				CElement *el=(m_pElementList+m_IsKeyboardEntry-2)->pElementObject;
				if ((el) && (el->Expression1) && (el->Expression2))
				{
					CExpression *base=(CExpression*)el->Expression1;
					if ((base->m_NumElements>1) || (base->m_pElementList->Type!=6))
					{
						CExpression *exp=(CExpression*)el->Expression2;
						KeyboardRefocus(exp,exp->m_NumElements);
						return 1;
					}
				}
			}

			if ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==7) && (this->m_pPaternalElement->Expression1==(CObject*)this))
			{
				//special handling for sigma/product/integral with limits defined - force limit editing
				int a=1,b=0;
				if (this->m_pPaternalElement->Data1[0]=='/') // integration limit bar (the function is on the left side)
				{
					a=this->m_NumElements;b=(int)strlen((this->m_pElementList+a-1)->pElementObject->Data1);
				}
				if ((m_IsKeyboardEntry==a) && (m_KeyboardCursorPos==b) && (this->m_pPaternalElement->Expression2))
				{
					KeyboardRefocus((CExpression*)this->m_pPaternalElement->Expression2,((CExpression*)(this->m_pPaternalElement->Expression2))->m_NumElements);
					return 1;
				}
			}
			if ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==3) && (this->m_pPaternalElement->Expression1==(CObject*)this) &&
				(m_IsKeyboardEntry>=m_NumElements))
			{
				//special handling for the exponent - go into exponent
				KeyboardRefocus((CExpression*)this->m_pPaternalElement->Expression2,0);
				return 1;
			}
			
			if ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==1) && (this->m_pPaternalElement->Expression1==(CObject*)this) &&
				(m_IsKeyboardEntry==1) && (m_KeyboardCursorPos==0))
			{
				//special handling for variable indexes - moving the cursor at the end of the variable
				//KeyboardRefocus((CExpression*)this->m_pPaternalExpression,this->m_pPaternalElement->GetPaternalPosition());
				KeyboardEntryObject=(CObject*)this->m_pPaternalExpression;
				this->m_pPaternalExpression->m_IsKeyboardEntry=this->m_pPaternalElement->GetPaternalPosition()+1;
				this->m_pPaternalExpression->m_KeyboardCursorPos=(short)strlen(this->m_pPaternalElement->Data1);
				m_IsKeyboardEntry=0;
				return 1;
			}

			if ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==8) && (this->m_pPaternalElement->Expression1==(CObject*)this) &&
				(m_IsKeyboardEntry==1) && (m_KeyboardCursorPos==0) && (this->m_pPaternalElement->Expression2))
			{
				//special handling for root
				KeyboardRefocus((CExpression*)this->m_pPaternalElement->Expression2,((CExpression*)this->m_pPaternalElement->Expression2)->m_NumElements);
				return 1;
			}
			m_IsKeyboardEntry=0;
		
			if (parent->KeyboardStartAt(X,Y-(m_FontSize/20)*ViewZoom/100,-1,1)==0)
			{
				//we found no new keyboard position in thcurrente same equation
				//try other equations (just above the  cursor position)

				int candidate=-1;
				int candidate_y=-100000;
				int absX=X*100/ViewZoom+KeyboardEntryBaseObject->absolute_X;
				int dist=2*GRID;
				if ((m_NumElements==0) || (m_pElementList->Type==0)) dist=3*GRID/2;

				tDocumentStruct *ds=TheDocument;
				for (int i=0;i<NumDocumentElements;i++,ds++)
					if ((ds->Type==1) && (ds->Object) && 
						(ds->absolute_X+ds->Length>absX) &&
						(ds->absolute_X<absX) &&
						(ds->absolute_Y<KeyboardEntryBaseObject->absolute_Y) &&
						(ds->absolute_Y>candidate_y) && 
						(ds->absolute_Y+ds->Below+dist>KeyboardEntryBaseObject->absolute_Y-KeyboardEntryBaseObject->Above))
					{
						candidate_y=ds->absolute_Y;
						candidate=i;
					}
				if (candidate>=0)
				{
					//found a new equation - try to set the cursor to it
					CExpression *c=(CExpression*)TheDocument[candidate].Object;
					if (c->KeyboardStartAt(X-(TheDocument[candidate].absolute_X-KeyboardEntryBaseObject->absolute_X)*ViewZoom/100,
						(TheDocument[candidate].Below)*ViewZoom/100,-1,2))
					{
						//done - change keyboard focus and return
						short l,a,b;
						parent->CalculateSize(DC,ViewZoom,&l,&a,&b);

						m_IsKeyboardEntry=0;
						KeyboardEntryBaseObject=TheDocument+candidate;
						return 2; //this forces repaint
					}
				}

				//we are going to create new object
				{
					int make_text=0;
					if ((this->m_NumElements==1) && (this->m_pElementList->Type==0))
					{
						make_text=IsText; //if we are 'moving' and empty box, then we will inherit its math/text type
					}
					else
					{
						if (prevEmptyBoxType!=-1) make_text=prevEmptyBoxType;
					}
					prevEmptyBoxType=make_text;

					int y_pos=((KeyboardEntryBaseObject->absolute_Y-KeyboardEntryBaseObject->Above-GRID)/GRID)*GRID;
					int x_pos=absX-DefaultFontSize/25;
					if (at_beginning) x_pos=KeyboardEntryBaseObject->absolute_X;
					if (y_pos<10)
					{
						m_IsKeyboardEntry=tmp_entry;
						InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
						m_KeyboardCursorPos=0;
						return 1;
					}

					AddDocumentObject(1,x_pos,y_pos);
					TheDocument[NumDocumentElements-1].Object=(CObject*)new CExpression(NULL,NULL,DefaultFontSize);
					((CExpression*)(TheDocument[NumDocumentElements-1].Object))->m_StartAsText=make_text;
					if (make_text) ((CExpression*)(TheDocument[NumDocumentElements-1].Object))->m_Alignment=1;
					KeyboardEntryBaseObject=TheDocument+NumDocumentElements-1;
					KeyboardRefocus((CExpression*)TheDocument[NumDocumentElements-1].Object,0);
					if (IsHighQualityRendering) pMainView->RepaintTheView();
					return 2;
				}
			}

			return 1;
		}

		if (ch==2) //down cursor key
		{
			//we will move the cursor down, either inside the same euquation object
			//or we will step otside (new empty object will be created) or step into 
			//another object
			m_ModeDefinedAt=0;

			//first check if we are at the very beginning of an object (not to change x position when stepping outside)
			int at_beginning=0;
			if (((m_IsKeyboardEntry==1) || ((m_pElementList+m_IsKeyboardEntry-2)->Type==12)) &&
				(m_KeyboardCursorPos==0) &&
				(this->m_pPaternalExpression==NULL)) at_beginning=1;

			CExpression *parent=this;
			while (parent->m_pPaternalExpression) parent=parent->m_pPaternalExpression;

			// first find X and Y position of the cursor 
			int X,Y;
			parent->GetKeyboardCursorPos(&X,&Y);

			RemoveEmptyVariable(DC,theElement,1);
			if ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==7) && (this->m_pPaternalElement->Expression1==(CObject*)this))
			{
				//special handling for sigma/product/integral with limits defined - force limit editing
				int a=1,b=0;
				if (this->m_pPaternalElement->Data1[0]=='/') // integration limit bar (the function is on the left side)
				{
					a=this->m_NumElements;b=(int)strlen((this->m_pElementList+a-1)->pElementObject->Data1);
				}
				if ((m_IsKeyboardEntry==a) && (m_KeyboardCursorPos==b) && (this->m_pPaternalElement->Expression3))
				{
					KeyboardRefocus((CExpression*)this->m_pPaternalElement->Expression3,((CExpression*)(this->m_pPaternalElement->Expression3))->m_NumElements);
					return 1;
				}
			}			
			m_IsKeyboardEntry=0;

			//now check if we can move cursor inside the same equation
			if (parent->KeyboardStartAt(X,Y+1+m_MarginY/8,1,1)==0)
			if (KeyboardEntryBaseObject)
			{
				//we found no new keyboard position in the same equation
				//try other equations (just below the current cursor position)

				int candidate=-1;
				int candidate_y=0x7FFFFFFF;
				int absX=X*100/ViewZoom+KeyboardEntryBaseObject->absolute_X;
				int dist=2*GRID;
				if ((m_NumElements==0) || (m_pElementList->Type==0)) dist=3*GRID/2;

				tDocumentStruct *ds=TheDocument;
				for (int i=0;i<NumDocumentElements;i++,ds++)
					if ((ds->Type==1) && (ds->Object) && 
						(ds->absolute_X+ds->Length>absX) &&
						(ds->absolute_X<absX) &&
						(ds->absolute_Y>KeyboardEntryBaseObject->absolute_Y) &&
						(ds->absolute_Y<candidate_y) &&
						(ds->absolute_Y-ds->Above-dist<KeyboardEntryBaseObject->absolute_Y+KeyboardEntryBaseObject->Below))
					{
						candidate_y=ds->absolute_Y;
						candidate=i;
					}
				if (candidate>=0)
				{
					//found a new equation - try to set the cursor to it
					CExpression *c;
					c=(CExpression*)TheDocument[candidate].Object;
					if (c->KeyboardStartAt(X-(TheDocument[candidate].absolute_X-KeyboardEntryBaseObject->absolute_X)*ViewZoom/100,
						(-TheDocument[candidate].Above)*ViewZoom/100,1,2))
					{
						//if (this->m_IsText) AdjustMatrix();

						//done - change keyboard focus and return
						short l,a,b;
						parent->CalculateSize(DC,ViewZoom,&l,&a,&b);

						m_IsKeyboardEntry=0;
						KeyboardEntryBaseObject=TheDocument+candidate;
						return 2; //this forces repaint
					}
				}

				//we are going to create new object
				{
					int make_text=0;
					if ((this->m_NumElements==1) && (this->m_pElementList->Type==0))
					{
						make_text=IsText; //if we are 'moving' and empty box, then we will inherit its math/text type
					}
						else
					{
						if (prevEmptyBoxType!=-1) make_text=prevEmptyBoxType;
					}
					prevEmptyBoxType=make_text;
					

					int y_pos=((KeyboardEntryBaseObject->absolute_Y+KeyboardEntryBaseObject->Below+3*GRID/2)/GRID)*GRID;
					int x_pos=absX-DefaultFontSize/25;
					if (at_beginning) x_pos=KeyboardEntryBaseObject->absolute_X;

					AddDocumentObject(1,x_pos,y_pos);
					TheDocument[NumDocumentElements-1].Object=(CObject*)new CExpression(NULL,NULL,DefaultFontSize);
					((CExpression*)(TheDocument[NumDocumentElements-1].Object))->m_StartAsText=make_text;
					if (make_text) ((CExpression*)(TheDocument[NumDocumentElements-1].Object))->m_Alignment=1;
					KeyboardEntryBaseObject=TheDocument+NumDocumentElements-1;
					KeyboardRefocus((CExpression*)TheDocument[NumDocumentElements-1].Object,0);
					if (IsHighQualityRendering) pMainView->RepaintTheView();
					return 2;
				}
			}

			return 1;
		}



		//determining wether double-quotes should be handled as exponent-insert (always in math) or as a quotes (in text, sometimes)
		int use_quotes_as_exponent=0;
		if (InhibitAllKeyHandling==0)
		if (ch=='\"')
		{
			if (IsText==0) use_quotes_as_exponent=1;
			else if (theElement->Type==1)
			{
				if ((m_KeyboardCursorPos>0) && (m_KeyboardCursorPos<2))  //only single-character variables 
				if (theElement->pElementObject->Data1[0]==lastkeystrokes[1])
				{
					use_quotes_as_exponent=1;
					

					int num_opens=0; //check the difference between opened and closed doble-quote signs
					for (int ii=m_IsKeyboardEntry-1;ii>=0;ii--)
					{
						tElementStruct *ts=m_pElementList+ii;
						if ((ts->Type==11) || (ts->Type==12)) break;
						if ((ts->Type==1) && (ts->pElementObject->Data1[0]))
						{
							for (int j=0;j<(int)strlen(ts->pElementObject->Data1);j++)
								if (ts->pElementObject->Data1[j]=='\"') num_opens++;
						}
					}
					if (num_opens&0x01) use_quotes_as_exponent=0;
				}
			}
		}

		if (InhibitAllKeyHandling==0)
		if ((ch=='^') || (use_quotes_as_exponent)) //kappa key (converting to power)
		{
			//the powering is only possible if 
			// - there are suitable symbols (non-operator) just before cursor or 
			// - there is a single operator and then the suitable symbol
			// - we are at the very beginning of the function argument (or there is only one single operator before)
			if ((m_KeyboardCursorPos) || 
				((m_IsKeyboardEntry>1) && ((theElement-1)->Type!=2) && ((theElement-1)->pElementObject)) ||
				((m_IsKeyboardEntry>2) && ((theElement-1)->Type==2) && ((theElement-2)->Type!=2) && ((theElement-2)->pElementObject)) ||
				((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==6) && (this->m_pPaternalElement->Expression1==(CObject*)this) && ((m_IsKeyboardEntry==1) || ((m_IsKeyboardEntry==2) && ((theElement-1)->Type==2)))) )
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("exponent entry",20310);
			else 
				return 1;

			theElement=KeyboardSplitVariable();
			if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;
			if (IsEditedVariableEmpty)
			{
				DeleteElement(m_IsKeyboardEntry-1);
				m_IsKeyboardEntry--;
			}

			CExpression *Baseline=this;
			int Basepos=m_IsKeyboardEntry-1;

			if ((m_IsKeyboardEntry==0) || (m_IsKeyboardEntry==1) && (m_pElementList->Type==2))
			{
				//we are in function argument - powering the function (move pointers outside the function)
				Basepos=this->m_pPaternalElement->GetPaternalPosition();
				Baseline=this->m_pPaternalExpression;

				//check if we are already inside an exponential element (if so, also move pointers outside it)
				if ((Baseline->m_NumElements==1) && (Baseline->m_pPaternalElement) && (Baseline->m_pPaternalElement->m_Type==3))
				{
					Basepos=Baseline->m_pPaternalElement->GetPaternalPosition();
					Baseline=Baseline->m_pPaternalExpression;
				}
				if ((m_IsKeyboardEntry==1) && (m_pElementList->Type==2))
				{
					Basepos++;
					Baseline->InsertElement(m_pElementList,Basepos);
					this->DeleteElement(0);
				}
			}

			if ((IsALTDown) && ((Baseline->m_pElementList+Basepos)->pElementObject) && ((Baseline->m_pElementList+Basepos)->Type==3))
			{
				//we are only adding to the existing exponent
				CExpression *exp=(CExpression*)((Baseline->m_pElementList+Basepos)->pElementObject->Expression2);
				KeyboardRefocus(exp,exp->m_NumElements);
				return 1;
			}

			int move_operator=0;
			if ((Baseline->m_pElementList+Basepos)->Type==2) {Basepos--;move_operator=1;} //the operator will be moved into the exponent

			Baseline->InsertEmptyElement(Basepos,3,0,fcolor); //insert power element
			tElementStruct *theElement2=Baseline->m_pElementList+Basepos; //power element

			theElement=Baseline->m_pElementList+Basepos+1; //non-operator element
			if (theElement2->pElementObject->Expression1)
			{
				if (theElement->pElementObject) theElement->pElementObject->m_Text=0;
				((CExpression*)(theElement2->pElementObject->Expression1))->InsertElement(theElement,0);
				if (move_operator)
					((CExpression*)(theElement2->pElementObject->Expression2))->InsertElement(theElement+1,0); //copy the operator into exponent

				KeyboardRefocus((CExpression*)theElement2->pElementObject->Expression2,move_operator);
				Baseline->DeleteElement(Basepos+1);
				if (move_operator) Baseline->DeleteElement(Basepos+1); //delete the operator

				return 1;
			}

			//we do nothing
			return 1;
		}


		if (InhibitAllKeyHandling==0)
		if (ch=='_') //underline key (editing index of an variable, function or parenthese)
		{
			if (((m_IsKeyboardEntry==1) || ((m_IsKeyboardEntry==2) && (this->m_pElementList->Type==2))) && 
				(m_KeyboardCursorPos==0) &&
				(this->m_pPaternalElement) && (this->m_pPaternalElement->Expression1==(CObject*)this) &&
				((this->m_pPaternalElement->m_Type==6) || (this->m_pPaternalElement->m_Type==7)) )
			{

				// the underscore was hit while in function argument 
				// (either as the first character, or second character just after an operator)
				if (m_IsKeyboardEntry==2)
					((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("index entry",20311);

				
				if (IsEditedVariableEmpty) DeleteElement(m_IsKeyboardEntry-1);

				CElement *elm=this->m_pPaternalElement;
				if (elm->Expression2==NULL)
				{
					elm->Expression2=(CObject*)new CExpression(elm,(CExpression*)elm->m_pPaternalExpression,elm->FontSizeForType(2));

					//((CExpression*)(elm->Expression2))->m_FontSizeHQ=elm->FontSizeForTypeHQ(2);
				}
				if ((elm->Expression3==NULL) && (this->m_pPaternalElement->m_Type==7))
				{
					elm->Expression3=(CObject*)new CExpression(elm,(CExpression*)elm->m_pPaternalExpression,elm->FontSizeForType(3));
					//((CExpression*)(elm->Expression3))->m_FontSizeHQ=elm->FontSizeForTypeHQ(3);
				}					
				
				CExpression *ee=(CExpression*)((this->m_pPaternalElement->m_Type==6)?elm->Expression2:elm->Expression3);

				int d=ee->m_NumElements;
				if (ee->m_pElementList->Type==0) d=0;
				if (m_IsKeyboardEntry==2) {ee->InsertElement(this->m_pElementList,d);d++;DeleteElement(0);}
				KeyboardRefocus(ee,d);
				return 1;
			}

			if ((m_KeyboardCursorPos) || 
				((m_IsKeyboardEntry>1) && 
				(((m_pElementList+m_IsKeyboardEntry-2)->Type==1) ||
				(((m_pElementList+m_IsKeyboardEntry-2)->Type==3) && (((CExpression*)(m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Expression1)->m_NumElements==1) && ((((CExpression*)(m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Expression1)->m_pElementList->Type==1) ||(((CExpression*)(m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Expression1)->m_pElementList->Type==6))) ||
				((m_pElementList+m_IsKeyboardEntry-2)->Type==5) ||
				(((m_pElementList+m_IsKeyboardEntry-2)->Type==2) && (m_IsKeyboardEntry>2) && (((m_pElementList+m_IsKeyboardEntry-3)->Type==1) || ((m_pElementList+m_IsKeyboardEntry-3)->Type==6) || ((m_pElementList+m_IsKeyboardEntry-3)->Type==5))) ||
				((m_pElementList+m_IsKeyboardEntry-2)->Type==6)) ))
				((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("index entry",20311);
			else if ((m_NumElements==1) &&
				(m_KeyboardCursorPos==0) && 
				(m_pElementList->pElementObject->Data1[0]==0) &&
				(m_pPaternalElement) && 
				(((CElement*)m_pPaternalElement)->Expression1==(CObject*)this) &&
				((((CElement*)m_pPaternalElement)->m_Type==1) /*|| (((CElement*)m_pPaternalElement)->m_Type==6)*/))
			{
				//the underline is hit at the beginning of index exponent for variable
				//add the underline character to the variable
				CExpression *exp=(CExpression*)m_pPaternalExpression;
				tElementStruct *ts=exp->GetElementStruct(this->m_pPaternalElement);
				if ((ts) && ((ts->Type==1) || (ts->Type==6)))
				{
					int j=(int)(ts-exp->m_pElementList);
					int len=(int)strlen(ts->pElementObject->Data1);
					if (len<22)
					{
						strcat(ts->pElementObject->Data1,"_");
						if (ts->pElementObject->Expression1)
						{
							KeyboardEntryObject=(CObject*)exp;
							exp->m_IsKeyboardEntry=j+1;
							exp->m_KeyboardCursorPos=len+1;
							m_IsKeyboardEntry=0;
							m_KeyboardCursorPos=0;
							delete (CExpression*)ts->pElementObject->Expression1;
							ts->pElementObject->Expression1=0;

							return 2;
						}
					}
				}
			}
			else
				return 1;

			theElement=KeyboardSplitVariable();
			if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;
			if (IsEditedVariableEmpty)
			{
				DeleteElement(m_IsKeyboardEntry-1);
				m_IsKeyboardEntry--;
			}
			if (m_IsKeyboardEntry>0)
			{
				int operator_flag=0;
				theElement=m_pElementList+m_IsKeyboardEntry-1;
				if (theElement->Type==2) {theElement--;operator_flag=1;}

				if (theElement->pElementObject->IsDifferential(1))
				{
					theElement=((CExpression*)theElement->pElementObject->Expression1)->m_pElementList;
				}
				else if (theElement->Type==3) 
				{
					theElement=((CExpression*)theElement->pElementObject->Expression1)->m_pElementList;
					if (theElement->pElementObject->IsDifferential(1))
						theElement=((CExpression*)theElement->pElementObject->Expression1)->m_pElementList;
				}

				short typ=theElement->Type;
				if ((typ==1) || (typ==6) || (typ==5)) //only the variable and function and parentheses can have index
				{
					CExpression *index;
					int expr;
					if (typ==1)
						{expr=1;index=(CExpression*)theElement->pElementObject->Expression1;}
					else
						{expr=2;index=(CExpression*)theElement->pElementObject->Expression2;}

					if (!index)
					{
						//it has no index expression, we will create it now
						index=new CExpression(theElement->pElementObject,this,theElement->pElementObject->FontSizeForType(expr));
						//index->m_FontSizeHQ=theElement->pElementObject->FontSizeForTypeHQ(expr);
						if (typ==1)
							theElement->pElementObject->Expression1=(CObject*)index;
						else
							theElement->pElementObject->Expression2=(CObject*)index;

						index->m_pPaternalElement=theElement->pElementObject;
						index->m_pPaternalExpression=(CExpression*)theElement->pElementObject->m_pPaternalExpression;
					}

					if (operator_flag) 
					{
						index->InsertElement(m_pElementList+m_IsKeyboardEntry-1,index->m_NumElements);
						DeleteElement(m_IsKeyboardEntry-1);
					}
					KeyboardRefocus(index,index->m_NumElements);
					//if ((index->m_NumElements==1) && (index->m_pElementList->Type==1) && (index->m_IsKeyboardEntry==1) && (index->m_KeyboardCursorPos==0))
					//{
					//	index->m_pElementList->pElementObject->m_Text=IsText;
					//}
					return 1;
				}
			}
			
			
			//do nothing
			return 1;
		}
	}


	if (nChar==9) //the TAB key
	{
		if (!IsSHIFTDown)
		{
			//just ad a spacer character (the tab)
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("spacer",20312);
			theElement=KeyboardSplitVariable();
			if (m_KeyboardCursorPos==0) DeleteElement(--m_IsKeyboardEntry);
			m_IsKeyboardEntry+=this->InsertTabSpacer(m_IsKeyboardEntry,0);

			//InsertEmptyElement(m_IsKeyboardEntry++,2,9,fcolor);
			//(m_pElementList+m_IsKeyboardEntry-1)->IsSelected=1; //we are selecting it just to display shortly the character
			m_IsKeyboardEntry++;
			InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
			m_KeyboardCursorPos=0;
			return 1;
		}

		//m_IsText=0;

		//add new column to the matrix by inserting the column spacer
		((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("column spacer",20300);
		theElement=KeyboardSplitVariable();
		if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;

		if (IsEditedVariableEmpty)
			if (RemoveEmptyVariable(DC,theElement)) m_IsKeyboardEntry--;

		//check if the cursor is at the first position in the cell
		char is_first=0;
		if ((m_IsKeyboardEntry==0) || ((m_pElementList+m_IsKeyboardEntry-1)->Type==11) || ((m_pElementList+m_IsKeyboardEntry-1)->Type==12))
			is_first=1;

		//determine row and cell where we are
		int crow=0,ccolumn=0;
		int ii;
		for (ii=0;ii<m_IsKeyboardEntry;ii++)
		{
			if ((m_pElementList+ii)->Type==11) ccolumn++;
			if ((m_pElementList+ii)->Type==12) {ccolumn=0;crow++;}
		}
		if (!is_first) ccolumn++;

		InsertMatrixColumn(ccolumn);

		AdjustMatrix();
		m_IsKeyboardEntry=FindMatrixElement(crow,ccolumn,1)+1;
		InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
		m_KeyboardCursorPos=0;
		return 1;
	
	}

	//handles the Enter key for adding new row into matrix or into text box
	if ((nChar==0x0D) && ((IsSHIFTDown)))
	{
		//if ((IsALTDown) && (m_MaxNumColumns==1)) {if (m_IsText==0) {m_Alignment=1;m_IsText=1;}}

		//add new line by inserting the row spacer
		((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("row spacer",20301);
		
		theElement=KeyboardSplitVariable();
		if (m_KeyboardCursorPos==0) IsEditedVariableEmpty=1;
		if (IsEditedVariableEmpty)
			if (RemoveEmptyVariable(DC,theElement)) m_IsKeyboardEntry--;

		//check if the cursor is at the first position in the cell
		char is_first=0;
		if ((m_IsKeyboardEntry==0) || ((m_pElementList+m_IsKeyboardEntry-1)->Type==11) || ((m_pElementList+m_IsKeyboardEntry-1)->Type==12))
			is_first=1;

		//determine row and cell where we are
		int crow=0,ccolumn=0;
		int ii;
		for (ii=0;ii<m_IsKeyboardEntry;ii++)
		{
			if ((m_pElementList+ii)->Type==11) ccolumn++;
			if ((m_pElementList+ii)->Type==12) {ccolumn=0;crow++;}
		}
		if (!is_first) crow++;

		
		char append=0;
		if (crow>=this->m_MaxNumRows) append=1;
		InsertMatrixRow(crow);
		AdjustMatrix();

		if (!is_first)
		{
			int i=m_IsKeyboardEntry;
			int j=FindMatrixElement(crow,ccolumn,1);
			if (j<0) j=0;
			while (((m_pElementList+i)->Type!=12) && (i<m_NumElements))
			{
				tElementStruct *ts=m_pElementList+i;
				if ((ts->Type==12) || (ts->Type==11)) break;
				InsertElement(ts,j);
				DeleteElement(i);
			}
		}

		m_IsKeyboardEntry=FindMatrixElement(crow,(append)?0:ccolumn,1)+1;

		InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
		(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=IsText;
		this->m_ModeDefinedAt=m_IsKeyboardEntry+(IsText<<14);
		m_KeyboardCursorPos=0;
		return 2;
	}


	char veryfirstch=theElement->pElementObject->Data1[0];


	//this part of code handles keyboard depending on what variable mode is selected
	//in 'general variable mode' it allows mult-letter variables, in 'simple variable mode'
	//it allows variables with indexes, in 'very simple variable mode' only single-letter 
	//variables.
	if (!IsText)
	if ((veryfirstch) && (veryfirstch!='\\') && (veryfirstch!='\''))
	if (nChar!='\'')
	if ((this->m_pPaternalElement==NULL) || 
		((this->m_pPaternalElement->m_Type!=1) && 
		((this->m_pPaternalElement->m_Type!=6) || (this->m_pPaternalElement->Expression2!=(CObject*)this)) &&
		((this->m_pPaternalElement->m_Type!=5) || (this->m_pPaternalElement->Expression2!=(CObject*)this))))
	{
		//this is an expression (non-index of variable)
		int previousnumber=0;
		int previouschar=0;
		int thisnumber=0;
		int thischar=0;
		char prevch=0;
		if (m_KeyboardCursorPos>0) 
			prevch=theElement->pElementObject->Data1[m_KeyboardCursorPos-1];
		else
		{
			//if we are entering the very first character
			char fc=theElement->pElementObject->Data1[0];
			if (((fc>='0') && (fc<='9')) || fc=='.') {previousnumber=1;prevch=fc;}
		}
		if ((prevch>='0') && (prevch<='9')) previousnumber=1;
		else if ((prevch=='.') && (m_KeyboardCursorPos>1)) previousnumber=1;
		else if ((prevch==',') && (UseCommaAsDecimal)) previousnumber=1;
		else if ((prevch>='@') && (prevch<='Z')) previouschar=1;
		else if ((prevch>='a') && (prevch<='z')) previouschar=1;
		else if (prevch&0x80) previouschar=1;
		else if ((prevch<0) || (prevch=='\'') || (prevch=='*')) previouschar=1;

		if ((nChar>='0') && (nChar<='9')) thisnumber=1;
		else if (nChar=='.') thisnumber=1;
		else if ((nChar==',') && (UseCommaAsDecimal)) thisnumber=1;
		else if ((nChar>='@') && (nChar<='Z')) thischar=1;
		else if ((nChar>='a') && (nChar<='z')) thischar=1;
		else if (nChar&0x80) thischar=1;
		else if (prevch<0) thischar=1;

		int varmode=IsSimpleVariableMode;
		if (theElement->Type==6) varmode=0; //entering function names
		if (theElement->pElementObject->IsMeasurementUnit()) varmode=0;
		if (theElement->pElementObject->Data1[m_KeyboardCursorPos]!=0) varmode=0;

		if ((m_KeyboardCursorPos==1) && (prevch=='D') && ((theElement->pElementObject->Data2[0]&0xE0)==0x60)) {thischar=0;thisnumber=1;}

		//the folowing line is special handling for drawing box command line - forces general variable mode
		if ((KeyboardEntryBaseObject) && (KeyboardEntryBaseObject->Type==2) &&
			(((CDrawing*)(KeyboardEntryBaseObject->Object))->IsSpecialDrawing==50)) varmode=0;
		
		if (varmode)
		{
			//very simple variable mode
			if (((previousnumber) && (thischar)) || ((previouschar) && (!thisnumber)) || (prevch==0))
			{
				//adds spaces between varibles and/or numbers
				char pshft=IsSHIFTDown;IsSHIFTDown=0;
				char palt=IsALTDown;IsALTDown=0;
				KeyboardKeyHit(DC,zoom,' ',nRptCnt,nFlags,fcolor,0);
				IsSHIFTDown=pshft;
				IsALTDown=palt;
				return ((CExpression*)KeyboardEntryObject)->KeyboardKeyHit(DC,zoom,nChar,nRptCnt,nFlags,fcolor,0); //napravljeno da se omoguci umetanje toèke u 'char * broj' (12.05.2011)
			}
		}
		else 
		{
			//general variable mode
			if ((previousnumber) && (thischar)) 
			{
				//handles adding a space between number and variable
				char pshft=IsSHIFTDown;IsSHIFTDown=0;
				char palt=IsALTDown;IsALTDown=0;
				KeyboardKeyHit(DC,zoom,' ',nRptCnt,nFlags,fcolor,0);
				IsSHIFTDown=pshft;
				IsALTDown=palt;
				theElement=m_pElementList+m_IsKeyboardEntry-1;
			}
		}
	}


	//finally, make space and add character to the variable
	{
		int i;
		unsigned char ch=nChar&0xFF;

		if (InhibitAllKeyHandling==0)
		{
			if (ch=='@') {ch=0xA5;nFlags=0x60;} //the '@' key will be translated to 'infinite' sign
			if (ch=='\'') nFlags=0; //the ' character is always writen with first font

			if ((ch=='%') && (m_KeyboardCursorPos) && (theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=='%'))
			{
				//changes percentage into permille sign (when percentage typed twice) - to be checked
				theElement->pElementObject->Data2[m_KeyboardCursorPos-1]=(char)0xE3;
				return 1;
			}
		}

		if (m_KeyboardCursorPos==23)
		{
			InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
			m_KeyboardCursorPos=0;
			theElement=m_pElementList+m_IsKeyboardEntry-1;
			if (IsText)
			{
				theElement->pElementObject->m_Text=2;
			}
		}

		//putting the characters into index if the space bar is held down
		/*if ((ch!=' ') && (!IsText) && (IsSimpleVariableMode!=1) && (GetKeyState(VK_SPACE)&0xFFFE))
		if ((m_IsKeyboardEntry>1) || 
			(m_IsKeyboardEntry==1) && (this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==6) ||
			(m_KeyboardCursorPos>0))
		{
			int nodel=0;
			tElementStruct *prevelm=NULL;
			if ((m_IsKeyboardEntry==1) && (m_KeyboardCursorPos==0))
			{
				for (int ii=0;ii<this->m_pPaternalExpression->m_NumElements;ii++)
					if ((this->m_pPaternalExpression->m_pElementList+ii)->pElementObject==this->m_pPaternalElement)
					{
						prevelm=this->m_pPaternalExpression->m_pElementList+ii;
						break;
					}
			}
			else if (m_KeyboardCursorPos>0)
			{
				prevelm=m_pElementList+m_IsKeyboardEntry-1;
				nodel=1;
			}
			else
				prevelm=m_pElementList+m_IsKeyboardEntry-2;

			if (prevelm)
			if ((prevelm->Type==1) || (prevelm->Type==6) || (prevelm->Type==5))
			{
				CExpression **exp=(CExpression**)&(prevelm->pElementObject->Expression1);
				if (prevelm->Type!=1) exp=(CExpression**)&(prevelm->pElementObject->Expression2);
				if (*exp==NULL)
				{
					*exp=new CExpression(prevelm->pElementObject,this,prevelm->pElementObject->FontSizeForType((prevelm->Type==1)?1:2));
					(*exp)->m_FontSizeHQ=prevelm->pElementObject->FontSizeForTypeHQ((prevelm->Type==1)?1:2);
				}
				CExpression *indexexp=*exp;
				if (indexexp->m_pElementList->Type==0) indexexp->InsertEmptyElement(0,1,0,fcolor);
				CElement *lastone=(indexexp->m_pElementList+indexexp->m_NumElements-1)->pElementObject;
				if ((lastone) && (lastone->m_Type==1))
				{
					int len=(int)strlen(lastone->Data1);
					if (len<23)
					{
					lastone->Data1[len]=ch;
					lastone->Data2[len]=nFlags;

					if ((prevelm->Type==1) && (!nodel))
					{
						//special handling for variables - we need this because otherwise the dot '.'will not convert the variable into function
						DeleteElement(m_IsKeyboardEntry-1);
						m_IsKeyboardEntry--;
						m_KeyboardCursorPos=(int)(strlen(prevelm->pElementObject->Data1));
					}
					return 1;
					}
				}
			}
		}*/

		if ((m_KeyboardCursorPos==0) && (theElement->pElementObject->Data1[0]==0))
		{
			((CMainFrame*)(theApp.m_pMainWnd))->UndoSave("variable entry",20313);
		}

		if (theElement->Type==1)
		{
			char pch=theElement->pElementObject->Data1[0];
			
			if ((ch>='0') &&(ch<='9'))
			if ((m_KeyboardCursorPos==1) && (theElement->pElementObject->Data1[1]==0) && (theElement->pElementObject->m_Text==2) && 
				((theElement->pElementObject->Data1[0]=='.') || ((theElement->pElementObject->Data1[0]==',') && (UseCommaAsDecimal))) &&
				(m_IsKeyboardEntry>1) && ((theElement-1)->Type==1) && ((theElement-1)->pElementObject->m_Text) && ((theElement-1)->pElementObject->Data1[0]<='9') && ((theElement-1)->pElementObject->Data1[0]>='0'))
			{
				//typing decimal numbers in text mode - the decimal separator does not separate words - we are splicing
				{
					int ln=(int)strlen((theElement-1)->pElementObject->Data1);
					if (ln<22)
					{
						(theElement-1)->pElementObject->Data1[ln]=theElement->pElementObject->Data1[0];
						(theElement-1)->pElementObject->Data1[ln+1]=0;
						if (((ch>='0') &&(ch<='9')) || (ch=='.'))
						{
							theElement--;
							m_KeyboardCursorPos=ln+1;
							DeleteElement(m_IsKeyboardEntry-1);
							m_IsKeyboardEntry--;
						}
						/*else
						{
							theElement->pElementObject->Data1[0]=0;
							if (theElement->pElementObject->m_Text) theElement->pElementObject->m_Text=1;
							m_KeyboardCursorPos=0;
						}*/
					}
				}
			}
			if ((IsText) && (m_KeyboardCursorPos) && (theElement->pElementObject->Data1[m_KeyboardCursorPos-1]!='.') && (theElement->pElementObject->Data1[m_KeyboardCursorPos]==0) &&
				((ch==',') || (ch=='.') || (ch==';') || (ch==':') || (ch=='!') || (ch=='?') || (ch==')') || (ch=='}') || (ch==']') || (ch=='\"')))
			{
				InsertEmptyElement(m_IsKeyboardEntry,1,0,fcolor);
				m_IsKeyboardEntry++;
				m_KeyboardCursorPos=0;
				theElement=m_pElementList+m_IsKeyboardEntry-1; //babaluj2
				theElement->pElementObject->m_Text=2;
			}
			if ((IsText) && (((m_KeyboardCursorPos==0) && (theElement->pElementObject->Data1[0])) || (m_KeyboardCursorPos==1)))
			{
				char pch=theElement->pElementObject->Data1[0];
				if (m_KeyboardCursorPos==0) 
				{
					pch=ch;
					if ((pch=='(') || (pch=='{') || (pch=='[') || (pch=='\"'))
					{
						InsertEmptyElement(m_IsKeyboardEntry-1,1,pch,fcolor);
						(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data2[0]=nFlags&0xFF;
						(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_VMods=(nFlags>>16)&0xFF;
						(m_pElementList+m_IsKeyboardEntry-1)->pElementObject->m_Text=4;
						m_IsKeyboardEntry++;
						m_KeyboardCursorPos=0;
						theElement=m_pElementList+m_IsKeyboardEntry-1; //babaluj2
						return 1;

					}
				}
				else
				{
					if ((pch=='(') || (pch=='{') || (pch=='[') || (pch=='\"'))
					{
						theElement->pElementObject->m_Text=4;
						m_IsKeyboardEntry++;
						InsertEmptyElement(m_IsKeyboardEntry-1,1,0,fcolor);
						m_KeyboardCursorPos=0;
						theElement=m_pElementList+m_IsKeyboardEntry-1; //babaluj2
					}
				}
			}

			if ((ch>='A') && (ch<='Z') || (ch>='a'))
			if ((theElement->pElementObject->Data1[m_KeyboardCursorPos]==0) && 
				(m_KeyboardCursorPos==1) && 
				(IsDoubleStrokeConversionUsed) &&
				(((theElement->pElementObject->Data2[0]&0xE0)==0x60) || ((theElement->pElementObject->Data2[0]==0x21))) && 
				(lastkeystrokes[1]==lastkeystrokes[2]))
			{
				if (((theElement->pElementObject->Data1[0]>='a') && (theElement->pElementObject->Data1[0]<='z') && (ch<='Z')) ||
					((theElement->pElementObject->Data1[0]=='m') && (((theElement->pElementObject->Data2[0])&0xE0)==0x60) && ((ch=='g') || (ch=='m') || (ch=='s'))) ||
					((theElement->pElementObject->Data1[0]=='D') && (((theElement->pElementObject->Data2[0])&0xE0)==0x60)))
				{
					//in some cases we don't want to revert from greek back to double latting even if the typing continues
					// - to write uP or uC (microporcessor, microcontroller) where lowercase greek is in front of uppercase lating
					// - to wrtie um, us or ug (micrometter microsecond microgram)
				}
				else
				{
					//if double letter was turned into Greek symbol (or special symbol letter), but the typing continues then we revert back
					if ((IsDoubleStrokeConversionUsed==2) && (theElement->pElementObject->Data1[0]=='m')) theElement->pElementObject->Data1[0]='u';
					theElement->pElementObject->Data2[0]=nFlags&0xFF;
					theElement->pElementObject->m_VMods=(nFlags>>16)&0xFF;
					theElement->pElementObject->Data2[1]=(nFlags&0xFF);
					theElement->pElementObject->m_VMods=(nFlags>>16)&0xFF;
					theElement->pElementObject->Data1[1]=theElement->pElementObject->Data1[0];
					m_KeyboardCursorPos++;
				}
			}
			IsDoubleStrokeConversionUsed=0;

			if ((theElement->pElementObject->IsMeasurementUnit()) && (((ch>='0') && (ch<='9')) || (ch=='.')))
			{
				//if a number is to be entered behind a measurement unit - separate it
				this->InsertEmptyElement(m_IsKeyboardEntry,1,0,fcolor);
				m_IsKeyboardEntry++;
				m_KeyboardCursorPos=0;
				theElement=this->m_pElementList+m_IsKeyboardEntry-1;
			}
			
			if ((m_KeyboardCursorPos>0) && (IsText==0) && (theElement->pElementObject->Data1[0]>='0') && (theElement->pElementObject->Data1[0]<='9') && (ch=='\''))
			{
				//typing the apostrophe after a number -> arc seconds and arc minutes
				if (theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=='.')
				{
					//if apostrophe is typed after dot - we will remove the dot (10.')
					theElement->pElementObject->Data1[m_KeyboardCursorPos-1]=0;
				}
		
				//convert the apostrophe into measurement unit 10'
				this->InsertEmptyElement(m_IsKeyboardEntry,1,'.',fcolor); //we use trick - as if the dot is typen erlier
				m_IsKeyboardEntry++;
				m_KeyboardCursorPos=1;
				theElement=this->m_pElementList+m_IsKeyboardEntry-1;
			}

			if ((IsText==0) &&
				((ch>='A')||(ch=='\'')) && (m_KeyboardCursorPos==1) && 
				(theElement->pElementObject) && (theElement->pElementObject->m_Text<2) &&
				(theElement->pElementObject->Data1[0]=='.') && 
				(theElement->pElementObject->Data1[1]==0))
			{
				//if the dot (period) was typen frist, then convert to measurement unit
				nFlags=(0x10<<16);
				m_KeyboardCursorPos=0;
				theElement->pElementObject->Data1[0]=0;
				theElement->pElementObject->m_VMods=0x10;
			}
			memmove(theElement->pElementObject->Data1+m_KeyboardCursorPos+1,theElement->pElementObject->Data1+m_KeyboardCursorPos,23-m_KeyboardCursorPos);
			memmove(theElement->pElementObject->Data2+m_KeyboardCursorPos+1,theElement->pElementObject->Data2+m_KeyboardCursorPos,23-m_KeyboardCursorPos);
			


			theElement->pElementObject->Data1[23]=0;
			theElement->pElementObject->Data1[m_KeyboardCursorPos]=ch;
			if (((theElement->pElementObject->m_VMods)==0x10) && (m_KeyboardCursorPos>0))
			{
				//if the variable is a measurement unit, then change everything to measurement unit font
				nFlags=0x00;
			}
			


			theElement->pElementObject->Data2[m_KeyboardCursorPos]=nFlags&0xFF; 
			if ((nFlags&0xFFFF00000) || (m_KeyboardCursorPos==0)) theElement->pElementObject->m_VMods=(nFlags>>16)&0xFF; 
			m_KeyboardCursorPos++;
			if ((m_IsKeyboardEntry>1) && /*(IsText==0) &&*/
				(theElement->pElementObject->Data1[0]!='\\') && 
				((theElement->pElementObject->Data1[0]>'9') || (theElement->pElementObject->Data1[0]=='\'')) &&
				((theElement->pElementObject->Data2[0]&0xF0)!=0x60))
			{
				//we are going set it as a measurement unit if it is typed behind an existing measurement unit
				CElement *el=(CElement*)((m_pElementList+m_IsKeyboardEntry-2)->pElementObject);
				int ellen=(int)strlen(el->Data1);
			
				if (((el->IsMeasurementUnit()) && (IsText==0)) || //if previous element is a measurement unit
					((el->m_Type==1) && (el->Data1[ellen-1]=='.') && (el->Data1[0]>='0') && (el->Data1[0]<='9') && (lastkeystrokes[1]!=' ')) || //or a previous element is a number that finishes with dot
					((el->m_Type==2) && ((el->Data1[0]==(char)0xD7) || (el->Data1[0]=='/')) && (m_IsKeyboardEntry>2) && ((m_pElementList+m_IsKeyboardEntry-3)->pElementObject->IsMeasurementUnit()))) //or if a previous element is * or / and the element before it is also a measurement unit
				{
					if (el->Data1[ellen-1]=='.') el->Data1[ellen-1]=0;
					for (int kk=0;((kk<(int)strlen(theElement->pElementObject->Data1)) && (kk<24));kk++)
					{
						/*if ((theElement->pElementObject->Data2[kk]&0xE0)==0x60)
							theElement->pElementObject->Data2[kk]=0x70;
						else
							theElement->pElementObject->Data2[kk]=0x10;*/
						theElement->pElementObject->Data2[kk]=0;
						theElement->pElementObject->m_VMods=0x10;
					}
				}
			}
			

			int xlen=(int)strlen(theElement->pElementObject->Data1);
			if ((m_KeyboardCursorPos==xlen) && (theElement->pElementObject->IsMeasurementUnit()))
			{
				//turn 'u' into micro sign when typing measurement units
				if (theElement->pElementObject->Data1[0]=='u')
				{
					int kk=0;
					while (ListOfKnownFunctions[kk].type)
					{
						if ((ListOfKnownFunctions[kk].type==100) && (strcmp(ListOfKnownFunctions[kk].name,theElement->pElementObject->Data1+1)==0))
						{
							theElement->pElementObject->Data2[0]=0x60;
							theElement->pElementObject->m_VMods=0x10;
							theElement->pElementObject->Data1[0]='m';
							break;
						}
						kk++;
					}
				}
				//change 'ohm' into ohm sign
				if ((xlen>=3) && (strcmp(theElement->pElementObject->Data1+xlen-3,"ohm")==0))
				{
					theElement->pElementObject->Data1[xlen-3]='W';
					theElement->pElementObject->Data2[xlen-3]=0x60;
					theElement->pElementObject->m_VMods=0x10;
					theElement->pElementObject->Data1[xlen-2]=0;
					xlen-=2;
					m_KeyboardCursorPos-=2;
				}
				//change 'deg' into the degree sign (also tripple apostrophe)
				if ((xlen==3) && ((strcmp(theElement->pElementObject->Data1,"deg")==0) || (strcmp(theElement->pElementObject->Data1,"\'\'\'")==0)))
				{
					theElement->pElementObject->Data1[0]=(char)0xB0;
					theElement->pElementObject->Data2[0]=0x60;
					theElement->pElementObject->m_VMods=0x10;
					theElement->pElementObject->Data1[1]=0;
					xlen=1;
					m_KeyboardCursorPos=1;
				}
				
				//change 'C into degree Celsius
				if ((xlen==2) && (strcmp(theElement->pElementObject->Data1,"\'C")==0))
				{
					theElement->pElementObject->Data1[0]=(char)0xB0;
					theElement->pElementObject->Data2[0]=0x60;
					theElement->pElementObject->Data1[1]='C';
					theElement->pElementObject->m_VMods=0x10;
					theElement->pElementObject->Data1[2]=0;
					xlen=2;
					m_KeyboardCursorPos=2;
				}

				//change the 'Nm' into newton-metre
				if ((xlen>=2) && (strcmp(theElement->pElementObject->Data1+xlen-2,"Nm")==0))
				{
					theElement->pElementObject->Data1[xlen-1]=0;
					InsertEmptyElement(m_IsKeyboardEntry,1,'m',fcolor);
					m_IsKeyboardEntry++;
					m_KeyboardCursorPos=1;
					theElement=this->m_pElementList+m_IsKeyboardEntry-1;
					theElement->pElementObject->m_VMods=0x10;
					xlen=1;
				}
				//change the 'Ns' into newton-second
				if ((xlen>=2) && (strcmp(theElement->pElementObject->Data1+xlen-2,"Ns")==0))
				{
					theElement->pElementObject->Data1[xlen-1]=0;
					InsertEmptyElement(m_IsKeyboardEntry,1,'s',fcolor);
					m_IsKeyboardEntry++;
					m_KeyboardCursorPos=1;
					theElement=this->m_pElementList+m_IsKeyboardEntry-1;
					theElement->pElementObject->m_VMods=0x10;
					xlen=1;
				}
			}
		}
		else if (((ch>='A') && (ch<'z')) || (ch=='\'') || (ch>=128) || ((ch>='0') && (ch<='9') && (m_KeyboardCursorPos>0)))
		{
			//typing function names (not a variable)
			for (i=23;i>m_KeyboardCursorPos;i--)
			{
				theElement->pElementObject->Data1[i]=0;
			}
			theElement->pElementObject->Data1[23]=0;
			theElement->pElementObject->Data1[m_KeyboardCursorPos]=ch;
			m_KeyboardCursorPos++;
		}
	}


	/*if (m_KeyboardCursorPos>22)
	{
		InsertEmptyElement(m_IsKeyboardEntry++,1,0,fcolor);
		
		m_KeyboardCursorPos=0;
	}*/


	return 1;
}

// only to be called from KeyboardKeyHit function!!
// This function will split the currently edited variable in two parts
// depending on the cursor position, it will return pointer to of two parts;
#pragma optimize("s",on)
tElementStruct* CExpression::KeyboardSplitVariable(void)
{
	if (m_IsKeyboardEntry<1) return NULL;
	if (m_IsKeyboardEntry>m_NumElements) return NULL;

	tElementStruct* theElement=m_pElementList+m_IsKeyboardEntry-1;

	if (theElement->pElementObject)
		if (m_KeyboardCursorPos<(short)strlen(theElement->pElementObject->Data1))
		{
			InsertEmptyElement(m_IsKeyboardEntry-1,1,0,Toolbox->GetFormattingColor());
			theElement=m_pElementList+m_IsKeyboardEntry-1;
			tElementStruct *theElement2=m_pElementList+m_IsKeyboardEntry;
			if (theElement2->pElementObject)
			{
				memcpy(theElement->pElementObject->Data1,theElement2->pElementObject->Data1,24);
				memcpy(theElement->pElementObject->Data2,theElement2->pElementObject->Data2,24);
				theElement->pElementObject->Data1[m_KeyboardCursorPos]=0;
				memmove(theElement2->pElementObject->Data1,theElement2->pElementObject->Data1+m_KeyboardCursorPos,24-m_KeyboardCursorPos);
				memmove(theElement2->pElementObject->Data2,theElement2->pElementObject->Data2+m_KeyboardCursorPos,24-m_KeyboardCursorPos);
			}
		}

	return theElement;
}

//this is used for quick-type functionality (text entry without text entry mode)
//the expression must be prepared (m_Selection)...
CElement *prevQuickTypeElement;
#pragma optimize("s",on)
int CExpression::KeyboardQuickType(CDC* DC, short zoom, UINT nChar, UINT nRepCnt, UINT nFlags,int fcolor, int *x, int *y)
{
	if (ViewOnlyMode) return 0;
	int retval=0;
	((CMainFrame*)(theApp.m_pMainWnd))->UndoDisableSaving();
	CExpression *tmp_clipboard_storage=ClipboardExpression;
	ClipboardExpression=NULL;

	KeyboardStart(DC,ViewZoom); //starts the keyboard entry at the m_Selection position
	KeyboardEntryObject=(CObject*)this;

	KeyboardExponentMode=KeyboardIndexMode=0;
	if (m_IsKeyboardEntry>=2)
	{
		//if the entered chaacter should be append to the just-to-left variable 
		tElementStruct *ts=m_pElementList+m_IsKeyboardEntry-2;
		if ((ts->pElementObject==prevQuickTypeElement) && (ts->Type==1))
		{
			DeleteElement(m_IsKeyboardEntry-1);
			m_IsKeyboardEntry--;
			m_KeyboardCursorPos=(int)strlen(ts->pElementObject->Data1);
		}
	
	}

	//adds the character
	CExpression *newFocus;
	if (KeyboardKeyHit(DC,ViewZoom,nChar,nRepCnt,nFlags,fcolor,2)==0) 
	{
		this->m_Selection=0;
		this->m_IsKeyboardEntry=0;
		goto keyboardquicktype_end;
	}
	newFocus=(CExpression*)KeyboardEntryObject; //the keyboard focus my change;
	if (newFocus==NULL) goto keyboardquicktype_end;
	if (newFocus->m_IsKeyboardEntry<1) goto keyboardquicktype_end;

	if ((KeyboardExponentMode) || (KeyboardIndexMode))
	{
		if (newFocus->KeyboardKeyHit(DC,ViewZoom,0x0D,nRepCnt,nFlags,fcolor,1)==0) goto keyboardquicktype_end;
		newFocus=(CExpression*)KeyboardEntryObject; //the keyboard focus my change;
		if (newFocus==NULL) goto keyboardquicktype_end;
		if (newFocus->m_IsKeyboardEntry<1) goto keyboardquicktype_end;
	}

	prevQuickTypeElement=(newFocus->m_pElementList+newFocus->m_IsKeyboardEntry-1)->pElementObject;
	if (nChar==' ') prevQuickTypeElement=NULL;

	CExpression *parent=newFocus;
	while (parent->m_pPaternalExpression) parent=parent->m_pPaternalExpression;	
	short l,a,b;
	parent->CalculateSize(DC,ViewZoom,&l,&a,&b);
	*x=0;
	*y=0;



	if (parent->GetKeyboardCursorPos(x,y))
	{
		int tt=newFocus->GetActualFontSize(ViewZoom);

		if ((newFocus->m_pElementList+newFocus->m_IsKeyboardEntry-1)->pElementObject->Data1[0]==0) 
		{
			//spacebar
			if (tt<20) *x-=1;
			*x-=tt/48;
		}
		else /*if (newFocus->m_IsKeyboardEntry<newFocus->m_NumElements)*/
			*x+=tt/20;
		
		
		
		*y+=newFocus->GetActualFontSize(ViewZoom)/8;
		retval=1;
	}


	if ((m_NumElements>2)&& (m_IsKeyboardEntry==m_NumElements) &&
		((m_pElementList+m_IsKeyboardEntry-1)->Type==1) &&
		((m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data1[0]==0) &&
		((m_pElementList+m_IsKeyboardEntry-2)->Type==2) && ((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]==(char)0xFF) && 
		(m_StartAsText))
	{
		//the last element was empty and in the new line - convert it to the null element
		DeleteElement(m_IsKeyboardEntry-1);
		InsertEmptyElement(m_IsKeyboardEntry-1,0,0,Toolbox->GetFormattingColor());
		*x+=MovingDotSize;
	}


	//finish the keyboard entry mode
	newFocus->KeyboardStop();
keyboardquicktype_end:
	KeyboardEntryObject=NULL;
	KeyboardEntryBaseObject=NULL;
	ClipboardExpression=tmp_clipboard_storage;
	((CMainFrame*)(theApp.m_pMainWnd))->UndoEnableSaving();

	return retval;
}
#pragma optimize("",on)

//Depending on the CalculateOnly flag, this function does two things
// - it calculates inter-character spacing (X coordinates) of characters in the string
// - it displays the text
// 'text' is the string (character array) that must be displayed/calculated
// 'font' is the array of font descriptions (every character has its own font description)
// 'spacing' is input/output array of X coordinates for characters
// returns overall length of the string
// THIS FUNCTION MUST BE FAST!
int CalculateText(CDC *DC,char * text, char * font, short * spacing, short TheFontSize, char *IsHigh, char *IsLow,char IsText, char IsFirst, char VMods)
{
	if (TheFontSize<4)
	{
		// very small text (tiles view) is only shown as a shadow area
		int len=(int)strlen(text);
		if (len==0) return 1;
		if (len>=2) memset(spacing,0,len-2);
		spacing[len]=spacing[len-1]=len*2/3+1;
		return spacing[len];
	}

	int retval,shift2;
	if (VMods==0x10)//*IsMeasurementUnit
	{
		//if this is unit, make condesed writing
		retval=shift2=-TheFontSize/14;
		if ((*text==(char)0xB0) || (*text=='\'')) //degrees or minutes must be shifted a lot to the right
			retval=-TheFontSize/8;
	}
	else
	{
		shift2=-TheFontSize/21;
		if ((IsFirst) || (IsText))
			retval=shift2=0; 
		else
			retval=-TheFontSize/20;
	}

	int fff;
	*IsLow=0;
	if (VMods&0xEF) {*IsHigh=1;fff=2;} else {*IsHigh=0;fff=1;} //need to set some decoration (dash, arrow, kappa...)
	char string[2];
	string[1]=0;
	char ch=-1;
	char ft=-1;
	
	while (*text)
	{
		CSize cs;
		if (*font==(char)0xE3) 
		{
			//special characters - drawn by GDI functions (not from fonts)
			cs.cx=2*TheFontSize/3; 
			if (*text=='%') cs.cx=TheFontSize;
		}
		else
		{
			if (ft!=((*font)&0xE3))
			{
				HFONT hfont=GetFontFromPool(*font,max(TheFontSize,2)|0x8000);
				DC->SelectObject(hfont);
			}

			//determining the character widht (cs.cx)
			if (*text=='\'') 
				cs.cx=TheFontSize/5;
			else
			{
				*string=*text;
				cs=DC->GetTextExtent(string);
				if (*(text+1)=='\'') 
				{
					if (*font&0x02) cs.cx+=TheFontSize/16; //for italic fonts
					if (*text=='f') 
					{
						cs.cx+=TheFontSize/8; //for the 'f' add some more
					}
				}
				else if  (*(text+1)=='*')
				{
					if (*text=='f') 
					{
						cs.cx+=TheFontSize/8; //for the 'f' add some more
					}
				}
			}

			//special conditions
			if (*text=='.') retval-=TheFontSize/20;
			if (ch=='.') retval-=TheFontSize/20;
			if (ft==*font)
			{
				//VA or AV combinations
				if ((ft&0xE0)!=0x60) //non-greek alphabet
				{
					if (((ch=='V') || (ch=='W') || (ch=='Y')) && (*text=='A')) retval-=TheFontSize/15;
					if ((ch=='A') && ((*text=='V') || (*text=='W') || (*text=='Y'))) retval-=TheFontSize/15;
				}
				else
				{
					if (((ch=='D') || (ch=='L') || (ch=='A')) && (*text=='Y')) retval-=TheFontSize/15;
					if ((ch=='Y') && ((*text=='D') || (*text=='L') || (*text=='A'))) retval-=TheFontSize/15;
				}
			}
			if ((*font&0xE2)==0x62) 
			{
				//italic greek leters should be moved to left a bit
				short dd=TheFontSize/12;
				retval-=dd;cs.cx+=dd;
			} 
		}

		if ((*IsHigh<2) && (IsCharacterHigh(*text,*font))) *IsHigh=fff;
		if ((*IsLow==0) && (IsCharacterLow(*text,*font))) *IsLow=1;
		*spacing=retval;

		retval+=(short)cs.cx;
		spacing++;
		ch=*text;
		ft=*font;
		font++;
		text++;
	}
	retval+=shift2;
	*spacing=retval;

	return retval;
}

//Paints the text - the text must be earlier prepared for painting by call to CalculateText
//THIS FUNCTION MUST BE VERY FAST!
int PaintText(CDC *DC,int X, int Y,char *text, char *font, short *spacing, short TheFontSize,int IsBlue,int color,char IsText,char VMods)
{
	if ((*text)==0) return 0;
	if (TheFontSize<4)
	{
		int len=(int)strlen(text);
		DC->FillSolidRect(X,Y,spacing[len-1],TheFontSize,(IsBlue)?BLUE_COLOR:PALE_RGB(color));
		return 1;
	}

	const int ftmp=TheFontSize/3;
	char prevFont=font[0];
	if ((text[1]==0) && (VMods==0)/* && (text[0]!='\'') */&& (prevFont!=(char)0xE3) && (text[15]!=(char)(126+128)))
	{
		//if there is only one character to be printed, and there is no need for special
		//decorations, then we can do it way faster.
		DC->SelectObject(GetFontFromPool(prevFont,TheFontSize|0x8000));
		if (!IsBlue)
		{
			DC->SetTextColor(color);
		}
		else
		{
			DC->SetTextColor(BLUE_COLOR);
			if ((ShadowSelection) && (TheFontSize>10) && (TheFontSize<40))
				DC->TextOut(X+spacing[0]+1,Y+ftmp,text,1);
		}
		DC->TextOut(X+spacing[0],Y+ftmp,text,1);
		return 1;
	}

	if (IsBlue) {DC->SetTextColor(BLUE_COLOR);}
	else if ((IsText) || (IsHighQualityRendering) || (VMods!=0x10)) DC->SetTextColor(color);
	else {DC->SetTextColor(PALE_RGB(color));}  //unit of measurement

	char HaveHighCharacters=0;
	int j=0;
	int prev_j=0;
	
	while (1)
	{
		if ((text[j]==0) || (prevFont!=font[j]) || (text[j]=='\'') || ((j>0) && (text[j-1]=='\'')))
		{
			if (prevFont==(char)0xE3)
			{
				CBrush *brush=NULL;

				//special handling for special characters (font 0xE3)
				if (IsBlue)
				{
					brush=new CBrush(BLUE_COLOR);
					DC->SelectObject(GetPenFromPool(1,1,0));
					DC->SelectObject(brush);					
				}
				else
				{
					brush=new CBrush(color);
					DC->SelectObject(brush);
					DC->SelectObject(GetPenFromPool(1,0,color));
				}

				for (int ii=prev_j;ii<j;ii++)
				{
					int r=max((TheFontSize+12)/12,1);
					int xii=X+spacing[ii];

					if (text[ii]=='H')  //horizontal triple dot
					{
						DC->Ellipse(xii,Y,xii+r,Y+r);
						DC->Ellipse(xii+2*TheFontSize/6-TheFontSize/16,Y,xii+2*TheFontSize/6+r-TheFontSize/16,Y+r);
						DC->Ellipse(xii+2*ftmp-r,Y,xii+2*ftmp,Y+r);
					}
					if (text[ii]=='V')  //vertical triple dot
					{
						DC->Ellipse(xii+ftmp,Y-ftmp,xii+ftmp+r,Y-ftmp+r);
						DC->Ellipse(xii+ftmp,Y-TheFontSize/16,xii+ftmp+r,Y+r-TheFontSize/16);
						DC->Ellipse(xii+ftmp,Y+ftmp-r,xii+ftmp+r,Y+ftmp);
					}
					if (text[ii]=='A')  //angled triple dot
					{
						DC->Ellipse(xii,Y-ftmp,xii+r,Y-ftmp+r);
						DC->Ellipse(xii+ftmp-TheFontSize/16,Y-TheFontSize/16,xii+ftmp+r-TheFontSize/16,Y+r-TheFontSize/16);
						DC->Ellipse(xii+2*ftmp-r,Y+ftmp-r,xii+2*ftmp,Y+ftmp);
					}
					if (text[ii]=='U')  //up-angled triple dot
					{
						DC->Ellipse(xii,Y+ftmp-r,xii+r,Y+ftmp);
						DC->Ellipse(xii+ftmp-TheFontSize/16,Y-TheFontSize/16,xii+ftmp+r-TheFontSize/16,Y+r-TheFontSize/16);
						DC->Ellipse(xii+2*ftmp-r,Y-ftmp,xii+2*ftmp,Y-ftmp+r);
					}
					if (text[ii]=='%') //permille
					{
						int r=max((TheFontSize+2)/4,1);
						DC->SelectObject(GetPenFromPool(max(1,TheFontSize/14),IsBlue,color));
						DC->Arc(xii,Y+ftmp-2*r-r/2,xii+r,Y+ftmp-1*r-r/8,-100,-100,-100,-101);
						DC->Arc(xii+1*r+r/4,Y+ftmp-r-r/2+r/8,xii+2*r+r/4,Y+ftmp,-100,-100,-100,-101);
						DC->Arc(xii+2*r+r/2,Y+ftmp-r-r/2+r/8,xii+3*r+r/2,Y+ftmp,-100,-100,-100,-101);
						DC->MoveTo(xii+r/4,Y+ftmp);
						DC->LineTo(xii+r+r,Y+ftmp-2*r-r/2);
					}
				}
				if (brush) delete brush;
			}
			else
			{
				int ggg[24];
				int k,l=0;
				for (k=prev_j;k<j;k++)
					ggg[l++]=spacing[k+1]-spacing[k];

				HFONT hfont;
				int aa;
				if (*(text+prev_j)=='\'') 
				{
					aa=TheFontSize/8;
					hfont=GetFontFromPool(0,max(TheFontSize,2)|0x8000);
				}
				else
				{
					aa=0;
					hfont=GetFontFromPool(prevFont,max(TheFontSize,2)|0x8000);
				}

				DC->SelectObject(hfont);
				if ((ShadowSelection) && (IsBlue) && (TheFontSize>10) && (TheFontSize<40))
					DC->ExtTextOut(X+spacing[prev_j]+1,Y+ftmp-aa,0,NULL,text+prev_j,j-prev_j,ggg);
				DC->ExtTextOut(X+spacing[prev_j],Y+ftmp-aa,0,NULL,text+prev_j,j-prev_j,ggg);
			}
			if (text[j]==0) break;
			prev_j=j;
			prevFont=font[j];
		}
		if ((HaveHighCharacters==0) && (VMods) && (IsCharacterHigh(text[j],font[j]))) 
			HaveHighCharacters=1;
		j++;
	}
	
	if (((text[14]==0) && (text[15]==(char)(126+128)) && (TheFontSize>13) && (j>0))
		|| (VMods==0x24))
	{
		//PAINTING A TILDAE SIGN (below the last digit if this is a rounded number, or above a symbol)
		int Y1=Y+ftmp+((TheFontSize>=20)?TheFontSize/20:1);
		int Y2=Y1+TheFontSize/10;
		int Y3=Y1+TheFontSize/20;
		int X1,X3;
		int col;

		if (VMods==0x24)
		{
			col=color;
			if (IsBlue) col=BLUE_COLOR;
			int dd=TheFontSize/2+TheFontSize/4;
			if (HaveHighCharacters) dd+=TheFontSize/10;
			Y1-=dd;
			Y2-=dd;
			Y3-=dd;
			X1=X+spacing[0]+TheFontSize/20;
			X3=X+spacing[j]-TheFontSize/20;
			if (font[0]&0x02) //italic font
			{
				X1+=TheFontSize/12;
				X3+=TheFontSize/12;
			}
			if (X3-X1<TheFontSize/4)
			{
				int d=TheFontSize/4-(X3-X1);
				X1-=d/2;
				X3+=d/2;
			}
			if (X3-X1>TheFontSize/2)
			{
				int d=(X3-X1)-TheFontSize/2;
				X1+=d/2;
				X3-=d/2;
			}
		}
		else
		{
			col=PALE_RGB(PALE_RGB(color));
			if (IsBlue) col=PALE_RGB(BLUE_COLOR); 
			X1=X+spacing[j-1]+TheFontSize/20;
			X3=X+spacing[j]-TheFontSize/20;
		}


		if (X3-X1<16)
		{
			int n=(X3-X1-3)/2;
			int ij=0;
			DC->SetPixel(X1+ij,Y3,col);ij++;
			for (int ijj=0;ijj<n;ijj++) {DC->SetPixel(X1+ij,Y3-1,col);ij++;}
			DC->SetPixel(X1+ij,Y3,col);ij++;
			for (int ijj=0;ijj<n;ijj++) {DC->SetPixel(X1+ij,Y3+1,col);ij++;}
			DC->SetPixel(X1+ij,Y3,col);
		}
		else
		{
			DC->SelectObject(GetPenFromPool(max(TheFontSize/24,1),0,col));
			int X2=(X1+X3)/2;
			int Y4=Y3+TheFontSize/48;
			int Y5=Y3;//-TheFontSize/132;
			DC->Arc(X1,Y2,X2,Y1,X2,Y3,X1,Y4);
			DC->Arc(X2,Y2,X3,Y1,X2,Y3,X3,Y5);
		}
	}

	if (VMods) //if we have to draw dash/arrow/...
	{
		int OverallLength=spacing[j];
		int corry=0;
		int corrx=0;
		int linesize=TheFontSize/15;if (linesize<1) linesize=1;
		if (HaveHighCharacters) corry=TheFontSize/8; else corry=-TheFontSize/12;
		if (font[0]&0x02) corrx+=TheFontSize/11; //italic font

		DC->SelectObject(GetPenFromPool(linesize,IsBlue,color));
		if ((VMods)==0x04) //dash
		{
			DC->MoveTo(X+corrx,Y-ftmp-corry);	
			DC->LineTo(X+OverallLength+corrx,Y-ftmp-corry);
		}
		if ((VMods)==0x08) //arrow
		{
			int arrow_len=9*TheFontSize/24;
			if (7*OverallLength/8>arrow_len) arrow_len=7*OverallLength/8;
			if (arrow_len>9*TheFontSize/8) arrow_len=9*TheFontSize/8;
			corrx+=(OverallLength-arrow_len)/2;
			POINT p[9];
			X=X+corrx;
			linesize=TheFontSize/15;
			Y=Y-corry-9*TheFontSize/24-linesize/2;

			if (((linesize%2)==0) && (linesize>0))
			{
				p[0].x=X;								p[0].y=Y-linesize/2;
				p[1].x=X+arrow_len-TheFontSize/10;		p[1].y=Y-linesize/2;
				p[2].x=p[1].x-TheFontSize/12;			p[2].y=Y-TheFontSize/10;
				p[3].x=X+arrow_len;						p[3].y=Y;
				p[4].x=p[2].x;							p[4].y=Y+TheFontSize/10;
				p[5].x=p[1].x;							p[5].y=Y+linesize/2-1;
				p[6].x=X;								p[6].y=Y+linesize/2-1;
			}
			else
			{
				p[0].x=X;								p[0].y=Y-linesize/2;
				p[1].x=X+arrow_len-TheFontSize/10;		p[1].y=Y-linesize/2;
				p[2].x=p[1].x-TheFontSize/12;			p[2].y=Y-TheFontSize/10;
				p[3].x=X+arrow_len;						p[3].y=Y;
				p[4].x=p[2].x;							p[4].y=Y+TheFontSize/10;
				p[5].x=p[1].x;							p[5].y=Y+linesize/2;
				p[6].x=X;								p[6].y=Y+linesize/2;
			}
			CBrush *blue=new CBrush((IsBlue)?BLUE_COLOR:color);
			DC->SelectObject(blue);
			DC->SelectObject(GetPenFromPool(1,IsBlue,color));
			DC->Polygon((LPPOINT)&p,7);
			delete blue;

		}
		if ((VMods)==0x0C) //hat
		{
			int arrow_len=ftmp;
			if (3*OverallLength/4>arrow_len) arrow_len=3*OverallLength/4;
			if (arrow_len>TheFontSize) arrow_len=TheFontSize;
			corrx+=(OverallLength-arrow_len)/2;
			Y+=linesize/2;
			DC->MoveTo(X+corrx,Y-ftmp-corry);	
			DC->LineTo(X+arrow_len/2+corrx,Y-ftmp-corry-TheFontSize/8);
			DC->LineTo(X+arrow_len+corrx,Y-ftmp-corry);
			DC->SetPixel(X+arrow_len+corrx,Y-ftmp-corry,(IsBlue)?BLUE_COLOR:0);

		}
		if ((VMods)==0x1C) //hacek
		{
			int arrow_len=TheFontSize/4;
			if (OverallLength/2>arrow_len) arrow_len=OverallLength/2;
			if (arrow_len>TheFontSize/2) arrow_len=TheFontSize/2;
			corrx+=(OverallLength-arrow_len)/2;
			corry-=TheFontSize/24;
			Y+=linesize/2;
			DC->MoveTo(X+corrx,Y-ftmp-corry-TheFontSize/8);	
			DC->LineTo(X+arrow_len/2+corrx,Y-ftmp-corry);
			DC->LineTo(X+arrow_len+corrx,Y-ftmp-corry-TheFontSize/8);
			DC->SetPixel(X+arrow_len+corrx,Y-ftmp-corry-TheFontSize/8,(IsBlue)?BLUE_COLOR:0);

		}
		if (((VMods)==0x14) || ((VMods)==0x18) || (VMods)==0x20) //dot, double dot, triple dot
		{
			int XX=X+OverallLength/2+corrx+TheFontSize/24;
			int YY=Y-ftmp-corry;
			int z=max((TheFontSize+20)/24,1);
			
			int offcenter=0;
			if ((VMods)==0x18) {offcenter=max(2,TheFontSize/10);if (TheFontSize<=12) offcenter=1;}
			if ((VMods)==0x20) {offcenter=max(2,TheFontSize/6);if (TheFontSize<=12) offcenter=2;}

			if ((TheFontSize>=20) && (TheFontSize<30))
			{
				DC->SetPixel(XX+offcenter,YY-1,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
				DC->SetPixel(XX+offcenter,YY-2,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
				DC->SetPixel(XX+offcenter-1,YY-1,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
				DC->SetPixel(XX+offcenter-1,YY-2,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
				if (((VMods)==0x18) || (VMods==0x20))
				{
					DC->SetPixel(XX-offcenter,YY-1,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
					DC->SetPixel(XX-offcenter,YY-2,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
					DC->SetPixel(XX-offcenter-1,YY-1,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
					DC->SetPixel(XX-offcenter-1,YY-2,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
				}
				if ((VMods)==0x20) 
				{
					DC->SetPixel(XX,YY-1,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
					DC->SetPixel(XX,YY-2,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
					DC->SetPixel(XX-1,YY-1,(IsBlue)?BLUE_COLOR:RGB(64,64,64));
					DC->SetPixel(XX-1,YY-2,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
				}
			}
			else if ((TheFontSize>8) && (TheFontSize<20))
			{
				DC->SetPixel(XX+offcenter-1,YY,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
				DC->SetPixel(XX+offcenter-1,YY-1,(IsBlue)?BLUE_COLOR:RGB(128,128,128));
				if (((VMods)==0x18) || (VMods==0x20))
				{
					DC->SetPixel(XX-offcenter-1,YY,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
					DC->SetPixel(XX-offcenter-1,YY-1,(IsBlue)?BLUE_COLOR:RGB(128,128,128));
				}
				if (VMods==0x20)
				{
					DC->SetPixel(XX-1,YY,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
					DC->SetPixel(XX-1,YY-1,(IsBlue)?BLUE_COLOR:RGB(128,128,128));
				}
				if (((VMods)!=0x18) && (VMods!=0x20)) 
				if (TheFontSize>15)
				{
					DC->SetPixel(XX+offcenter,YY,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
					DC->SetPixel(XX+offcenter,YY-1,(IsBlue)?BLUE_COLOR:RGB(128,128,128));
					{
						DC->SetPixel(XX-offcenter,YY,(IsBlue)?BLUE_COLOR:RGB(0,0,0));
						DC->SetPixel(XX-offcenter,YY-1,(IsBlue)?BLUE_COLOR:RGB(128,128,128));
					}
				}
			}
			else
			{
				CBrush *blue=new CBrush((IsBlue)?BLUE_COLOR:color);
				DC->SelectObject(blue);			
				DC->Ellipse(XX-z/2+offcenter,YY-z/2,XX+(z+1)/2+offcenter,YY+(z+1)/2);
				if (((VMods)==0x18) || (VMods==0x20))
				{
					DC->Ellipse(XX-z/2-offcenter,YY-z/2,XX+(z+1)/2-offcenter,YY+(z+1)/2);
				}
				if (VMods==0x20)
					DC->Ellipse(XX-z/2,YY-z/2,XX+(z+1)/2,YY+(z+1)/2);

				delete blue;
			}
		}
	}
	return 1;
}


int CExpression::Autocomplete(int is_internal)
{
	if (is_internal)
	{
		int i;
		int Points=0;

		if ((this->m_NumElements==1) && (this->m_pElementList->Type==2) || (this->m_pElementList->Type==0)) 
			return 1; //some pointless math line (single operator - this happens sometimes with exponents or indexes)
		
		CExpression *org=(CExpression*)KeyboardEntryObject;

		if (org==this) return 1;
		
		//we must check if the KeyboardEntryObject is conatained in 
		//this expression, if yes we should not try (avoid self-reference)
		CExpression *e=org;
		while (e)
		{
			if (e==this) goto autocomplete_doall;
			if ((e->m_pPaternalElement) && (e->m_pPaternalElement==this->m_pPaternalElement)) goto autocomplete_doall;
			e=e->m_pPaternalExpression;
		}
		e=this;
		while (e)
		{
			if (e==org) goto autocomplete_doall;
			if ((e->m_pPaternalElement) && (e->m_pPaternalElement==org->m_pPaternalElement)) goto autocomplete_doall;
			e=e->m_pPaternalExpression;
		}
		
		int num_obj=org->m_NumElements;
		if (num_obj)
		if (((org->m_pElementList+num_obj-1)->Type==1) && 
			((org->m_pElementList+num_obj-1)->pElementObject->Data1[0]==0))
			num_obj--; //if the last element of is an empty varaible, don't take it into the account

		if (num_obj)
		if (((org->m_pElementList+num_obj-1)->Type==2) && 
			((org->m_pElementList+num_obj-1)->pElementObject->Data1[0]==','))
			num_obj--; //if the last element of is comma, don't take it into the account (this enables double-comma triggering)

		//check if all elements are equal (up to the number of typed elements in org)
		i=0;
		if (num_obj<m_NumElements)
			for (;i<num_obj;i++)
			{
				if (i>=m_NumElements) break;
				tElementStruct *es1=org->m_pElementList+i;
				tElementStruct *es2=m_pElementList+i;
				if (es1!=es2) 
					if (this->CompareElement(es2,es1)==0) break;
			}

		if (i==num_obj)
		{
			//we will add points
			CExpression *a=org;
			CExpression *b=this;
			char decrease_points=0;
			if ((org->m_pPaternalElement) && (this->m_pPaternalElement))
			{
				//if one of objects hast parentheses around, then we will move to levelo lower (outside parentheses)
				if ((a->m_pPaternalElement->m_Type==5) && (a->m_pPaternalElement->Expression2==NULL) &&
					(b->m_pPaternalElement->m_Type!=5))
				{
					a=a->m_pPaternalExpression;
					decrease_points=1;
				}
				if ((b->m_pPaternalElement->m_Type==5) && (b->m_pPaternalElement->Expression2==NULL) &&
					(a->m_pPaternalElement->m_Type!=5))
				{
					b=b->m_pPaternalExpression;
					decrease_points=1;
				}
			}

			if ((a->m_pPaternalElement) && (b->m_pPaternalElement) && (a->m_pPaternalElement!=b->m_pPaternalElement))
			{

				if (a->m_pPaternalElement->m_Type==b->m_pPaternalElement->m_Type)
				{
					if (((b->m_pPaternalElement->m_Type==1) || (b->m_pPaternalElement->m_Type==6)) && 
						(strcmp(a->m_pPaternalElement->Data1,b->m_pPaternalElement->Data1)==0))
						Points+=10;//add one point if the name of string/function is the same
					if (((b->m_pPaternalElement->m_Type==4) || (b->m_pPaternalElement->m_Type==7) || (b->m_pPaternalElement->m_Type==8)) && 
						(a->m_pPaternalElement->Data1[0]==b->m_pPaternalElement->Data1[0]))
					{
						Points+=10;
					}
					if ((b->m_pPaternalElement->m_Type==3) && (b->m_pPaternalElement->Expression2==(CObject*)b) && (a->m_pPaternalElement->Expression2==(CObject*)a))
					{
						//if exponent bases are equal, then we can copy exponent
						CExpression *base=((CExpression*)(b->m_pPaternalElement->Expression1));
						CExpression *base2=((CExpression*)(a->m_pPaternalElement->Expression1));
						if (base->IsSuitableForComputation())
						if (base2->IsSuitableForComputation())
						if (base->CompareExpressions(0,-1,base2,0,-1))
							Points+=10;
					}
					if (b->m_pPaternalElement->m_Type==5)
						Points+=10;
					if (Points)
					{
						if ((a->m_pPaternalElement->Expression1==(CObject*)a) && (b->m_pPaternalElement->Expression1!=(CObject*)b)) Points=0;
						if ((a->m_pPaternalElement->Expression2==(CObject*)a) && (b->m_pPaternalElement->Expression2!=(CObject*)b)) Points=0;
						if ((a->m_pPaternalElement->Expression3==(CObject*)a) && (b->m_pPaternalElement->Expression3!=(CObject*)b)) Points=0;
					}
					if (Points)
					{
						//if depth is the same, add some more points
						int depth1=0;
						int depth2=0;
						int f=2;
						CExpression *p1=a;
						while (p1->m_pPaternalExpression)
						{
							depth1+=(p1->m_pPaternalElement->m_Type*f);
							if (p1->m_pPaternalElement->Expression1==(CObject*)p1) depth1+=10;
							if (p1->m_pPaternalElement->Expression2==(CObject*)p1) depth1+=20;
							if (p1->m_pPaternalElement->Expression3==(CObject*)p1) depth1+=30;
							p1=p1->m_pPaternalExpression;
						}
						f=2;
						p1=b;
						while (p1->m_pPaternalExpression)
						{
							depth2+=(p1->m_pPaternalElement->m_Type*f);
							if (p1->m_pPaternalElement->Expression1==(CObject*)p1) depth2+=10;
							if (p1->m_pPaternalElement->Expression2==(CObject*)p1) depth2+=20;
							if (p1->m_pPaternalElement->Expression3==(CObject*)p1) depth2+=30;
							p1=p1->m_pPaternalExpression;
						}
						if (depth1==depth2) Points+=8;
					}
					if (Points)
					{
						//check what is in front of - if the same, add some more points
						CElement *e1=a->m_pPaternalElement->GetPreviousElement();
						CElement *e2=b->m_pPaternalElement->GetPreviousElement();
						if ((e1==NULL) && (e2==NULL)) 
							Points+=6;
						else if ((e1) && (e2) && (e1!=e2))
						{
							tElementStruct *ts1=a->m_pPaternalExpression->GetElementStruct(e1);
							tElementStruct *ts2=b->m_pPaternalExpression->GetElementStruct(e2);
							if ((ts1) && (ts2) && (b->CompareElement(ts1,ts2))) Points+=8;
						}
					}
					if (Points)
					{
						//check what follows - if the same, add some more points
						CElement *e1=a->m_pPaternalElement->GetNextElement();
						CElement *e2=b->m_pPaternalElement->GetNextElement();
						if ((e1==NULL) && (e2==NULL)) 
							Points+=4;
						else if ((e1) && (e2) && (e1!=e2))
						{
							tElementStruct *ts1=a->m_pPaternalExpression->GetElementStruct(e1);
							tElementStruct *ts2=b->m_pPaternalExpression->GetElementStruct(e2);
							if ((ts1) && (ts2) && (b->CompareElement(ts1,ts2))) Points+=6;
						}
					}
					//check if other expressions in the same object are the same - if yes, add some more points
					if ((a->m_pPaternalElement->Expression1!=(CObject*)a) &&
						(b->m_pPaternalElement->Expression1!=(CObject*)b) &&
						(a->m_pPaternalElement->Expression1) && (b->m_pPaternalElement->Expression1))
					{
						int ttmp=CalcStructuralChecksumOnly;
						CalcStructuralChecksumOnly=1;
						if (((CExpression*)a->m_pPaternalElement->Expression1)->CalcChecksum()==((CExpression*)b->m_pPaternalElement->Expression1)->CalcChecksum())
							Points+=10;
						else 
							if ((((CExpression*)a->m_pPaternalElement->Expression1)->IsSuitableForComputation()) &&
								(((CExpression*)b->m_pPaternalElement->Expression1)->IsSuitableForComputation()) &&
								(((CExpression*)a->m_pPaternalElement->Expression1)->CompareExpressions(0,-1,(CExpression*)b->m_pPaternalElement->Expression1,0,-1)))
								Points+=5;
						CalcStructuralChecksumOnly=ttmp;
					}

					if ((a->m_pPaternalElement->Expression2!=(CObject*)a) &&
						(b->m_pPaternalElement->Expression2!=(CObject*)b) &&
						(a->m_pPaternalElement->Expression2) && (b->m_pPaternalElement->Expression2))
					{
						int ttmp=CalcStructuralChecksumOnly;
						CalcStructuralChecksumOnly=1;
						if (((CExpression*)a->m_pPaternalElement->Expression2)->CalcChecksum()==((CExpression*)b->m_pPaternalElement->Expression2)->CalcChecksum())
							Points+=10;
						else 
							if ((((CExpression*)a->m_pPaternalElement->Expression2)->IsSuitableForComputation()) &&
								(((CExpression*)b->m_pPaternalElement->Expression2)->IsSuitableForComputation()) &&
								(((CExpression*)a->m_pPaternalElement->Expression2)->CompareExpressions(0,-1,(CExpression*)b->m_pPaternalElement->Expression2,0,-1)))
								Points+=5;
						CalcStructuralChecksumOnly=ttmp;
					}

					if ((a->m_pPaternalElement->Expression3!=(CObject*)a) &&
						(b->m_pPaternalElement->Expression3!=(CObject*)b) &&
						(a->m_pPaternalElement->Expression3) && (b->m_pPaternalElement->Expression3))
					{
						int ttmp=CalcStructuralChecksumOnly;
						CalcStructuralChecksumOnly=1;
						if (((CExpression*)a->m_pPaternalElement->Expression3)->CalcChecksum()==((CExpression*)b->m_pPaternalElement->Expression3)->CalcChecksum())
							Points+=10;
						else 
							if ((((CExpression*)a->m_pPaternalElement->Expression3)->IsSuitableForComputation()) &&
								(((CExpression*)b->m_pPaternalElement->Expression3)->IsSuitableForComputation()) &&
								(((CExpression*)a->m_pPaternalElement->Expression3)->CompareExpressions(0,-1,(CExpression*)b->m_pPaternalElement->Expression3,0,-1)))
								Points+=5;
						CalcStructuralChecksumOnly=ttmp;
					}
				}
				if (decrease_points) Points=Points*3/4;
			}
			if ((Points) && (Points>=AutocompletePoints) && (this->m_pElementList->pElementObject))
			{
				if ((org->m_IsKeyboardEntry<=org->m_NumElements) &&
					((org->m_pElementList+org->m_IsKeyboardEntry-1)->Type==1) && 
					((org->m_pElementList+org->m_IsKeyboardEntry-1)->pElementObject->Data1[0]==0))
					AutocompleteTriggered=1;
				else
					AutocompleteTriggered=0;

				AutocompletePoints=Points;
				AutocompleteSource=this;
				
			}
			
		}
autocomplete_doall:
		for (i=0;i<m_NumElements;i++)
		{
			tElementStruct *ts=m_pElementList+i;
			if (ts->pElementObject)
			{
				if (ts->pElementObject->Expression1) ((CExpression*)ts->pElementObject->Expression1)->Autocomplete(1);
				if (ts->pElementObject->Expression2) ((CExpression*)ts->pElementObject->Expression2)->Autocomplete(1);
				if (ts->pElementObject->Expression3) ((CExpression*)ts->pElementObject->Expression3)->Autocomplete(1);

			}
		}
		return 1;
	}

	AutocompleteSource=NULL;
	AutocompletePoints=0;
	AutocompleteTriggered=0;

	if (KeyboardEntryObject==NULL) return 0;
	if (KeyboardEntryBaseObject==NULL) return 0;
	if (m_IsKeyboardEntry<=0) return 0;
	if (m_NumElements>m_IsKeyboardEntry) return 0;
	if ((m_pElementList+m_IsKeyboardEntry-1)->Type!=1) return 0;
	if (m_NumElements>m_IsKeyboardEntry+1) return 0;

	
	int X=KeyboardEntryBaseObject->absolute_X;
	int Y=KeyboardEntryBaseObject->absolute_Y;
	int L=KeyboardEntryBaseObject->Length;

	for (int i=0;i<NumDocumentElements;i++)
	{
		tDocumentStruct *ds=TheDocument+i;
		if ((ds->Type==1) && (ds->absolute_X+ds->Length>X-100) && (ds->absolute_X<X+L+100) &&
			(ds->absolute_Y<=Y+20) && (ds->absolute_Y>Y-200))
		{
			((CExpression*)ds->Object)->Autocomplete(1);
		}
	}

	if (AutocompleteSource)
	{
		//found something
	
	}
	return 1;
}

CObject *CExpression::KeyboardFindEntryPos()
{
	//searches for an expression that has m_IsKeyboardEntry flag set

	if (m_IsKeyboardEntry) return (CObject*)this;
	int i;
	for (i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if (ts->pElementObject)
		{
			CObject *ret=NULL;
			if (ts->pElementObject->Expression1) ret=((CExpression*)(ts->pElementObject->Expression1))->KeyboardFindEntryPos();
			if (ret) return ret;
			if (ts->pElementObject->Expression2) ret=((CExpression*)(ts->pElementObject->Expression2))->KeyboardFindEntryPos();
			if (ret) return ret;
			if (ts->pElementObject->Expression3) ret=((CExpression*)(ts->pElementObject->Expression3))->KeyboardFindEntryPos();
			if (ret) return ret;
		}
	}
	return NULL;
}


//inserts new equation just below the current expression
#pragma optimize("s",on)
int CExpression::KeyboardInsertNewEquation(CDC *DC, short zoom, UINT nChar, CExpression*orig, int TypingMode)
{
	//find the root parent of this equation, and then check if it equals to edited object
	CExpression *parent=this;
	while (parent->m_pPaternalExpression) parent=parent->m_pPaternalExpression;	
	if ((!KeyboardEntryBaseObject) || (KeyboardEntryBaseObject->Object!=(CObject*)parent)) 
		return 0; //strage error



	//turn off keyboard entry mode for this expression
	m_IsKeyboardEntry=0;

	//create the new element in the main document
	tDocumentStruct *ds;
	tDocumentStruct *org_ds=KeyboardEntryBaseObject;

	short l,a,b;
	parent->CalculateSize(DC,100,&l,&a,&b);
	int zed=parent->m_FontSize;

	/*if (!parent->m_IsText)
	{
		zed-=parent->m_FontSize/6;
	}*/

	int delta, delta2;

	if (IsShowGrid)
	{
		delta=b+(zed)/4;
		delta2=b+(zed)/4;

		delta=(delta/GRID+1)*GRID;
		delta2=(delta2/GRID+1)*GRID;
	}
	else
	{
		delta=b+(zed)/4;
		delta2=b+(zed)/4;
	}
	
	int fs=((CExpression*)(org_ds->Object))->m_FontSize;if ((((CExpression*)(org_ds->Object))->m_IsHeadline) || (((CExpression*)(org_ds->Object))->m_FontSize>170)) fs=DefaultFontSize;
	//int fsh=((CExpression*)(org_ds->Object))->m_FontSizeHQ;if ((((CExpression*)(org_ds->Object))->m_IsHeadline) || (((CExpression*)(org_ds->Object))->m_FontSize>170)) fsh=DefaultFontSize;
	int clr=((CExpression*)(org_ds->Object))->m_Color;
	int istxt=((CExpression*)(org_ds->Object))->m_StartAsText;
	int algn=((CExpression*)(org_ds->Object))->m_Alignment;

	if ((this->m_NumElements==1) && 
		(this->m_pPaternalExpression==NULL) &&
		((this->m_pElementList->Type==0) || ((this->m_pElementList->Type==1) && (this->m_pElementList->pElementObject->Data1[0]==0))))
	{
		ds=org_ds;
		ds->absolute_Y+=delta;
		((CExpression*)(ds->Object))->Delete();
	}
	else
	{
		int i;
		for (i=0;i<NumDocumentElements;i++)
			if (TheDocument+i==KeyboardEntryBaseObject) break;
		AddDocumentObject(1,org_ds->absolute_X,org_ds->absolute_Y+delta);
		KeyboardEntryBaseObject=org_ds=TheDocument+i;
		ds=TheDocument+NumDocumentElements-1;
		ds->Object=(CObject*)new CExpression(NULL,NULL,fs);
		((CExpression*)(org_ds->Object))->CalculateSize(DC,zoom,&l,&a,&b);
		org_ds->Above=(short)((int)a*100/(int)ViewZoom);
		org_ds->Below=(short)((int)b*100/(int)ViewZoom); 
		org_ds->Length=(short)((int)l*100/(int)ViewZoom);
	}

	((CExpression*)(ds->Object))->m_StartAsText=0;
	if (orig)
	{
		((CExpression*)(ds->Object))->m_StartAsText=(char)istxt; //if the object was non-empty then inherit paragraph formatting

		for (int i=0;i<orig->m_NumElements;i++)
			((CExpression*)(ds->Object))->InsertElement(orig->m_pElementList+i,i);
	}
	//((CExpression*)(ds->Object))->m_FontSizeHQ=fsh;
	((CExpression*)(ds->Object))->m_Color=(char)clr;
	((CExpression*)(ds->Object))->m_Alignment=(char)algn;
	((CExpression*)(ds->Object))->InsertEmptyElement(0,1,0,Toolbox->GetFormattingColor());
	((CExpression*)(ds->Object))->m_pElementList->pElementObject->m_Text=(char)TypingMode;
	((CExpression*)(ds->Object))->m_ModeDefinedAt=1+(TypingMode<<14);
	((CExpression*)(ds->Object))->CalculateSize(DC,ViewZoom,&l,&a,&b);
	ds->Length=org_ds->Length*6/5; //temporary - needed when calling RearangeObjects
	ds->Above=(short)((int)a*100/(int)ViewZoom);
	ds->Below=(short)((int)b*100/(int)ViewZoom);  
	ds->MovingDotState=(char)0x80;

	((CMainFrame*)(theApp.m_pMainWnd))->RearangeObjects(delta/*ds->Below+ds->Above+fs/10*/);

	parent->CalculateSize(DC,ViewZoom,&l,&a,&b);

	ds->Length=(short)((int)l*100/(int)ViewZoom);
	ds->Below=0x7FFF;  //this will force recalcuation and repainting
	
	KeyboardEntryObject=ds->Object;
	KeyboardEntryBaseObject=ds;
	((CExpression*)(ds->Object))->m_IsKeyboardEntry=1;
	((CExpression*)(ds->Object))->m_KeyboardCursorPos=0;
	


	if ((ds->absolute_X+ds->Length+20)>ViewMaxX) ViewMaxX=ds->absolute_X+ds->Length+20;
	if ((ds->absolute_Y+ds->Below+PaperHeight)>ViewMaxY) ViewMaxY=ds->absolute_Y+ds->Below+PaperHeight;

	if ((UseToolbar) && (Toolbox->Toolbar)) Toolbox->Toolbar->ConfigureToolbar();

	return 1;
}
#pragma optimize("",on)
//will start keyboard entry nearest to given x,y position
// direction<0 find positions above x,y;  direction>0 find positions below x,y
int KSAdistance=0x7FFFFFFF;
CExpression *KSAfexpr;
int KSAfselection;
char KSAInternal=0;
char KSAcurpos=0;
CExpression *KSAoriginal=NULL;
int CExpression::KeyboardStartAt(int X, int Y, char direction,char between)
{
	int i;

	if (!KSAInternal)
	{
		if (m_pPaternalExpression==NULL) 
		{
			if (KSAoriginal==NULL) KSAoriginal=this;
			KSAdistance=0x7FFFFFFF;
			KSAfexpr=NULL;
			KSAfselection=0;
			KSAInternal=1;
			KSAcurpos=-1;
		}
		else
		{
			if (KSAoriginal==NULL) KSAoriginal=this;
			int ii;
			for (ii=0;ii<m_pPaternalExpression->m_NumElements;ii++)
			{
				tElementStruct *ts=m_pPaternalExpression->m_pElementList+ii;
				if ((ts->pElementObject) && (ts->Type!=0) && (ts->Type!=11) && (ts->Type!=12))
				{
					if (ts->pElementObject->Expression1==(CObject*)this)
					{	
						X+=ts->X_pos+ts->pElementObject->E1_posX;	
						Y+=ts->Y_pos+ts->pElementObject->E1_posY; 
						break;
					}
					if (ts->pElementObject->Expression2==(CObject*)this)
					{	
						X+=ts->X_pos+ts->pElementObject->E2_posX;	
						Y+=ts->Y_pos+ts->pElementObject->E2_posY; 
						break;
					}
					if (ts->pElementObject->Expression3==(CObject*)this)
					{	
						X+=ts->X_pos+ts->pElementObject->E3_posX;	
						Y+=ts->Y_pos+ts->pElementObject->E3_posY; 
						break;
					}
				}
			}
			return m_pPaternalExpression->KeyboardStartAt(X,Y,direction,between);
		}
	}

	for (i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if ((direction==-1) && (ts->Y_pos<=Y)) //finding UP
		{
			int delta=Y-ts->Y_pos;
			if ((ts->Type!=1) || (ts->pElementObject->m_Text==0) || (between==0))
			{
			if ((abs(ts->X_pos-X)<=delta*2) || (between==2)) //candidate found
			{
				int d=abs(ts->X_pos-X)*2+delta; //not really distance (for simple calculation)
				if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i;KSAcurpos=-1;}
			}
			if ((abs(ts->X_pos+ts->Length-X)<=delta*2) || (between==2))
			{
				int d=abs(ts->X_pos+ts->Length-X)*2+delta;
				if ((i<m_NumElements-1) && ((m_pElementList+i+1)->Y_pos>Y)) d=0x7FFFFFFF;
				if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i+1;KSAcurpos=-1;if (ts->Type==0) KSAfselection=i;}
			}
			}
			if ((between) && (ts->Type==1) && (ts->pElementObject->m_Text)) //try positions inside variables
			{
				for (int j=0;j<=(int)strlen(ts->pElementObject->Data1);j++)
				{
					if (abs(ts->X_pos+ts->pElementObject->Data3[j]-X)<=delta*2)
					{
						int d=abs(ts->X_pos+ts->pElementObject->Data3[j]-X)*2+delta;
						if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i;KSAcurpos=j;}
					}
				}
			}
		}

		if ((direction==1) && (ts->Y_pos>=Y)) //finding DOWN
		{
			int delta=ts->Y_pos-Y;
			if ((ts->Type!=1) || (ts->pElementObject->m_Text==0) || (between==0))
			{
			if ((abs(ts->X_pos-X)<=delta*2) || (between==2)) //candidate found
			{
				int d=abs(ts->X_pos-X)*2+delta; //not really distance (for simple calculation)
				if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i;KSAcurpos=-1;}
			}
			if ((abs(ts->X_pos+ts->Length-X)<=delta*2) || (between==2))
			{
				int d=abs(ts->X_pos+ts->Length-X)*2+delta;
				if ((i<m_NumElements-1) && ((m_pElementList+i+1)->Y_pos<Y)) d=0x7FFFFFFF;
				if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i+1;KSAcurpos=-1;if (ts->Type==0) KSAfselection=i;}
			}
			}
			if ((between) && (ts->Type==1) && (ts->pElementObject->m_Text)) //try positions inside variables
			{
				for (int j=0;j<=(int)strlen(ts->pElementObject->Data1);j++)
				{
					if (abs(ts->X_pos+ts->pElementObject->Data3[j]-X)<=delta*2)
					{
						int d=abs(ts->X_pos+ts->pElementObject->Data3[j]-X)*2+delta;
						if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i;KSAcurpos=j;}
					}
				}
			}
		}

		if ((direction==-2) && (ts->X_pos<=X)) //finding LEFT
		{
			int tmpy=abs(ts->Y_pos-Y+1+m_MarginY/6);

			{
				int delta=X-ts->X_pos-ts->Length;
				if (tmpy<=delta*5) //candidate found
				//if (delta>0)
				{
					int d=tmpy*3+delta*2; //not really distance (for simple calculation)
					if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i+1;if ((ts->Type==0) || (ts->Type==11) || (ts->Type==12)) KSAfselection=i;}
				}
			}
			if ((ts->Type!=0) && (ts->Type!=11) && (ts->Type!=12))
			{
				int delta=X-ts->X_pos;

				if (tmpy<=delta*5) //candidate found
				//if (delta>0)
				{
					int d=tmpy*3+delta*2; //not really distance (for simple calculation)
					if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i;}
				}
			}
		}

		if ((direction==2) && (ts->X_pos+ts->Length>=X)) //finding RIGHT
		{
			int tmpy=abs(ts->Y_pos-Y+1+m_MarginY/6);

			{
				int delta=ts->X_pos-X;
				if (tmpy<=delta*5) //candidate found
				//if (delta>0)
				{
					int d=tmpy*3+delta*2; //not really distance (for simple calculation)
					if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i;}
				}
			}
			if ((ts->Type!=0) && (ts->Type!=11) && (ts->Type!=12))
			{
				int delta=ts->X_pos+ts->Length-X;

				if (tmpy<=delta*5) //candidate found
				//if (delta>0)
				{
					int d=tmpy*3+delta*2; //not really distance (for simple calculation)
					if (d<KSAdistance) {KSAdistance=d;KSAfexpr=this;KSAfselection=i+1;if ((ts->Type==0) || (ts->Type==11) || (ts->Type==12)) KSAfselection=i;}
				}
			}
		}
		if ((ts->pElementObject) && (ts->Type!=0) && (ts->Type!=11) && (ts->Type!=12))
		{
			int is_ok=7;
			CExpression *e1=(CExpression*)ts->pElementObject->Expression1;
			CExpression *e2=(CExpression*)ts->pElementObject->Expression2;
			CExpression *e3=(CExpression*)ts->pElementObject->Expression3;
			
			//special handlings
			if (KSAoriginal==this)
			{
				if ((ts->Type!=4) && ((direction==2) || (direction==-2))) is_ok&=0x01;
			}

			if ((e1) && (is_ok&0x01)) e1->KeyboardStartAt(X-ts->X_pos-ts->pElementObject->E1_posX,Y-ts->Y_pos-ts->pElementObject->E1_posY,direction,between);
			if ((e2) && (is_ok&0x02)) e2->KeyboardStartAt(X-ts->X_pos-ts->pElementObject->E2_posX,Y-ts->Y_pos-ts->pElementObject->E2_posY,direction,between);
			if ((e3) && (is_ok&0x04)) e3->KeyboardStartAt(X-ts->X_pos-ts->pElementObject->E3_posX,Y-ts->Y_pos-ts->pElementObject->E3_posY,direction,between);
			
		}
	}

	if (m_pPaternalExpression==NULL) 
	{
		KSAInternal=0;
		if (KSAfexpr)
		{
			if (KSAoriginal) 
			{
				KSAoriginal->m_Selection=0;KSAoriginal->m_IsKeyboardEntry=0;
			}

			KeyboardEntryObject=(CObject*)(KSAfexpr);
			if ((between) && (KSAcurpos>=0)) 
			{
				KSAfexpr->m_IsKeyboardEntry=KSAfselection+1;
				KSAfexpr->m_KeyboardCursorPos=KSAcurpos;
				KSAoriginal=NULL;
				CDC *mdc=Toolbox->GetDC();
				Toolbox->PaintTextcontrolbox(mdc);
				Toolbox->ReleaseDC(mdc);
				return 1;
			}
			KSAfexpr->m_IsKeyboardEntry=KSAfselection+1;
			KSAfexpr->m_KeyboardCursorPos=0;
			if (KSAfexpr->m_IsKeyboardEntry>1)
			{
				if ((KSAfexpr->m_pElementList+KSAfexpr->m_IsKeyboardEntry-2)->Type==0) KSAfexpr->m_IsKeyboardEntry--;
			}
			KSAfexpr->InsertEmptyElement(KSAfexpr->m_IsKeyboardEntry-1,1,0);
			KSAoriginal=NULL;
				CDC *mdc=Toolbox->GetDC();
				Toolbox->PaintTextcontrolbox(mdc);
				Toolbox->ReleaseDC(mdc);
			return 1;
		}
		else
		{
			KSAoriginal=NULL;
			return 0;
		}
	}

	return 0;
}

//returns cursor position (used to automaticli scroll the window)
int CExpression::GetKeyboardCursorPos(int * X, int * Y)
{
	if (m_IsKeyboardEntry)
	{
		tElementStruct *ts=m_pElementList+min(m_IsKeyboardEntry-1,m_NumElements-1);
		*Y=ts->Y_pos;
		*X=ts->X_pos;
		if (ts->Type==1) 
			*X+=ts->pElementObject->Data3[m_KeyboardCursorPos];
		else if (m_IsKeyboardEntry==m_NumElements)
			*X+=ts->Length;
		goto getkeyboardcursorpos_finish;
	}

	int i;
	for (i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if ((ts->Type!=0) && (ts->Type!=11) && (ts->Type!=12) && (ts->pElementObject))
		{
			if (ts->pElementObject->Expression1)
				if (((CExpression*)(ts->pElementObject->Expression1))->GetKeyboardCursorPos(X,Y))
				{
					*X+=ts->X_pos+ts->pElementObject->E1_posX;
					*Y+=ts->Y_pos+ts->pElementObject->E1_posY;
					goto getkeyboardcursorpos_finish;
				}
			if (ts->pElementObject->Expression2)
				if (((CExpression*)(ts->pElementObject->Expression2))->GetKeyboardCursorPos(X,Y))
				{
					*X+=ts->X_pos+ts->pElementObject->E2_posX;
					*Y+=ts->Y_pos+ts->pElementObject->E2_posY;
					goto getkeyboardcursorpos_finish;
				}
			if (ts->pElementObject->Expression3)
				if (((CExpression*)(ts->pElementObject->Expression3))->GetKeyboardCursorPos(X,Y))
				{
					*X+=ts->X_pos+ts->pElementObject->E3_posX;
					*Y+=ts->Y_pos+ts->pElementObject->E3_posY;
					goto getkeyboardcursorpos_finish;
				}

		}
	}
	return 0;
getkeyboardcursorpos_finish:

	if ((m_IsVertical) && (m_pPaternalExpression==NULL))
	{
		int tmp=*X;
		*X=*Y+m_OverallAbove;
		*Y=m_OverallLength/2-tmp;
	}
	return 1;

}

