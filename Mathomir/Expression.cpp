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




unsigned char is_call_from_ploter;

int KeyboardIndexMode=0;
int KeyboardExponentMode=0;

CExpression *AutocompleteSource;
int AutocompletePoints;
int AutocompleteTriggered;
int CalcStructuralChecksumOnly; //for speed - as global variable (should be used with care in single thread)

const char *FunctionListString="arcsin,arccos,arctan,arccot,arctg,arcsec,arccsc,cosec,csc,sec,sin,cos,tan,log,ln,par,ctg,tg,cot,lim,arch,arsh,arth,arcoth,arsech,arcsch,sech,csch,sh,ch,th,coth,Re,Im,max,min,exp,arg,Res,sum,int,";

const struct LIST_OF_KNOWN_FUNCTIONS ListOfKnownFunctions[]={
	{6,23,"d"}, //differential
	{6,24,"par"}, //partial differential
	{6,24,"partial"}, //partial differential
	{4,'d',"dd"}, //d/d()
	{4,'p',"parpar"}, // parc/parc()
	{2,'a',"and"},
	{2,'o',"or"},
	{2,'m',"mod"},
	{2,'A',"nand"},
	{2,'O',"nor"},
	{2,'x',"xor"},
	{2,'n',"not"},
	//{6,0,"lim"},
	{4,0,"frac"},
	{8,1,"sqrt"},
	{8,0,"root"},
	{4,' ',"binom"},
	{2,(char)0xAE,"to"},
	{7,'I',"int"},
	{7,'I'-3,"iint"},
	{7,'I'-4,"iiint"},
	{7,'O',"oint"},
	{7,'O'-3,"oiint"},
	{7,'O'-4,"oiiint"},
	{7,'S',"sum"},

	{2,(char)0xB1,"pm"},
	{2,(char)0xB2,"mp"},
	{10,5,"case"},

	{2,9,"space"},
	{2,'*',"ast"},
	{7,'P',"prod"},
	{2,(char)0xB9,"neq"},
	{2,(char)0xD1,"nabla"},
	{2,(char)0xB4,"times"},
	{2,(char)0xD7,"cdot"},
	{2,(char)0xB7,"bullet"},
	{2,(char)0xB8,"div"},
	{2,(char)0xC5,"oplus"},
	{2,(char)0xC4,"otimes"},
	{2,(char)0xC8,"cup"},
	{2,(char)0xC7,"cap"},
	{2,(char)0x7E,"sim"},
	{2,(char)0x40,"cong"},
	{2,(char)0xBA,"equiv"},
	{2,(char)0xA0,"doteq"},
	{2,'P',"parallel"},
	{2,'p',"perp"},
	{2,(char)0xB5,"propto"},
	{2,(char)0xCC,"subset"},
	{2,(char)0xCD,"subseteq"},
	{2,(char)0xC9,"supset"},
	{2,(char)0xCA,"supseteq"},
	{2,0x7C,"mid"},
	{2,(char)0x5C,"therefore"},
	{2,(char)0x5B,"because"},
	{2,']',"setminus"},


	{2,(char)0xBB,"approx"},
	{2,(char)0xD0,"angle"},

	{1,(char)0xC0,"aleph"},
	{1,(char)0xC6,"emptyset"},
	{1,(char)0xA5,"infty"},
	{1,'a',"alpha"},
	{1,'b',"beta"},
	{1,'g',"gamma"},
	{1,'d',"delta"},
	{1,'e',"epsilon"},
	{1,'e',"ep"},
	{1,'z',"zeta"},
	{1,'h',"eta"},
	{1,'q',"theta"},
	{1,'i',"iota"},
	{1,'k',"kappa"},
	{1,'l',"lambda"},
	{1,'m',"mu"},
	{1,'n',"nu"},
	{1,'x',"xi"},

	{1,'p',"pi"},
	{1,'r',"rho"},
	{1,'s',"sigma"},
	{1,'t',"tau"},
	{1,'u',"upsilon"},
	{1,'u',"ups"},
	{1,'f',"phi"},
	{1,'c',"chi"},
	{1,'y',"psi"},
	{1,'w',"omega"},
	{1,'j',"varphi"},
	{1,'v',"varpi"},
	
	/*{1,4,"e"}, //natural number e
	{1,11,"i"}, //imaginary unit
	{1,12,"j"}, //imaginary unit*/

	{2,(char)0xA3,"leq"},
	{2,(char)0xB3,"geq"},
	{2,(char)0xCE,"elm"}, 
	{2,(char)0x27,"owns"}, 
	{2,(char)0xCF,"notin"},
	{2,(char)0x03,"circ"},
	{2,(char)0xE2,"mapsto"},
	{2,(char)0x24,"exists"},
	{2,(char)0x22,"forall"},
	{2,(char)0xF0,"square"},
	{2,(char)0x9E,"triangle"},

	//{5,'T',"text"},
	{5,'a',"bra"},
	{5,'k',"ket"},
	{5,'c',"ceil"},
	{5,'f',"floor"},
	{9,'H',"link"},
	{9,'L',"label"},

	{100,' ',"t"}, //tonne
	{100,' ',"g"}, //gram

	{100,' ',"m"}, //meter
	{100,' ',"s"}, //second
	{100,' ',"mol"}, //
	{100,' ',"cd"}, //candela
	{100,' ',"Hz"}, //hertz

	{100,' ',"A"}, //ampere
	{100,' ',"V"}, //volt
	{100,' ',"T"}, //tesla
	{100,' ',"Wb"}, //webber
	{100,' ',"F"}, //Faraday
	{100,' ',"C"}, //Coloumb
	{100,' ',"ohm"}, //Ohm
	{100,' ',"S"}, //Siemens
	{100,' ',"H"}, //Henry
	{100,' ',"eV"}, //electron-volt
	{100,' ',"lm"}, //lumen
	{100,' ',"lx"}, //lux
	{100,' ',"Bq"}, //Faraday
	{100,' ',"Gy"}, //Faraday
	{100,' ',"Sv"}, //Faraday
	{100,' ',"kat"}, //Faraday

	{100,' ',"J"}, //joul
	{100,' ',"N"}, //Newton
	{100,' ',"W"}, //watt
	{100,' ',"K"}, //kelvin
	{100,' ',"Pa"}, //pascal
	{100,' ',"Wh"}, //Watt-hour
	{101,' ',"$"}, //dollar sign n
	{101,' ',"€"}, //euro sign 

	{101,' ',"deg"}, //degreens
	{101,' ',"\'\'\'"}, //degreens (alternative way)
	{101,' ',"'"}, //minutes
	{101,' ',"''"}, //seconds
	{101,' ',"rad"}, //radians
	{101,' ',"sr"}, //steradians
	{101,' ',"L"}, //liter
	{101,' ',"degC"}, //celsius
	{101,' ',"\'\'\'C"}, //celsius (alternative way)
	{101,' ',"\'C"}, //celsius (alternative way)
	{101,' ',"lb"}, //pound
	{101,' ',"lbm"}, //pound
	{101,' ',"oz"}, //ounce
	{101,' ',"ton"}, //ton
	{101,' ',"mi"}, //mile
	{101,' ',"nmi"}, //nautical-mile
	{101,' ',"ft"}, //foot
	{101,' ',"in"}, //inch
	{101,' ',"yd"}, //yard
	{101,' ',"h"}, //hour
	{101,' ',"mn"}, //minute
	{101,' ',"day"}, //day
	{101,' ',"yr"}, //year
	{101,' ',"pt"}, //pint
	{101,' ',"qt"}, //quarat
	{101,' ',"gal"}, //galon
	{101,' ',"bbl"}, //barrel
	{101,' ',"dB"},  //decibel
	{101,' ',"ppm"},  //part per milion
	{101,' ',"mph"}, //miles per hour

	/*{101,' ',"mps"}, // m/s
	{101,' ',"radps"}, // rad/s
	{101,' ',"Apm"}, // A/m
	{101,' ',"kgpm"}, // kg/m
	{101,' ',"Vpm"}, //ounce*/
	{101,' ',"Nm"}, // Nm
	{101,' ',"Ns"}, // Ns
	{101,' ',"mph"}, // km/h

	{0,0,""}
};

unsigned char CursorBlinkState;
unsigned char OperatorLevelTable[256];
//#define PROFILE_ON

#ifdef PROFILE_ON
	PROFILER_DATA PROFILER;
	tProfiler *profiler_last_timed;
#endif



const char *GetCommandFromCreationCode(short CreationCode)
{
	int i=0;
	while (ListOfKnownFunctions[i].name[0])
	{
		int type=ListOfKnownFunctions[i].type;
		if ((type*256+ListOfKnownFunctions[i].oper)==CreationCode) return ListOfKnownFunctions[i].name;
		i++;
	}
	return NULL;
}


//the CExpression represents an mathematical expression of type 'A+B*C/3'
//the CExpression contains list of its elements
//the CExpression has frame around its elements (all elements can be selected by pointing at the frame)
//note: an CExpression cannot be element of CExpression. Only CElement can be element of CExpression
//      however, and CElement can have up to three CExpression subelements
//must be very fast
CExpression::CExpression(CElement *PaternalElement, CExpression *PaternalExpression, short int FontSize)
{
	//paternal element and paternal expression cannot be changed later
	m_pPaternalElement=PaternalElement;
	m_pPaternalExpression=PaternalExpression;

	m_FontSize=FontSize; 
	m_ElementListReservations=0;
	m_pElementList=NULL;
	m_MatrixRows=NULL;
	m_MatrixColumns=NULL;
	m_StartAsText=0;

	//creating memory list for elements, adds an dummy object (type=0)
	Delete();
}

//must be very fast
CExpression::~CExpression(void)
{
	//special handling - if clipboard is deleted, send command to other windows that it must be deleted
	if (this==ClipboardExpression)
	{
		if (theApp.m_pMainWnd)
		if (theApp.m_pMainWnd->OpenClipboard())
		{
			HANDLE hmem=GlobalAlloc(GMEM_ZEROINIT,16);
			LPVOID pntr=GlobalLock(hmem);
			int *control=(int*)pntr;
			*control=0xBBCCDD11; //special code
			GlobalUnlock(hmem);
			UINT format=RegisterClipboardFormat("MATHOMIR_EXPR");
			HANDLE ret=SetClipboardData(format,hmem);
			CloseClipboard();
		}
	}

	if (KeyboardEntryObject==(CObject*)this) {KeyboardEntryObject=NULL;KeyboardEntryBaseObject=NULL;}

	if (m_MatrixRows) {HeapFree(ProcessHeap,0,m_MatrixRows);m_MatrixRows=NULL;}
	if (m_MatrixColumns) {HeapFree(ProcessHeap,0,m_MatrixColumns);m_MatrixColumns=NULL;}
	if (m_pElementList)
	{
		tElementStruct *theElement=m_pElementList+m_NumElements-1;
		for (;theElement>=m_pElementList;theElement--)
			if (theElement->pElementObject)
				delete theElement->pElementObject;

		HeapFree(ProcessHeap,0,m_pElementList);
	}
}

//this will insert an empty element into the expression
//this is primarely used in toolboxes (to create toolbox elements)
//shouf be fast
int CExpression::InsertEmptyElement(short position, short type,char Operator,int color)
{
	int ret;
	//if (type<0) return 0;
	if (position<0) return 0;
	if (position>m_NumElements) return 0;

	tElementStruct myElement;
	myElement.Above=0;
	myElement.Below=0;
	myElement.Length=0;
	myElement.IsSelected=0;
	myElement.X_pos=0;
	myElement.Y_pos=0;
	myElement.Type=(char)type;
	myElement.pElementObject=NULL;
	myElement.Decoration=0;

	if (type!=0)
	{
		//temporary creating an element
		CElementInitPaternalExpression=(CObject*)this;
		CElementInitType=type;
		myElement.pElementObject=new CElement(); 
		myElement.pElementObject->Empty(Operator);
		
		//determine the text mode (depending if there is a text variable just before)
		myElement.pElementObject->m_Text=DetermineInsertionPointType(position);
		myElement.pElementObject->m_Color=color;
	}

	ret=MoveElementInto(&myElement,position);
	return ret;
}




void CExpression::SelectElement(char Select,int position)
{
	//Select=0 - deselection
	//Select=1 - standard selection
	//Select=2 - keyboard selection (when element is selected by SHIFT+arrow key)

	tElementStruct *theElement=m_pElementList+position;
	theElement->IsSelected=Select;
	if (theElement->Type>0)
	{
		CElement *object=(CElement*)theElement->pElementObject;
		if (object)
		{
			if (Select)
			{
				if (object->Expression1) ((CExpression*)(object->Expression1))->SelectExpression(1);
				if (object->Expression2) ((CExpression*)(object->Expression2))->SelectExpression(1);
				if (object->Expression3) ((CExpression*)(object->Expression3))->SelectExpression(1);
			}
			else
			{
				if (object->Expression1) ((CExpression*)(object->Expression1))->DeselectExpression();
				if (object->Expression2) ((CExpression*)(object->Expression2))->DeselectExpression();
				if (object->Expression3) ((CExpression*)(object->Expression3))->DeselectExpression();

			}
		}
	}
}

//this one selects/deseclects the whole expression (together with its subelements)
void CExpression::SelectExpression(char Select)
{
	//Select=0 - deselection
	//Select=1 - standard selection
	//Select=2 - standard selection without parentheses
	//Select=3 - special selection (no shadowing when painted - used for ClipboardExpression)

	m_ParenthesesSelected=Select;
	if (Select==2) {m_ParenthesesSelected=0;Select=1;}
	m_Selection=(Select)?0x7FFF:0;
	if (Select==0)
		m_IsPointerHover=0;
	m_IsRowInsertion=0;
	m_IsColumnInsertion=0;
	m_IsMatrixElementSelected=0;
	m_InternalInsertionPoint=0;

	tElementStruct *theElement=m_pElementList;
	for (int i=0;i<m_NumElements;i++,theElement++)
	{
		theElement->IsSelected=Select;
		if (theElement->Type>0) 
		{
			CElement *object=(CElement*)theElement->pElementObject;
			if (object)
			{
				if (object->Expression1) ((CExpression*)(object->Expression1))->SelectExpression(Select);
				if (object->Expression2) ((CExpression*)(object->Expression2))->SelectExpression(Select);
				if (object->Expression3) ((CExpression*)(object->Expression3))->SelectExpression(Select);
			}
		}
	}
}

