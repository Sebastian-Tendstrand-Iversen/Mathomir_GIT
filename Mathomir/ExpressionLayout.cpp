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

//calculates the size (in pixels) of the whole expression. It prepares the expression
//for displaying
//this function should be relatively fast.

void CExpression::CalculateSize(CDC *DC,short int zoom, short int * length, short int * above, short int * below,char HQR,char optimize_for_readability)
{
	
	try
	{
	int external=0;
	if ((HQR==-1) && ((zoom<=50) || (IsHighQualityRendering)) && (optimize_for_readability==0)) {external=zoom;zoom=HQZM;}



	int startHQR=-1;
	int endHQR=-1;

	if (HQR==-1) 
	{
		HQR=IsHighQualityRendering;

		if ((HQR) && (KeyboardEntryBaseObject) && (this->m_pPaternalExpression==NULL))
		{
			if (this==(CExpression*)KeyboardEntryBaseObject->Object)
			{
				int t=ContainsBlinkingCursor();
				if ((t>0) && (t<=m_NumElements))
				{
					if ((this->m_MaxNumColumns>1) || (this->m_MaxNumRows>1))
					{
						int fnd=0;
						startHQR=0;
						for (int i=0;i<m_NumElements;i++)
						{
							tElementStruct *ts=m_pElementList+i;
							if ((ts->Type==11) || (ts->Type==12)) {if (fnd==0) startHQR=i;if (fnd==1) {endHQR=i;fnd=2;}}
							if (i==t-1) fnd=1;
						}
						if (endHQR==-1) endHQR=m_NumElements;
					}
					else 
					{
						HQR=0;
						startHQR=0;
						endHQR=m_NumElements;
					}
				}
			}
		}
	}



	if (this==NULL) return;
	if (DC==NULL) return;
	if (zoom<5) zoom=5;
	if (zoom>5000) zoom=5000;




	int is_matrix=0;
	{
		tElementStruct *p=m_pElementList+1;
		for (int i=1;i<m_NumElements-1;i++,p++)
			if ((p->Type==11) || (p->Type==12)) {is_matrix=1;break;}
	}

	int ActualSize=GetActualFontSize(zoom);
	//mf=(CMainFrame*)theApp.m_pMainWnd;

	m_ParenthesesAbove=5*ActualSize/12;
	m_ParenthesesBelow=5*ActualSize/12;


	//deciding whether it is needed to paint parentheses around the expression
	//m_ParenthesesFlags is a bit mask, second bit tells if parentheses are automatic or not
	m_DrawParentheses=0;
	m_ParenthesesFlags&=0x7F;  //the most important bit will be calculated below

	if ((m_ParenthesesFlags&0x02) &&   //auto parentheses
		(m_pPaternalElement) &&
		(m_pPaternalElement->Expression1==(CObject*)this))
	{
		if (m_pPaternalElement->m_Type==3)  //exponent (power)
		{
			if (m_NumElements>2)
			{				
				m_ParenthesesFlags|=0x80; //force on
			}
			else if (m_NumElements==2)
			{
				tElementStruct *ts1=m_pElementList;
				tElementStruct *ts2=ts1+1;
				if (((ts1->Type==1) && (ts1->pElementObject->Data1[0]==0) && ((ts2->Type==6) || (ts2->Type==1) ||(ts2->Type==5))  ) ||
					((ts2->Type==1) && (ts2->pElementObject->Data1[0]==0) && ((ts1->Type==6) || (ts1->Type==1) ||(ts1->Type==5)) ))
				{
				}
				else
					m_ParenthesesFlags|=0x80; //force on
				if (FrameSelections==0) m_ParenthesesFlags|=0x80;
			}
			else if ((m_pElementList->Type!=1) && (m_pElementList->Type!=6) && 
					((m_pElementList->Type!=4) || (m_pElementList->pElementObject->Data1[0]!=' ')) && 
					(m_pElementList->Type!=0) && (m_pElementList->Type!=5))
					m_ParenthesesFlags|=0x80; //force on
		}

		if (m_pPaternalElement->m_Type==5) //parentheses
		{
			m_ParenthesesFlags|=0x80; //always force
		}

		if (m_pPaternalElement->m_Type==6)  //function
		{	
			if (m_pPaternalElement->IsDifferential())
			{
				if (m_NumElements>2) 
					m_ParenthesesFlags|=0x80; //force on
				else if (m_NumElements==2)
				{
					tElementStruct *ts1=m_pElementList;
					tElementStruct *ts2=ts1+1;
					if (((ts1->Type==1) && (ts1->pElementObject->Data1[0]==0)) ||
						((ts2->Type==1) && (ts2->pElementObject->Data1[0]==0)))
					{
					}
					else
						m_ParenthesesFlags|=0x80; //force on
					if (FrameSelections==0) m_ParenthesesFlags|=0x80;
				}
			
			}
			else
			{
				//go through element list, if found any operator other than multyplying dot'
				//and even if found some strange elements...
				int ii;
				char found_one_already=0;
				for (ii=0;ii<m_NumElements;ii++)
				{
					int Type=(m_pElementList+ii)->Type;
					if ((Type==2) /*&& ((m_pElementList+ii)->pElementObject->Data1[0]!=(char)0xD7)*/) break;
					if (Type>=6) break; 
					if (Type>2) //no two or more other elements
					{
						if (found_one_already) break;
						found_one_already=1;
					}
				}
				if (ii<m_NumElements)
					m_ParenthesesFlags|=0x80;
			}
		}

		if ((m_pPaternalElement->m_Type==7) && 
			(m_pPaternalElement->Data1[0]!='I') && //integral
			(m_pPaternalElement->Data1[0]!='O')) //circular integral
		{	
			//go through element list, if found any operator other tha...
			//and even if found some strange elements...
			int ii;
			for (ii=0;ii<m_NumElements;ii++)
			{
				int Type=(m_pElementList+ii)->Type;
				if ((Type==2) && ((m_pElementList+ii)->pElementObject->Data1[0]!=(char)0xD7)) break;
				if (Type>=9) break;
			}
			if (ii<m_NumElements)
				m_ParenthesesFlags|=0x80;
		}
	}

	//show parentheses if they are forced by user or by automatic algoritam (above)
	if (m_ParenthesesFlags&0x81)
	{
		m_DrawParentheses=m_ParentheseShape;
		if ((m_DrawParentheses!='[') && (m_DrawParentheses!='{') && (m_DrawParentheses!='|') &&
			(m_DrawParentheses!='/') && (m_DrawParentheses!='\\') &&
			(m_DrawParentheses!='<') && (m_DrawParentheses!='b') &&
			(m_DrawParentheses!='l') && (m_DrawParentheses!='r') &&
			(m_DrawParentheses!='a') && (m_DrawParentheses!='k') &&
			(m_DrawParentheses!='c') && (m_DrawParentheses!='f') &&
			(m_DrawParentheses!='x') && (m_DrawParentheses!='T')) 
			m_DrawParentheses='(';
	} 
	else
		m_ParenthesesSelected=0;

	//calculate margines
	int MarginX; 
	int MarginY; 
	int PrecisionMarginX;
	int PrecisionMarginY;
	if (HQR) 
		{MarginY=ActualSize/8;PrecisionMarginY=64*ActualSize/8;}
	else
		{MarginY=ActualSize/4;PrecisionMarginY=64*ActualSize/4;if (zoom>200) {MarginY=2*ActualSize/9;PrecisionMarginY=64*2*ActualSize/9;}}
	MarginX=(ActualSize+2)/5;
	PrecisionMarginX=64*(ActualSize+2)/5;
	int is_index=0;
	if ((m_pPaternalElement) && 
		((m_pPaternalElement->m_Type==1) ||
		((m_pPaternalElement->m_Type==5) && (m_pPaternalElement->Expression2==(CObject*)this)) ||
		((m_pPaternalElement->m_Type==6) && (m_pPaternalElement->Expression2==(CObject*)this))))
		is_index=1;

	//store margines for later usage
	m_MarginX=MarginX;
	m_MarginY=MarginY;


	//int xposerror=0;
	*length=MarginX;
	//xposerror=PrecisionMarginX-66*MarginX;

	if ((m_FontSize>250) && (m_pPaternalExpression==NULL) && ((m_ParenthesesFlags&0x81)==0) && (!is_matrix))
		*length=*length*250/m_FontSize;  //for better left alignent
	if ((HQR)&&(m_pPaternalExpression) && (!is_matrix)) {*length=MarginX/4;if (m_ParenthesesFlags&0x81) *length=(PrecisionMarginX+26)/256; }
	if ((this->m_pPaternalElement) && (this->m_pPaternalElement->m_Type==3) && (this->m_pPaternalElement->Expression1==(CObject*)this) &&
		((this->m_ParenthesesFlags&0x81)==0)) 
	{
		//special handling for exponents - no insertion point in front of an exponent (for better rendering and simpler editing) //BABA
		if (this->m_pElementList->Type)
			*length=0; 
		else 
			*length=MarginX/2;
	}

	
	*above=0;
	*below=0;


	int contains_text=IsTextContained(-1);
	int Ycenterline=0,LastlineBelow=0;
	int TextlineStart=0;
	int TextBeginning=0;
	int Row=0;
	int Column=0;
	int MaxNumColumns=1;
	int MaxNumRows=1;
	if (m_MatrixRows)
		memset((void*)m_MatrixRows,0,sizeof(tMatrixRows)*50);
	if (m_MatrixColumns)
		memset((void*)m_MatrixColumns,0,sizeof(tMatrixColumns)*50);

	int textlinestartpos=*length;
	int LineXpos=textlinestartpos;
	
	int i;
	for (i=0;i<m_NumElements;i++)
	{

		tElementStruct *theElement;
		theElement=m_pElementList+i;

		if (theElement->Type==0)  //empty frame
		{
			theElement->X_pos=LineXpos;
			theElement->Y_pos=Ycenterline;
			theElement->Length=ActualSize/3;//ActualSize/3;
			theElement->Above=4*ActualSize/9;//ActualSize/4;
			theElement->Below=4*ActualSize/10;//ActualSize/3;
			if (HQR) {theElement->Above=7*ActualSize/18;theElement->Below=4*ActualSize/10;}
			if (m_StartAsText)
			{
				theElement->Length=ActualSize/2;
				theElement->Above=ActualSize/3;
			}
		}

		
		if ((theElement->Type>0) && (theElement->pElementObject))
		{
			char tmpHQR=HQR;
			if ((i>=startHQR) && (i<=endHQR)) tmpHQR=0;

			theElement->X_pos=LineXpos;
			theElement->Y_pos=Ycenterline;
			theElement->pElementObject->CalculateSize(DC,zoom,&(theElement->Length),&(theElement->Above),&(theElement->Below),i,tmpHQR);
			LineXpos=theElement->X_pos; //because the X_pos can change in previous call
		}

		if (is_index) 
			LineXpos+=theElement->Length+MarginX/2; //whthin index, we make more condensed rendering
		else
			LineXpos+=theElement->Length+MarginX;


		if (((theElement->Type!=2) || (theElement->pElementObject->Data1[0]!=(char)0xFF)) &&
			(theElement->Type!=12) && (theElement->Type!=11))
		if (LineXpos>*length) *length=LineXpos;

		if (((theElement->Type==2) && (theElement->pElementObject->Data1[0]==(char)0xFF)) || (i==m_NumElements-1) || (theElement->Type==11) || (theElement->Type==12))
		{
			int txAbove=0,txBelow=0;

			for (int j=TextlineStart;j<=i;j++)
			{
				tElementStruct *ts=m_pElementList+j;
				int delta_above=(contains_text)?ActualSize/8:0;
				int delta_below=delta_above;
				if (ts->Type==1)
				{
					delta_above=(contains_text)?-ActualSize/16:-ActualSize/16;
					if (ts->pElementObject->Expression1==0) 
						delta_below=(contains_text)?-ActualSize/16:-ActualSize/16;
					else
						delta_below=(contains_text)?ActualSize/3:0;
				}
				if (ts->Type==3)
				{
					if (contains_text) delta_above=ActualSize/4;
				}
				if (ts->Above-delta_above>txAbove) txAbove=ts->Above-delta_above;
				if (ts->Below-delta_below>txBelow) txBelow=ts->Below-delta_below; 
			}

			if (txAbove<2*txBelow/3) txAbove=2*txBelow/3;
			if (txBelow<2*txAbove/3) txBelow=2*txAbove/3;
			if (TextlineStart==TextBeginning) Ycenterline-=txAbove+7*ActualSize/16;
			Ycenterline+=max(1,LastlineBelow+txAbove+7*ActualSize/16);


			for (int j=TextlineStart;j<=i;j++)
			{
				tElementStruct *ts=m_pElementList+j;
				if (ts->Y_pos<Ycenterline) ts->Y_pos=Ycenterline;

				if (ts->Type==1) 
				{
					if (ts->Y_pos-ts->Above-MarginY<-*above) *above=ts->Above+MarginY;
					if (ts->pElementObject->Expression1==NULL)
					{
						if (ts->Y_pos+ts->Below+MarginY>*below) *below=ts->Y_pos+ts->Below+MarginY;
					}
					else
					{
						if (ts->Y_pos+ts->Below>*below) *below=ts->Y_pos+ts->Below;
					}
				}
				else 
				{
					if (ts->Y_pos-ts->Above<-*above) *above=ts->Above;
					if (ts->Y_pos+ts->Below>*below) *below=ts->Y_pos+ts->Below;
				}
				if (ts->pElementObject)
				{
					if (m_ParenthesesAbove<ts->pElementObject->ParenthesesAbove-ts->Y_pos) m_ParenthesesAbove=ts->pElementObject->ParenthesesAbove-ts->Y_pos;
					if (m_ParenthesesBelow<ts->pElementObject->ParenthesesBelow+ts->Y_pos) m_ParenthesesBelow=ts->pElementObject->ParenthesesBelow+ts->Y_pos;
				}
			}
			

			LastlineBelow=txBelow;
			if (theElement->Type==2) TextlineStart=i+1;
			LineXpos=textlinestartpos;
			//xposerror=0;
		}

		if ((theElement->Type==11) || (theElement->Type==12) || (i==m_NumElements-1))  //Matrix horizontal and vertical spacer
		{
			if (((this->m_pPaternalExpression) || (i<m_NumElements-1) || (Row) || (Column))
				&& (TextlineStart!=TextBeginning))
			{
				//center align text verticaly (if not simple text at document level)
				int delta=(*below-*above)/2;
				for (int j=TextBeginning;j<=i;j++)
					(m_pElementList+j)->Y_pos-=delta;
				*below-=delta;
				*above+=delta;
				m_ParenthesesAbove+=delta;
				m_ParenthesesBelow-=delta;
			}

			//aligning text center-left-right
			int LineStart=TextBeginning;
			for (int j=TextBeginning;j<=i;j++)
			{
				if ((((m_pElementList+j)->Type==2) && ((m_pElementList+j)->pElementObject->Data1[0]==(char)0xFF)) || (j==i))
				{
					int EndX=(m_pElementList+j)->X_pos+(m_pElementList+j)->Length;
					if (j)
					if ((((m_pElementList+j)->Type==2) && ((m_pElementList+j)->pElementObject->Data1[0]==(char)0xFF)) ||
						((m_pElementList+j)->Type==11) ||
						((m_pElementList+j)->Type==12))
						EndX=(m_pElementList+j-1)->X_pos+(m_pElementList+j-1)->Length;
					int align=this->m_Alignment;
					int delta=0;
					tCellAttributes attrib;
					if (GetCellAttributes(Row,Column,&attrib))
					{
						if (*attrib.alignment=='l') align=1;
						if (*attrib.alignment=='c') align=0;
						if (*attrib.alignment=='r') align=2;
					}
					if (align==0) delta=(*length-EndX-MarginX)/2; //center alignmet
					if (align==2) delta=*length-EndX-MarginX; //right alignment
					for (int k=LineStart;k<=j;k++)
						(m_pElementList+k)->X_pos+=delta;
					LineStart=j+1;
				}
			}

			if ((theElement->Type==11) || (theElement->Type==12))
			{
				if (m_MatrixRows==NULL) m_MatrixRows=(tMatrixRows*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,50*sizeof(tMatrixRows));
				if (m_MatrixColumns==NULL) m_MatrixColumns=(tMatrixColumns*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,50*sizeof(tMatrixColumns));
			
				if ((HQR) && (m_pPaternalExpression) && (!is_matrix)) 
				{
					if (m_ParenthesesFlags&0x81) 
						*length-=MarginX-(PrecisionMarginX+26)/256;
					else
						*length-=MarginX-MarginX/4;
				}

				//if (HQR) *length-=MarginX;
				if (m_MatrixRows[Row].above<*above) m_MatrixRows[Row].above=*above;
				if (m_MatrixRows[Row].below<*below) m_MatrixRows[Row].below=*below;
				if (m_MatrixColumns[Column].length<*length) m_MatrixColumns[Column].length=*length;
				*length=MarginX;
				if ((HQR)&&(m_pPaternalExpression)&&(!is_matrix)) {*length=MarginX/4;if (m_ParenthesesFlags&0x81) *length=(PrecisionMarginX+26)/256;}

				*above=0;*below=0;
				TextlineStart=i+1;
				TextBeginning=i+1;
				Ycenterline=0;
				textlinestartpos=*length;
				LineXpos=textlinestartpos;
				//xposerror=0;
				LastlineBelow=0;
				//Column++;
				if (theElement->Type==12)
				{
					if (Column>MaxNumColumns) MaxNumColumns=Column;
					if (i<m_NumElements-1)
					{
						Column=0;
						Row++;
					}
				}
				else
					Column++;
			}
		}
	}

	if ((HQR) && (m_pPaternalExpression) && (!is_matrix)) 
	{
		if (m_ParenthesesFlags&0x81) 
			*length-=MarginX-(PrecisionMarginX+26)/256;
		else
			*length-=MarginX-MarginX/4;
	}



	/*{
	if (xposerror>64) (*length)++;
	if (xposerror<-64) if ((*length)>0) (*length)--;
	}*/

	if ((Column==0) && (Row==0)) goto CalculateSize_DrawParentheses;

	//the following part of code is only for matrices

	//if (HQR) *length-=MarginX;
	if (m_MatrixRows[Row].above<*above) m_MatrixRows[Row].above=*above;
	if (m_MatrixRows[Row].below<*below) m_MatrixRows[Row].below=*below;
	if (m_MatrixColumns[Column].length<*length) m_MatrixColumns[Column].length=*length;
	if (Column+1>MaxNumColumns) MaxNumColumns=Column+1;
	if (Row+1>MaxNumRows) MaxNumRows=Row+1;

	//okay, now we have calculated size of every element, width of
	//every column,height of every row and number of columns and rows.
	//now continue placing elements into matrix

	Row=0;Column=0;
	int l=MarginX,a=0,b=0;
	int ColumnStart=0;
	int ColumnStartX=MarginX/2;//(HQR)?0:MarginX/2;
	int MatrixHeight=0;
	
	int ggg;
	if (HQR)
		ggg=6*(((zoom>200)?(128*ActualSize/9):(16*ActualSize))-64*MarginY-3)/4;
	else
		ggg=5*(PrecisionMarginY-64*MarginY)/2;
	int ttt=0;
	int ttt2=0;
	for (i=0;i<MaxNumRows;i++) 
	{
		ttt2+=ggg;
		int ccc=(ttt2-ttt)/64;
		m_MatrixRows[i].above+=ccc;
		m_MatrixRows[i].below+=ccc;
		ttt+=ccc*64;
		
		MatrixHeight+=m_MatrixRows[i].above+m_MatrixRows[i].below;
	}

	MatrixHeight+=(MaxNumRows+1)*MarginY;

	int RowStart=0;
	int RowStartY=-(MatrixHeight/2)+m_MatrixRows[0].above+MarginY;
	if (MaxNumRows==1) 
	{
		RowStartY=0;
	}

	m_MaxNumRows=MaxNumRows;
	m_MaxNumColumns=MaxNumColumns;

	for (int i=0;i<m_MaxNumColumns;i++)
		m_MatrixColumns[i].length+=m_MarginX;

	*length=0;
	*above=0;
	*below=0;


	char *prevcellalign=NULL;
	for (i=0;i<=m_NumElements;i++)
	{
		tElementStruct *theElement;
		theElement=m_pElementList+i;

		if ((i==m_NumElements) || (theElement->Type==11) || ((theElement->Type==12) && (i<m_NumElements-1)))
		{
			int j;
			l-=2*MarginX;
			int Delta;
			int align=m_Alignment;
			char *cellalign=NULL;
			if (i<m_NumElements) 
			{
				cellalign=&(theElement->pElementObject->Data1[10]);
				if (theElement->Type==11) prevcellalign=&(theElement->pElementObject->Data1[11]); else prevcellalign=&(theElement->pElementObject->Data1[12]);
			}
			else
				cellalign=prevcellalign;
			if (cellalign)
			{
				if (*cellalign=='l') align=1;
				if (*cellalign=='c') align=0;
				if (*cellalign=='r') align=2;
			}

			if (align==1) Delta=5*MarginX/4;								        //left alignment
			else if (align==2) Delta=(m_MatrixColumns[Column].length-l)-5*MarginX/4;   //right alignment
			else Delta=(m_MatrixColumns[Column].length-l)/2;					//center alignment
			int increment=-MarginX;
			if (HQR) 
			{
				//if (Column==0) increment+=MarginX/2;
				//if (Column==m_MaxNumColumns-1) increment-=MarginX/2;
			}
			int hh=ColumnStartX-(m_pElementList+ColumnStart)->X_pos;
			for (j=ColumnStart;j<i;j++)
			{
				tElementStruct *ts=m_pElementList+j;
				ts->X_pos+=ColumnStartX+Delta+increment;
			}
			m_MatrixColumns[Column].x=ColumnStartX;

			if (i<m_NumElements)
			{
				theElement->X_pos+=ColumnStartX+Delta+increment;
				theElement->Length=0;
				if (theElement->Type==11) ColumnStartX+=(HQR)?(1*MarginX):MarginX;
			}
			ColumnStartX+=m_MatrixColumns[Column].length;
			if (*length<ColumnStartX) *length=ColumnStartX;
			ColumnStart=i+1;
			l=MarginX;
			Column++;
			if ((theElement->Type==11) && (i<m_NumElements)) continue;
		}

		if ((i==m_NumElements) || ((theElement->Type==12) && (i<m_NumElements-1)))
		{
			int j;
			int Delta=0;m_MarginY;
			int hh=RowStartY-(m_pElementList+RowStart)->Y_pos;
			for (j=RowStart;j<i;j++)
			{
				tElementStruct *ts=m_pElementList+j;
				ts->Y_pos+=RowStartY;//hh+Delta;
				if (ts->Type==11) {ts->Above=m_MatrixRows[Row].above;ts->Below=m_MatrixRows[Row].below;}
			}
			if (*above<m_MatrixRows[Row].above-RowStartY) *above=m_MatrixRows[Row].above-RowStartY;
			if (*below<m_MatrixRows[Row].below+RowStartY) *below=m_MatrixRows[Row].below+RowStartY;

			m_MatrixRows[Row].y=RowStartY;

			if (i<m_NumElements)
			{
				theElement->Length=0;
				theElement->Y_pos+=RowStartY;
				theElement->Above=m_MatrixRows[Row].above;
				theElement->Below=m_MatrixRows[Row].below;
				RowStartY+=m_MatrixRows[Row].below+MarginY;
				RowStart=i+1;
				ColumnStartX=MarginX/2;//(HQR)?0:MarginX/2;
				Column=0;
				a=0;b=0;
				Row++;
				RowStartY+=m_MatrixRows[Row].above;
				continue;
			}
			else break;
		}

		if ((theElement->Type!=12) && (theElement->Type!=11) &&
			((theElement->Type!=2) || (theElement->pElementObject->Data1[0]!=(char)0xFF)))
		if (l<MarginX+theElement->X_pos+theElement->Length) l=MarginX+theElement->X_pos+theElement->Length;

		if (theElement->Type==1)
		{
			if (theElement->pElementObject->Expression2==NULL)
			{
				if (a<theElement->Above+MarginY) a=theElement->Above+MarginY;
			}
			else
			{
				if (a<theElement->Above) a=theElement->Above;
			}
			if ((theElement->pElementObject->Expression1==NULL) && (theElement->pElementObject->Expression3==NULL))
			{
				if (b<theElement->Below+MarginY) b=theElement->Below+MarginY;
			}
			else
			{
				if (b<theElement->Below) b=theElement->Below;
			}
		}
		else
		{
			if (a<theElement->Above) a=theElement->Above;
			if (b<theElement->Below) b=theElement->Below;
		}
	}
	

	if ((MaxNumColumns>1) || (MaxNumRows>1))
	{
		if (!HQR)
		{
			*above+=2*MarginY/3;
			*below+=2*MarginY/3;
			
		}
		*length+=MarginX/2;
		m_ParenthesesAbove=*above;
		m_ParenthesesBelow=*below;
	}

CalculateSize_DrawParentheses:

	if (m_DrawParentheses) 
	{
		//calculate parenthese height
		if (((m_ParenthesesFlags&0x04)==0) && (m_DrawParentheses!='b') && (m_DrawParentheses!='x'))
		{
			//for vertical (standard) parentheses
			/*if (m_ParentheseHeightFactor==0) //large - to cover full height of expression
			{
				m_ParenthesesAbove=*above;
				m_ParenthesesBelow=*below;
			}
			else if (m_ParentheseHeightFactor==1) // medium - to cover only rational numbers (but no margin, exponent and indexes)
			{
				//just use the above calculated size
			} else if (m_ParentheseHeightFactor==2) //forced small parentheses - only the font size
			{
				m_ParenthesesAbove=(9*ActualSize/24);
				m_ParenthesesBelow=(9*ActualSize/24);
				if (m_MaxNumRows>1)
				{
					m_ParenthesesAbove+=-m_MatrixRows[0].y;
					m_ParenthesesBelow+=m_MatrixRows[m_MaxNumRows-1].y;
				}
			}*/

			int tmmp=(int)sqrt(((double)(m_ParenthesesAbove+m_ParenthesesBelow))/ActualSize);
			m_ParentheseWidth=ActualSize/5+tmmp;
			if (m_ParentheseShape=='{') m_ParentheseWidth=ActualSize/4+tmmp;
			if ((m_ParentheseShape=='/') || (m_ParentheseShape=='<')) m_ParentheseWidth=ActualSize/3+2*tmmp;
			if (HQR)
			{
				if (m_ParentheseShape=='(')
					m_ParentheseWidth+=ActualSize/9;
				else
					m_ParentheseWidth+=(ActualSize/20)*2;
				m_ParenthesesAbove+=(ActualSize/16);
				m_ParenthesesBelow+=(ActualSize/16);
			}
		}
		else
		{
			//for horizontal parentheses
			m_ParentheseWidth=ActualSize/5+(*length)/80;
			//if (!m_DontAddParentheseWidth)
			{
				if (!(m_ParenthesesFlags&0x08))
					*above+=m_ParentheseWidth;
				if (!(m_ParenthesesFlags&0x10))
					*below+=m_ParentheseWidth;	
			}
		}

		if (*above<m_ParenthesesAbove) *above=m_ParenthesesAbove;
		if (*below<m_ParenthesesBelow) *below=m_ParenthesesBelow;

		if (((m_ParenthesesFlags&0x04)==0) || (m_DrawParentheses=='b') || 
			(m_DrawParentheses=='x'))
		{
			int ii;
			int deltax=m_ParentheseWidth;
			if ((HQR) && (m_pPaternalExpression==NULL) && (!is_matrix)) deltax-=ActualSize/8;
			if ((!(m_ParenthesesFlags&0x08)) || (m_DrawParentheses=='b') || (m_DrawParentheses=='x'))
			{
				
				for (ii=0;ii<m_NumElements;ii++)
				{
					tElementStruct *ts=m_pElementList+ii;
					ts->X_pos+=deltax;
				}
				if (m_MatrixColumns)
					for (ii=0;ii<m_MaxNumColumns;ii++)
						m_MatrixColumns[ii].x+=deltax;
				*length+=deltax;
			}
			if ((!(m_ParenthesesFlags&0x10)) || (m_DrawParentheses=='b') || (m_DrawParentheses=='x'))
				*length+=deltax;

			

			//if ((HQR==0) && (IsHighQualityRendering))
			//	m_ParentheseWidth+=ActualSize/10;
		}
		if ((HQR) && (m_DrawParentheses)) m_DrawParentheses|=0x80;
	}


	if ( (m_pPaternalExpression==NULL) && (m_MatrixRows))
	{
		int shift=-m_MatrixRows[0].y;//*above-1*ActualSize/3-MarginY;
		for (int i=0;i<m_NumElements;i++)
		{
			tElementStruct *ts=m_pElementList+i;
			ts->Y_pos+=shift;
		}
		for (int i=0;i<this->m_MaxNumRows;i++)
		{
			m_MatrixRows[i].y+=shift;
		}
		this->m_ParenthesesAbove-=shift;
		this->m_ParenthesesBelow+=shift;

		*below+=shift;
		*above-=shift;
	}


	if ((m_IsVertical) && (HQR))
	{
		*above+=ActualSize/8;
		*below+=ActualSize/8;
	}

	m_OverallLength=*length; //store for future use
	m_OverallAbove=*above;
	m_OverallBelow=*below;


	if ((m_IsVertical) && (m_pPaternalExpression==NULL))
	{
		int l=*length;
		*length=*above+*below;
		*above=(unsigned short)(l/2);
		*below=(unsigned short)(l-l/2);
	}



	if (external)
	{
		CalculateSizeReadjust(external,length,above,below);
	}

	}
	catch(...)
	{
		FatalErrorHandling();
	}


	return;
}