//this is a redundant function - for speed
void CExpression::DeselectExpressionExceptKeyboardSelection(void)
{
	if (!KeyboardEntryObject) DeselectExpression();
	m_ParenthesesSelected=0;
	m_Selection=0;
	m_IsRowInsertion=0;
	m_IsColumnInsertion=0;
	m_IsMatrixElementSelected=0;
	m_IsPointerHover=0;

	tElementStruct *theElement=m_pElementList;
	for (int i=m_NumElements-1;i>=0;i--,theElement++)
	if ((theElement->IsSelected!=2) || /*(!KeyboardEntryObject) ||*/
		((this!=(CExpression*)KeyboardEntryObject) && (this!=((CExpression*)KeyboardEntryObject)->m_pPaternalExpression)))
	{
		theElement->IsSelected=0;
		if (theElement->Type>0)
		{
			CElement *object=(CElement*)theElement->pElementObject;
			if (object)
			{
				if (object->Expression1) ((CExpression*)(object->Expression1))->DeselectExpressionExceptKeyboardSelection();
				if (object->Expression2) ((CExpression*)(object->Expression2))->DeselectExpressionExceptKeyboardSelection();
				if (object->Expression3) ((CExpression*)(object->Expression3))->DeselectExpressionExceptKeyboardSelection();
			}
		}
	}
}

void CExpression::DeselectExpression()
{
	m_ParenthesesSelected=0;
	m_Selection=0;
	m_IsRowInsertion=0;
	m_IsColumnInsertion=0;
	m_IsMatrixElementSelected=0;
	m_IsPointerHover=0;

	tElementStruct *theElement=m_pElementList;
	for (int i=m_NumElements-1;i>=0;i--,theElement++)
	{
		theElement->IsSelected=0;
		if (theElement->Type>0)
		{
			CElement *object=(CElement*)theElement->pElementObject;
			if (object)
			{
				if (object->Expression1) ((CExpression*)(object->Expression1))->DeselectExpression();
				if (object->Expression2) ((CExpression*)(object->Expression2))->DeselectExpression();
				if (object->Expression3) ((CExpression*)(object->Expression3))->DeselectExpression();
			}
		}
	}
}

//selects and returns object the cursor is pointing at
//it work recursively (can return its subelements)
CObject* CExpression::SelectObjectAtPoint(CDC* DC, short zoom, short X, short Y,short *IsExpression, char *IsParenthese,char ForceInsertionPoints)
{
	int i;
	if ((DC==NULL) || (X<-5000) || (X>30000) || (Y<-5000) || (Y>15000) || (IsExpression==NULL)) return NULL;

	if ((m_IsVertical) && (m_pPaternalExpression==NULL)) 
	{
		short tmp=X;
		X=m_OverallLength/2-Y;
		Y=tmp-m_OverallAbove;
	}

	m_RowSelection=0;
	m_ColumnSelection=0;
	m_IsRowInsertion=0;
	m_IsColumnInsertion=0;

	if (zoom<5) zoom=5;
	if (zoom>5000) zoom=5000;
	int ActualSize=this->GetActualFontSize(zoom);

	int startItem=-1; //start item of an matrix cell
	int column=0,row=0;
	this->m_IsPointerHover=1;
	*IsParenthese=0;

	int insertion_points_only=0; //if only insertion points are to be touched (for example if ALT key is held down)
	int no_insertion_points=0; //if insertion points are not to be touched (for example if SHIFT key is held down)
	int delta=0; //used in insertion_points_only mode to allow easier selection of an insertion point)
	if (((GetKeyState(VK_MENU)&0xFFFE)) || (ForceInsertionPoints==2) || (QuickTypeUsed)) {insertion_points_only=1;delta=2*m_MarginX/3;}
	else if (((GetKeyState(VK_SHIFT)&0xFFFE)) || (TouchMouseMode)) {if (ForceInsertionPoints==0) no_insertion_points=1;}

	//check if the pointer is pointing at any element or insertion point inside the Expression
	for (i=0;i<=m_NumElements;i++)
	{
		tElementStruct *theElement=m_pElementList+i;
		if (startItem==-1) startItem=i;

		//handling matrices
		if ((!insertion_points_only) && (m_MatrixRows) && (m_MatrixColumns))
		if ((i==m_NumElements) || (theElement->Type==11) || (theElement->Type==12))
		{
			int Ybaseline=m_MatrixRows[row].y;
			int startX=m_MatrixColumns[column].x;
			int endX=m_MatrixColumns[column].x+m_MatrixColumns[column].length;
			int maxAbove=-m_MatrixRows[row].above+Ybaseline;
			int maxBelow=m_MatrixRows[row].below+Ybaseline;

			if (startItem==i) endX=startX;

			int t1=m_OverallLength-((m_DrawParentheses)?m_ParentheseWidth:0);
			int t2=((m_DrawParentheses)?m_ParentheseWidth:0);
			if ((GetKeyState(VK_SHIFT)&0xFFFE)==0)
			if (TouchMouseMode==0)
			if ( ((X>=endX) && (X<t1) && (i==m_NumElements) && (Y>m_OverallBelow-ActualSize/6)) ||
				 /*((X>=endX) && (X<t1) && (row==0) && (column==m_MaxNumColumns-1) && (Y<-m_OverallAbove+ActualSize/6)) ||*/
				 ((X<=startX) && (X>t2) && (column==0) && (row==m_MaxNumRows-1) && (Y>m_OverallBelow-ActualSize/6)) 
				 /*((X<=startX) && (X>t2) && (column==0) && (row==0) && (Y<-m_OverallAbove+ActualSize/6))*/)
			{
				//the cursor is pointing at the corner of the expression - select the whole expression
				if (ContainsBlinkingCursor()) return NULL;
				SelectExpression(2);
				m_Selection=0x7FFF;
				*IsExpression=0x7FFF;
				return (CObject*)this;
			}

			if ((m_MaxNumRows==1) && (m_MaxNumColumns==1))
			{
				maxAbove=-m_OverallAbove;
				maxBelow=m_OverallBelow;
			}

			if ((TouchMouseMode==0) && ((GetKeyState(VK_SHIFT)&0xFFFE)==0))
			if ((m_MaxNumRows>1) || (m_MaxNumColumns>1))
			{
				//check if the mouse is pointing at column insert point
				if ((Y>=maxAbove) && (Y<=maxBelow))
				{
					int lx;
					if (column>0) lx=m_MatrixColumns[column-1].x+m_MatrixColumns[column-1].length;
					else lx=m_MatrixColumns[column].x-m_MarginX;

					if ((X<m_MatrixColumns[column].x) && (X>lx))
					{
						m_RowSelection=row;
						m_ColumnSelection=column;
						m_IsColumnInsertion=1;
						m_IsRowInsertion=0;
						m_Selection=0;
						*IsExpression=i+1;
						return(CObject*)this;
					}
					if (column==m_MaxNumColumns-1)
					if ((X>m_MatrixColumns[column].x+m_MatrixColumns[column].length) && (X<m_MatrixColumns[column].x+m_MatrixColumns[column].length+m_MarginX))
					{
						m_RowSelection=row;
						m_ColumnSelection=column+1;
						m_IsColumnInsertion=1;
						m_IsRowInsertion=0;
						m_Selection=0;
						*IsExpression=i+1;
						return(CObject*)this;
					}
				}

				//check if the mouse is pointing at row insert point
				if ((X>m_MatrixColumns[column].x) && (X<m_MatrixColumns[column].x+m_MatrixColumns[column].length))
				{
					int ly;
					if (row==m_MaxNumRows-1) ly=maxBelow+m_MarginY;
					else ly=m_MatrixRows[row+1].y-m_MatrixRows[row+1].above;

					if ((Y>maxBelow+m_MarginY/4) && (Y<=ly-m_MarginY/4)) 
					{
						m_RowSelection=row+1;
						m_ColumnSelection=column;
						m_IsColumnInsertion=0;
						m_IsRowInsertion=1;
						m_Selection=0;
						*IsExpression=i+1;
						return(CObject*)this;
					}

					if (row==0) ly=maxAbove-m_MarginY;
					else ly=m_MatrixRows[row-1].y+m_MatrixRows[row-1].below;

					if ((Y<maxAbove-m_MarginY/4) && (Y>=ly+m_MarginY/4)) 
					{
						m_RowSelection=row;
						m_ColumnSelection=column;
						m_IsColumnInsertion=0;
						m_IsRowInsertion=1;
						m_Selection=0;
						*IsExpression=i+1;
						return(CObject*)this;
					}
				}
			}

			if ((X>startX) && (X<endX))
			{
				if (((Y<=maxBelow+m_MarginY/4) && (Y>=maxBelow-ActualSize/8)) ||
					((Y>=maxAbove-m_MarginY/4) && (Y<=maxAbove+ActualSize/8)))
				{
					if ((startItem==0) && (i==m_NumElements))
					{
						//all items are being selected
						if (ContainsBlinkingCursor()) return NULL;
						SelectExpression(2); //no parentheses included in selection
						m_Selection=0x7FFF;
						*IsExpression=0x7FFF;
						return (CObject*)this;
					}
					//select the whole matrix element
					SelectMatrixElement(row,column);
					if ((ClipboardExpression) && ((ClipboardExpression->m_MaxNumColumns>1) || (ClipboardExpression->m_MaxNumRows>1)))
					{
						//there is some matrix/vector in clipboard expression that we are carying with the cursor
						//adjust selection according to its size so that cell-replacement can be done
						int ii,jj;
						for (ii=row;ii<row+ClipboardExpression->m_MaxNumRows;ii++)
							for (jj=column;jj<column+ClipboardExpression->m_MaxNumColumns;jj++)
								SelectMatrixElement(ii,jj);
					}
					m_Selection=0;
					*IsExpression=-startItem;
					return (CObject*)this;
				}
			}
			column++;
			startItem=-1;
			if (theElement->Type==12) {column=0;row++;}
		}
		
		//checking if particular elements are pointed-at (touched)
		if (i<m_NumElements)
		{
			int is_ok=0;
			if ((Y>=theElement->Y_pos-theElement->Above-ActualSize/20) && (Y<=theElement->Y_pos+theElement->Below+ActualSize/20))
			{
				int ldelta=delta;
				int rdelta=delta;
				if (theElement->Type==3) rdelta=ActualSize/8;
				if ((Y>theElement->Y_pos+theElement->Below-ActualSize/2) || (Y<=theElement->Y_pos-theElement->Above+ActualSize/2))
				{
					if (theElement->Type==3) rdelta=0;
					if (theElement->Type==7) {if (theElement->pElementObject->Data1[0]!='/') ldelta=0; else rdelta=0;}
					if (theElement->Type==9) rdelta=0;
					if (theElement->Type==4) rdelta=0;
				}
				if ((X>theElement->X_pos+ldelta) && (X<theElement->X_pos+theElement->Length-rdelta)) 
				{
					is_ok=1;
				}

				if (is_ok==0)
				{
					//in some cases (variable with indexes or exponents) allow non-rectangle regions (so that index/exponent end insertion point can be touched)
					if ((theElement->Type==3) && (theElement->pElementObject->Expression1))
					{
						CExpression* base=(CExpression*)theElement->pElementObject->Expression1;
						int has_index=0;
						if (base->m_DrawParentheses==0)
						{
							if (((base->m_pElementList+base->m_NumElements-1)->Type==1) && ((base->m_pElementList+base->m_NumElements-1)->pElementObject->Expression1)) 
								has_index=1;
							if (((base->m_pElementList+base->m_NumElements-1)->Type==5) && ((base->m_pElementList+base->m_NumElements-1)->pElementObject->Expression2)) 
								has_index=1;
						}
						if ((Y<=theElement->Y_pos-2*this->m_MarginY/3) && (X>theElement->X_pos+ldelta) && (X<theElement->X_pos+theElement->Length+2*this->m_MarginX/3-rdelta))
							is_ok=1;
						if (has_index)
						if ((Y>theElement->Y_pos+this->m_MarginY) && (X>theElement->X_pos+ldelta) && (X<theElement->X_pos+theElement->Length+2*this->m_MarginX/3-rdelta))
							is_ok=1;
					}
					if ((theElement->Type==1) && (theElement->pElementObject->Expression1))
					{
						//special handling for indexes
						if ((Y>theElement->Y_pos+this->m_MarginY) && (X>theElement->X_pos+delta) && (X<theElement->X_pos+theElement->Length+2*this->m_MarginX/3))
							is_ok=1;
					}
				}
			}

			if (is_ok)
			{
				if ((theElement->Type==0) || (theElement->Type==11) || (theElement->Type==12))
				{
					//this is only an empty frame (placeholder)
					//we will pretend exactly as if it is clicked at insertion point just before this element
					m_Selection=i+1;
					*IsExpression=i+1;
					return (CObject*)this;
				}
				
				//an element is being pointed at - we will call its 'selectAtPoint' function to recursively determine which final element is being touched
				CObject *obj=NULL;
				if (theElement->pElementObject)
				{
					obj=theElement->pElementObject->SelectAtPoint(DC,zoom,X-theElement->X_pos,Y-theElement->Y_pos,IsExpression,IsParenthese,i);
					if (obj==NULL)
					{
						m_Selection=0;
						*IsExpression=0;
						return NULL;
					}
				}
				m_Selection=0;
				if (obj==(CObject*)theElement->pElementObject)
					theElement->IsSelected=1;
				return obj;
			}
		}
	}

	SelectedTab=0;

	if (!insertion_points_only)
	{
		//check if it is pointing at the parenthese 
		if (m_DrawParentheses) 
		{
			int parenthese_width_top=0;
			int parenthese_width_bottom=0;
			int parenthese_width_right=0;
			int parenthese_width_left=0;
			char parenthese_shape=m_DrawParentheses; //this contains the shape of parenth. or 0 if no parentheses are to be displayed
			if (m_ParenthesesFlags&0x04) //if parentheses are horizontal
			{
				if ((m_ParenthesesFlags&0x08)==0)
					parenthese_width_top=m_ParentheseWidth;
				if ((m_ParenthesesFlags&0x10)==0)
					parenthese_width_bottom=m_ParentheseWidth;
			}
			else
			{
				if ((m_ParenthesesFlags&0x08)==0)
					parenthese_width_left=m_ParentheseWidth;
				if ((m_ParenthesesFlags&0x10)==0)
					parenthese_width_right=m_ParentheseWidth;
			}
			if ((parenthese_shape=='x') || (parenthese_shape=='b')) //for box or crossed
			{
				parenthese_width_top=parenthese_width_bottom=parenthese_width_left=parenthese_width_right=m_ParentheseWidth;
			}
			
			if (IsHighQualityRendering) {parenthese_width_left=max(1,3*parenthese_width_left/4);parenthese_width_right=max(1,3*parenthese_width_right/4);}
			if ((X<parenthese_width_left) || (X>m_OverallLength-parenthese_width_right) ||
				(Y<-m_OverallAbove+parenthese_width_top) || (Y>m_OverallBelow-parenthese_width_bottom))
			{
				if (ContainsBlinkingCursor()) return NULL;
				m_ParenthesesSelected=1;
				SelectExpression(1);
				m_Selection=0x7FFF;
				*IsExpression=0x7FFF;
				*IsParenthese=1;
				return (CObject*)this;
			}
		}


		//then check if it is pointing at the expression edge (selecting all elements in the Expression)
		if ((TouchMouseMode==0) && (m_MaxNumRows==1) && ((GetKeyState(VK_SHIFT)&0xFFFE)==0))
		{
			//int maxAbove=m_OverallAbove-ActualSize/6;
			int maxBelow=m_OverallBelow-ActualSize/6;
			//if (IsHighQualityRendering) {maxAbove+=ActualSize/16;maxBelow+=ActualSize/16;}
			int maxXb;
			//int minXa;
			//int maxXa;
			if (m_NumElements)
				maxXb=max((m_pElementList+m_NumElements-1)->X_pos+(m_pElementList+m_NumElements-1)->Length,ActualSize);
			/*minXa=min(m_pElementList->X_pos,this->m_OverallLength-ActualSize);
			maxXa=this->m_OverallLength;
			for (int i=0;i<m_NumElements;i++) //for multi-line expressions, the uppermost-line length is determined
			{
				tElementStruct *ts=m_pElementList+i;
				if ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF))
				{
					maxXa=ts->X_pos+ts->Length;
					break;
				}
			}*/

			if (/*((Y<=-maxAbove) && (X<=maxXa) && (X>=minXa)) ||*/ ((Y>=maxBelow) && (X<=maxXb)))
			{
				if (ContainsBlinkingCursor()) return NULL;
				SelectExpression(2);
				m_Selection=0x7FFF;
				*IsExpression=0x7FFF;
				return (CObject*)this;
			}
		}
	}


	if (no_insertion_points) return NULL;

	//Finally check if it is pointing between elements (insertion point)
	if (m_NumElements==0) 
	{
		//an empty expression (should not be) 
		m_Selection=1;
		*IsExpression=1;
		return (CObject*)this;
	}
	
	//checking the very last insertion point
	{
		tElementStruct *theElement;
		theElement=m_pElementList+m_NumElements-1;

		int xHighLimit=theElement->X_pos+theElement->Length+5*m_MarginX/2+delta;
		
		if ((this->m_MaxNumColumns>1) || (this->m_MaxNumRows>1))
		{
			xHighLimit=min(xHighLimit,this->m_MatrixColumns[this->m_MaxNumColumns-1].x+this->m_MatrixColumns[this->m_MaxNumColumns-1].length);
		}

		if ((X>=theElement->X_pos+theElement->Length-delta)  && (X<=xHighLimit) 
			&& (Y>theElement->Y_pos-ActualSize/2) && (Y<theElement->Y_pos+ActualSize/2))
		if ((this->m_IsKeyboardEntry!=m_NumElements) || (theElement->pElementObject->Data1[0]))
		{
			if (theElement->Type==0) //the dummy object can be only pointed before
			{
				m_Selection=m_NumElements;
				*IsExpression=m_NumElements;
				return (CObject*)this;
			}
			
			//if (!insertion_points_only)
			if (ClipboardExpression==NULL)
			if ((theElement->Type==1) && (theElement->pElementObject->m_Text) && (X<theElement->X_pos+theElement->Length+m_MarginX*2/3))
			{
				CObject *obj=(theElement->pElementObject)->SelectAtPoint(DC,zoom,X-theElement->X_pos,Y,IsExpression,IsParenthese,1);
				if (obj) theElement->IsSelected=1;
				return obj;
			}

			m_Selection=m_NumElements+1;
			*IsExpression=m_NumElements+1;

			return (CObject*)this;
		}
	}

	//checking the very first insertion point
	{
		tElementStruct *theElement;
		theElement=m_pElementList;
		int xLowLimit=theElement->X_pos-5*m_MarginX/2;
		if ((this->m_MaxNumColumns>1) || (this->m_MaxNumRows>1))
		{
			xLowLimit=max(xLowLimit,0);
		}
		if ((X<=theElement->X_pos+delta) && (X>xLowLimit) &&
			(Y>theElement->Y_pos-ActualSize/2) && (Y<theElement->Y_pos+ActualSize/2))
			if ((this->m_IsKeyboardEntry!=1) || (theElement->pElementObject->Data1[0]))
		{
			//check the space just before an element
			//if (!insertion_points_only)
			if (ClipboardExpression==NULL)
			if ((theElement->Type==1) && (theElement->pElementObject->m_Text) && (X>theElement->X_pos-m_MarginX/2))
			{
				//babaluj
				CObject *obj=(theElement->pElementObject)->SelectAtPoint(DC,zoom,X-theElement->X_pos,Y,IsExpression,IsParenthese,1);
				if (obj) theElement->IsSelected=1;
				return obj;
			}

			m_Selection=1;
			*IsExpression=1;

			return (CObject*)this;
		}
	}

	//checking all other insertion points
	{
		int row=0;
		int col=0;
		for (i=1;i<m_NumElements;i++)
		{
			tElementStruct *theElement;
			tElementStruct *prevElement;
			theElement=m_pElementList+i;
			prevElement=m_pElementList+i-1;
			int after_word=0;
			if (prevElement->Type==1) after_word=1;
	

			int extends=0;
			int extends2=0;
			if (((prevElement->Type==2) && (prevElement->pElementObject->Data1[0]==(char)0xFF))  || //newline
				(prevElement->Type==11) || (prevElement->Type==12))
				extends=3*m_MarginX/2;
			if (i<m_NumElements-1)
			{
				tElementStruct *postElement=m_pElementList+i+1;
				if (((theElement->Type==2) && (theElement->pElementObject->Data1[0]==(char)0xFF)) || //newline
					(theElement->Type==11) || (theElement->Type==12))
					extends2=3*m_MarginX/2;
			}


			int xHighLimit=theElement->X_pos+delta+extends2;
			int xLowLimit=(after_word)?(prevElement->X_pos+prevElement->Length-delta-extends):(theElement->X_pos-m_MarginX-delta-extends);
			if ((this->m_MaxNumColumns>1) || (this->m_MaxNumRows>1))
			{
				xHighLimit=min(xHighLimit,this->m_MatrixColumns[col].x+this->m_MatrixColumns[col].length);
				xLowLimit=max(xLowLimit,this->m_MatrixColumns[col].x);
			}
			if (theElement->Type==11) col++;
			if (theElement->Type==12) {col=0;row++;}
			


			if ((X<=xHighLimit) && (X>=xLowLimit) 
				 && (Y>theElement->Y_pos-ActualSize/2) && (Y<theElement->Y_pos+ActualSize/2))
			if ((this->m_IsKeyboardEntry!=i+1) || (theElement->pElementObject->Data1[0]))
			if ((this->m_IsKeyboardEntry!=i) || ((m_pElementList+m_IsKeyboardEntry-1)->pElementObject->Data1[0]))
			{
				if (ClipboardExpression==NULL)
				if ((prevElement->Type==1) && (prevElement->pElementObject->m_Text) && (X<=theElement->X_pos-m_MarginX/2-m_MarginX/8))
				{
					//babaluj
					CObject *obj=(prevElement->pElementObject)->SelectAtPoint(DC,zoom,X-prevElement->X_pos,Y,IsExpression,IsParenthese,1);
					if (obj) prevElement->IsSelected=1;
					return obj;
				}
				//if (!insertion_points_only)
				if (ClipboardExpression==NULL)
				if ((theElement->Type==1) && (theElement->pElementObject->m_Text) && (X>theElement->X_pos-m_MarginX/2-m_MarginX/8))
				{
					//babaluj
					CObject *obj=(theElement->pElementObject)->SelectAtPoint(DC,zoom,X-theElement->X_pos,Y,IsExpression,IsParenthese,1);
					if (obj) theElement->IsSelected=1;
					return obj;
				}
				//check the space just before an element
				if (((theElement->Type==11) || (theElement->Type==12)) && (prevElement->Type==0))
				{
					m_Selection=i;
					*IsExpression=i;
					return (CObject*)this;
				}
				m_Selection=i+1;
				*IsExpression=i+1;
				return (CObject*)this;
			}
		}
	}

	return NULL;
}


void CExpression::AddToStackClipboard(int add_forcefully)
{
	//check if this is a very simple expression - in this case we dont't add it to the clipboard
	//(because it is easier to type it than to paste it)

	if (add_forcefully==0)
	{
		if (GetKeyState(VK_CONTROL)&0xFFFE)return; //we do not remember keyboard accelerator generated objects
		if (this->m_NumElements==1)
		{
			if (this->m_pElementList->Type==0) return;

			if (this->m_pElementList->Type==1)
			{
				if (strlen(this->m_pElementList->pElementObject->Data1)==1)
				{
					char ch=this->m_pElementList->pElementObject->Data1[0];
					if ((ch>=0) && (ch<='z')) return;
				}
			}
			if (this->m_pElementList->Type==2)
			{
				char ch=this->m_pElementList->pElementObject->Data1[0];
				if ((ch=='+') || (ch=='-') || (ch=='/') || (ch==(char)0xD7) || (ch=='>') || (ch=='<') || (ch=='=')) return;
			}
		}
		if (this->m_NumElements>25) return; //we are not going to add too long objects either
	}
	//int i;
	//check if we need to add the expression into the stack-clipboard
	/*CalcStructuralChecksumOnly=1;
	unsigned int chksm=this->CalcChecksum();
	for (i=0;i<5;i++)
	{
		if ((prevClipboardExpression[i]))
		{
			int chksm2=prevClipboardExpression[i]->CalcChecksum();
			if (chksm==chksm2)
			{
				//we find the same object already in the stack-clipboard list - we are just reordering
				CExpression *temp=prevClipboardExpression[i];
				for (int j=i;j>0;j--)
					prevClipboardExpression[j]=prevClipboardExpression[j-1];
				prevClipboardExpression[0]=temp;
				break;
			}
		}
	}
	CalcStructuralChecksumOnly=0;*/


	//if (i==5)
	{
		if (prevClipboardExpression) delete prevClipboardExpression;
		prevClipboardExpression=new CExpression(NULL,NULL,100);
		prevClipboardExpression->CopyExpression(this,0,0,0);
	}
		
}