void CExpression::CalculateSizeReadjust(short zoom, short *length, short *above, short *below)
{
	*length=((*length)*zoom+HQZMp)/HQZM;
	*above=((*above)*zoom+HQZMp)/HQZM;
	*below=((*below)*zoom+HQZMp)/HQZM;

	if (this->m_MatrixColumns)
	for (int i=0;i<this->m_MaxNumColumns;i++)
	{
		m_MatrixColumns[i].length=(m_MatrixColumns[i].length*zoom+HQZMp)/HQZM;
		m_MatrixColumns[i].x=(m_MatrixColumns[i].x*zoom+HQZMp)/HQZM;
	}
	if (this->m_MatrixRows)
	for (int i=0;i<this->m_MaxNumRows;i++)
	{
		m_MatrixRows[i].above=(m_MatrixRows[i].above*zoom+HQZMp)/HQZM;
		m_MatrixRows[i].below=(m_MatrixRows[i].below*zoom+HQZMp)/HQZM;
		m_MatrixRows[i].y=(m_MatrixRows[i].y*zoom+HQZMp)/HQZM;
	}
	this->m_MarginX=(this->m_MarginX*zoom+HQZMp)/HQZM;
	this->m_MarginY=(this->m_MarginY*zoom+HQZMp)/HQZM;
	this->m_OverallAbove=(m_OverallAbove*zoom+HQZMp)/HQZM;
	this->m_OverallBelow=(m_OverallBelow*zoom+HQZMp)/HQZM;
	this->m_OverallLength=(m_OverallLength*zoom+HQZMp)/HQZM;
	this->m_ParenthesesAbove=(m_ParenthesesAbove*zoom+HQZMp)/HQZM;
	this->m_ParenthesesBelow=(m_ParenthesesBelow*zoom+HQZMp)/HQZM;
	this->m_ParentheseWidth=(m_ParentheseWidth*zoom+HQZMp)/HQZM;
	
	tElementStruct *ts=this->m_pElementList;
	int row=0;
	int col=0;
	for (int i=0;i<m_NumElements;i++,ts++)
	{
		ts->Above=(ts->Above*zoom+HQZMp)/HQZM;
		ts->Below=(ts->Below*zoom+HQZMp)/HQZM;
		ts->Length=(ts->Length*zoom+HQZMp)/HQZM;
		ts->X_pos=(ts->X_pos*zoom+HQZMp)/HQZM;
		ts->Y_pos=(ts->Y_pos*zoom+HQZMp)/HQZM;
		if ((i>0) && (ts->Type==1) && ((ts-1)->Type==1))
		{
			//handling for text that is joined left (like coma, dot ...)
			CElement *el=ts->pElementObject;
			if ((el->m_Text==2) || (el->m_Text==3))
			{
				CElement *pel=(ts-1)->pElementObject;
				ts->X_pos=(ts-1)->X_pos+pel->Data3[strlen(pel->Data1)]+(m_MarginX/8);
			}
		}
		short l,a,b;
		tCellAttributes attr;
		if (((this->m_MaxNumColumns==1) && (this->m_MaxNumRows==1)) || 
			(this->GetCellAttributes(row,col,&attr)==0))
			attr.alignment=((this->m_Alignment==0)?"c":((this->m_Alignment==1)?"l":"r"));

		if (ts->pElementObject)
			((CElement*)ts->pElementObject)->CalculateSizeReadjust(zoom,&l,&a,&b,*attr.alignment);

		if (ts->Type==11) col++;
		if (ts->Type==12) {col=0;row++;}

	}
}