// Copies all data from original expression into this one
int CopyExpressionSpecialFlag=0;
extern int LastTakenChecksum;
int CExpression::CopyExpression(const CExpression* Original,const char OnlySelected,const char selection_type,const char update_clipboard)
{
	//first delete all data in this expression if not empty
	if ((m_NumElements!=1) || (m_pElementList->Type!=0))
	{
		Delete();
	}

	//check if original is valid
	if (Original==NULL) return 0;
	if (Original->m_NumElements<0) return 0;
	if (Original->m_NumElements>0x7FFF) return 0;

	if (OnlySelected==2) CopyExpressionSpecialFlag=1;
	
	//now copy data from original
	int i,j=0;
	const int num_elements=Original->m_NumElements;

	if (OnlySelected!=1)
	{
		tElementStruct *theElement=Original->m_pElementList;
		for (i=0;i<num_elements;i++,theElement++)
		{
			if (!InsertElement(theElement,j++)) 
			{
				//some unexpected error (return)
				if (OnlySelected==2) CopyExpressionSpecialFlag=0;
				return 0;
			}
		}
	}
	else
	{
		int lastrow=-1,lastcol=1;
		int row=0,column=0;
		char tmp_data[24];
		tmp_data[0]=0;
		int data_copied=0;
		int is_matrix=0;
		tElementStruct *theElement=Original->m_pElementList;
		for (i=0;i<num_elements;i++,theElement++)
		{			
			if (theElement->Type==11) {column++;if ((data_copied) && (!tmp_data[0])) memcpy(tmp_data,theElement->pElementObject->Data1,24);if (OnlySelected==1) theElement->IsSelected=0;}
			if (theElement->Type==12) {row++;column=0;if ((data_copied) && (!tmp_data[0])) memcpy(tmp_data,theElement->pElementObject->Data1,24);if (OnlySelected==1) theElement->IsSelected=0;}
			if ((theElement->IsSelected==selection_type) || (OnlySelected!=1))
			{
				if (OnlySelected==1)
				{
					if ((lastrow!=-1) && (lastcol!=-1))
					{
						if (lastrow!=row) {is_matrix=1;InsertEmptyElement(j,12,0);memcpy((m_pElementList+j)->pElementObject->Data1,tmp_data,24);data_copied=0;tmp_data[0]=0;j++;}
						else if (lastcol!=column) {is_matrix=1;InsertEmptyElement(j,11,0);	memcpy((m_pElementList+j)->pElementObject->Data1,tmp_data,24);data_copied=0;tmp_data[0]=0;j++;}
					}
				}
				if ((OnlySelected!=1) || (theElement->Type!=1) || (theElement->pElementObject->Data1[0]))
				{
					data_copied=1;
					if (!InsertElement(theElement,j)) 
					{
						//some unexpected error (return)
						if (OnlySelected==2) CopyExpressionSpecialFlag=0;
						return 0;
					}
					j++;
				}
				lastrow=row;
				lastcol=column;
			}
		}
		if (is_matrix)
		{
			if (lastrow!=row) {is_matrix=1;InsertEmptyElement(j,12,0);memcpy((m_pElementList+j)->pElementObject->Data1,tmp_data,24);data_copied=0;tmp_data[0]=0;j++;}
			else if (lastcol!=column) {is_matrix=1;InsertEmptyElement(j,11,0);	memcpy((m_pElementList+j)->pElementObject->Data1,tmp_data,24);data_copied=0;tmp_data[0]=0;j++;}

		}
	}
	m_Selection=0;

	m_StartAsText=Original->m_StartAsText;
	m_IsHeadline=Original->m_IsHeadline;
	m_Color=Original->m_Color;
	m_IsComputed=Original->m_IsComputed;
	m_Alignment=Original->m_Alignment;
	m_ParentheseShape=Original->m_ParentheseShape;
	m_ParenthesesFlags=Original->m_ParenthesesFlags;
	if (m_pPaternalExpression) m_IsVertical=0; else m_IsVertical=Original->m_IsVertical;

	if (OnlySelected==1)
	{
		if (!(Original->m_ParenthesesSelected)) m_ParenthesesFlags&=0xFE;  //clear show parentheses flag
		if ((Original->m_DrawParentheses) && (Original->m_ParenthesesSelected)) m_ParenthesesFlags|=0x01; //set show parentheses flag
	}
	if (CopyExpressionSpecialFlag)
	{
		m_IsKeyboardEntry=Original->m_IsKeyboardEntry;
		m_KeyboardCursorPos=Original->m_KeyboardCursorPos;
	}
	if (OnlySelected==2) CopyExpressionSpecialFlag=0;

	if ((Original->m_MaxNumRows>1) || (Original->m_MaxNumColumns>1))
	{
		//we must call calculate size in order to generate valid matrix/table parameters
		//AdjustMatrix();
		CDC *DC=pMainView->GetDC();
		short l,a,b;
		this->CalculateSize(DC,ViewZoom,&l,&a,&b);
		pMainView->ReleaseDC(DC);
	}

	//special handling - if copied into clipboard, copy also into windows clipboard
	if ((this==ClipboardExpression) && (update_clipboard))
	{
		CopyToWindowsClipboard();
	}

	return 1;
}


//this function deletes all exprssion contents (including its subelements)
//it then creates one single dummy element of the expression (empty frame)
void CExpression::Delete(void)
{
	if (KeyboardEntryObject==(CObject*)this) {KeyboardEntryObject=NULL;KeyboardEntryBaseObject=NULL;}

	m_Selection=0;
	m_ModeDefinedAt=0;
	m_IsPointerHover=0;
	m_IsMatrixElementSelected=0;

	if (m_MatrixRows) {HeapFree(ProcessHeap,0,m_MatrixRows);m_MatrixRows=NULL;}
	if (m_MatrixColumns) {HeapFree(ProcessHeap,0,m_MatrixColumns);m_MatrixColumns=NULL;}

	if (m_pElementList==NULL)
	{
		m_ElementListReservations=1;
		m_pElementList=(tElementStruct*)HeapAlloc(ProcessHeap,0,sizeof(tElementStruct));
		if (m_pElementList==NULL) {AfxMessageBox("Cannot reserve memory(3)",MB_OK,NULL);return;}
	}
	else
	{
		tElementStruct *theElement=m_pElementList+m_NumElements-1;
		for (;theElement>=m_pElementList;theElement--)
			if (theElement->pElementObject)
				delete theElement->pElementObject;
	}
	m_NumElements=1;

	//create an empty frame object
	m_pElementList->Type=0;
	m_pElementList->IsSelected=0;
	m_pElementList->pElementObject=NULL;
	m_pElementList->Decoration=0;

	m_ParentheseShape='(';
	m_ParenthesesFlags=0;
	m_ParenthesesSelected=0;
	m_IsKeyboardEntry=0;
	m_KeyboardCursorPos=0;
	m_RowSelection=0;
	m_ColumnSelection=0;
	m_IsColumnInsertion=0;
	m_IsRowInsertion=0;
	m_Alignment=0;
	m_MaxNumRows=1;
	m_MaxNumColumns=1;
	m_IsComputed=0;
	m_IsVertical=0;
	m_Color=-1;
	m_IsHeadline=0;
	m_DrawParentheses=0;

	return;
}


//this function inserts the given element at the given position into this expression
//if neccessary, te function expands memory list (note: the copy of original object is made and inserted)
int CExpression::InsertElement(const tElementStruct* Element, int position)
{
	if (Element==NULL) return 0;
	if (position<0) return 0;
	if (position>m_NumElements) return 0;
	//if (Element->Type<0) return 0;
	if (m_NumElements>0x7FFF-2) return 0; //0x7FFF-2 elements is the maximum for an expression

	CExpression *ccc=this;
	do
	{
		ccc->m_IsComputed=0;
		ccc=ccc->m_pPaternalExpression;
	} while (ccc);

	if ((m_NumElements>=position) && (position>0) && ((m_pElementList+position-1)->Type==0)
		&& (Element->Type!=11) && (Element->Type!=12)) position--;

	if ((m_NumElements>position) && ((m_pElementList+position)->Type==0))
	{
		//only the 'empty frame' is part of expression - will be replaced
		tElementStruct *ts=m_pElementList+position;
		ts->Type=Element->Type;
		ts->IsSelected=0;
		ts->Decoration=Element->Decoration;
		ts->X_pos=Element->X_pos;
		ts->Y_pos=Element->Y_pos;
		ts->Length=Element->Length;
		ts->Above=Element->Above;
		ts->Below=Element->Below;
		if ((Element->Type>0) /*&& (Element->Type!=11) && (Element->Type!=12)*/)
		{
			CElementInitPaternalExpression=(CObject*)this;
			CElementInitType=Element->Type;
			ts->pElementObject=new CElement();
			ts->pElementObject->CopyElement(Element->pElementObject);
		}
		else
			ts->pElementObject=NULL;
		return 1;
	}


	//expanding the element list
	m_NumElements++;
	if (m_NumElements>m_ElementListReservations)
	{
		if (m_ElementListReservations==1) m_ElementListReservations+=3; else m_ElementListReservations+=6;
		m_pElementList=(tElementStruct*)HeapReAlloc(ProcessHeap,0,(void*)m_pElementList,m_ElementListReservations*sizeof(tElementStruct));
		if (m_pElementList==NULL) {AfxMessageBox("Cannot alloc memory!!!",MB_OK,0);return 0;}
	}

	//shifting data
	tElementStruct *ts=m_pElementList+position;
	memmove(ts+1,ts,(m_NumElements-position-1)*sizeof(tElementStruct));


	//creating the element
	ts->Type=Element->Type;
	ts->IsSelected=0;
	ts->Decoration=Element->Decoration;
	ts->X_pos=Element->X_pos;
	ts->Y_pos=Element->Y_pos;
	ts->Length=Element->Length;
	ts->Above=Element->Above;
	ts->Below=Element->Below;
	if ((Element->Type>0) /*&& (Element->Type!=11) && (Element->Type!=12)*/ && (Element->pElementObject))
	{
		CElementInitPaternalExpression=(CObject*)this;
		CElementInitType=Element->Type;
		ts->pElementObject=new CElement();
		ts->pElementObject->CopyElement(Element->pElementObject);
	}
	else
		ts->pElementObject=NULL;
	return 1;
}


//this function moves the given element at the given position into this expression
//if neccessary, te function expands memory list. (note - the original element object is inserted, not it's copy)
int CExpression::MoveElementInto(const tElementStruct* Element, int position)
{
	if (Element==NULL) return 0;
	if (position<0) return 0;
	if (position>m_NumElements) return 0;
	if (Element->Type<0) return 0;
	if (m_NumElements>0x7FFF-2) return 0; //0x7FFF-2 elements is the maximum for an expression

	CExpression *ccc=this;
	do
	{
		ccc->m_IsComputed=0;
		ccc=ccc->m_pPaternalExpression;
	} while (ccc);

	if ((m_NumElements>=position) && (position>0) && ((m_pElementList+position-1)->Type==0)
		&& (Element->Type!=11) && (Element->Type!=12)) position--;

	if ((m_NumElements>position) && ((m_pElementList+position)->Type==0))
	{
		//only the 'empty frame' is part of expression - will be replaced
		tElementStruct *ts=m_pElementList+position;
		ts->Type=Element->Type;
		ts->IsSelected=0;
		ts->Decoration=Element->Decoration;
		ts->X_pos=Element->X_pos;
		ts->Y_pos=Element->Y_pos;
		ts->Length=Element->Length;
		ts->Above=Element->Above;
		ts->Below=Element->Below;
		if (Element->Type>0)
			ts->pElementObject=Element->pElementObject;
		else
			ts->pElementObject=NULL;
		return 1;
	}

	//expanding the element list
	m_NumElements++;
	if (m_NumElements>m_ElementListReservations)
	{
		if (m_ElementListReservations==1) m_ElementListReservations+=3; else m_ElementListReservations+=6;
		m_pElementList=(tElementStruct*)HeapReAlloc(ProcessHeap,0,(void*)m_pElementList,m_ElementListReservations*sizeof(tElementStruct));
		if (m_pElementList==NULL) {AfxMessageBox("Cannot alloc memory!!!",MB_OK,0);return 0;}
	}

	//moving data
	tElementStruct *ts=m_pElementList+position;
	memmove(ts+1,ts,(m_NumElements-position-1)*sizeof(tElementStruct));

	//creating the element
	ts->Type=Element->Type;
	ts->IsSelected=0;
	ts->Decoration=Element->Decoration;
	ts->X_pos=Element->X_pos;
	ts->Y_pos=Element->Y_pos;
	ts->Length=Element->Length;
	ts->Above=Element->Above;
	ts->Below=Element->Below;
	if (Element->Type>0)
		ts->pElementObject=Element->pElementObject;
	else
		ts->pElementObject=NULL;
	return 1;
}

/*
//This functions moves elements from one expression to another expression (elements are moved, not copied)
//TODO  -  unfinished
int CExpression::MovePortionInto(int position, CExpression *Original, int source_pos, int num_elements)
{
	int i;

	CExpression *ccc=this;
	do
	{
		ccc->m_IsComputed=0;
		ccc=ccc->m_pPaternalExpression;
	} while (ccc);

	if ((m_NumElements>=position) && (position>0) && ((m_pElementList+position-1)->Type==0)
		&& ((Original->m_pElementList+source_pos)->Type!=11) && ((Original->m_pElementList+source_pos)->Type!=12)) position--;

	tElementStruct *ts;
	if ((m_NumElements>position) && ((m_pElementList+position)->Type==0))
	{
		//expanding the element list
		m_NumElements+=num_elements-1;
		if (m_NumElements>m_ElementListReservations)
		{
			m_ElementListReservations=m_NumElements;
			m_pElementList=(tElementStruct*)HeapReAlloc(ProcessHeap,0,(void*)m_pElementList,m_ElementListReservations*sizeof(tElementStruct));
			if (m_pElementList==NULL) {AfxMessageBox("Cannot alloc memory (6)!!!",MB_OK,0);return 0;}
		}
		ts=m_pElementList+position;
		memmove(ts+num_elements-1,ts,(m_NumElements-position-2)*sizeof(tElementStruct));
	}
	else
	{
		//expanding the element list
		m_NumElements+=num_elements;
		if (m_NumElements>m_ElementListReservations)
		{
			m_ElementListReservations=m_NumElements;
			m_pElementList=(tElementStruct*)HeapReAlloc(ProcessHeap,0,(void*)m_pElementList,m_ElementListReservations*sizeof(tElementStruct));
			if (m_pElementList==NULL) {AfxMessageBox("Cannot alloc memory (7)!!!",MB_OK,0);return 0;}
		}
		ts=m_pElementList+position;
		memmove(ts+num_elements,ts,(m_NumElements-position-1)*sizeof(tElementStruct));
	}

	//moving elements
	for (i=0;i<num_elements;i++)
	{
		tElementStruct *Element=Original->m_pElementList+source_pos+i;
		ts->Type=Element->Type;
		ts->IsSelected=0;
		ts->Decoration=Element->Decoration;
		ts->X_pos=Element->X_pos;
		ts->Y_pos=Element->Y_pos;
		ts->Length=Element->Length;
		ts->Above=Element->Above;
		ts->Below=Element->Below;
		if (Element->Type>0)
			ts->pElementObject=Element->pElementObject;
		else
			ts->pElementObject=NULL;
		ts++;
	}

	
	tElementStruct *theElement;
	theElement=Original->m_pElementList+source_pos;

	//then reduce the element list
	memmove(theElement,theElement+num_elements,(Original->m_NumElements-source_pos-num_elements)*sizeof(tElementStruct));

	Original->m_NumElements-=num_elements;
	
	ccc=Original;
	do
	{
		ccc->m_IsComputed=0;
		ccc=ccc->m_pPaternalExpression;
	} while (ccc);
	

	if (Original->m_NumElements==0)
	{
		//if emptied, we will add a dummy 'empty frame'
		Original->m_pElementList->Type=0;
		Original->m_pElementList->IsSelected=0;
		Original->m_pElementList->pElementObject=NULL;
		Original->m_pElementList->X_pos=0;
		Original->m_pElementList->Y_pos=0;
		Original->m_pElementList->Length=0;
		Original->m_pElementList->Below=0;
		Original->m_pElementList->Above=0;

		Original->m_NumElements=1;
	}

	return 1;
}
*/

//this function copies original somewhere into the equation - the position
//to copy at, is specified in coordinates X,Y (in pixels). This is used
//to copy for clipboard, at mouse click.
CExpression *CExpression::CopyAtPoint(CDC* DC, short zoom, short X, short Y, CExpression* Original,int keyboard_select)
{
	if (zoom<5) zoom=5;
	if (zoom>5000) zoom=5000;
	if (X<-5000) return 0;
	if (X>30000) return 0;
	if (Y<-5000) return 0;
	if (Y>15000) return 0;
	if (Original==NULL) return 0;
	if (Original->m_NumElements<0) return 0;
	if (Original->m_NumElements>0x7FFF) return 0;

	//first, find the grand paternal expression
	CExpression *expr=this;
	while (expr->m_pPaternalExpression) expr=expr->m_pPaternalExpression;

	//now find the paternal expression of all selected expressions
	expr=expr->AdjustSelection(keyboard_select);

	//if found no selection, then continue using provided coordinates
	if (expr==NULL)
	{
		if (DC==NULL) 
		{
			expr=this;
		}
		else
		{
			short IsExpression;
			char IsParenthese;
			CObject *obj=SelectObjectAtPoint(DC,zoom,X,Y,&IsExpression,&IsParenthese);
			if (obj==NULL) return 0;
			if (IsExpression==0) return 0;
			expr=(CExpression*)obj;
		}
	}

	if (expr->m_Selection==0x7FFF)
	{
		//the whole expression being selected for replacement

		if (expr->m_DrawParentheses==0)
		{
			//if the destination expression has no parentheses, then just copy
			expr->CopyExpression(Original,0);
			return expr;
		}

		if (expr->m_ParenthesesSelected==0) //no parentheses are to be replaced
		{
			//the destination has parentheses, but are not selected for replacement
			if (Original->m_DrawParentheses)
			{
				//the original has parentheses, we will add these also
				expr->CopyExpression(Original,0);
				return expr;
			}

			//int p1=expr->m_ParentheseData;
			//int p2=expr->m_ParentheseHeightFactor;
			int p3=expr->m_ParentheseShape;
			int p4=expr->m_ParenthesesFlags;
			int tmp=expr->m_ParenthesesSelected;
			expr->CopyExpression(Original,0);
			//expr->m_ParentheseData=p1;
			//expr->m_ParentheseHeightFactor=p2;
			expr->m_ParentheseShape=(char)p3;
			expr->m_ParenthesesFlags=p4;
			return expr;
		}
		else
		{
			//parentheses are to be replaced, and original has no parentheses
			if ((Original->m_DrawParentheses==0) && (expr->m_pPaternalExpression) && 
				(expr->m_pPaternalElement) && (expr->m_pPaternalElement->m_Type==5) && 
				(Original->m_MaxNumRows==1) && (Original->m_MaxNumColumns==1))
			{
				//we are puting something over parentheses, we need to kill existing parentheses
				int i;
				for (i=0;i<expr->m_pPaternalExpression->m_NumElements;i++)
				{
					tElementStruct *ts=(expr->m_pPaternalExpression->m_pElementList)+i;
					if ((ts->Type==5) && (ts->pElementObject->Expression1==(CObject*)expr))
					{
						int j;
						for (j=0;j<Original->m_NumElements;j++)
						{
							tElementStruct *tts=Original->m_pElementList+j;
							expr->m_pPaternalExpression->InsertElement(tts,i+j+1);
						}
						expr->m_pPaternalExpression->DeleteElement(i);
						break;
					}
				}
				return expr;
			}

			//the original has parentheses, just copy
			expr->CopyExpression(Original,0);
			return expr;
		}
		return expr;
	}
	else if (expr->m_Selection)
	{
		int pos=expr->m_Selection-1;
		int IsExpressionEmpty=0;
		if (expr->m_NumElements==0) IsExpressionEmpty=1;
		if ((expr->m_NumElements==1) && (expr->m_pElementList->Type==0)) IsExpressionEmpty=1;
		//inserting into expression
		int OriginalIsText=Original->IsTextContained(-1);
		//int ThisIsText=expr->IsTextContained(pos);
		int ThisIsText=expr->DetermineInsertionPointType(pos);
		if ((expr->m_NumElements==1) && (expr->m_pElementList->Type==0)) ThisIsText=OriginalIsText;

		if ((Original->m_DrawParentheses) /*|| ((OriginalIsText!=ThisIsText) && (ThisIsText==0))*/ || 
			((!IsExpressionEmpty) && ((Original->m_MaxNumColumns>1) || (Original->m_MaxNumRows>1))))
		{
			//the original has parentheses (or is matrix/vector), we will add these also
			expr->InsertEmptyElement(pos,5,0);
			expr=(CExpression*)(((expr->m_pElementList+pos)->pElementObject)->Expression1);
			expr->CopyExpression(Original,0);
			/*if ((Original->m_DrawParentheses==0) && (OriginalIsText)) 
			{
				expr->m_DrawParentheses=expr->m_ParentheseShape='/';
				expr->m_ParenthesesFlags=0x01;
			}*/
			return expr;
		}

		//the original has no parentheses, so we will insert just here
		int i;
		for (i=0;i<Original->m_NumElements;i++)
		{
			int ret;
			tElementStruct *theElement;
			theElement=Original->m_pElementList+i;
			if ((theElement->Type==2) && (theElement->pElementObject->Data1[0]==(char)0xFF) && (expr->m_MaxNumRows==1) && (expr->m_MaxNumColumns==1))
			{
				//expr->m_IsText=1;
				expr->m_Alignment=1;
			}
			ret=expr->InsertElement(theElement,pos+i);

			if (ret==0) return 0;
		}
		return expr;
	}
	else
	{
		//we replace over all selected objects
		int i;
		int first_found=-1;
		int row=0,column=0;
		int first_found_row=-1;
		int first_found_column=-1;

		if (expr->m_IsColumnInsertion)
		{
			//column insertion
			int i;
			for (i=0;i<Original->m_MaxNumColumns;i++)
				InsertMatrixColumn(expr->m_ColumnSelection);

			expr->m_IsMatrixElementSelected=1;
			first_found=expr->FindMatrixElement(expr->m_RowSelection,expr->m_ColumnSelection,1);
			if (first_found==-1) return 0;
			first_found_row=expr->m_RowSelection;
			first_found_column=expr->m_ColumnSelection;
		}
		else if (expr->m_IsRowInsertion)
		{
			//row insertion
			int i;
			for (i=0;i<Original->m_MaxNumRows;i++)
				InsertMatrixRow(expr->m_RowSelection);

			expr->m_IsMatrixElementSelected=1;
			first_found=expr->FindMatrixElement(expr->m_RowSelection,expr->m_ColumnSelection,1);
			if (first_found==-1) return 0;
			first_found_row=expr->m_RowSelection;
			first_found_column=expr->m_ColumnSelection;
		}
		else
		{
			//overwrite (first delete content of existing cells - selected ones will be overwriten)
			for (i=0;i<expr->m_NumElements;i++)
			{
				tElementStruct *ts=expr->m_pElementList+i;
				if (ts->Type==11) {ts->IsSelected=0;column++;}
				if (ts->Type==12) {ts->IsSelected=0;column=0;row++;}
				if (ts->IsSelected)
				{
					if (first_found==-1) {first_found=i;first_found_row=row;first_found_column=column;}
					expr->DeleteElement(i);
					i--;
				}
			}
		}
		if (first_found==-1) {first_found=0;first_found_column=0;first_found_row=0;}

		if ((Original->m_DrawParentheses) || 
			(((Original->m_MaxNumColumns>1) || (Original->m_MaxNumRows>1)) && (!(expr->m_IsMatrixElementSelected))))
		{
			//the original has parentheses, we will add these also
			expr->InsertEmptyElement(first_found,5,0);
			expr=(CExpression*)(((expr->m_pElementList+first_found)->pElementObject)->Expression1);
			expr->CopyExpression(Original,0);
			return expr;
		}
		row=0;column=0;
		if (expr->m_IsMatrixElementSelected)
		{
			//we have to paste over matrix elements
			first_found=expr->FindMatrixElement(first_found_row,first_found_column,1);
			for (i=0;i<Original->m_NumElements;i++)
			{
				tElementStruct *ts=Original->m_pElementList+i;
				if (ts->Type==11) 
				{
					tCellAttributes att;
					if (Original->GetCellAttributes(row,column,&att))
						SetCellAttributes(first_found_row+row,first_found_column+column,*att.alignment,*att.top_border,*att.bottom_border,*att.left_border,*att.right_border);
					column++;
					first_found=expr->FindMatrixElement(first_found_row+row,first_found_column+column,1);
					continue;
				}
				if (ts->Type==12) 
				{
					tCellAttributes att;
					if (Original->GetCellAttributes(row,column,&att))
						SetCellAttributes(first_found_row+row,first_found_column+column,*att.alignment,*att.top_border,*att.bottom_border,*att.left_border,*att.right_border);
					if (i<Original->m_NumElements-1)
					{
						row++;column=0;
						first_found=expr->FindMatrixElement(first_found_row+row,first_found_column+column,1);
					}
					continue;
				}
				if (first_found==-1) return 0;
				if ((expr->InsertElement(ts,first_found))==0) return 0;
				first_found++;
			}
			expr->AdjustMatrix();
			return expr;
		}

		for (i=0;i<Original->m_NumElements;i++)
		{
			tElementStruct *ts=Original->m_pElementList+i;
			if ((expr->InsertElement(ts,first_found+i))==0) return 0;
		}
		return expr;
	}



	return 0;
}

int CExpression::ContainsBlinkingCursor()
{
	if ((this->m_IsKeyboardEntry) && (KeyboardEntryObject==(CObject*)this)) return m_IsKeyboardEntry;

	for (int i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if (ts->pElementObject)
		{
			int t=ts->pElementObject->ContainsBlinkingCursor();
			if (t) return i+1;
		}
	}
	return 0;
}


CElement *CExpression::DecodeInternalInsertionPoint() //babaluj
{
	int ns=0;
	int fp=-1;
	for (int i=0;i<m_NumElements;i++)
		if ((m_pElementList+i)->IsSelected) {ns++;fp=i;}

	if ((ns==1) && ((m_pElementList+fp)->Type==1) && ((m_pElementList+fp)->pElementObject->m_Text) && (this->m_InternalInsertionPoint))
		return (m_pElementList+fp)->pElementObject;
	else
		return NULL;
}

//deletes an element of the expression
int CExpression::DeleteElement(short position)
{
	if (position>=m_NumElements) return 0;
	if (position<0) return 0;

	//first delete element itself
	tElementStruct *theElement;
	theElement=m_pElementList+position;
	if ((theElement->Type>0) && (theElement->pElementObject))
	{
		delete theElement->pElementObject;
	}

	//then reduce the element list
	memmove(theElement,theElement+1,(m_NumElements-position-1)*sizeof(tElementStruct));

	m_NumElements--;
	
	CExpression *ccc=this;
	do
	{
		ccc->m_IsComputed=0;
		ccc=ccc->m_pPaternalExpression;
	} while (ccc);
	

	if (m_NumElements==0)
	{
		//if emptied, we will add a dummy 'empty frame'
		m_pElementList->Type=0;
		m_pElementList->IsSelected=0;
		m_pElementList->pElementObject=NULL;
		m_pElementList->X_pos=0;
		m_pElementList->Y_pos=0;
		m_pElementList->Length=0;
		m_pElementList->Below=0;
		m_pElementList->Above=0;

		m_NumElements=1;
	}

	return 1;
}

CExpression *CExpression::GetLabel()
{
	//search if there is Label contained in this expression
	tElementStruct *ts=m_pElementList;
	for (int i=0;i<m_NumElements;i++,ts++)
	if (ts->pElementObject)
	{
		CElement *el=ts->pElementObject;
		if ((ts->Type==9) && (el->Data1[0]=='L') && (el->Expression2==NULL) && (el->Expression3==NULL) && (el->Expression1))
		{
			//label element found - now return its expression
			return (CExpression*)el->Expression1;
		}
		CExpression *found;
		if (el->Expression1) {found=((CExpression*)el->Expression1)->GetLabel();if (found) return found;}
		if (el->Expression2) {found=((CExpression*)el->Expression2)->GetLabel();if (found) return found;}
		if (el->Expression3) {found=((CExpression*)el->Expression3)->GetLabel();if (found) return found;}
		
	}
	return NULL;
}