CBitmap *cursor_bitmap;
//paints the expression - the expression must be already prepared for displaying (by call to CalculateSize)
//this function must be fast!!
void CExpression::PaintExpression(CDC * DC, short zoom, short X, short Y,RECT *ClipReg, int color)
{
	try
	{
	if (zoom<5) zoom=5;
	if ((X<-8000) || (Y<-8000)) return;

	int ActualSize=GetActualFontSize(zoom);

	//determine the color of expression
	if (m_Color!=-1) 
		color=ColorTable[m_Color];
	else if ((m_IsHeadline) && (color==0) && (m_pPaternalExpression==NULL))
		color=RGB(0,128,128);

	//painting yellow shadow (for autocomplete-soruce objects) or blue shadow (when typing indexes or exponents
	if ((AutocompleteSource==this) || ((KeyboardEntryObject==(CObject*)this) && ((KeyboardIndexMode)||(KeyboardExponentMode))))
	if ((KeyboardEntryObject) && (KeyboardEntryBaseObject))
	{
		int l,a,b;
		a=this->m_OverallAbove;
		b=this->m_OverallBelow;
		l=this->m_OverallLength-2*m_MarginX;
		int is_empty=0;
		if (AutocompleteSource)
		{
			if (AutocompleteTriggered) is_empty=1;
			int fade=min(a+b,l)/2;
			fade=min(fade,6);
			for (int ii=0;ii<fade+1;ii++)
			{
				int clr;
				
				if (is_empty)
					clr=RGB(255,240+(fade-ii)*2,160+(fade-ii)*8);
				else 
					clr=RGB(255,248+(fade-ii)*1,204+(fade-ii)*3);
				int x=X+ii+m_MarginX/2;
				int y=Y-a-1+ii;
				int len=l-2*ii+m_MarginX;
				int height=a+b+2-2*ii;
				if (ii<fade)
				{
					DC->FillSolidRect(x,y,len,1,clr);
					DC->FillSolidRect(x+len-1,y,1,height,clr);
					DC->FillSolidRect(x,y+height-1,len,1,clr);
					DC->FillSolidRect(x,y,1,height,clr);
				}
				else
					DC->FillSolidRect(x,y,len,height,clr);
			}
			if (!is_empty)
			{
				int w=max(ActualSize/12,1);
				DC->FillSolidRect(X+m_MarginX,Y+b-w,l,w,RGB(255,248,128));
			}
		}
		else
		{
			DC->FillSolidRect(X+m_MarginX,Y-a-1,l,a+b+2,SHADOW_BLUE_COLOR);
		}
	}

	int ActualSize2; 
	if (IsHighQualityRendering) 
	{
		ActualSize2=ActualSize/4;
		if (ActualSize2==0) ActualSize2=1;
	}
	else 
		ActualSize2=ActualSize/3;


	CBitmap *cb=NULL;
	CDC *orgDC=NULL;
	int orgX=X;
	int orgY=Y;
	if (m_pPaternalExpression==NULL)
	{
		if (m_IsVertical)
		{
			orgDC=DC;
			DC=new CDC();
			CDC *ldc=theApp.m_pMainWnd->GetDC();
			DC->CreateCompatibleDC(ldc/*orgDC*/); //IMPORTANT - what DC should be used? Printer or screen? For doPDF it works with screen DC.
			theApp.m_pMainWnd->ReleaseDC(ldc);
			cb=new CBitmap();
			cb->CreateCompatibleBitmap(orgDC,m_OverallLength,m_OverallAbove+m_OverallBelow);
			DC->SelectObject(cb);
			DC->FillSolidRect(0,0,m_OverallLength,m_OverallAbove+m_OverallBelow,RGB(255,255,255));
			X=0;
			Y=m_OverallAbove;
			ClipReg=NULL;
		}

		//we are going to set some DC properties
		DC->SetBkMode(TRANSPARENT);
		DC->SetTextAlign(TA_BASELINE);
	}
	else if (FrameSelections)
	{
		//paint frame around selection ( if is selected or is keyboard entry mode)
		if ((m_Selection==1) || (m_Selection==m_NumElements+1) || 
			((m_IsKeyboardEntry==1) && (m_KeyboardCursorPos==0) && ((m_pElementList+m_IsKeyboardEntry-1)->Type==1)) || 
			((m_IsKeyboardEntry==m_NumElements) && (m_NumElements) && ((m_pElementList+m_IsKeyboardEntry-1)->Type==1) && ((m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data1[m_KeyboardCursorPos]==0)))
		{
			//finding paternal object, if exists
			int is_pater_object_selected=0;
			tElementStruct *ts=NULL;
			CExpression *exp=this;
			int corr=0;

			int is_cursor_at_end=0;
			if ((m_NumElements==m_IsKeyboardEntry) && (m_IsKeyboardEntry>0) && (m_KeyboardCursorPos>=0) && (m_KeyboardCursorPos<=23))
				if ((m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data1[m_KeyboardCursorPos]==0) is_cursor_at_end=1;

			if ((this->m_pPaternalElement) && (this->m_pPaternalElement->IsDifferential(1)) && (this->m_pPaternalExpression->m_pPaternalElement))
			{
				//we are transferring to the parent object of the differential //BABA2
				exp=this->m_pPaternalExpression;
				tElementStruct *ts=exp->GetElementStruct(this->m_pPaternalElement);
				if (ts)
				{
					corr=ts->X_pos+ts->pElementObject->E1_posX;
					if (ts-exp->m_pElementList<exp->m_NumElements-1) is_cursor_at_end=0;
				}
			}
		
			ts=exp->m_pPaternalExpression->m_pElementList+exp->m_pPaternalElement->GetPaternalPosition();
			if (ts->IsSelected) is_pater_object_selected=1;
			
			int Selection=exp->m_Selection;
			int IsKeyboardEntry=exp->m_IsKeyboardEntry;
			int NumElements=exp->m_NumElements;
			int KeyboardCursorPos=exp->m_KeyboardCursorPos;
			char ParenthesesFlags=exp->m_ParenthesesFlags;
			tElementStruct *pElementList=exp->m_pElementList;

			if ((is_pater_object_selected==0) && (ts) && 
				((!exp->m_DrawParentheses) || (ParenthesesFlags&0x18)) && (ts->pElementObject->Expression1==((CObject*)exp)))
			{
				if (((ts->Type==3) && ((Selection==1) || ((IsKeyboardEntry==1) && (KeyboardCursorPos==0)))) ||
					((ts->Type==3) && (NumElements<=2) && (pElementList->Type==6) && ((Selection==NumElements+1) || ((IsKeyboardEntry==NumElements) && ((pElementList+IsKeyboardEntry-1)->pElementObject->Data1[0]==0)))) ||
					((ts->Type==6) && (ts->pElementObject->IsDifferential(1)==0) && ((Selection==NumElements+1) || (is_cursor_at_end))) ||
					((ts->Type==4) && (ts->pElementObject->Data1[0]=='d') && ((Selection==NumElements+1) || (is_cursor_at_end))) ||
					((ts->Type==7) && (ts->pElementObject->Data1[0]!='/') && ((Selection==NumElements+1) || (is_cursor_at_end))) ||
					((ts->Type==7) && (ts->pElementObject->Data1[0]=='/') && ((Selection==1) || ((IsKeyboardEntry==1) && (KeyboardCursorPos==0)))) ||
					((ts->Type==5) && (ParenthesesFlags&0x10) && ((Selection==NumElements+1) || (is_cursor_at_end))) ||
					((ts->Type==5) && (ParenthesesFlags&0x08) && ((Selection==1) || ((IsKeyboardEntry==1) && (KeyboardCursorPos==0)))) ||
					((ts->Type==9) && ((Selection==1) || ((IsKeyboardEntry==1) && (KeyboardCursorPos==0)))) )
				{
					int X1,Y1,X2,Y2;

					CPen pen(PS_DOT,1,RGB(176,176,240));
					DC->SelectObject(pen);
					
					//now we are ploting the rectangle frame around this expression
					X1=X-corr-ActualSize/10;
					Y1=Y-exp->m_OverallAbove-ActualSize/16;
					X2=X+exp->m_OverallLength-corr+((IsHighQualityRendering)?ActualSize/8:0);
					Y2=Y+exp->m_OverallBelow;
					int cc=zoom/200+1;
					X1+=cc;X2-=cc;
					Y1+=cc;Y2-=cc;
					int X3=X2;
					int X4=X2;
					int Y3=Y1;
					int Y4=Y1;

					if (ts->Type==3)
					{
						X3=min(X-ts->pElementObject->E1_posX+ts->pElementObject->E2_posX,X3);
						X4=min(X3+ts->pElementObject->E2_length,X4);
						Y3=max(Y-ts->pElementObject->E1_posY+ts->pElementObject->E2_posY+ts->pElementObject->E2_below,Y3);
						if (X2<=X4) Y4=Y3;
						X3+=cc;X4+=cc;
						Y3+=cc;Y4+=cc;
					}

					DC->MoveTo(X2,Y2);
					DC->LineTo(X1,Y2);
					DC->LineTo(X1,Y1);
					DC->LineTo(X3,Y1);
					DC->LineTo(X3,Y3);
					DC->LineTo(X4,Y3);
					DC->LineTo(X4,Y4);
					DC->LineTo(X2,Y4);
					DC->LineTo(X2,Y2);
					DC->SelectObject(GetStockObject(BLACK_PEN));
				}
			}
		}
	}


	//the main loop for painting
	char LastDecoration=m_pElementList->Decoration;
	short LastDecorationElement=0;
	tElementStruct *theElement=m_pElementList;
	for (int i=0;i<m_NumElements;i++,theElement++)
	{
		if ((((theElement->IsSelected) || ((theElement->Type==5) && (((CExpression*)theElement->pElementObject->Expression1)->m_ParenthesesSelected)))
			&& ((TouchMouseMode>1) || ((GetKeyState(VK_SHIFT)&0xFFFE) && (DisableMultitouch==0)))) || 
			(theElement->IsSelected==2))//painting blue-hue behind selected elements
		{
			int a=theElement->Above;
			int b=theElement->Below;
			int l=theElement->Length;
			if (a<ActualSize/2) a=ActualSize/2;
			if (b<ActualSize/2) b=ActualSize/2;
			l+=m_MarginX;
			DC->FillSolidRect(X+theElement->X_pos-m_MarginX/2,Y+theElement->Y_pos-a,l,a+b,RGB(240,240,255));
		}

		if (theElement->Type==0)  //empty frame
		{	
			if (!PrintRendering)
			{
				if ((m_StartAsText) && (i==0) && (m_MaxNumRows==1) && (m_MaxNumColumns==1) && 
					((this->m_pPaternalElement==NULL) || (this->m_pPaternalElement->m_Type==5)))
				{
					DC->SelectObject(GetFontFromPool(1,0,1,ActualSize));
					DC->SetTextColor((theElement->IsSelected)?BLUE_COLOR:color);
					DC->TextOut(X+theElement->X_pos,Y+theElement->Y_pos+ActualSize/3,"T");
				}
				else
				{
					int paint=1;
					if ((this->m_pPaternalElement) && 
						(this->m_pPaternalElement->m_Type==7) && 
						(theElement->IsSelected==0) && (this->m_Selection==0) &&
						(this->m_pPaternalElement->Expression2==(CObject*)this) &&
						(this->m_pElementList->Type==0) && (this->m_NumElements==1) && 
						(this->m_pPaternalElement->Expression3!=KeyboardEntryObject) &&
						(((CExpression*)this->m_pPaternalElement->Expression3)->m_pElementList->Type))
						paint=0; //for signa or integral signs, no upper limit will be desplayed if empty
					if (paint) 
					{
						POINT p[5];
						int CLR=PALE_RGB(color);
						DC->SelectObject(GetPenFromPool((ActualSize<9)?1:0,(theElement->IsSelected)?1:0,CLR));
						p[0].x=X+theElement->X_pos;						p[0].y=Y+theElement->Y_pos-3*theElement->Above/5-ActualSize/20;
						p[1].x=X+theElement->X_pos+theElement->Length;	p[1].y=p[0].y;
						p[2].x=p[1].x;									p[2].y=Y+theElement->Y_pos+7*theElement->Below/8-ActualSize/20;
						p[3].x=p[0].x;									p[3].y=p[2].y;
						p[4].x=p[0].x;									p[4].y=p[0].y;
						DC->Polyline(p,5);
					}
				}
			}
		}
		else //if (theElement->Type>0)
		{
			if ((ClipReg==NULL) ||
				((X+theElement->X_pos<=ClipReg->right+32) && (X+theElement->X_pos+theElement->Length>=ClipReg->left-32) &&
				(Y+theElement->Y_pos-theElement->Above<=ClipReg->bottom+32) && (Y+theElement->Y_pos+theElement->Below>=ClipReg->top-32)))
			{
				theElement->pElementObject->PaintExpression(DC,zoom,X+theElement->X_pos,Y+theElement->Y_pos,theElement->IsSelected,ActualSize,ClipReg,color);
			}
		}

		//go paint decoration
		if (theElement->Decoration!=LastDecoration)
		{
			if (LastDecoration)
				PaintDecoration(DC,zoom,X,Y,LastDecorationElement,i,LastDecoration,color);
			LastDecoration=theElement->Decoration;
			LastDecorationElement=i;
		}

		//paint insertion point
		if (m_Selection)
		{
			int Xpos;
			int Ypos=Y+theElement->Y_pos-ActualSize2-ActualSize/11+ActualSize/24-ActualSize2/6-1;
			int width=max((ActualSize+12)/16,2);
			int height=(5*ActualSize2+1)/2+ActualSize/16+1;
			int do_green;

			if ((i==m_NumElements-1) && (m_Selection-1==m_NumElements))
			{
				//the last one
				do_green=this->DetermineInsertionPointType(m_NumElements);
				Xpos=X+theElement->X_pos+theElement->Length+((do_green)?10*m_MarginX/8:m_MarginX*2/3)-width/2;// /*-ActualSize/20*/-((ActualSize<=20)?1:0);
				
				if (theElement->pElementObject)
				if ((theElement)->pElementObject->Data2[0]&0x02) Xpos+=(ActualSize+8)/32; //if the previous character is italic, then move insertion point position a bit to the right
				
				if (IsDrawingMode)
					DC->FillSolidRect(Xpos+width/4,Ypos,width/2,height,PALE_RGB((do_green)?GREEN_COLOR:BLUE_COLOR));
				else
					DC->FillSolidRect(Xpos,Ypos,width,height,(do_green)?GREEN_COLOR:BLUE_COLOR);
			}
			else if (m_Selection-1==i)
			{
				//all the others
				do_green=this->DetermineInsertionPointType(m_Selection-1);
				if ((i==0) || (((theElement-1)->Type==2) && ((theElement-1)->pElementObject->Data1[0]==(char)0xFF)) ||
					((theElement-1)->Type==11) || ((theElement-1)->Type==12))
				{
					//first in the line or matrix/table cell
					Xpos=X+theElement->X_pos-((do_green)?m_MarginX:m_MarginX*2/3)-width/2;
					if (Xpos<X-width/2) Xpos=X-width/2;
				}
				else if ((theElement->Type==11) || (theElement->Type==12) || ((theElement->Type==2) && (theElement->pElementObject->Data1[0]==(char)0xFF)))
				{
					//the last in the line or matrix/table cell
					Xpos=X+(theElement-1)->X_pos+(theElement-1)->Length+((do_green)?10*m_MarginX/8:m_MarginX*2/3)-width/2;
				}
				else
				{
					int delta=width/2;//ActualSize/20;
					Xpos=X+(theElement->X_pos+(theElement-1)->X_pos+(theElement-1)->Length)/2-width/2;
					if ((theElement-1)->pElementObject->Data2[0]&0x02) Xpos+=(ActualSize+8)/32; //if the previous character is italic, then move insertion point position a bit to the right
				}
				if (IsDrawingMode)
					DC->FillSolidRect(Xpos+width/4,Ypos,width/2,height,PALE_RGB((do_green)?GREEN_COLOR:BLUE_COLOR));
				else
					DC->FillSolidRect(Xpos,Ypos,width,height,(do_green)?GREEN_COLOR:BLUE_COLOR);
			}
		}

		//paint cursor (the blinking cursor used in keyboard entry mode)
		if (m_IsKeyboardEntry-1==i)
		{
			int CPos=0;
			if (theElement->pElementObject) CPos=theElement->pElementObject->Data3[m_KeyboardCursorPos];
			if (((m_KeyboardCursorPos>0) && (theElement->pElementObject->Data2[m_KeyboardCursorPos-1]&0x02)) ||
				((m_KeyboardCursorPos==0) && (m_IsKeyboardEntry>1) && ((theElement-1)->pElementObject->Data2[0]&0x02))) 
				CPos+=(ActualSize+8)/32;
			
			if (theElement->Type==6)
			{
				CSize cz;
				cz=DC->GetTextExtent(theElement->pElementObject->Data1,m_KeyboardCursorPos);
				CPos=cz.cx;
			}
			int do_green;
			if (theElement->Type==1)
				do_green=theElement->pElementObject->m_Text;
			else
				do_green=this->DetermineInsertionPointType(m_IsKeyboardEntry);

			if ((do_green!=TextControlboxMode) && ((IsDrawingMode==0) || (TextControlboxMode!=-1)))
			{
				//repainting the text controlbox
				if (TextControlboxMode==-1) {Toolbox->AdjustPosition();Toolbox->InvalidateRect(NULL,0);} else Toolbox->PaintTextcontrolbox(NULL);
				TextControlboxMode=do_green;
			}

			int hhh=2*ActualSize2+2+ActualSize/10;
			int pY=Y+theElement->Y_pos-ActualSize2-1-ActualSize/10;
			if (IsHighQualityRendering) {hhh+=ActualSize/12;}
			int www=max(2*ActualSize/5,1)-ActualSize/32;
			int pX=X+theElement->X_pos+CPos-2*ActualSize/10+ActualSize/32;
			if ((theElement->Type==1) && (theElement->pElementObject->Data1[0]==0) && (!IsWindowOutOfFocus))
			{
				//adds some hue (blue/green) behind the blinking cursor when the variable is empty
				CDC tempdc;
				tempdc.CreateCompatibleDC(DC);
				tempdc.SelectObject(cursor_bitmap);
				if (cursor_bitmap==NULL)
				{
					cursor_bitmap=new CBitmap();
					cursor_bitmap->CreateCompatibleBitmap(DC,130,260);
				}
				tempdc.SelectObject(cursor_bitmap);
				
				tempdc.FillSolidRect(0,0,www,hhh,do_green?RGB(228,255,228):RGB(240,240,255));
				tempdc.TransparentBlt(0,0,www,hhh,DC,pX,pY,www,hhh,RGB(255,255,255));
				DC->BitBlt(pX,pY, www,hhh,&tempdc,0,0,SRCCOPY);
			}

			if ((CursorBlinkState) || (IsWindowOutOfFocus))
			{
				int cw=max((ActualSize+12)/16,2);
				int clr=(do_green)?(GREEN_COLOR):(BLUE_COLOR);
				if (IsWindowOutOfFocus) clr=PALE_RGB(PALE_RGB(clr));
				DC->FillSolidRect(X+theElement->X_pos+CPos-cw/2,
								  pY,
								  cw,
								  hhh,clr);
			}
			if ((IsTextContained(i,1)) && (m_MaxNumColumns==1) && (m_MaxNumRows==1))
			{
				//painting a small sign below the cursor to inform the user that the Enter key would wrap the line
				DWORD clr=PALE_RGB((do_green)?(GREEN_COLOR):(BLUE_COLOR));
				int width=max(ActualSize/24,1);
				int ttt=0;if (IsHighQualityRendering) ttt=ActualSize/8;
				DC->FillSolidRect(X+theElement->X_pos+CPos+ActualSize2/4,
						  Y+theElement->Y_pos+ActualSize2+ActualSize2/6+ttt,
						  width,ActualSize2/3,clr);
				DC->FillSolidRect(X+theElement->X_pos+CPos+ActualSize2/4-ActualSize2/2,
						  Y+theElement->Y_pos+ActualSize2+ActualSize2/6+ActualSize2/3+ttt,
						  ActualSize2/2+max(ActualSize/24,1),width,clr);
			}

			if ((m_NumElements==1)&&(m_pElementList->Type==1)&&(m_pElementList->pElementObject->Data1[0]==0)&&
				(m_pPaternalExpression==NULL) && ((this->m_ParenthesesFlags&0x81)==0))
			{
				//paint frame around blinking cursor when the expression is empty
				DWORD clr=(do_green)?RGB(132,216,132):RGB(132,132,255);
				if (IsWindowOutOfFocus) clr=PALE_RGB(clr);

				CPen pen(PS_DOT,1,clr);
				DC->SelectObject(pen);
				int tmp=(IsHighQualityRendering)?-1:1;
				int x1=pX;
				int y1=pY+hhh-1;
				int x2=pX+www-1;
				int y2=pY;

				DC->MoveTo(x1,y1);
				DC->LineTo(x2,y1);
				DC->MoveTo(x2,y2);
				DC->LineTo(x2,y1);
				DC->MoveTo(x2,y2);
				DC->LineTo(x1,y2);
				DC->LineTo(x1,y1);
				DC->SetPixel(x1,y1,clr);
				DC->SetPixel(x1,y2,clr);
				DC->SetPixel(x2,y1,clr);
				DC->SetPixel(x2,y2,clr);
			}
		}
	}

	//go paint decoration
	if (LastDecoration)
	{
		PaintDecoration(DC,zoom,X,Y,LastDecorationElement,m_NumElements,LastDecoration,color);
	}

	//matrix insertion points 
	//also drawing table border lines
	if ((m_MatrixColumns) && (m_MatrixRows))
	{
		int Xpositions[90];
		int Ypositions[90];

		for (int i=0;i<=m_MaxNumColumns;i++)
		{
			int xx;
			if (i<m_MaxNumColumns)
			{
				int lx;
				if (i>0)
					lx=m_MatrixColumns[i-1].x+m_MatrixColumns[i-1].length;
				else
					lx=m_MatrixColumns[i].x-m_MarginX;
				xx=X+(m_MatrixColumns[i].x+lx)/2; 
			}
			else 
				xx=X+m_MatrixColumns[m_MaxNumColumns-1].x+m_MatrixColumns[m_MaxNumColumns-1].length+m_MarginX/2;
			Xpositions[i]=xx-ActualSize/32;
		}
		
		for (int i=0;i<=m_MaxNumRows;i++)
		{
			int yy;
			if (i<m_MaxNumRows) 
			{
				int ly;
				if (i==0)
					ly=m_MatrixRows[i].y-m_MatrixRows[i].above-m_MarginY;
				else
					ly=m_MatrixRows[i-1].y+m_MatrixRows[i-1].below;
				yy=Y+(m_MatrixRows[i].y-m_MatrixRows[i].above+ly)/2; 
			}
			else 
				yy=Y+m_MatrixRows[m_MaxNumRows-1].y+m_MatrixRows[m_MaxNumRows-1].below+m_MarginY/2;
			Ypositions[i]=yy-ActualSize/32;
		}

		for (int i=0;i<=m_MaxNumColumns;i++)
			for (int j=0;j<=m_MaxNumRows;j++)
			{
				int xx=Xpositions[i];
				int yy=Ypositions[j];
				int lenx=(i<m_MaxNumColumns)?Xpositions[i+1]-xx:0;
				int leny=(j<m_MaxNumRows)?Ypositions[j+1]-yy:0;
				int alternate_data=0;
				if ((this->m_IsPointerHover) ||(this==(CExpression*)KeyboardEntryObject))
				{
					DC->FillSolidRect(xx,yy,lenx,max(1,ActualSize/24),RGB(240,240,240)); //painting tiny lines
					DC->FillSolidRect(xx,yy,max(1,ActualSize/24),leny,RGB(240,240,240));
				}

				if ((i<m_MaxNumColumns) || (j<m_MaxNumRows))
				{
					tCellAttributes attrib;
					char horiz=0,vert=0;
					if ((i<m_MaxNumColumns) && (j<m_MaxNumRows))
					{
						if (this->GetCellAttributes(j,i,&attrib))
						{
							horiz=*attrib.top_border;
							vert=*attrib.left_border;
						}
					}
					else if (i==m_MaxNumColumns)
					{
						if (this->GetCellAttributes(j,i-1,&attrib))
						{
							horiz=*attrib.top_border;
							vert=*attrib.right_border;
						}
					}
					else if (j==m_MaxNumRows)
					{
						if (this->GetCellAttributes(j-1,i,&attrib))
						{
							horiz=*attrib.bottom_border;
							vert=*attrib.left_border;
						}
					}
					
					if (horiz=='-') DC->FillSolidRect(xx,yy,lenx,max(1,ActualSize/24),RGB(0,0,0));
					if (horiz=='=') {DC->FillSolidRect(xx,yy-(ActualSize+8)/24,lenx,max(1,ActualSize/24),RGB(0,0,0));DC->FillSolidRect(xx,yy+(ActualSize+8)/24,lenx,max(1,ActualSize/24),RGB(0,0,0));}
					if (vert=='-') DC->FillSolidRect(xx,yy,max(1,ActualSize/24),leny,RGB(0,0,0));
					if (vert=='=') {DC->FillSolidRect(xx-(ActualSize+8)/24,yy,max(1,ActualSize/24),leny,RGB(0,0,0));DC->FillSolidRect(xx+(ActualSize+8)/24,yy,max(1,ActualSize/24),leny,RGB(0,0,0));}
				}
				
				//painting the selected line in blue color
				if ((m_IsRowInsertion) && (m_RowSelection==j))
					DC->FillSolidRect(xx,yy,lenx,max(1,ActualSize/24),BLUE_COLOR);
				if ((m_IsColumnInsertion) && (m_ColumnSelection==i))
					DC->FillSolidRect(xx,yy,max(1,ActualSize/24),leny,BLUE_COLOR);
			}
		if (m_IsMatrixElementSelected)
		{
			//painting light-blue frame around a matrix cell when the whole cell is selected
			int row=0,column=0;
			int painted=0;
			int lw=max(1,ActualSize/24);
			for (int i=0;i<m_NumElements;i++)
			{
				tElementStruct *ts=m_pElementList+i;
				if (ts->Type==11) {painted=0;column++;}
				else if (ts->Type==12) {painted=0;column=0;row++;}
				else if (ts->IsSelected)
				{
					if (!painted)
					{
						int width=max(1,(ActualSize+12)/16);
						DC->FillSolidRect(Xpositions[column]+lw,Ypositions[row]+lw,Xpositions[column+1]-Xpositions[column]-lw,width,SHADOW_BLUE_COLOR2);
						DC->FillSolidRect(Xpositions[column]+lw,Ypositions[row+1]-width,Xpositions[column+1]-Xpositions[column]-lw,width,SHADOW_BLUE_COLOR2);
						DC->FillSolidRect(Xpositions[column]+lw,Ypositions[row]+lw,width,Ypositions[row+1]-Ypositions[row]-lw,SHADOW_BLUE_COLOR2);
						DC->FillSolidRect(Xpositions[column+1]-width,Ypositions[row]+lw,width,Ypositions[row+1]-Ypositions[row]-lw,SHADOW_BLUE_COLOR2);
						painted=1;
					}
				}
			}
		}
	}

	//go paint parentheses if needed
	if (m_DrawParentheses)
	{
		char IsBlue=m_ParenthesesSelected;

		if ((m_ParenthesesFlags&0x04) || (m_DrawParentheses=='b'))
		{
			PaintHorizontalParentheses(DC,zoom,X,Y-m_OverallAbove,X+m_OverallLength,Y+m_OverallBelow,m_ParentheseWidth,m_DrawParentheses,m_ParenthesesFlags,IsBlue,color);
		}
		else
		{	
			int increase=0;
			if (m_OverallAbove)
			{
				increase=m_OverallLength*m_MarginX/4/(m_OverallAbove+m_OverallBelow);
				if (increase>m_MarginX) increase=m_MarginX;
			}
			if ((ShadowSelection) && (IsBlue==1) && (ActualSize>10) && (ActualSize<40))
				PaintParentheses(DC,zoom,X+1,Y-m_ParenthesesAbove-increase/5,X+m_OverallLength+1,Y+m_ParenthesesBelow+increase/2,m_ParentheseWidth,m_DrawParentheses,m_ParenthesesFlags,IsBlue,color);
			PaintParentheses(DC,zoom,X,Y-m_ParenthesesAbove-increase/5,X+m_OverallLength,Y+m_ParenthesesBelow+increase/2,m_ParentheseWidth,m_DrawParentheses,m_ParenthesesFlags,IsBlue,color);
		}
	}

	if ((m_IsVertical) && (m_pPaternalExpression==NULL))
	{
		//TODO: it doesn't want to print vertical text into doPDF (PDF creator)

		//roatating the image to vertical position
		int fast_method=1;
		int bits_per_pixel=orgDC->GetDeviceCaps(BITSPIXEL);
		if (bits_per_pixel%8) fast_method=0;
		int bytes_per_pixel=bits_per_pixel/8;
		if (PrintRendering) fast_method=0;
		unsigned char *bits=NULL;
		if (fast_method)
				bits=(unsigned char*)HeapAlloc(ProcessHeap,0,(m_OverallAbove+m_OverallBelow)*m_OverallLength*bytes_per_pixel);
		if (!bits)
			fast_method=0;
		else
			if (!cb->GetBitmapBits((m_OverallAbove+m_OverallBelow)*m_OverallLength*bytes_per_pixel,bits)) 
			{
				fast_method=0;
				HeapFree(ProcessHeap,0,bits);
			}

		if (fast_method)
		{
			unsigned char *bits2=(unsigned char*)HeapAlloc(ProcessHeap,0,(m_OverallAbove+m_OverallBelow)*m_OverallLength*bytes_per_pixel);
			if (bits2)
			{
				int line_size2=bytes_per_pixel*(m_OverallAbove+m_OverallBelow);
				//if (line_size2%2) line_size2++; //ist this true - mst be rounded to 16 bits?
				int line_size=bytes_per_pixel*m_OverallLength;
				//if (line_size%2) line_size++; //is this true - must be rounded to 16 bits?

				unsigned char *src=bits;
				unsigned char *dst=bits2+(m_OverallLength-1)*line_size2;

				if (bytes_per_pixel==4)
					for (int i=0;i<m_OverallAbove+m_OverallBelow;i++,dst+=m_OverallLength*line_size2+bytes_per_pixel,src=bits+i*line_size)
						for (int j=0;j<m_OverallLength;j++,src+=bytes_per_pixel,dst-=line_size2)
							*((unsigned int*)dst)=*((unsigned int*)src);
				if (bytes_per_pixel==3)
					for (int i=0;i<m_OverallAbove+m_OverallBelow;i++,dst+=m_OverallLength*line_size2+bytes_per_pixel,src=bits+i*line_size)
						for (int j=0;j<m_OverallLength;j++,src+=bytes_per_pixel,dst-=line_size2)
						{
							*((unsigned short*)dst)=*((unsigned short*)src);
							*((unsigned char*)(dst+2))=*((unsigned char*)(src+2));
						}
				if (bytes_per_pixel==2)
					for (int i=0;i<m_OverallAbove+m_OverallBelow;i++,dst+=m_OverallLength*line_size2+bytes_per_pixel,src=bits+i*line_size)
						for (int j=0;j<m_OverallLength;j++,src+=bytes_per_pixel,dst-=line_size2)
							*((unsigned short*)dst)=*((unsigned short*)src);
				if (bytes_per_pixel==1)
					for (int i=0;i<m_OverallAbove+m_OverallBelow;i++,dst+=m_OverallLength*line_size2+bytes_per_pixel,src=bits+i*line_size)
						for (int j=0;j<m_OverallLength;j++,src+=bytes_per_pixel,dst-=line_size2)
							*((unsigned char*)dst)=*((unsigned char*)src);

				
				CBitmap cb2;
				cb2.CreateCompatibleBitmap(orgDC,(m_OverallAbove+m_OverallBelow),m_OverallLength);
				cb2.SetBitmapBits((m_OverallAbove+m_OverallBelow)*m_OverallLength*bytes_per_pixel,bits2);
				DC->SelectObject(cb2);
				orgDC->TransparentBlt(orgX,orgY-m_OverallLength/2,m_OverallAbove+m_OverallBelow,m_OverallLength,DC,0,0,m_OverallAbove+m_OverallBelow,m_OverallLength,RGB(255,255,255));
				HeapFree(ProcessHeap,0,bits2);
			}
			HeapFree(ProcessHeap,0,bits);
		}
		else
		{
			//unsuported bits-per-pixel resolution - do it the slow way - pixel by pixel
			orgY-=m_OverallLength/2;
			for (int i=0;i<m_OverallAbove+m_OverallBelow;i++)
			{
				int tmp=m_OverallLength-1;
				for (int j=0;j<m_OverallLength;j++)
				{
					int clr=DC->GetPixel(tmp,i);
					if (clr!=RGB(255,255,255))
					{
						orgDC->SetPixelV(orgX,orgY+j,clr);
					}
					tmp--;
				}
				orgX++;
			}
		}
		DC->DeleteDC();
		delete DC;
		cb->DeleteObject();
		delete cb;
	}
	}
	catch(...)
	{
		FatalErrorHandling();
	}
}

short CExpression::GetActualFontSize(short zoom)
{
	return (short)(((int)zoom*(int)m_FontSize*20+3000)/10000);
}


int CExpression::PaintParentheses(CDC * DC, short zoom, short X1, short Y1, short X2, short Y2, short ParentheseWidth, char Type,short data,char IsBlue,int color)
{
	short tmp;
	int HQPenWidth=0;
	int PenWidth;
	int ActualSize=GetActualFontSize(zoom);

	if (X2<X1) {tmp=X2;X2=X1;X1=tmp;}
	if (Y2<Y1) {tmp=Y2;Y2=Y1;Y1=tmp;}

	char HQR=IsHighQualityRendering;
	if (HQR)
	{
		if ((Type&0x80)==0) ParentheseWidth=11*ParentheseWidth/8; //when expression is edited in presentation mode
		Y1+=ActualSize/20;
		Y2-=ActualSize/20;
		ParentheseWidth-=2*(ActualSize/20);

		Type=Type&0x7F;
		if (Type=='{') HQPenWidth=7*ParentheseWidth/8;
		else if ((Type=='/') || (Type=='<')) HQPenWidth=ParentheseWidth*5/8;
		else HQPenWidth=9*ParentheseWidth/8;
		if (HQPenWidth<1) HQPenWidth=1;
	}

	Type=Type&0x7F;
	if (Type=='{') PenWidth=7*ParentheseWidth/24;
	else if ((Type=='/') || (Type=='<')) PenWidth=ParentheseWidth*5/24;
	else PenWidth=ParentheseWidth/3;
	if (PenWidth<1) PenWidth=1;

	int PaintLeft=1;
	int PaintRight=1;
	if (data&0x08) PaintLeft=0;
	if (data&0x10) PaintRight=0;

	CMainFrame *mf=(CMainFrame*)theApp.m_pMainWnd;
	HPEN pen=GetPenFromPool(PenWidth,IsBlue,color);
	DC->SelectObject(pen);

	if ((Type=='(') || (Type=='l') || (Type=='r'))
	{
		ActualSize=3*ActualSize/2;
		if ((Y2-Y1)<ActualSize) ActualSize=(Y2-Y1);

		if ((!HQR) || ((ActualSize<18) && (IsHalftoneRendering==0)))
		{
			int half=ActualSize/2;
			int bit=ParentheseWidth/4;
			X1+=bit;
			X2-=bit;
			ParentheseWidth-=bit;
			if ((PaintLeft) && ((Type=='(') || (Type=='l')))
			{
				if (Y2-Y1==ActualSize)
					DC->Arc(X1,Y1,X1+ParentheseWidth*2,Y2,  X1+ParentheseWidth,Y1,X1+ParentheseWidth+1,Y2+100);
				else
				{
					DC->Arc(X1,Y1,X1+ParentheseWidth*2,Y1+ActualSize,  X1+ParentheseWidth,Y1,X1,Y1+half);
					DC->MoveTo(X1,Y1+half-1);
					DC->LineTo(X1,Y2-half);
					DC->Arc(X1,Y2-ActualSize,X1+ParentheseWidth*2,Y2,  X1,Y2-half,X1+ParentheseWidth+1,Y2+100);
				}
			}
			if ((PaintRight)&& ((Type=='(') || (Type=='r')))
			{
				if (Y2-Y1==ActualSize)
					DC->Arc(X2-ParentheseWidth*2,Y1,X2,Y2,X2-ParentheseWidth+1,Y2+100,X2-ParentheseWidth-1,Y1-100);
				else
				{
					DC->Arc(X2-ParentheseWidth*2,Y1,X2,Y1+ActualSize,  X2,Y1+half,X2-ParentheseWidth-1,Y1-100);
					DC->MoveTo(X2,Y1+half-1);
					DC->LineTo(X2,Y2-half);
					DC->Arc(X2-ParentheseWidth*2,Y2-ActualSize,X2,Y2,  X2-ParentheseWidth+1,Y2+100,X2,Y2-half);
				}
			}
			if (Type=='(') return 1;
		}
		else
		{
			int H=(Y2-Y1)*4;
			int i;
			mf->StartMyPainting(DC,ParentheseWidth*4,0,(Y2-Y1)*4,color);
			for (i=0;i<=HQPenWidth;i++)
			{
				mf->MyArc(DC,i,0,ParentheseWidth*8-i,ActualSize*4,  ParentheseWidth*4,0,0,ActualSize*2,IsBlue);
				mf->MyMoveTo(DC,i,ActualSize*2-1);
				mf->MyLineTo(DC,i,H-ActualSize*2,IsBlue);
				mf->MyArc(DC,i,H-ActualSize*4,ParentheseWidth*8-i,H, 0,H-ActualSize*2,ParentheseWidth*4,H,IsBlue);
			}
			mf->MySetPixel(DC,ParentheseWidth*4,H,IsBlue);
			if ((PaintLeft) && ((Type=='(') || (Type=='l'))) mf->EndMyPainting(DC,X1,Y1);
			if ((PaintRight) && ((Type=='(') || (Type=='r'))) mf->EndMyPainting(DC,X2-ParentheseWidth,Y1,0,1);
		}
	}

	if ((Type=='[') || (Type=='l') || (Type=='r') || (Type=='c') || (Type=='f'))
	{
		if ((PaintLeft) && ((Type=='[') || (Type=='r') || (Type=='c') || (Type=='f')))
		{				
			if (Type!='f') DC->FillSolidRect(X1+PenWidth/2,Y1,ParentheseWidth,PenWidth,(IsBlue)?BLUE_COLOR:color);
			DC->FillSolidRect(X1+PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
			if (Type!='c') DC->FillSolidRect(X1+PenWidth/2,Y2-PenWidth,ParentheseWidth,PenWidth,(IsBlue)?BLUE_COLOR:color);
		}
		if ((PaintRight) && ((Type=='[') || (Type=='l') || (Type=='c') || (Type=='f')))
		{
			if (Type!='f') DC->FillSolidRect(X2-ParentheseWidth-PenWidth/2,Y1,ParentheseWidth,PenWidth,(IsBlue)?BLUE_COLOR:color);
			DC->FillSolidRect(X2-3*PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
			if (Type!='c') DC->FillSolidRect(X2-ParentheseWidth-PenWidth/2,Y2-PenWidth,ParentheseWidth,PenWidth,(IsBlue)?BLUE_COLOR:color);
		}
		return 1;
	}

	if (Type=='{')
	{
		short height2=(Y2-Y1)/2;
		ActualSize=2*ActualSize;
		if (3*(Y2-Y1)/2<ActualSize) ActualSize=3*(Y2-Y1)/2;
		if (!HQR)
		{
			if (height2<ParentheseWidth*2)
			{
				int bit=2*ParentheseWidth/7;
				ParentheseWidth-=bit;
				X2-=bit;
				X1+=bit;
			}
			if (PaintLeft)
			{
				DC->MoveTo(X1+ParentheseWidth,Y1);
				DC->LineTo(X1+ParentheseWidth/2,Y1+ParentheseWidth/2);
				DC->LineTo(X1+ParentheseWidth/2,Y1+height2-ParentheseWidth/2);
				DC->LineTo(X1,Y1+height2);
				DC->LineTo(X1+ParentheseWidth/2,Y2-height2+ParentheseWidth/2);
				DC->LineTo(X1+ParentheseWidth/2,Y2-ParentheseWidth/2);
				DC->LineTo(X1+ParentheseWidth,Y2);
			}
			if (PaintRight)
			{
				DC->MoveTo(X2-ParentheseWidth,Y1);
				DC->LineTo(X2-ParentheseWidth/2,Y1+ParentheseWidth/2);
				DC->LineTo(X2-ParentheseWidth/2,Y1+height2-ParentheseWidth/2);
				DC->LineTo(X2,Y1+height2);
				DC->LineTo(X2-ParentheseWidth/2,Y2-height2+ParentheseWidth/2);
				DC->LineTo(X2-ParentheseWidth/2,Y2-ParentheseWidth/2);
				DC->LineTo(X2-ParentheseWidth,Y2);
			}
			return 1;
		}
		else
		{
			int H=(Y2-Y1)*4;
			int i;
			
			mf->StartMyPainting(DC,ParentheseWidth*4,0,(Y2-Y1)*4,color);
			for (i=0;i<=HQPenWidth;i++)
			{
				mf->MyArc(DC,ParentheseWidth*2-HQPenWidth/2+i, 0,
						3*ParentheseWidth*2+HQPenWidth/2-i,4*ActualSize/3,  
						ParentheseWidth*4,0,
						ParentheseWidth*2,4*ActualSize/6,IsBlue);
				mf->MyMoveTo(DC,ParentheseWidth*2-HQPenWidth/2+i,4*ActualSize/6-1);
				mf->MyLineTo(DC,ParentheseWidth*2-HQPenWidth/2+i,H/2-4*ActualSize/6,IsBlue);
				mf->MyArc(DC,-ParentheseWidth*2+HQPenWidth/2-i,H/2-4*ActualSize/3,
						ParentheseWidth*2-HQPenWidth/2+i,H/2,  
						0, H/2,
						ParentheseWidth*2, H/2-4*ActualSize/6,IsBlue);

				mf->MyArc(DC,-ParentheseWidth*2+HQPenWidth/2-i,H/2,
						ParentheseWidth*2-HQPenWidth/2+i,H/2+4*ActualSize/3,  
						ParentheseWidth*2, H/2+4*ActualSize/6,
						0, H/2,IsBlue);
				mf->MyMoveTo(DC,ParentheseWidth*2-HQPenWidth/2+i,H/2+4*ActualSize/6);
				mf->MyLineTo(DC,ParentheseWidth*2-HQPenWidth/2+i,H-4*ActualSize/6,IsBlue);
				mf->MyArc(DC,ParentheseWidth*2-HQPenWidth/2+i,H-4*ActualSize/3, 
						3*ParentheseWidth*2+HQPenWidth/2-i,H,
						ParentheseWidth*2, H-4*ActualSize/6,
						ParentheseWidth*4, H, IsBlue);
			}
			if (PaintLeft) mf->EndMyPainting(DC,X1,Y1);
			if (PaintRight) mf->EndMyPainting(DC,X2-ParentheseWidth,Y1,0,1);
		}
	}

	if ((Type=='|') || (Type=='a') || (Type=='k'))
	{
		if ((PaintLeft) && (Type!='a'))
		{
			DC->FillSolidRect(X1+ParentheseWidth/2-PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
		}
		if ((PaintRight) && (Type!='k'))
		{
			DC->FillSolidRect(X2-ParentheseWidth/2-PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
		}
		if (Type=='|') return 1;
	}
	
	if (Type=='/')
	{
		if (PaintLeft)
		{
			DC->MoveTo(X1+9*ParentheseWidth/10,Y1);
			DC->LineTo(X1,Y2);
		}
		if (PaintRight)
		{
			DC->MoveTo(X2,Y1);
			DC->LineTo(X2-9*ParentheseWidth/10,Y2);
		}
		return 1;
	}

	if (Type=='\\')  //absolute value || ||
	{
		if (PaintLeft)
		{
			DC->FillSolidRect(X1+ParentheseWidth/4-PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
			DC->FillSolidRect(X1+3*ParentheseWidth/4-PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
		}
		if (PaintRight)
		{
			DC->FillSolidRect(X2-ParentheseWidth/4-PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
			DC->FillSolidRect(X2-3*ParentheseWidth/4-PenWidth/2,Y1,PenWidth,Y2-Y1,(IsBlue)?BLUE_COLOR:color);
		}
		return 1;
	}

	if ((Type=='<')  || (Type=='a') || (Type=='k'))
	{
		if ((PaintLeft) && (Type!='k'))
		{
			DC->MoveTo(X1+9*ParentheseWidth/10,Y1);
			DC->LineTo(X1+ParentheseWidth/10,(Y1+Y2)/2);
			DC->LineTo(X1+9*ParentheseWidth/10,Y2);
		}

		if ((PaintRight) && (Type!='a'))
		{
			DC->MoveTo(X2-9*ParentheseWidth/10,Y1);
			DC->LineTo(X2-ParentheseWidth/10,(Y1+Y2)/2);
			DC->LineTo(X2-9*ParentheseWidth/10,Y2);
		}
		return 1;
	}

	if ((Type=='b') || ((Type=='T') && (IsBlue)))  //box or text
	{
		int tt=0;if (IsHighQualityRendering) tt=5*this->m_MarginY/2;

		if (PaintLeft)
		{
			DC->MoveTo(X1+ParentheseWidth/10,Y2-ParentheseWidth/10+3*tt/2);
			DC->LineTo(X1+ParentheseWidth/10,Y1+ParentheseWidth/10-tt);
			DC->LineTo(X2-ParentheseWidth/10,Y1+ParentheseWidth/10-tt);
		}
		if (PaintRight)
		{
			DC->MoveTo(X1+ParentheseWidth/10,Y2-ParentheseWidth/10+3*tt/2);
			DC->LineTo(X2-ParentheseWidth/10,Y2-ParentheseWidth/10+3*tt/2);
			DC->LineTo(X2-ParentheseWidth/10,Y1+ParentheseWidth/10-tt);
		}
		return 1;
	}

	if (Type=='x')  //crossed
	{
		if (PaintLeft)
		{
			DC->MoveTo(X1+ParentheseWidth/10,Y1+ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y2-ParentheseWidth/10);
		}
		if (PaintRight)
		{
			DC->MoveTo(X1+ParentheseWidth/10,Y2-ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y1+ParentheseWidth/10);
		}
		return 1;
	}
	return 0;
}

#pragma optimize("s",on)
int CExpression::PaintHorizontalParentheses(CDC * DC, short zoom, short X1, short Y1, short X2, short Y2, short ParentheseWidth, char Type,short data,char IsBlue,int color)
{
	char HQR=IsHighQualityRendering;
	//if (((Type&0x80)==0) && (HQR)) ParentheseWidth=11*ParentheseWidth/8;
	Type=Type&0x7F;

	int PaintTop=1;
	int PaintBottom=1;
	if (data&0x08) PaintTop=0;
	if (data&0x10) PaintBottom=0;

	short tmp;
	if (X2<X1) {tmp=X2;X2=X1;X1=tmp;}
	if (Y2<Y1) {tmp=Y2;Y2=Y1;Y1=tmp;}
	short height3=(Y2-Y1)/3;
	short height2=(Y2-Y1)/2;
	int ActualSize=GetActualFontSize(zoom);

	CMainFrame *mf=(CMainFrame*)theApp.m_pMainWnd;
	int PenWidth=ParentheseWidth/3;if (PenWidth<1) PenWidth=1;
	HPEN pen=GetPenFromPool(PenWidth,IsBlue,color);
	DC->SelectObject(pen);

	if ((Type=='(') || (Type=='r') || (Type=='l'))
	{
		ActualSize=3*ActualSize/2;
		if ((X2-X1)<ActualSize) ActualSize=(X2-X1);
		if (!IsHighQualityRendering)
		{
			if ((PaintTop) && ((Type=='(') || (Type=='l')))
			{
			DC->Arc(X1,Y1,X1+ActualSize,Y1+ParentheseWidth*2,  X1+ActualSize/2,Y1,X1,Y1+ParentheseWidth);
			DC->MoveTo(X1+ActualSize/2,Y1);
			DC->LineTo(X2-ActualSize/2,Y1);
			DC->Arc(X2-ActualSize,Y1,X2,Y1+ParentheseWidth*2,  X2,Y1+ParentheseWidth,X2-ActualSize/2,Y1);
			}
			if ((PaintBottom) && ((Type=='(') || (Type=='r')))
			{
			DC->Arc(X1,Y2-ParentheseWidth*2,X1+ActualSize,Y2,  X1,Y2-ParentheseWidth,X1+ActualSize/2,Y2);
			DC->MoveTo(X1+ActualSize/2,Y2);
			DC->LineTo(X2-ActualSize/2,Y2);
			DC->Arc(X2-ActualSize,Y2-ParentheseWidth*2,X2,Y2,  X2-ActualSize/2,Y2,X2,Y2-ParentheseWidth);
			}
			if (Type=='(') return 1;
		}
		else
		{
			int PenWidth=ParentheseWidth;
			int H=(X2-X1)*4;
			int i;

			//if ((PaintTop) && ((Type=='(') || (Type=='l')))
			{
				mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
				for (i=0;i<=PenWidth;i++)
				{
					mf->MyArc(DC,0,i,ActualSize*4,ParentheseWidth*8-i,   ActualSize*2,0,0,ParentheseWidth*4,IsBlue);
					mf->MyMoveTo(DC,ActualSize*2,i);
					mf->MyLineTo(DC,H-ActualSize*2,i,IsBlue);
					mf->MyArc(DC,H-ActualSize*4,i,H,ParentheseWidth*8-i, H,ParentheseWidth*4,H-ActualSize*2,0,IsBlue);
				}
				if ((PaintTop) && ((Type=='(') || (Type=='l')))mf->EndMyPainting(DC,X1,Y1);
				if ((PaintBottom) && ((Type=='(') || (Type=='r'))) mf->EndMyPainting(DC,X1,Y2-ParentheseWidth,0,2);
				/*mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
				for (i=0;i<=PenWidth;i++)
				{
					mf->MyArc(DC,0,i-ParentheseWidth*4,ActualSize*4,ParentheseWidth*4-i,  0,0,ActualSize*2,ParentheseWidth*4,IsBlue);
					mf->MyMoveTo(DC,ActualSize*2,ParentheseWidth*4-i);
					mf->MyLineTo(DC,H-ActualSize*2,ParentheseWidth*4-i,IsBlue);
					mf->MyArc(DC,H-ActualSize*4,i-ParentheseWidth*4,H,ParentheseWidth*4-i, H-ActualSize*2,ParentheseWidth*4,H,0,IsBlue);
				}
				mf->EndMyPainting(DC,X1,Y2-ParentheseWidth);*/
			}
		}
	}

	if ((Type=='[') || (Type=='r') || (Type=='l'))
	{
		//if (!IsHighQualityRendering)
		{
			if ((PaintTop) && ((Type=='[') || (Type=='r')))
			{
				DC->MoveTo(X1+PenWidth/2,Y1+ParentheseWidth);
				DC->LineTo(X1+PenWidth/2,Y1+PenWidth);
				DC->LineTo(X2-PenWidth/2,Y1+PenWidth);
				DC->LineTo(X2-PenWidth/2,Y1+ParentheseWidth);
			}
			if ((PaintBottom) && ((Type=='[') || (Type=='l')))
			{
				DC->MoveTo(X1+PenWidth/2,Y2-ParentheseWidth);
				DC->LineTo(X1+PenWidth/2,Y2-PenWidth);
				DC->LineTo(X2-PenWidth/2,Y2-PenWidth);
				DC->LineTo(X2-PenWidth/2,Y2-ParentheseWidth);
			}
			return 1;
		}
		/*else
		{
			int PenWidth=ParentheseWidth;
			int H=(X2-X1)*4;
			//if ((PaintTop) && ((Type=='[') || (Type=='r')))
			{
				mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
				for (int i=0;i<=PenWidth;i++)
				{
					POINT points[6];
					points[0].x=i;  points[0].y=ParentheseWidth*4;
					points[1].x=i;		points[1].y=i+PenWidth/2;
					points[2].x=H-i;		points[2].y=i+PenWidth/2;
					points[3].x=H-i;  points[3].y=ParentheseWidth*4;
					mf->MyPolyline(DC,points,4,1,IsBlue);
				}
				if ((PaintTop) && ((Type=='[') || (Type=='r')))mf->EndMyPainting(DC,X1,Y1);
				if ((PaintBottom) && ((Type=='[') || (Type=='l'))) mf->EndMyPainting(DC,X1,Y2-ParentheseWidth,0,2);
			}
		}*/
	}

	if (Type=='{')
	{
		ActualSize=2*ActualSize;
		if (3*(X2-X1)/2<ActualSize) ActualSize=3*(X2-X1)/2;
		height2=(X2-X1)/2;
		if (!IsHighQualityRendering)
		{
			HPEN pen=GetPenFromPool(max(7*PenWidth/8,1),IsBlue,color);
			DC->SelectObject(pen);

			if (PaintTop)
			{
			DC->MoveTo(X1,Y1+ParentheseWidth);
			DC->LineTo(X1+ParentheseWidth/2,Y1+ParentheseWidth/2);
			DC->LineTo(X1+height2-ParentheseWidth/2,Y1+ParentheseWidth/2);
			DC->LineTo(X1+height2,Y1);
			DC->LineTo(X2-height2+ParentheseWidth/2,Y1+ParentheseWidth/2);
			DC->LineTo(X2-ParentheseWidth/2,Y1+ParentheseWidth/2);
			DC->LineTo(X2,Y1+ParentheseWidth);
			}

			if (PaintBottom)
			{
			DC->MoveTo(X1,Y2-ParentheseWidth);
			DC->LineTo(X1+ParentheseWidth/2,Y2-ParentheseWidth/2);
			DC->LineTo(X1+height2-ParentheseWidth/2,Y2-ParentheseWidth/2);
			DC->LineTo(X1+height2,Y2);
			DC->LineTo(X2-height2+ParentheseWidth/2,Y2-ParentheseWidth/2);
			DC->LineTo(X2-ParentheseWidth/2,Y2-ParentheseWidth/2);
			DC->LineTo(X2,Y2-ParentheseWidth);
			}
			return 1;
		}
		int PenWidth=3*ParentheseWidth/4;
		int H=(X2-X1)*4;
		int i;
		{
			mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
			for (i=0;i<=PenWidth;i++)
			{
				mf->MyArc(DC,0,ParentheseWidth*2-PenWidth/2+i, 
						4*ActualSize/3,3*ParentheseWidth*2+PenWidth/2-i,  					
						4*ActualSize/6,ParentheseWidth*2,
						0,ParentheseWidth*4,IsBlue);
				mf->MyMoveTo(DC,4*ActualSize/6-1,ParentheseWidth*2-PenWidth/2+i);
				mf->MyLineTo(DC,H/2-4*ActualSize/6,ParentheseWidth*2-PenWidth/2+i,IsBlue);
				mf->MyArc(DC,H/2-4*ActualSize/3,-ParentheseWidth*2+PenWidth/2-i,
						H/2,ParentheseWidth*2-PenWidth/2+i,  					 
						H/2-4*ActualSize/6,ParentheseWidth*2,
						H/2,0, IsBlue);

				mf->MyArc(DC,H/2,-ParentheseWidth*2+PenWidth/2-i,
						H/2+4*ActualSize/3,ParentheseWidth*2-PenWidth/2+i,  					
						H/2,0,
						H/2+4*ActualSize/6,ParentheseWidth*2,  IsBlue);
				mf->MyMoveTo(DC,H/2+4*ActualSize/6,ParentheseWidth*2-PenWidth/2+i);
				mf->MyLineTo(DC,H-4*ActualSize/6,ParentheseWidth*2-PenWidth/2+i,IsBlue);
				mf->MyArc(DC,H-4*ActualSize/3, ParentheseWidth*2-PenWidth/2+i,
						H,3*ParentheseWidth*2+PenWidth/2-i,					 
						H,ParentheseWidth*4,
						H-4*ActualSize/6,ParentheseWidth*2,  IsBlue);
			}
			if (PaintTop) mf->EndMyPainting(DC,X1,Y1);
			if (PaintBottom) mf->EndMyPainting(DC,X1,Y2-ParentheseWidth,0,2);
			/*mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
			for (i=0;i<=PenWidth;i++)
			{
				mf->MyArc(DC,0,ParentheseWidth*2+PenWidth/2-i,
						4*ActualSize/3,-ParentheseWidth*2-PenWidth/2+i,  
						0,0,		
						4*ActualSize/6,ParentheseWidth*2,IsBlue);
				mf->MyMoveTo(DC,4*ActualSize/6-1,ParentheseWidth*2+PenWidth/2-i);
				mf->MyLineTo(DC,H/2-4*ActualSize/6,ParentheseWidth*2+PenWidth/2-i,IsBlue);
				mf->MyArc(DC,H/2-4*ActualSize/3,3*ParentheseWidth*2-PenWidth/2+i,
						H/2,ParentheseWidth*2+PenWidth/2-i,   
						H/2,ParentheseWidth*4,
						H/2-4*ActualSize/6, ParentheseWidth*2, IsBlue);

				mf->MyArc(DC,H/2,3*ParentheseWidth*2-PenWidth/2+i,
						H/2+4*ActualSize/3,ParentheseWidth*2+PenWidth/2-i,  					 
						H/2+4*ActualSize/6,ParentheseWidth*2,
						H/2,ParentheseWidth*4, IsBlue);
				mf->MyMoveTo(DC,H/2+4*ActualSize/6,ParentheseWidth*2+PenWidth/2-i);
				mf->MyLineTo(DC,H-4*ActualSize/6,ParentheseWidth*2+PenWidth/2-i,IsBlue);
				mf->MyArc(DC,H-4*ActualSize/3,ParentheseWidth*2+PenWidth/2-i, 
						H,-ParentheseWidth*2-PenWidth/2+i,
						H-4*ActualSize/6, ParentheseWidth*2,
						H,0, IsBlue);
			}
			mf->EndMyPainting(DC,X1,Y2-ParentheseWidth);*/
		}
	}

	if ((Type=='|') || (Type=='a') || (Type=='k'))
	{
		//if (!IsHighQualityRendering)
		{
			if ((PaintTop) && (Type!='a'))
			{
			DC->MoveTo(X1,Y1+ParentheseWidth/2);
			DC->LineTo(X2,Y1+ParentheseWidth/2);
			}

			if ((PaintBottom) && (Type!='k'))
			{
			DC->MoveTo(X1,Y2-ParentheseWidth/2);
			DC->LineTo(X2,Y2-ParentheseWidth/2);
			}
			if (Type=='|') return 1;
		}

		/*int PenWidth=6*ParentheseWidth/5;
		int H=(X2-X1)*4;
		POINT points[6];

		//if (PaintTop)
		{
			mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
			points[0].x=0;  points[0].y=ParentheseWidth*2;
			points[1].x=H;  points[1].y=ParentheseWidth*2;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			if (PaintTop) mf->EndMyPainting(DC,X1,Y1);
			if (PaintBottom) mf->EndMyPainting(DC,X1,Y2-ParentheseWidth,0,2);
		}*/
	}
	
	if (Type=='/')
	{
		//if (!IsHighQualityRendering)
		{
			if (PaintTop)
			{
			DC->MoveTo(X1,Y1+9*ParentheseWidth/10);
			DC->LineTo(X2,Y1);
			}

			if (PaintBottom)
			{
			DC->MoveTo(X1,Y2);
			DC->LineTo(X2,Y2-9*ParentheseWidth/10);
			}

			return 1;
		}
		/*int PenWidth=ParentheseWidth;
		int H=(X2-X1)*4;
		POINT points[6];

		//if (PaintTop)
		{
			mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
			points[0].x=0;  points[0].y=-PenWidth+ParentheseWidth*4;
			points[1].x=H;  points[1].y=PenWidth;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			if (PaintTop) mf->EndMyPainting(DC,X1,Y1);
			if (PaintBottom) mf->EndMyPainting(DC,X1,Y2-ParentheseWidth);
			
		}*/
	}


	if (Type=='\\') // absolute value
	{
		//if (!IsHighQualityRendering)
		{
			HPEN pen=GetPenFromPool(max(2*PenWidth/3,1),IsBlue,color);
			DC->SelectObject(pen);
			if (PaintTop)
			{
			DC->MoveTo(X1,Y1+ParentheseWidth/4);
			DC->LineTo(X2,Y1+ParentheseWidth/4);
			DC->MoveTo(X1,Y1+3*ParentheseWidth/4);
			DC->LineTo(X2,Y1+3*ParentheseWidth/4);
			}

			if (PaintBottom)
			{
			DC->MoveTo(X1,Y2-ParentheseWidth/4);
			DC->LineTo(X2,Y2-ParentheseWidth/4);
			DC->MoveTo(X1,Y2-3*ParentheseWidth/4);
			DC->LineTo(X2,Y2-3*ParentheseWidth/4);
			}
			return 1;
		}

		/*int PenWidth=ParentheseWidth;
		int H=(X2-X1)*4;
		POINT points[6];

		//if (PaintTop)
		{
			mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
			points[0].x=0;  points[0].y=ParentheseWidth;
			points[1].x=H;  points[1].y=ParentheseWidth;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			points[0].x=0;  points[0].y=3*ParentheseWidth;
			points[1].x=H;  points[1].y=3*ParentheseWidth;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			if (PaintTop) mf->EndMyPainting(DC,X1,Y1);
			if (PaintBottom) mf->EndMyPainting(DC,X1,Y2-ParentheseWidth,0,2);
		}*/

	}

	if ((Type=='<') || (Type=='a') || (Type=='k'))
	{
		//if (!IsHighQualityRendering)
		{
			if ((PaintTop) && (Type!='k'))
			{
			DC->MoveTo(X1,Y1+9*ParentheseWidth/10);
			DC->LineTo((X1+X2)/2,Y1+ParentheseWidth/10);
			DC->LineTo(X2,Y1+9*ParentheseWidth/10);
			}

			if ((PaintBottom) && (Type!='a'))
			{
			DC->MoveTo(X1,Y2-9*ParentheseWidth/10);
			DC->LineTo((X1+X2)/2,Y2-ParentheseWidth/10);
			DC->LineTo(X2,Y2-9*ParentheseWidth/10);
			}
			return 1;
		}
		/*int PenWidth=ParentheseWidth;
		int H=(X2-X1)*4;
		POINT points[6];

		//if (PaintTop)
		{
			mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
			points[0].x=0;  points[0].y=-PenWidth+ParentheseWidth*4;
			points[1].x=H/2;  points[1].y=PenWidth;
			points[2].x=H;  points[2].y=-PenWidth+ParentheseWidth*4;
			mf->MyPolyline(DC,points,3,PenWidth,IsBlue);
			if (PaintTop) mf->EndMyPainting(DC,X1,Y1);
			if (PaintBottom) mf->EndMyPainting(DC,X1,Y2-ParentheseWidth,0,2);

		}*/
	}

	if (Type=='b')  //box
	{
		//if (!IsHighQualityRendering)
		{
			if ((PaintTop) && (PaintBottom))
			{
			DC->MoveTo(X1+ParentheseWidth/10,Y1+ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y1+ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y2-ParentheseWidth/10);
			DC->LineTo(X1+ParentheseWidth/10,Y2-ParentheseWidth/10);
			DC->LineTo(X1+ParentheseWidth/10,Y1+ParentheseWidth/10);
			}
			else if (PaintTop)
			{
			DC->MoveTo(X1+ParentheseWidth/10,Y1+ParentheseWidth+ActualSize);
			DC->LineTo(X1+ParentheseWidth/10,Y1+ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y1+ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y1+ParentheseWidth+ActualSize);
			} 
			else if (PaintBottom)
			{
			DC->MoveTo(X1+ParentheseWidth/10,Y2-ParentheseWidth-ActualSize);
			DC->LineTo(X1+ParentheseWidth/10,Y2-ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y2-ParentheseWidth/10);
			DC->LineTo(X2-ParentheseWidth/10,Y2-ParentheseWidth-ActualSize);
			}
			return 1;
		}
		/*int PenWidth=ParentheseWidth;

		POINT points[6];
		if (PaintTop)
		{
		mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
		points[0].x=PenWidth;  points[0].y=PenWidth;
		points[1].x=(X2-X1)*4-PenWidth;  points[1].y=PenWidth;
		mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
		mf->EndMyPainting(DC,X1,Y1);

		if (!PaintBottom)
		{
			mf->StartMyPainting(DC,ParentheseWidth*4,0,(ParentheseWidth+ActualSize)*4,color);
			points[0].x=PenWidth;  points[0].y=PenWidth;
			points[1].x=PenWidth;  points[1].y=(ParentheseWidth+ActualSize)*4;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			mf->EndMyPainting(DC,X1,Y1);
			mf->StartMyPainting(DC,ParentheseWidth*4,0,(ParentheseWidth+ActualSize)*4,color);
			points[0].x=ParentheseWidth*4-PenWidth;  points[0].y=PenWidth;
			points[1].x=ParentheseWidth*4-PenWidth;  points[1].y=(ParentheseWidth+ActualSize)*4;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			mf->EndMyPainting(DC,X2-ParentheseWidth,Y1);
		}
		}
		if (PaintBottom)
		{
		mf->StartMyPainting(DC,(X2-X1)*4,0,ParentheseWidth*4,color);
		points[0].x=PenWidth;  points[0].y=4*ParentheseWidth-PenWidth;
		points[1].x=(X2-X1)*4-PenWidth;  points[1].y=4*ParentheseWidth-PenWidth;
		mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
		mf->EndMyPainting(DC,X1,Y2-ParentheseWidth);
		if (!PaintTop)
		{
			mf->StartMyPainting(DC,ParentheseWidth*4,0,(ParentheseWidth+ActualSize)*4,color);
			points[0].x=PenWidth;  points[0].y=0;
			points[1].x=PenWidth;  points[1].y=(ParentheseWidth+ActualSize)*4-PenWidth;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			mf->EndMyPainting(DC,X1,Y2-ParentheseWidth-ActualSize);
			mf->StartMyPainting(DC,ParentheseWidth*4,0,(ParentheseWidth+ActualSize)*4,color);
			points[0].x=ParentheseWidth*4-PenWidth;  points[0].y=0;
			points[1].x=ParentheseWidth*4-PenWidth;  points[1].y=(ParentheseWidth+ActualSize)*4-PenWidth;
			mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
			mf->EndMyPainting(DC,X2-ParentheseWidth,Y2-ParentheseWidth-ActualSize);
		}
		}

		if ((PaintTop) && (PaintBottom))
		{
		mf->StartMyPainting(DC,ParentheseWidth*4,0,(Y2-Y1)*4,color);
		points[0].x=PenWidth;  points[0].y=PenWidth;
		points[1].x=PenWidth;  points[1].y=(Y2-Y1)*4-PenWidth;
		mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
		mf->EndMyPainting(DC,X1,Y1);

		mf->StartMyPainting(DC,ParentheseWidth*4,0,(Y2-Y1)*4,color);
		points[0].x=ParentheseWidth*4-PenWidth;  points[0].y=PenWidth;
		points[1].x=ParentheseWidth*4-PenWidth;  points[1].y=(Y2-Y1)*4-PenWidth;
		mf->MyPolyline(DC,points,2,PenWidth,IsBlue);
		mf->EndMyPainting(DC,X2-ParentheseWidth,Y1);
		}*/

	}

	if (Type=='x')  //crossed
	{
		if (1/*!IsHighQualityRendering*/)  //only non-high-quality is proveded because lot of memory is consumet for large pictures
		{
			if (PaintTop)
			{
				DC->MoveTo(X1+ParentheseWidth/10,Y1+ParentheseWidth/10);
				DC->LineTo(X2-ParentheseWidth/10,Y2-ParentheseWidth/10);
			}
			if (PaintBottom)
			{
				DC->MoveTo(X1+ParentheseWidth/10,Y2-ParentheseWidth/10);
				DC->LineTo(X2-ParentheseWidth/10,Y1+ParentheseWidth/10);
			}
			return 1;
		}
	}
	return 0;
}
#pragma optimize("",on)

int CExpression::PaintDecoration(CDC *DC,short zoom,int X, int Y,int LastDecorationElement,int i, int LastDecoration,int color)
{
	int ActualSize=GetActualFontSize(zoom);
	int X1=(m_pElementList+LastDecorationElement)->X_pos;
	int X2;
	int AllSelected=1;
	int maxabove=ActualSize/4;
	int maxbelow=ActualSize/4;
	Y+=(m_pElementList+LastDecorationElement)->Y_pos;
	X2=(m_pElementList+i-1)->X_pos+(m_pElementList+i-1)->Length;
	int ii;
	for (ii=LastDecorationElement;ii<i;ii++)
	{
		if ((m_pElementList+ii)->IsSelected==0) AllSelected=0;
		if (((m_pElementList+ii)->Type!=11) && ((m_pElementList+ii)->Type!=12))
		{
			int b=(m_pElementList+ii)->Below;
			int a=(m_pElementList+ii)->Above;
			if (b>ActualSize/4) b-=m_MarginY; //trick test - checking if the margin is already included or not
			if (a>ActualSize/4) a-=m_MarginY; //trick test - -||-
			if (a>maxabove) maxabove=a;
			if (b>maxbelow) maxbelow=b;
		}
	}

	if (LastDecoration==1) //strikeout
	{
		DC->SelectObject(GetPenFromPool(max(ActualSize/20,1),AllSelected,color));
		DC->MoveTo(X+X1,Y+min(ActualSize/2,maxbelow));
		DC->LineTo(X+X2,Y-min(ActualSize/2,maxabove));
	}
	if (LastDecoration==2) //encircle
	{
		DC->SelectObject(GetPenFromPool(max(ActualSize/20,1),AllSelected,color));
		DC->Arc(X+X1-m_MarginX,Y-maxabove-m_MarginY,X+X2+m_MarginX,Y+maxbelow+m_MarginY, X+X1,Y+1,X+X1,Y);
	}
	if (LastDecoration==3) //underline
	{
		DC->SelectObject(GetPenFromPool(max(ActualSize/20,1),AllSelected,color));
		DC->MoveTo(X+X1,Y+maxbelow+m_MarginY+((IsHighQualityRendering)?ActualSize/20:-ActualSize/12));
		DC->LineTo(X+X2,Y+maxbelow+m_MarginY+((IsHighQualityRendering)?ActualSize/20:-ActualSize/12));

	}
	if (LastDecoration==4) //overline
	{
		DC->SelectObject(GetPenFromPool(max(ActualSize/20,1),AllSelected,color));
		DC->MoveTo(X+X1,Y-maxabove-3*m_MarginY/4+((IsHighQualityRendering)?-ActualSize/10:-ActualSize/20));
		DC->LineTo(X+X2,Y-maxabove-3*m_MarginY/4+((IsHighQualityRendering)?-ActualSize/10:-ActualSize/20));
	}
	if (LastDecoration==5) //under curly parentheses
	{
		int start=X+X1;
		int stop=X+X2;
		int len=X2-X1;
		int py=Y+maxbelow+m_MarginY+((IsHighQualityRendering)?ActualSize/20:-ActualSize/12)+ActualSize/12;
		int dy=2*ActualSize/13;
		if (len<dy*5) dy=len/5;
		DC->SelectObject(GetPenFromPool(max(ActualSize/20,1),AllSelected,color));

		DC->MoveTo(start,py-dy);
		DC->LineTo(start+dy,py);
		DC->LineTo(start+len/2-dy,py);
		DC->LineTo(start+len/2,py+dy);
		DC->LineTo(start+len/2+dy,py);
		DC->LineTo(stop-dy,py);
		DC->LineTo(stop,py-dy);
	}
	return 0;
}