//this function checks if all selected elements into the equation have one common parent
//If not, the selection is expanded, and the parent expression is returned
//NULL is returned if nothing is selected
//this function must be fast!
CExpression *CExpression::AdjustSelection(char keyboard_select)
{
	//now go recursively
	CExpression* retval=NULL; //retval contains the parent expression of all selected items
	short i;
	short row=0,column=0;
	short FoundSelectedObjectRow=32767;
	short FoundSelectedObjectColumn=32767;
	short FoundSelectedObjectRow2=-1;
	short FoundSelectedObjectColumn2=-1;
	short FoundSelectedObject=32767;
	short FoundSelectedObject2=-1;
	
	tElementStruct *theElement=m_pElementList;
	for (i=0;i<m_NumElements;i++,theElement++)
	{
		if (theElement->Type==11) column++;
		else if (theElement->Type==12) {row++;column=0;}
		else 
		{
			for (int j=0;j<4;j++) //there can be three subexpressions in an element plus the element itself
			{
				CExpression *ret=NULL;
				if ((j==0) && (theElement->IsSelected)) ret=this;
				else if (theElement->pElementObject)
				{
					if ((j==1) && (theElement->pElementObject->Expression1)) ret=((CExpression*)theElement->pElementObject->Expression1)->AdjustSelection(keyboard_select);
					if ((j==2) && (theElement->pElementObject->Expression2)) ret=((CExpression*)theElement->pElementObject->Expression2)->AdjustSelection(keyboard_select);
					if ((j==3) && (theElement->pElementObject->Expression3)) ret=((CExpression*)theElement->pElementObject->Expression3)->AdjustSelection(keyboard_select);
				}
				if (ret)
				{					
					if (!retval) retval=ret; else retval=this;
					FoundSelectedObjectRow=min(FoundSelectedObjectRow,row);
					FoundSelectedObjectColumn=min(FoundSelectedObjectColumn,column);
					FoundSelectedObjectRow2=max(FoundSelectedObjectRow2,row);
					FoundSelectedObjectColumn2=max(FoundSelectedObjectColumn2,column);
					FoundSelectedObject=min(FoundSelectedObject,i);
					FoundSelectedObject2=max(FoundSelectedObject2,i);
				}			
			} //for (all subexpression in the element object)
		} // if (the element has element object)
	} //for (all elements in expression)

	if (retval!=this) return retval;
	
	if ((FoundSelectedObjectRow==FoundSelectedObjectRow2) && (FoundSelectedObjectColumn==FoundSelectedObjectColumn2))
	{
		if (FoundSelectedObject<=i)
			for (int jj=FoundSelectedObject;jj<=FoundSelectedObject2;jj++)
			{
				if ((m_pElementList+jj)->IsSelected==0)
					(m_pElementList+jj)->IsSelected=keyboard_select;
				CElement *elm=(m_pElementList+jj)->pElementObject;
				if (elm)
				{
					if (elm->Expression1!=NULL) ((CExpression*)(elm->Expression1))->SelectExpression(1);
					if (elm->Expression2!=NULL) ((CExpression*)(elm->Expression2))->SelectExpression(1);
					if (elm->Expression3!=NULL) ((CExpression*)(elm->Expression3))->SelectExpression(1);
				}
			}
	}
	else
	{
		for(int ii=FoundSelectedObjectRow;ii<=FoundSelectedObjectRow2;ii++)
			for (int jj=FoundSelectedObjectColumn;jj<=FoundSelectedObjectColumn2;jj++)
			{
				SelectMatrixElement(ii,jj,keyboard_select);
			}
	}		

	return retval;
}

tElementStruct *CExpression::GetElementStruct(CElement *element)
{
	tElementStruct *ts=m_pElementList;
	for (int i=0;i<m_NumElements;i++,ts++)
	{
		if (ts->pElementObject==element) return ts;
	}
	return NULL;
}

int CExpression::SetCellAttributes(int row, int column,char align, char top, char bottom, char left, char right)
{
	tCellAttributes att;

	if (row>=m_MaxNumRows) return 0;
	if (column>=m_MaxNumColumns) return 0;
	if ((m_MaxNumRows==1) && (m_MaxNumColumns==1)) return 0;


	if (GetCellAttributes(row,column,&att))
	{
		*att.alignment=align;
		*att.top_border=top;
		*att.bottom_border=bottom;
		*att.left_border=left;
		*att.right_border=right;
		*att.data_known=' ';
		if ((column<m_MaxNumColumns-1) && (GetCellAttributes(row,column+1,&att)))
			*att.left_border=right;
		if ((row<m_MaxNumRows-1) && (GetCellAttributes(row+1,column,&att)))
			*att.top_border=bottom;

		return 1;
	}
	else 
		return 0;
}

/*int CExpression::GetCellAttributes(int row, int column,char *align, char *top, char *bottom, char *left, char *right)
{
	tCellAttributes att;
	*align=0;
	*top=*bottom=*left=*right=0;

	if (row>=m_MaxNumRows) return 0;
	if (column>=m_MaxNumColumns) return 0;
	if ((m_MaxNumRows==1) && (m_MaxNumColumns==1)) return 0;

	if (GetCellAttributes(row,column,&att))
	{
		*align=*att.alignment;
		*top=*att.top_border;
		*bottom=*att.bottom_border;
		*left=*att.left_border;
		*right=*att.right_border;
		return 1;
	}
	else 
		return 0;
}
*/


//returns pointers to cell attributes (collected inside the tCellAttributes structure
//The 'alternative_data' can be requested (1=data for cell to the right, 2=data for cell below)
int  CExpression::GetCellAttributes(int row, int column,tCellAttributes *attributes)
{
	if (row>=m_MaxNumRows) return 0;
	if (column>=m_MaxNumColumns) return 0;
	if ((m_MaxNumRows==1) && (m_MaxNumColumns==1)) return 0;

	int elm=FindMatrixElement(row,column,0); //getting the first element within the cell
	if (elm<0) elm=0;
	int k;
	for (k=elm;k<m_NumElements;k++)
	{
		if (((m_pElementList+k)->Type==11) || ((m_pElementList+k)->Type==12)) break;
	}
	if (k==m_NumElements) return 0; //not found

	/*if (k==m_NumElements)
	{
		if ((elm>0) && (alternative_data==0))
		{
			k=elm-1;
			if ((m_pElementList+k)->Type==11)
			{
				attributes->top_border=&((m_pElementList+k)->pElementObject->Data1[4]);
				attributes->right_border=&((m_pElementList+k)->pElementObject->Data1[5]);
				attributes->bottom_border=&((m_pElementList+k)->pElementObject->Data1[6]);
				attributes->left_border=&((m_pElementList+k)->pElementObject->Data1[1]);
				attributes->alignment=&((m_pElementList+k)->pElementObject->Data1[11]);
				attributes->data_known=&((m_pElementList+k)->pElementObject->Data1[21]);
				return 1;
			}
			if ((m_pElementList+k)->Type==12)
			{
				attributes->top_border=&((m_pElementList+k)->pElementObject->Data1[2]);
				attributes->right_border=&((m_pElementList+k)->pElementObject->Data1[7]);
				attributes->bottom_border=&((m_pElementList+k)->pElementObject->Data1[8]);
				attributes->left_border=&((m_pElementList+k)->pElementObject->Data1[9]);
				attributes->alignment=&((m_pElementList+k)->pElementObject->Data1[12]);
				attributes->data_known=&((m_pElementList+k)->pElementObject->Data1[21]);
				return 1;
			}
		}
		return 0;
	}*/
		
	attributes->top_border=&((m_pElementList+k)->pElementObject->Data1[0]);
	attributes->right_border=&((m_pElementList+k)->pElementObject->Data1[1]);
	attributes->bottom_border=&((m_pElementList+k)->pElementObject->Data1[2]);
	attributes->left_border=&((m_pElementList+k)->pElementObject->Data1[3]);
	attributes->alignment=&((m_pElementList+k)->pElementObject->Data1[10]);
	attributes->data_known=&((m_pElementList+k)->pElementObject->Data1[21]);

	/*if (alternative_data==1)
	{
		attributes->top_border=&((m_pElementList+k)->pElementObject->Data1[4]);
		attributes->right_border=&((m_pElementList+k)->pElementObject->Data1[5]);
		attributes->bottom_border=&((m_pElementList+k)->pElementObject->Data1[6]);
		attributes->alignment=&((m_pElementList+k)->pElementObject->Data1[11]);

		attributes->left_border=&((m_pElementList+k)->pElementObject->Data1[1]);
	}
	if (alternative_data==2)
	{
		attributes->right_border=&((m_pElementList+k)->pElementObject->Data1[7]);
		attributes->bottom_border=&((m_pElementList+k)->pElementObject->Data1[8]);
		attributes->left_border=&((m_pElementList+k)->pElementObject->Data1[9]);
		attributes->alignment=&((m_pElementList+k)->pElementObject->Data1[12]);

		attributes->top_border=&((m_pElementList+k)->pElementObject->Data1[2]);
	}*/
	return 1;
}

//this text makes tekst wraping of the text box to the given 'width' (absolute coordinates)
//if rewrap_all is set, then the texti is completely rewraped, otherwise only lines longer than 'width'
int CExpression::AutowrapText(CDC *DC,int width,int rewrap_all)
{
	if (this->IsTextContained(-1)==0) return 0;
	if (this->m_MaxNumColumns>1) return 0;
	if (width<ViewZoom) return 0;

	int startelm=0;

autowraptext_start:
	short l,a,b;
	this->CalculateSize(DC,ViewZoom,&l,&a,&b);
	if ((l<width) && (rewrap_all==0))
	{

		return 0;
	}
	int linestart=startelm;
	int ip_type=1; //text type insertion point
	for (int i=startelm;i<this->m_NumElements;i++)
	{
		tElementStruct *ts=this->m_pElementList+i;
		if (i==linestart) continue; //we never do wraping at the beginning of a line
		
		if ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF) && (ts->X_pos+ts->Length<width) && (rewrap_all) && (i<m_NumElements-1))
		{
			//this line is too short, we will check if new elements can be added from below

			tElementStruct *ts2=this->m_pElementList+i+1;
			int ok_to_wrap=1;
			if ((ts2->Type==1) && (ts2->pElementObject->Data1[1]==0))
			{
				char ch=ts2->pElementObject->Data1[0];
				if ((ch=='-') || (ch=='+') || (ch=='#')) ok_to_wrap=0; //if starts with minus character it can be a list
			}

			if (ts2->Type==2)
			{
				char ch=ts2->pElementObject->Data1[0];
				if ((ch==9) || (ch==(char)0xB7)) ok_to_wrap=0; //if starts with a tab or bullet
			}
			if ((ts2->Type==11) || (ts2->Type==12) || (ts2->Type==0)) ok_to_wrap=0;

			if ((ok_to_wrap) && (ts->X_pos+ts2->Length<width))
			{
				this->DeleteElement(i);
				if (m_IsKeyboardEntry>i) m_IsKeyboardEntry--;
				goto autowraptext_start;
			}
		}		
		if ((ts->Type==2)&& (ts->pElementObject->Data1[0]==(char)0xFF)) {linestart=i;continue;}

		//determining the type of insertion point (math or text - only text can be wraped)
		//if (DetermineInsertionPointType(i)!=1) continue;
		

		//handling spliced text
		int wpos=ts->X_pos+ts->Length;
		if ((ts->Type==1) && (ts->pElementObject->m_Text==4) && (i<m_NumElements-1) && ((ts+1)->Type==1))
		{
			wpos=(ts+1)->X_pos+(ts+1)->Length;
			if ((i<m_NumElements-2) && ((ts+2)->Type==1) && ((ts+2)->pElementObject->m_Text==2))
				wpos=(ts+2)->X_pos+(ts+2)->Length;
		}
		if ((ts->Type==1) && (i<m_NumElements-1) && ((ts+1)->Type==1) && ((ts+1)->pElementObject->m_Text==2))
			wpos=(ts+1)->X_pos+(ts+1)->Length;


		if (wpos>width)
		{
			//this line is too long, we are going to wrap the text before this line

			//first find the beginning of the math section (if there is math section)
			int old=i;
			while (i>0)
			{
				if ((i>1) && ((m_pElementList+i-1)->Type==1) && (m_pElementList+i-1)->pElementObject->m_Text) break;
				if (DetermineInsertionPointType(i)==1)
				{
					if ((m_pElementList+i)->Type==1)
					{
						char ch=(m_pElementList+i)->pElementObject->Data1[0];
						if ((ch==',') || (ch=='.') || (ch==';') || (ch==':') || (ch=='!') || (ch=='?')) {i--;continue;}
					}
					if (((m_pElementList+i)->Type==2) && ((m_pElementList+i)->pElementObject->Data1[0]==(char)0xFF))
						{i++;break;} //we reached beginning of the row (no wraping possible=
					break;
				}
				i--;
			}

			if ((i>0) && (((m_pElementList+i-1)->Type!=2) || ((m_pElementList+i-1)->pElementObject->Data1[0]!=(char)0xFF)))
			{
				//first we check if the line is unwraped until now - if yet unwraped, we adjust alignment
				{
					int j;
					for (j=0;j<m_NumElements;j++)
						if (((m_pElementList+j)->Type==2) && ((m_pElementList+j)->pElementObject->Data1[0]==(char)0xFF))
							break;
					if (j==m_NumElements) this->m_Alignment=1;
				}

				//first we insert the row separator here
				InsertEmptyElement(i,2,(char)0xFF);
				if (m_IsKeyboardEntry>i) m_IsKeyboardEntry++;
				startelm=i+1;
				//then we search until the end of the line and check if we can delete this row separator
				int j;
				for (j=i+1;j<m_NumElements;j++)
				{
					tElementStruct *ts2=this->m_pElementList+j;
					if ((ts2->Type==2) && (ts2->pElementObject->Data1[0]==(char)0xFF)) {;break;}
				}
				if (j<m_NumElements-1)
				{
					tElementStruct *ts2=this->m_pElementList+j+1;
					int ok_to_wrap=1;
					if ((ts2->Type==1) && (ts2->pElementObject->Data1[1]==0))
					{
						char ch=ts2->pElementObject->Data1[0];
						if ((ch<'0')) ok_to_wrap=0;
					}
					if (ts2->Type==2)
					{
						char ch=ts2->pElementObject->Data1[0];
						if ((ch==9) || (ch==(char)0xB7)) ok_to_wrap=0;

					}
					if ((ts2->Type==11) || (ts2->Type==12) || (ts2->Type==0)) ok_to_wrap=0;
					if (ok_to_wrap) 
					{
						this->DeleteElement(j);
						if (m_IsKeyboardEntry>j) m_IsKeyboardEntry--;
					}
				}
				goto autowraptext_start;
			}
			i=old;
		}

		
	}

	//if (m_IsText==0) {m_IsText=1;this->m_Alignment=1;}

	return 1;
}

//this function determines whether the insertion point at given position is of math or text type
int CExpression::DetermineInsertionPointType(int position)
{
	int retval=0;
	if (position>m_NumElements) position=m_NumElements;
	if (position<0) position=0;
	if (KeyboardEntryBaseObject==NULL) 
		m_ModeDefinedAt=0;
	if ((position<m_NumElements) && (this==(CExpression*)KeyboardEntryObject) && (position==m_IsKeyboardEntry-1) &&
		((this->m_pElementList+position)->Type==1) && ((this->m_pElementList+position)->pElementObject->Data1[0]=='\\')) return 1; //command entry is always uniform
 
	int defposss=(m_ModeDefinedAt&0x3FFF)-1;  //position at which the mode is explicitly defined (by m_ModeDefinedAt variable)
	if ((defposss==position)) return (char)(m_ModeDefinedAt>>14);
	if ((defposss<position) && (defposss>=0)) 
	{
		int i;
		for (i=min(position,m_NumElements-1);i>=defposss;i--)
			if ((m_pElementList+i)->Type==12) break;
		if (i<defposss) return (char)(m_ModeDefinedAt>>14);
	}

	if ((position==0) && (position<m_NumElements))
		if ((m_pElementList)->Type==1) return (m_pElementList)->pElementObject->m_Text;

	while (position>0)
	{
		tElementStruct *ts=m_pElementList+position-1;

		if (defposss==position) return (char)(m_ModeDefinedAt>>14);
		if ((ts->Type==12) || (ts->Type==11))
		{
			if (position<m_NumElements) 
			{
				if ((ts+1)->Type==1) return (ts+1)->pElementObject->m_Text;
			}
			return this->m_StartAsText;
		}

		int irrelevant_object=0;
		if ((ts->Type==2) && (ts->pElementObject->Data1[0]==9)) irrelevant_object=1;
		if ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xB7)) irrelevant_object=1; //bullet
		if ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF)) irrelevant_object=1;
		if ((ts->Type!=1) && (defposss!=-1) && (defposss<position)) irrelevant_object=1;

		if (ts->pElementObject)
		{
			if (!irrelevant_object)
			{
				//we found an relevant object, determine its type and the type of the object to the right of it
				int type1=0;
				int type2=0;
				if (position>0)
				{
					if ((m_pElementList+position-1)->Type==1) 
						type1=(m_pElementList+position-1)->pElementObject->m_Text;
					else 
						type1=0;
				}
				if (position<m_NumElements)
				{
					if ((m_pElementList+position)->Type==1) 
						type2=(m_pElementList+position)->pElementObject->m_Text;
					else 
						type2=0;
				}
				if (position==0) type1=type2;
				if (position==m_NumElements) type2=type1;
				if ((type1) || (type2)) return 1; else return 0;
			}
		}
		position--;
	}

	return m_StartAsText;
}

//copies expression data into windows clipboard
//should be fast
int CExpression::CopyToWindowsClipboard(void)
{
#ifdef TEACHER_VERSION
	if (TheFileType=='r') return 0;
#endif
	if (theApp.m_pMainWnd->OpenClipboard())
	{
		char tmp[64];
		int len=XML_output(tmp,0,1);
		if ((len>0) && (len<1000000))
		{
			EmptyClipboard();
			HANDLE hmem=GlobalAlloc(GMEM_ZEROINIT,len+256);
			LPVOID pntr=GlobalLock(hmem);
			int *control=(int*)pntr;
			int *checksum=control+1;
			char *data=(char*)(checksum+1);
			*control=0xAABBCC11;
			LastTakenChecksum=*checksum=CalcChecksum()+rand();

			XML_output(data,0,0);
			GlobalUnlock(hmem);
			UINT format=RegisterClipboardFormat("MATHOMIR_EXPR");
			HANDLE ret=SetClipboardData(format,hmem);
			CloseClipboard();
		}
	}
	return 0;
}

//the following function determines wether the expression contains text or math around the given position
//If the position=-1 then the whole expression is considered.
//Returns 1 if it contains text.
int CExpression::IsTextContained(int position, char unmark_at_line_start)
{
	if (position>m_NumElements-1) position=m_NumElements-1;
	if (position<-1) position=-1;
	if ((position==-1) && (m_pElementList->Type==0)) return this->m_StartAsText;
	if ((position>=0) && ((m_pElementList+position)->Type==0)) return this->m_StartAsText;

	int from=0;
	int to=m_NumElements-1;
	if (position>=0)
	{
		from=position;while((from>=0) && ((m_pElementList+from)->Type!=12) && ((m_pElementList+from)->Type!=11)) from--;
		to=position;while((to<m_NumElements) && ((m_pElementList+to)->Type!=12) && ((m_pElementList+to)->Type!=11)) to++;
		from++;
		to--;
		if (from<0) from=0;
		if (to>m_NumElements-1) to=m_NumElements-1;
	}

	//check if the keyboard entry is active and the cursor stands at the beginning of a line
	if (unmark_at_line_start)
	{
		//if the 'unmark_at_line_start' flag is set then we don't mark the object as text if the
		//cursor is at the beginning of the line
		if (((CObject*)this==KeyboardEntryObject) && (KeyboardEntryBaseObject))
		{
			if ((m_IsKeyboardEntry>=1) && (m_IsKeyboardEntry<=m_NumElements))
			{
				if (((m_pElementList+m_IsKeyboardEntry-1)->Type==1) && (m_KeyboardCursorPos==0))
				{
					if (m_IsKeyboardEntry==1) return 0;
					
					if ((m_IsKeyboardEntry>=2) && 
						(((m_pElementList+m_IsKeyboardEntry-2)->Type==12) || ((m_pElementList+m_IsKeyboardEntry-2)->Type==11)) ||
						(((m_pElementList+m_IsKeyboardEntry-2)->Type==2) && ((m_pElementList+m_IsKeyboardEntry-2)->pElementObject->Data1[0]==(char)0xFF)))
					{
						return 0;
					}
				}
			}
		}

		//also if there is anything selected
		for (int i=from;i<=to;i++)
		{
			if ((m_pElementList+i)->IsSelected==2) return 0;
		}

		//also if we are not in the main equation line
		if (m_pPaternalElement)
		{
			if ((m_pPaternalElement->Expression2==(CObject*)this) || (m_pPaternalElement->Expression3==(CObject*)this))
				return 0;
			if (m_pPaternalElement->m_Type==4) return 0;
		}
	}

	//we determine number of text and math elements;
	int text=0;
	int math=0;
	for (int i=from;i<=to;i++)
	{
		tElementStruct *ts=m_pElementList+i;

		if (ts->pElementObject==NULL) continue;
		if ((ts->Type==1) && (ts->pElementObject->Data1[0]==0)) continue;
		if ((ts->Type==11) || (ts->Type==12)) return 0; //a table cannot be considered as a text object
		if (ts->pElementObject->m_Text) text++; else if (ts->pElementObject->m_Type!=2) math++;
		if (i==0) {text*=3;math*=3;} //the first member has more weight
	}

	if (text==math) return m_StartAsText;
	if (text>math) return 1; else return 0;
}

// select element of the matris at (row,column)
int CExpression::SelectMatrixElement(int row, int column,char select_type)
{
	int r=0,c=0;
	int found_anything=0;
	tElementStruct *ts=m_pElementList;
	m_InternalInsertionPoint=0;
	for (int i=0;i<m_NumElements;i++,ts++)
	{
		if (ts->Type==11) c++;
		if (ts->Type==12) {r++;c=0;}

		if ((r==row) && (c==column))
		{
			found_anything=1;
			m_IsMatrixElementSelected=1;
			if ((ts->Type!=12) && (ts->Type!=11)) 
			{
				SelectElement(select_type,i);
			}
		}
	}
	return found_anything;
}

int CExpression::InsertMatrixColumn(int position)
{
	if (position>=50) return 0;
	if (position>this->m_MaxNumColumns) return 0;

	if ((m_pElementList+m_NumElements-1)->Type!=12)
		InsertEmptyElement(m_NumElements,12,0);

	int col=0;
	int separator_inserted=0;
	for (int i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if ((col==position) && (!separator_inserted))
		{
			separator_inserted=1;
			InsertEmptyElement(i,11,0);
			InsertEmptyElement(i,0,0);
			i+=1;
			continue;
		}

		if (ts->Type==11)
		{
			col++;
		}
		if (ts->Type==12) 
		{
			col++;
			if ((col==position) && (!separator_inserted))
			{
				ts->Type=11;
				InsertEmptyElement(i+1,12,0);
				InsertEmptyElement(i+1,0,0);
				i+=2;
			}
			col=0;
			separator_inserted=0;
		}
	}
	m_MaxNumColumns++;

	if (position==0)
	{
		for (int j=0;j<m_MaxNumRows;j++)
		{
			tCellAttributes attr;
			if (GetCellAttributes(j,1,&attr))
				SetCellAttributes(j,0,*attr.alignment,*attr.top_border,*attr.bottom_border,*attr.left_border,*attr.left_border);
		}
	}
	else
	{
		for (int j=0;j<m_MaxNumRows;j++)
		{
			tCellAttributes attr;
			if (GetCellAttributes(j,position-1,&attr))
				SetCellAttributes(j,position,*attr.alignment,*attr.top_border,*attr.bottom_border,*attr.right_border,*attr.right_border);
		}
	}

	return 1;
}

int CExpression::InsertMatrixRow(int position)
{
	if (position>=50) return 0;
	if (position>this->m_MaxNumRows) return 0;

	if ((m_pElementList+m_NumElements-1)->Type!=12)
		InsertEmptyElement(m_NumElements,12,0);


	if (position==0)
	{
		InsertEmptyElement(0,12,0);
		InsertEmptyElement(0,0,0);
		for (int j=0;j<m_MaxNumColumns-1;j++)
		{
			InsertEmptyElement(0,11,0);
			InsertEmptyElement(0,0,0);
		}
		m_MaxNumRows++;
		for (int j=0;j<m_MaxNumColumns;j++)
		{
			tCellAttributes attr;
			if (GetCellAttributes(1,j,&attr))
				SetCellAttributes(0,j,*attr.alignment,*attr.top_border,*attr.top_border,*attr.left_border,*attr.right_border);
		}
		return 1;
	}

	int row=0;
	for (int i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if (ts->Type==12) 
		{
			row++;
			if (position==row)
			{
				InsertEmptyElement(i+1,12,0);
				InsertEmptyElement(i+1,0,0);
				for (int j=0;j<m_MaxNumColumns-1;j++)
				{
					InsertEmptyElement(i+1,11,0);
					InsertEmptyElement(i+1,0,0);
				}
				m_MaxNumRows++;
				for (int j=0;j<m_MaxNumColumns;j++)
				{
					tCellAttributes attr;
					if (GetCellAttributes(row-1,j,&attr))
						SetCellAttributes(row,j,*attr.alignment,*attr.bottom_border,*attr.bottom_border,*attr.left_border,*attr.right_border);
				}
				return 1;
			}
		}
	}
	return 0;
}

// returns the postion of the first element at (row,column), also expands matrix if neccessary
int CExpression::FindMatrixElement(int row, int column,int expand_flag)
{
	int r=0,c=0;
	int i;
	tElementStruct *ts=m_pElementList;
	for (i=0;i<m_NumElements;i++,ts++)
	{
		if ((r==row) && (c==column)) 
			return i;
		if (ts->Type==11) 
			c++;
		if (ts->Type==12)
		{
			//if (c!=m_MaxNumColumns-1)
			//	break; //irregular matrix - we must do it slowly and correct the matrix structure
			c=0;
			r++;
		}
	}

	//we did not find the cell
	//if we are not alowed to expand the matrix, then return error ('cell not found')
	if (!expand_flag) 
		return -1;

	//we ensure the matrix is regular
	AdjustMatrix();

	//check if we need to add more columns
	for (i=m_MaxNumColumns;i<=column;i++)
		InsertMatrixColumn(i);

	//check if we need to add more rows
	for (i=m_MaxNumRows;i<=row;i++)
		InsertMatrixRow(i);

	//recursive call to return the cell element
	if  ((column<m_MaxNumColumns) && (row<m_MaxNumRows))
		return FindMatrixElement(row,column,0);

	//something went wrong
	return -1;
}

//adujust rows and columns of mattrix (it fills rows with empty elements if neccessary)
int CExpression::AdjustMatrix(void)
{
	//finding the actual matrix size (by counting row and column separators)
	int i;
	int row,column;
	m_MaxNumColumns=m_MaxNumRows=1;
	column=1;
	tElementStruct *ts=m_pElementList;
	for (i=0;i<m_NumElements;i++,ts++)
	{
		if (ts->Type==11) 
			column++;
		if (ts->Type==12)
		{
			if (column>m_MaxNumColumns) 
				m_MaxNumColumns=column;
			if (i<m_NumElements-1)
				m_MaxNumRows++;
			column=1;
		}
	}

	//check if this is a matrix at all
	if ((m_MaxNumColumns==1) && (m_MaxNumRows==1))
	{
		//if this is not a matrix, then it should not end with type 12 or type 11 element
		if (((m_pElementList+m_NumElements-1)->Type==12) ||
			((m_pElementList+m_NumElements-1)->Type==11))
			DeleteElement(m_NumElements-1);
		return 0;
	}

	//make sure the matrix ends with row separator (element of type 12)
	if ((m_pElementList+m_NumElements-1)->Type!=12) 
		InsertEmptyElement(m_NumElements,12,0);

	//we are expanding rows that may be too short
	row=column=0;
	for (i=0;i<m_NumElements;i++)
	{
		ts=m_pElementList+i;
		if (ts->Type==11)
			column++;
		if (ts->Type==12)
		{
			if (column<m_MaxNumColumns-1)
			{
				ts->Type=11;
				InsertEmptyElement(i+1,12,0);
			}
			else
			{
				row++;
				column=0;
			}
		}
	}

	//inserty dummy objects if neccessary
	int found_any=0;
	//ts=m_pElementList;
	for (i=0;i<m_NumElements;i++)
	{
		ts=m_pElementList+i;
		if (ts->Type==11) 
		{
			if (!found_any) 
			{InsertEmptyElement(i,0,0);i++;;if (m_Selection>i) m_Selection++;}
			found_any=0;
			continue;
		}
		if (ts->Type==12) 
		{
			if (!found_any) {InsertEmptyElement(i,0,0);i++;if (m_Selection>i) m_Selection++;}
			found_any=0;
			continue;
		}
		found_any=1;
	}

	//adjust borderlines of matrix cells
	for (int i=0;i<m_MaxNumRows;i++)
		for (int j=0;j<m_MaxNumColumns;j++)
		{
			tCellAttributes attrib,attrib2;
			if (GetCellAttributes(i,j,&attrib))
			{
				if ((j<m_MaxNumColumns-1) && (GetCellAttributes(i,j+1,&attrib2)))
					*(attrib.right_border)=*(attrib2.left_border);
				if ((i<m_MaxNumRows-1) && (GetCellAttributes(i+1,j,&attrib2)))
					*(attrib.bottom_border)=*(attrib2.top_border);

			}
		}
	return 1;
} 

//used for text search feature
int CExpression::ConvertToPlainText(int buffer_size,char *compile,char force_parentheses)
{
	char parentheses=(this->m_ParenthesesFlags&0x81)?this->m_DrawParentheses:0;
	if ((force_parentheses) && (parentheses==0)) parentheses='(';
	if (parentheses)
	{
		int l=(int)strlen(compile);
		compile[l]=parentheses;
		compile[++l]=0;
		if (parentheses=='(') parentheses=')';
		if (parentheses=='[') parentheses=']';
		if (parentheses=='{') parentheses='}';
	}

	char wordend=0;
	for (int i=0;i<this->m_NumElements;i++)
	{
		int len=(int)strlen(compile);
		if (len>=buffer_size) break;

		tElementStruct *ts=this->m_pElementList+i;
		if (!ts->pElementObject) {strcat(compile,"\01");continue;}

		if ((ts->Type==1) || (ts->Type==6))
		{
			int ismath=1;
			if ((ts->Type==1) && (ts->pElementObject->m_Text)) ismath=0;

			if (len+(int)strlen(ts->pElementObject->Data1)>=buffer_size) return 0;
			if ((ts->Type!=1) || ((ts->pElementObject->m_Text!=2) && (ts->pElementObject->m_Text!=3)))
			{
				if (wordend) {strcat(compile+len," ");len++;}

				if ((i==0) || ((ts-1)->Type!=1) || ((ts-1)->pElementObject->m_Text==0))
				if ((!ismath) && (len) && (compile[len-1]!=' ') && (compile[len-1]!='(') && (compile[len-1]!='[')) {strcat(compile+len," ");len++;}
			}
			strcat(compile+len,ts->pElementObject->Data1);
			if (!ismath) wordend=1;
			if ((ts->Type==1) && (ts->pElementObject->m_Text==4)) wordend=0;

			if ((ts->Type==6) && (ts->pElementObject->Expression1))
			{
				int ret=((CExpression*)ts->pElementObject->Expression1)->ConvertToPlainText(buffer_size,compile,1);
				if (ret==0) return 0;
			}
		}
		else if (ts->Type==2)
		{
			char ch=ts->pElementObject->Data1[0];
			if (ch!=ts->pElementObject->Data2[1]) ch=1;
			if (ch==(char)0xD7) ch='*';
			compile[len]=ch;
			compile[++len]=0;
			wordend=0;
		}
		else if (ts->Type==3)
		{
			int ret=((CExpression*)ts->pElementObject->Expression1)->ConvertToPlainText(buffer_size,compile,(((CExpression*)ts->pElementObject->Expression1)->m_NumElements>1)?1:0);
			if (ret==0) return 0;
			strcat(compile+len,"^");
			ret=((CExpression*)ts->pElementObject->Expression2)->ConvertToPlainText(buffer_size,compile,(((CExpression*)ts->pElementObject->Expression2)->m_NumElements>1)?1:0);
			if (ret==0) return 0;
			wordend=0;
		}
		else if (ts->Type==5)
		{
			int ret=((CExpression*)ts->pElementObject->Expression1)->ConvertToPlainText(buffer_size,compile);
			if (ret==0) return 0;
			wordend=0;
		}
		else if (ts->Type==7)
		{
			char ch=ts->pElementObject->Data1[0];
			if (ch=='S') strcat(compile,"sum");
			else if (ch=='P') strcat(compile,"prod");
			else if (ch=='I') strcat(compile,"int");
			else strcat(compile+len,"\01");
			int ret=((CExpression*)ts->pElementObject->Expression1)->ConvertToPlainText(buffer_size,compile,1);
			if (ret==0) return 0;
			wordend=0;
		}
		else if (ts->Type==9)
		{
			int ret=((CExpression*)ts->pElementObject->Expression1)->ConvertToPlainText(buffer_size,compile);
			if (ret==0) return 0;
			strcat(compile+len,"\01");
			wordend=0;
		}
		else
		{
			strcat(compile+len,"\01");
			wordend=0;
		}
	}


	if (parentheses)
	{
		int l=(int)strlen(compile);
		compile[l]=parentheses;
		compile[++l]=0;
	}
	return 1;
}

int CExpression::SearchForString(char *str)
{
	{
		char *compile=(char*)malloc(8192);
		compile[0]=0;
		ConvertToPlainText(8000,compile);

		//check if the compiled string containst the asked string
		int x1=(int)strlen(compile);
		int x2=(int)strlen(str);
		if (x1>=x2)
		{
			for (int j=0;j<=x1-x2;j++)
			{
				if (strnicmp(compile+j,str,x2)==0) return 1;
			}
		}
		free(compile);
	}

	for (int i=0;i<this->m_NumElements;i++)
	{
		tElementStruct *ts=this->m_pElementList+i;
		if (ts->pElementObject)
		{
			CExpression *e1=((CExpression*)ts->pElementObject->Expression1);
			CExpression *e2=((CExpression*)ts->pElementObject->Expression2);
			CExpression *e3=((CExpression*)ts->pElementObject->Expression3);

			if (ts->Type==4)
			{
				if ((e1) && (e1->SearchForString(str))) return 1;
				if ((e2) && (e2->SearchForString(str))) return 1;
			}
			else if (ts->Type==8)
			{
				if ((e1) && (e1->SearchForString(str))) return 1;
			}
			else if (ts->Type==10)
			{
				if ((e1) && (e1->SearchForString(str))) return 1;
				if ((e2) && (e2->SearchForString(str))) return 1;
				if ((e3) && (e3->SearchForString(str))) return 1;
			}
		}
	}

	return 0;

}

int CExpression::DeleteSelection(char selection_type)
{
	if ((m_Selection==0x7FFF) && (selection_type!=2))  //the whole expression is to be deleted
	{
		if ((m_DrawParentheses) && (m_pPaternalElement) && (m_pPaternalElement->m_Type==5))
		{
			//special handling for parenthese type element
			if ((m_ParenthesesSelected) && (m_pPaternalExpression))
			{
				for (int i=0;i<m_pPaternalExpression->m_NumElements;i++)
				{
					tElementStruct *theElement=m_pPaternalExpression->m_pElementList+i;
					if ((theElement->pElementObject==this->m_pPaternalElement))
					{
						m_pPaternalExpression->DeleteElement(i);
						return 2; //returns 2 to show that the whole expression is deleted
					}
				}
			}
			else
			{
				goto delete_one_by_one;
			}
		}

		Delete();
		return 1;
	}


	if (m_Selection) return 1; //nothing to be deleted - the cursor is pointing at insertion point
delete_one_by_one:
	if (m_IsRowInsertion) return 1;
	if (m_IsColumnInsertion) return 1;

	int i;

	if (m_IsMatrixElementSelected)
	{
		//matrix mode deletion
		//first go for every row and check if everything is selected
		for (i=0;i<m_MaxNumRows;i++)
		{
			int j;
			int all_selected=1;
			int any_found=0;
			for (j=0;j<m_MaxNumColumns;j++)
			{
				int first=FindMatrixElement(i,j,0);
				if (first<0) first=0;
				while ((first<m_NumElements) && ((m_pElementList+first)->Type!=11) && ((m_pElementList+first)->Type!=12))
				{
					if ((m_pElementList+first)->IsSelected!=selection_type) {all_selected=0;break;}
					else any_found=1;
					first++;
				}
				if (all_selected==0) break;
			}

			if ((any_found) && (all_selected))
			{
				//deleting the whole row
				j=FindMatrixElement(i,0,0);
				if (j<0) j=0;
				while (j<m_NumElements)
				{
					if ((m_pElementList+j)->Type==12)
					{
						DeleteElement(j);
						break;
					} 
					DeleteElement(j);
					if ((m_NumElements==1) && (m_pElementList->Type==0)) break;
					if ((m_NumElements<=j) && (j>0))
					{
						DeleteElement(j-1);
						break;
					}
				}
				i--;
				m_MaxNumRows--;
			}
		}

		if (m_NumElements<=1) {m_MaxNumColumns=1;m_MaxNumRows=1;}


		//now go and check if there is any column to be deleted
		for (i=0;i<m_MaxNumColumns;i++)
		{
			int j;
			int all_selected=1;
			int any_found=0;
			for (j=0;j<m_MaxNumRows;j++)
			{
				int first=FindMatrixElement(j,i,0);
				if (first<0) first=0;
				while ((first<m_NumElements) && ((m_pElementList+first)->Type!=11) && ((m_pElementList+first)->Type!=12))
				{
					if ((m_pElementList+first)->IsSelected!=selection_type) {all_selected=0;break;}
					else any_found=1;
					first++;
				}
				if (all_selected==0) break;
			}

			if ((any_found) && (all_selected))
			{
				//deleting the whole column
				int ii;
				for (ii=0;ii<m_MaxNumRows;ii++)
				{
					j=FindMatrixElement(ii,i,0);
					if (j<0) j=0;
					while (j<m_NumElements)
					{
						if (((m_pElementList+j)->Type==12) || (m_pElementList+j)->Type==11)
						{
							if (((m_pElementList+j)->Type==12) && (i>0))
								(m_pElementList+j-1)->Type=12;
							DeleteElement(j);
							break;
						}
						DeleteElement(j);
						if ((m_NumElements==1) && (m_pElementList->Type==0)) break;
					}
				}
				if ((m_pElementList+m_NumElements-1)->Type==11)
					(m_pElementList+m_NumElements-1)->Type=12;
				i--;
				m_MaxNumColumns--;
			}
		}
	}

	{
		//delete all selected elements
		for (i=0;i<m_NumElements;i++)
		{
			tElementStruct *ts=m_pElementList+i;
			//if (selection_type!=2)
			{
				if (selection_type!=2) if (ts->Type==11) {ts->IsSelected=0;continue;}
				if (ts->Type==12) {ts->IsSelected=0;continue;}
			}
			if (ts->IsSelected==selection_type) {DeleteElement(i);i--;}
		}
	}

	AdjustMatrix();

	return 1;
}

int CExpression::ChangeFontSize(float factor)
{
	float fs=(float)m_FontSize;
	fs*=factor;
	m_FontSize=(short)fs;
	if ((fs-((float)m_FontSize))>0.5) m_FontSize++;
	if (m_FontSize<10) 
		m_FontSize=10;

	//now go to all submembers;
	int i;
	for (i=0;i<m_NumElements;i++)
	{
		tElementStruct *theElement=m_pElementList+i;

		if ((theElement->Type>0) && (theElement->pElementObject))
		{
			if (theElement->pElementObject->Expression1) 
				((CExpression*)(theElement->pElementObject->Expression1))->ChangeFontSize(factor);
			if (theElement->pElementObject->Expression2) 
				((CExpression*)(theElement->pElementObject->Expression2))->ChangeFontSize(factor);
			if (theElement->pElementObject->Expression3) 
				((CExpression*)(theElement->pElementObject->Expression3))->ChangeFontSize(factor);
		}
	}
	return 0;
}

int CExpression::SetColor(int color)
{
	m_Color=color;
	for (int i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if ((ts->Type!=0) && (ts->Type!=11)  && (ts->Type!=12) && (ts->pElementObject))
			ts->pElementObject->SetColor(-1);
	}
	return 1;
}


/*struct UNIT_CONVERTER
{
	int group;
	char compound_unit[6];
	struct
	{
		char name[4];
		int order;
	} units[6];
	float conversion_factor;
} unit_converter[]=
{
	{0,"N",{{"kg",1},{"m",1},{"s",-2}},1.0},

	{0,"",{{"",1}},0.0}

};

int CExpression::ComputeUnits()
{
NOT FINISHED!!!
	if (this->FindLowestOperatorLevel((char)0xD7)!=MulLevel) return 0;

	int summand_no=0;
	tVariableList *VarList=(tVariableList*)this->GenerateVariableList(0,this->m_NumElements-1,&summand_no);
	if (VarList==NULL) {return 0;} //unexpected error

	//check if there is any physical unit
	for (int i=0;i<VarList->NumVariables;i++)
	{
		if (VarList->Variables[i].len==1)
		{
			tElementStruct *ts=VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos;
			if (ts->pElementObject->IsMeasurementUnit())
			{
			
				//found and measurement unit - now run throught list of compound units and check if the same
				int j=0;
				while (unit_converter[j].compound_unit[0])
				{
					char *str1=unit_converter[j].compound_unit;
					char *str2=ts->pElementObject->Data1[0];
					if (strcmp(str1,str2)==0)
					{

					}
				}
				
				

			}
		}
	}


	this->FreeVariableList(VarList);
	
}
*/
