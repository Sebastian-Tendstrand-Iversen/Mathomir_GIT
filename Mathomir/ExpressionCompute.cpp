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

// ************************************************************************************
// ************************************************************************************
// ***********************  symbolic calculator routines  *****************************
// ************************************************************************************
// ************************************************************************************

//this structure definses levels of operators
const struct OPERATOR_LEVELS
{
	char comutative;
	char default_operator;
	char operator_list[14];
} Operators[]=
{
	{(char)0,(char)0xFF,{(char)0xFF,(char)0xFE,0}},		//column and row separators (matrix)
	{(char)0,';',       {';',0}},
	{(char)1,',',		{',',0}},
	{(char)1,'=',		{'=','>','<',(char)0xB9,(char)0xBB,(char)0xA3,(char)0xB3,(char)0x01,(char)0x02,0}},
	{(char)1,'+',		{'+','-',(char)0xB1,(char)0xB2,0}},
	{(char)1,(char)0xD7,{(char)0xD7,'/',0}},
	//{(char)1,'*',       {'*',0}},				//convolution
	{(char)0,0,{0}}
};

//three levels are pre-defined (in 'InitCalculator' function) because are often used
int PlusLevel=-1;
int MulLevel=-1;
int EqLevel=-1;


//returns defualt operator for given level 
//(this is somewhat inverse function to 'GetOperatorLevel')
char CExpression::GetDefaultElementType(const int Level)
{
	return Operators[Level].default_operator;
}


//this function returns the size and type of first mathematical element (at the same operator level)
// for example in expression  -a*b*c+g-h*d and for Level that equals '+' operator
// the function will return 6 (length of '-a*b*c') and will set element_type to '-' and has_preoperator to 1)
int CExpression::GetElementLen(const unsigned int StartPos, const unsigned int EndPos, const unsigned int Level, char * element_type, char *has_preoperator)
{
	unsigned char prev_elm_type;
	unsigned char oper_type;
	unsigned char ll;

	tElementStruct *theElement=m_pElementList+StartPos;
	prev_elm_type=theElement->Type;

	if (prev_elm_type==2) {oper_type=(unsigned char)theElement->pElementObject->Data1[0];ll=OperatorLevelTable[oper_type];}
	else if (prev_elm_type==11) {prev_elm_type=2;oper_type=0xFF;ll=0;}
	else if (prev_elm_type==12) {prev_elm_type=2;oper_type=0xFE;ll=0;}
	else goto getelementlen_continue;

	if (ll==Level)
	{
		*element_type=oper_type;
		*has_preoperator=1;
	}
	else
	{
getelementlen_continue:
		*element_type=Operators[Level].default_operator;
		*has_preoperator=0;
	}

	unsigned int i=StartPos+1;
	theElement++;

	for (;i<=EndPos;i++,theElement++)
	{
		int elm_type=theElement->Type;
		if (elm_type==2) {prev_elm_type=2;oper_type=(unsigned char)theElement->pElementObject->Data1[0];ll=OperatorLevelTable[oper_type];}
		else if ((elm_type==11) || (elm_type==12)) {prev_elm_type=2;ll=0;}
		else if (prev_elm_type!=2) {prev_elm_type=elm_type;ll=MulLevel;}
		else {prev_elm_type=elm_type;continue;}

		if (ll<=Level) return i-StartPos;
	}
	
	return i-StartPos;
}


//this function returns level of the lowest-level operator found at specified positions
//if it cannot determine operator level (for example if only one variable is contained)
//then the level of the 'default_oper' is returned (or -1 if 'default_oper'==0)
int CExpression::FindLowestOperatorLevel(const unsigned int StartPos,const unsigned int EndPos,const char default_oper)
{
	//if (EndPos==-1) EndPos=m_NumElements-1;
	if (StartPos==EndPos)
	{
		//the fast case
		if (default_oper) return OperatorLevelTable[(unsigned char)default_oper];
		return -1;
	}

	unsigned char prev_elm_type=2;
	unsigned char Level=0xFF;
	tElementStruct *theElement=m_pElementList+StartPos;
	for (unsigned int i=StartPos;i<=EndPos;i++,theElement++)
	{
		int elm_type=theElement->Type;
		if (elm_type==2) 
		{
			char oper_type=theElement->pElementObject->Data1[0];

			//special handling for leading '+' and '-'.(No operator level can be determined from leading + and -.)
			if ((i==StartPos) && 
				((oper_type=='-') || (oper_type=='+') || (oper_type==(char)0xB1) || (oper_type==(char)0xB2))) 
				continue;

			prev_elm_type=2;
			unsigned char j=OperatorLevelTable[(unsigned char)oper_type];
			if (j<Level) Level=j;
			continue;
		}
		else if ((elm_type==11) || (elm_type==12)) {return (0);} //cannot go any lower level
		else if ((prev_elm_type!=2) && (MulLevel<Level)) Level=MulLevel; 
		prev_elm_type=elm_type;
	}

	if (Level!=0xFF) return (Level);  //level found

	if (default_oper) return (OperatorLevelTable[(unsigned char)default_oper]);
	return (-1);
}

//faster version of the above function - used when the whole expression is to be analyzed
int CExpression::FindLowestOperatorLevel(const char default_oper)
{
	if (m_NumElements==1)
	{
		//the fast case
		if (default_oper) return OperatorLevelTable[(unsigned char)default_oper];
		return -1;
	}

	const unsigned int EndPos=m_NumElements;
	unsigned char prev_elm_type=2;
	unsigned char Level=0xFF;
	tElementStruct *theElement=m_pElementList;
	for (unsigned int i=0;i<EndPos;i++,theElement++)
	{
		int elm_type=theElement->Type;
		if (elm_type==2) 
		{
			char oper_type=theElement->pElementObject->Data1[0];

			//special handling for leading '+' and '-'. 
			//No operator level can be determined from leading + and -.
			if ((i==0) && 
				((oper_type=='+') || (oper_type=='-') || (oper_type==(char)0xB1) || (oper_type==(char)0xB2))) 
				continue;
			prev_elm_type=2;
			unsigned char j=OperatorLevelTable[(unsigned char)oper_type];
			if (j<Level) Level=j;
			continue;
		}
		else if ((elm_type==11) || (elm_type==12)) {return 0;} //cannot go any lower level
		else if ((prev_elm_type!=2) && (MulLevel<Level)) Level=MulLevel; 
		prev_elm_type=elm_type;
	}

	if (Level!=0xFF) {return Level;}  //level found

	if (default_oper) return OperatorLevelTable[(unsigned char)default_oper];
	return -1;
}

//compare this expression (fragment) to the other one (fragment)
//returns non-zero if equal, or zero if non-equal
//'a+b+c' is equal to 'b+c+a'.
int CExpression::CompareExpressions(int StartPos, int EndPos, CExpression* Other, int StartPos2, int EndPos2)
{
	if (Other==NULL) return 0;
	PROFILE_TIME(&PROFILER.CompareExpressions);

	if (EndPos<0) EndPos=m_NumElements-1;
	if (EndPos2<0) EndPos2=Other->m_NumElements-1;

	int Level,Level2;
	if (EndPos==StartPos)
	{
		if (EndPos2==StartPos2)
		{
			//this one single element is to be compared (not used for fraction 'type=4')
			tElementStruct *theElement=m_pElementList+StartPos;
			tElementStruct *theElement2=Other->m_pElementList+StartPos2;

			if (theElement->Type==theElement2->Type)
				if (theElement->Type!=4)
					xreturn (CompareElement(theElement,theElement2)); 

			Level2=MulLevel;
		}
		else if (StartPos2>EndPos2)
		{xreturn (0);}
		else
			Level2=Other->FindLowestOperatorLevel(StartPos2,EndPos2,(char)0xD7);

		Level=MulLevel;
	}
	else if (StartPos>EndPos)
		{xreturn (0);}
	else
	{
		if (EndPos2==StartPos2)
			Level2=MulLevel;
		else if (StartPos2>EndPos2)
		{xreturn (0);}
		else
			Level2=Other->FindLowestOperatorLevel(StartPos2,EndPos2,(char)0xD7);
		Level=FindLowestOperatorLevel(StartPos,EndPos,(char)0xD7);
	}


	if (Level!=Level2) xreturn (0);

	//special compare for multiplication level fragments
	if ((Level==MulLevel) || (Level2==MulLevel))
	{
		int rval=this->StrikeoutCommonFactors(StartPos,EndPos,1,Other,StartPos2,EndPos2,1);
		StrikeoutRemove(StartPos,EndPos);
		Other->StrikeoutRemove(StartPos2,EndPos2);
		xreturn (rval);
	}

	if (Operators[Level].comutative==0)
	{
		//non-comutative comparation - for levels where order is important 'a;b'!='b;a'
		int i=StartPos;
		int j=StartPos2;
		while (1)
		{
			char element_type,element_type2;
			char preoperator,preoperator2;
			int l1=GetElementLen(i,EndPos,Level,&element_type,&preoperator);
			int l2=Other->GetElementLen(j,EndPos2,Level,&element_type2,&preoperator2);
			//if ((l1==0) || (l2==0)) xreturn (0);  //removed for speed
			if (element_type!=element_type2) xreturn (0);
			if (CompareExpressions(i+preoperator,i+l1-1,Other,j+preoperator2,j+l2-1)==0) 
				xreturn (0);
			i+=l1;
			j+=l2;
			if (i>EndPos) break;
			if (j>EndPos2) break;
		}
		if (i!=EndPos+1) xreturn (0);
		if (j!=EndPos2+1) xreturn (0);
		xreturn (1);
	}
	else
	{
		//comutative comparation - for levels where order is un-important 'a+b'='b+a'
		int i=StartPos;
		int OtherLenSum=0;
		while (1)
		{
			char element_type,preoperator;
			int l1=GetElementLen(i,EndPos,Level,&element_type,&preoperator);
			//if (l1==0) goto compare_expressions_earlyexit; //removed for speed
			int j=StartPos2;
			while (1)
			{
				char element_type2,preoperator2;
				tElementStruct *theElement=Other->m_pElementList+j;
				int l2=Other->GetElementLen(j,EndPos2,Level,&element_type2,&preoperator2);
				//if (l2==0) goto compare_expressions_earlyexit; //removed for speed
				if ((element_type==element_type2) && ((theElement->IsSelected&0x08)==0))
				{
					if (CompareExpressions(i+preoperator,i+l1-1,Other,j+preoperator2,j+l2-1)==1) 
					{OtherLenSum+=l2;theElement->IsSelected|=0x08;break;}
				}

				j+=l2;
				if (j>EndPos2) goto compare_expressions_earlyexit; //did not find matching
			}
			i+=l1;
			if (i>EndPos) break;
		}
		if (OtherLenSum+StartPos2!=EndPos2+1) goto compare_expressions_earlyexit;

		//the two expresions are the same
		tElementStruct *te=Other->m_pElementList+StartPos2;
		for (int ii=StartPos2;ii<=EndPos2;ii++,te++) te->IsSelected&=0xF7;
		xreturn (1);
	}

compare_expressions_earlyexit:
	//the  two expression differ
	tElementStruct *te=Other->m_pElementList+StartPos2;
	for (int ii=StartPos2;ii<=EndPos2;ii++,te++) te->IsSelected&=0xF7;
	xreturn (0);
}


typedef struct
{
	unsigned short position;
	char et;
	char p;
} tElementStorage;


//Calculates the given equation. Returns non-zero if any computation is done.
//Returns zero if no computation can be done.
int CExpression::Compute(int StartPos, int EndPos,int ComputationType, int OutsideLevel)
{
	//initial testing of input parameters
	if (EndPos<0) EndPos=m_NumElements-1;
	if (StartPos>EndPos) return 0;
	if (EndPos>m_NumElements-1) return 0;


	//special handling for absolute value or determinants
	if ((this->m_pPaternalExpression==NULL) && 
		((this->m_ParentheseShape=='|') || (this->m_ParentheseShape=='\\') ||(this->m_ParentheseShape=='c') || (this->m_ParentheseShape=='f')) && 
		((this->m_ParenthesesFlags&0x1C)==0) && (StartPos==0) && (EndPos==m_NumElements-1))
	{
		// we do a trick - nest the whole expression into empty one (expand otside)
		// so that computation can be made in "ComputeParenthese"

		CExpression *tmp=new CExpression(NULL,NULL,this->m_FontSize);

		char shape=this->m_ParentheseShape;
		tmp->InsertEmptyElement(0,5,shape);
		CExpression *tmptmp=(CExpression*)tmp->m_pElementList->pElementObject->Expression1;
		tmptmp->CopyExpression(this,0);
		if (tmp->ComputeParentheses(0,5,ComputationType,OutsideLevel))
		{
			if ((tmp->m_NumElements>1) || (tmp->m_pElementList->Type!=5) ||
				(((CExpression*)((tmp->m_pElementList->pElementObject)->Expression1))->m_ParentheseShape!=shape))
				this->CopyExpression(tmp,0);
			else
				this->CopyExpression(tmptmp,0);
			delete tmp;
			int cntr=0;
			while ((Compute(0,m_NumElements-1,ComputationType,OutsideLevel)) && (cntr<50)) cntr++;
			return 1;
		}
		delete tmp;
	}
	

	if ((StartPos==EndPos) && 
		(((m_pElementList+StartPos)->Type<=2) || 
		 ((m_pElementList+StartPos)->Type==11) || 
		 ((m_pElementList+StartPos)->Type==12))) 
		return 0;


	PROFILE_TIME(&PROFILER.Compute);

	int IsComputedTestMask=0;
	int IsComputedTestMask2=0;
	if ((StartPos==0) && (EndPos==m_NumElements-1))
	{
		//if the whole expression is taken in computation, then calculate the mask
		IsComputedTestMask=1<<(ComputationType*2);
		IsComputedTestMask2=IsComputedTestMask<<1;

		//if we already made all computations of this equation (for the same ComputationType)
		//then there is no need to try any further
		if (m_IsComputed&IsComputedTestMask) xreturn (0);
	}

	int Level=FindLowestOperatorLevel(StartPos,EndPos);

	int tmpLevel=Level;
	if (tmpLevel==-1) tmpLevel=PlusLevel;

	//store position of all elements into an structure array
	int pos=StartPos;
	int num_factors=0;
	tElementStorage *es;
	tElementStorage small_storage[5];
	tElementStorage *large_storage=NULL;
	tElementStorage *first_element=small_storage;
	int ElementsReserved=5;
	es=first_element;

	while (1)
	{
		int l=GetElementLen(pos,EndPos,tmpLevel,&(es->et),&(es->p));
		if (l==0) goto compute_exit;
		es->position=(unsigned short)pos;
		es++;
		num_factors++;
		pos+=l;
		if (pos>EndPos) break;
		if (num_factors>=ElementsReserved-1)
		{
			large_storage=(tElementStorage*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,(ElementsReserved+32)*sizeof(tElementStorage));
			memcpy(large_storage,first_element,sizeof(tElementStorage)*ElementsReserved);
			if (ElementsReserved>32) HeapFree(ProcessHeap,0,first_element);
			first_element=large_storage;
			es=first_element+num_factors;
			ElementsReserved+=32;
		}
	}
	es->position=(unsigned short)EndPos+1;



	//computation algorithm for comutative operators - try pairs, every member with every memeber
	int fnd=0;
	if ((Level!=-1) && (Operators[Level].comutative==1) && ((m_IsComputed&IsComputedTestMask2)==0))
	{
		es=first_element;
		for (int i=0;i<num_factors-1;i++)
		{
			tElementStorage *es2=es+1;
			for (int j=i+1;j<num_factors;j++)
			{				
				if (ExecuteComputation(	es->position+es->p,  (es+1)->position-1, es->et,
										es2->position+es2->p,(es2+1)->position-1,es2->et,ComputationType))
				{
					if (IsComputedTestMask)
					{
						//for speed, start from beginning instead of returning
						tElementStorage *es3=es;
						int pos=es3->position;
						num_factors=i;
						EndPos=m_NumElements-1;
						while (1)
						{
							int l=GetElementLen(pos,EndPos,Level,&(es3->et),&(es3->p));
							if (l==0) goto compute_finish;
							es3->position=(unsigned short)pos;
							num_factors++;
							pos+=l;
							es3++;
							if (num_factors>=ElementsReserved-1)
							{
								large_storage=(tElementStorage*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,(ElementsReserved+32)*sizeof(tElementStorage));
								memcpy(large_storage,first_element,sizeof(tElementStorage)*ElementsReserved);
								if (ElementsReserved>32) HeapFree(ProcessHeap,0,first_element);
								first_element=large_storage;
								es3=first_element+num_factors;
								ElementsReserved+=32;
							}

							if (pos>EndPos) break;
						}
						es3->position=(unsigned short)(EndPos+1);
						fnd=1;
						i--;
						es=first_element+i;
						break;
					}
					else
						goto compute_finish;
				}
				es2++;
			}
			es++;
		}
	}
	if (fnd) goto compute_finish;
	m_IsComputed|=IsComputedTestMask2;

	//if still here, then all pairs are tried, but no computation is made
	//Now try computation over individual elements


    

	//no pair can be calculated - try calculate element by element
	if (Level==-1) Level=(OutsideLevel>PlusLevel)?OutsideLevel:PlusLevel;
	int retval=0;
	es=first_element;
	for (int ii=0;ii<num_factors;ii++)
	{
		char element_type=es->et;
		char preoperator=es->p;
		int i=es->position;
		int l1=(es+1)->position-i;

		es++;

		tElementStruct *ts=m_pElementList+i+preoperator;

		if ((l1-preoperator==1) && (Level>=PlusLevel) && (ts->pElementObject))
		{
			//one single element is found
			int rval=0;
			int cnt=0;

			if ((ts->Type==5) && (ts->pElementObject->Expression1))
			{
				//parentheses
				{
					while (((rval=ComputeParentheses(i+preoperator,element_type,ComputationType,Level))<0) && (cnt<50)) cnt++;
					if (cnt) rval=-1;
				}
			}			
			else if ((ts->Type==6) && (ts->pElementObject->Expression1))
			{
				int is_ln=0;
				int is_log=0;
				int is_sincos=0;
				int is_asincos=0;
				int is_hsincos=0;
				if ((strnicmp(ts->pElementObject->Data1,"ln",2)==0) && 
					(strlen(ts->pElementObject->Data1)==2)) is_ln=1;
				if ((strnicmp(ts->pElementObject->Data1,"log",3)==0) && 
					(strlen(ts->pElementObject->Data1)==3)) is_log=1;
				if (strcmp(ts->pElementObject->Data1,"sin")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"cos")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"tg")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"tan")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"cot")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"ctg")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"sec")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"cosec")==0) is_sincos=1;
				if (strcmp(ts->pElementObject->Data1,"csc")==0) is_sincos=1;

				if (strcmp(ts->pElementObject->Data1,"arcsin")==0) is_asincos=1;
				if (strcmp(ts->pElementObject->Data1,"arccos")==0) is_asincos=1;
				if (strcmp(ts->pElementObject->Data1,"arctg")==0) is_asincos=1;
				if (strcmp(ts->pElementObject->Data1,"arctan")==0) is_asincos=1;
				if (strcmp(ts->pElementObject->Data1,"arccot")==0) is_asincos=1;
				if (strcmp(ts->pElementObject->Data1,"arcsec")==0) is_asincos=1;
				if (strcmp(ts->pElementObject->Data1,"arccsc")==0) is_asincos=1;
				
				if (strcmp(ts->pElementObject->Data1,"sh")==0) is_hsincos=1;
				if (strcmp(ts->pElementObject->Data1,"ch")==0) is_hsincos=1;
				if (strcmp(ts->pElementObject->Data1,"th")==0) is_hsincos=1;
				if (strcmp(ts->pElementObject->Data1,"cth")==0) is_hsincos=1;

				if ((is_ln) || (is_log))
				{
					//Logarithm
					while (((rval=ComputeLog(i+preoperator,element_type,ComputationType))<0) && (cnt<50)) cnt++;
					if (cnt) rval=-1;
				}
				else if (is_sincos)
				{
					//trigonometric functions
					while (((rval=ComputeSinCos(i+preoperator,element_type,ComputationType))<0) && (cnt<50)) cnt++;
					if (cnt) rval=-1;
				}
				else if (is_asincos)
				{
					//trigonometric functions
					while (((rval=ComputeASinCos(i+preoperator,element_type,ComputationType))<0) && (cnt<50)) cnt++;
					if (cnt) rval=-1;
				}
				else if (is_hsincos)
				{
					//trigonometric functions
					while (((rval=ComputeHSinCos(i+preoperator,element_type,ComputationType))<0) && (cnt<50)) cnt++;
					if (cnt) rval=-1;
				}
				else goto compute_continue_unknown;
			}
			else if ((ts->Type==4) && (ts->pElementObject->Expression1) &&
				(ts->pElementObject->Expression2))
			{
				//fraction
				while (((rval=ComputeFraction(i+preoperator,element_type,ComputationType))<0) && (cnt<50)) cnt++;
				if (cnt) rval=-1;
			}
			else if ((ts->Type==8) && (ts->pElementObject->Expression1))
			{
				//root
				while (((rval=ComputeRoot(i+preoperator,element_type,ComputationType))<0) && (cnt<50)) cnt++;
				if (cnt) rval=-1;
			}
			else if ((ts->Type==3) && (ts->pElementObject->Expression1) && (ts->pElementObject->Expression2))
			{
				//exponent
				while (((rval=ComputeExponent(i+preoperator,element_type,ComputationType))<0) && (cnt<50)) cnt++;
				if (cnt) rval=-1;
			}
			else
			{
compute_continue_unknown:
				if (ts->pElementObject->Expression1)
					while ((((CExpression*)(ts->pElementObject->Expression1))->Compute(0,-1,ComputationType)) && (cnt<50)) cnt++;
				if (cnt) rval=-1;
				cnt=0;
				if (ts->pElementObject->Expression2)
					while ((((CExpression*)(ts->pElementObject->Expression2))->Compute(0,-1,ComputationType)) && (cnt<50)) cnt++;
				if (cnt) rval=-1;
				cnt=0;
				if (ts->pElementObject->Expression3)
					while ((((CExpression*)(ts->pElementObject->Expression3))->Compute(0,-1,ComputationType)) && (cnt<50)) cnt++;
				if (cnt) rval=-1;
			}

			if (rval>0) goto compute_finish;
			if (rval) retval=1;
		}

		if ((l1-preoperator>1) || (Level<PlusLevel))
		{
			int k=0;
			if ((Level==MulLevel) && ((m_pElementList+i)->Type==2) &&
				(GetOperatorLevel((m_pElementList+i)->pElementObject->Data1[0])==PlusLevel))
			{
				//for example '-a*b'
				k=1;
			}
			
			if (Compute(i+preoperator+k,i+l1-1,ComputationType,Level)) goto compute_finish;
		}
	}

	if (retval) goto compute_finish;

	//flag that we succesfully finished computation of this expression
	m_IsComputed|=IsComputedTestMask;
compute_exit:
	if (large_storage) HeapFree(ProcessHeap,0,large_storage);
	xreturn (0);

compute_finish:
	if (large_storage) HeapFree(ProcessHeap,0,large_storage);
	xreturn (1);
}



//multiplies two elements, if possible
int CExpression::MultiplyElements(int StartPos, int EndPos, int inv, CExpression *Other, int StartPos2, int EndPos2, int inv2,int ComputationType)
{
	PROFILE_TIME(&PROFILER.MultiplyElements);
	if (EndPos==-1) EndPos=m_NumElements-1;
	if (EndPos2==-1) EndPos2=Other->m_NumElements-1;

	double N1,N2;
	int prec1,prec2;
	int is_pure1=IsPureNumber(StartPos,EndPos-StartPos+1,&N1,&prec1);
	int is_pure2=Other->IsPureNumber(StartPos2,EndPos2-StartPos2+1,&N2,&prec2);
	int Level1=FindLowestOperatorLevel(StartPos,EndPos,(char)0xD7);
	int Level2=Other->FindLowestOperatorLevel(StartPos2,EndPos2,(char)0xD7);


	// ***************************************************************************
	// multiplications with 'zero' and 'one'
	// ***************************************************************************
	if (is_pure1)
	{
		int minus_adjusted=0;
		if ((fabs(N1+1.0)<1e-100) && ((m_pElementList+StartPos)->Type==2) && //minus one
			(GetOperatorLevel((m_pElementList+StartPos)->pElementObject->Data1[0])==PlusLevel))
		{StartPos++;N1=-N1;minus_adjusted=1;}

		if (fabs(N1-1.0)<1e-100)
		{
			int ok=1;

			//we will not do it if the form is '1/something' (at the beginning of the group)
			if ((StartPos<m_NumElements-1) &&
				((m_pElementList+StartPos+1)->Type==2) && 
				((m_pElementList+StartPos+1)->pElementObject->Data1[0]=='/'))
			{
				if (StartPos==0) ok=0;
				else if ((m_pElementList+StartPos-1)->Type==11) ok=0;
				else if ((m_pElementList+StartPos-1)->Type==12) ok=0;
				else if (((m_pElementList+StartPos-1)->Type==2) && ((m_pElementList+StartPos-1)->pElementObject) &&
					(GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0])<MulLevel))
					ok=0;
			}

			//also not if the 'one' or 'minus one' is the only variable in expression
			if (FindLowestOperatorLevel()==-1)
				xreturn (0);
		
			if (ok)
			{
				RemoveSequence(MulLevel,StartPos,EndPos);
				xreturn (1);
			}

		}

		if ((fabs(N1)<1e-100) && (inv==1))
		{
			Other->RemoveSequence(MulLevel,StartPos2,EndPos2);
			for (int k=StartPos;k<=EndPos;k++)
				DeleteElement(StartPos);
			if ((StartPos>0) && ((m_pElementList+StartPos-1)->Type==2) &&
				(GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0])==MulLevel))
				{StartPos--;DeleteElement(StartPos);}
			InsertEmptyElement(StartPos,1,'0');
			xreturn (1);
		}
		if (minus_adjusted) //minus one
			{StartPos--;N1=-N1;}
	}

	if (is_pure2)
	{
		int minus_adjusted=0;
		if ((fabs(N2+1.0)<1e-100) && ((Other->m_pElementList+StartPos2)->Type==2) && //minus one
			(GetOperatorLevel((Other->m_pElementList+StartPos2)->pElementObject->Data1[0])==PlusLevel))
		{StartPos2++;N2=-N2;minus_adjusted=1;}

		if (fabs(N2-1.0)<1e-100)
		{
			int ok=1;

			//we will not do it if the form is '1/something' (at the beginning of the group)
			if ((StartPos2<Other->m_NumElements-1) &&
				((Other->m_pElementList+StartPos2+1)->Type==2) && 
				((Other->m_pElementList+StartPos2+1)->pElementObject->Data1[0]=='/'))
			{
				if (StartPos2==0) ok=0;
				else if ((Other->m_pElementList+StartPos2-1)->Type==11) ok=0;
				else if ((Other->m_pElementList+StartPos2-1)->Type==12) ok=0;
				else if (((Other->m_pElementList+StartPos2-1)->Type==2) && ((Other->m_pElementList+StartPos2-1)->pElementObject) &&
					(GetOperatorLevel((Other->m_pElementList+StartPos2-1)->pElementObject->Data1[0])<MulLevel))
					ok=0;
			}

			//also not if the 'one' or 'minus one' is the only variable in expression
			if (Other->FindLowestOperatorLevel()==-1)
				xreturn (0);
		
			if (ok)
			{
				Other->RemoveSequence(MulLevel,StartPos2,EndPos2);
				xreturn (1);
			}
		}

		if ((fabs(N2)<1e-100) && (inv2==1))
		{
			for (int k=StartPos2;k<=EndPos2;k++)
				Other->DeleteElement(StartPos2);
			if ((StartPos2>0) && ((Other->m_pElementList+StartPos2-1)->Type==2) &&
				(GetOperatorLevel((Other->m_pElementList+StartPos2-1)->pElementObject->Data1[0])==MulLevel))
				{StartPos2--;Other->DeleteElement(StartPos2);}
			Other->InsertEmptyElement(StartPos2,1,'0');

			RemoveSequence(MulLevel,StartPos,EndPos);
			xreturn (1);
		}
		if (minus_adjusted) //minus one
			{StartPos2--;N2=-N2;}
	}


	if ((StartPos==EndPos) && (!is_pure1))
	{
		tElementStruct *ts=m_pElementList+StartPos;
		if (ts->Type==5)
		{
			int retval=((CExpression*)(ts->pElementObject->Expression1))->MultiplyElements(0,-1,inv,Other,StartPos2,EndPos2,inv2,ComputationType);
			if (retval) xreturn (retval);
		}
	}

	if ((StartPos2==EndPos2) && (!is_pure2))
	{
		tElementStruct *ts=Other->m_pElementList+StartPos2;
		if (ts->Type==5)
		{
			if (ComputationType==10) //special handling for 1/(2/3)
				((CExpression*)(ts->pElementObject->Expression1))->Compute(0,-1,ComputationType,GetOperatorLevel('/'));
			int retval=MultiplyElements(StartPos,EndPos,inv,(CExpression*)(ts->pElementObject->Expression1),0,-1,inv2,ComputationType);
			if (retval) xreturn (retval);
		}
	}

	if ((StartPos==EndPos) && (!is_pure1) && ((Level2>=MulLevel) || (inv!=inv2)))
	{
		tElementStruct *ts=m_pElementList+StartPos;
		if (ts->Type==4)
		{
			int retval=((CExpression*)(ts->pElementObject->Expression1))->MultiplyElements(0,-1,inv,Other,StartPos2,EndPos2,inv2,ComputationType);
			if (retval) xreturn (retval);
			retval=((CExpression*)(ts->pElementObject->Expression2))->MultiplyElements(0,-1,-inv,Other,StartPos2,EndPos2,inv2,ComputationType);
			if (retval) xreturn (retval);
		}
	}

	if ((StartPos2==EndPos2) && (!is_pure2) && ((Level1>=MulLevel) || (inv!=inv2)))
	{
		tElementStruct *ts=Other->m_pElementList+StartPos2;
		if (ts->Type==4)
		{
			int retval=MultiplyElements(StartPos,EndPos,inv,(CExpression*)(ts->pElementObject->Expression1),0,-1,inv2,ComputationType);
			if (retval) xreturn (retval);
			retval=MultiplyElements(StartPos,EndPos,inv,(CExpression*)(ts->pElementObject->Expression2),0,-1,-inv2,ComputationType);
			if (retval) xreturn (retval);
		}
	}

	//we never multiply numbers in form A*10^X (where 1<A<10, and X is integer)
	//this is to avoid infinite loop for pure numbers in scientific form
	//if (Other==this)  //this line is comented out to prevent infinte loop: (A*10^x)*10^y
	if ((StartPos2==EndPos2) && ((Other->m_pElementList+StartPos2)->Type==3) && ((Other->m_pElementList+StartPos2)->pElementObject))
	if ((StartPos==EndPos) && ((m_pElementList+StartPos)->Type==1))
	if (inv2==inv)
	{
		CExpression *argument=(CExpression*)((Other->m_pElementList+StartPos2)->pElementObject->Expression1);
		CExpression *exponent=(CExpression*)((Other->m_pElementList+StartPos2)->pElementObject->Expression2);
		int prec1,prec2,prec3;
		double N1,N2,N3;
		if (IsPureNumber(StartPos,1,&N1,&prec1))
			if ((N1>=(1.0-1e-100)) && (N1<10.0))
				if (argument->IsPureNumber(0,argument->m_NumElements,&N2,&prec2))
					if (fabs(N2-10.0)<1e-100)
						if (exponent->IsPureNumber(0,exponent->m_NumElements,&N3,&prec3))
							if (fabs(N3-(int)N3)<1e-100) 
								xreturn (0);

	}

	//*********************************************************************
	//multiplication of two pure numbers 
	//*********************************************************************
	if ((is_pure1) && (is_pure2) && 
		(((fabs(N1-1.0)>1e-100) && (fabs(N2-1.0)>1e-100)) || (ComputationType==10)))
	{
		int prec=max(prec1,prec2);
		if (((prec1>0) && (prec2>0)) || (inv==inv2) || (ComputationType==10))
		{
			double result;
			int ResultPos=-1;
			CExpression *Res;
			if ((inv==-1) && (inv2==1) && (fabs(N1)>1e-100))
			{
				result=N2/N1;
				ResultPos=StartPos2;
				Res=Other;
			}
			if ((inv2==-1) && (inv==1) && (fabs(N2)>1e-100))
			{
				result=N1/N2;
				ResultPos=StartPos;
				Res=this;
			}
			if (inv==inv2)
			{
				result=N1*N2;
				ResultPos=StartPos;
				Res=this;
			}
			if (ResultPos>=0)
			{
				for (int k=StartPos2;k<=EndPos2;k++)
					Other->DeleteElement(StartPos2);
				if ((fabs(result-1.0)>1e-100) && (Res==Other) && (ResultPos==StartPos2))
					Other->GenerateASCIINumber(result,(long long)(result+((result>=0)?0.01:-0.01)),(result-(long long)(result+((result>=0)?0.01:-0.01)))<1e-100?1:0,prec,ResultPos);
				else if (Other->m_pElementList->Type==0)
					Other->InsertEmptyElement(0,1,'1');
				else if ((Other->m_NumElements==1) && (Other->m_pElementList->Type==2) &&
					(GetOperatorLevel(Other->m_pElementList->pElementObject->Data1[0])==PlusLevel))
					Other->InsertEmptyElement(1,1,'1');
				else
				{
					if ((StartPos2>0) && ((Other->m_pElementList+StartPos2-1)->Type==2) &&
						(GetOperatorLevel((Other->m_pElementList+StartPos2-1)->pElementObject->Data1[0])==MulLevel))
						{StartPos2--;Other->DeleteElement(StartPos2);}
					if (((Other->m_pElementList+StartPos2)->Type==2) && 
						((StartPos2==0) || 
						((Other->m_pElementList+StartPos2-1)->Type==11) || 
						((Other->m_pElementList+StartPos2-1)->Type==12) || 
						(((Other->m_pElementList+StartPos2-1)->Type==2) && (GetOperatorLevel((Other->m_pElementList+StartPos2-1)->pElementObject->Data1[0])<MulLevel))))
					{
						if ((Other->m_pElementList+StartPos2)->pElementObject->Data1[0]==(char)0xD7)
							Other->DeleteElement(StartPos2);
						if ((Other->m_pElementList+StartPos2)->pElementObject->Data1[0]=='/')
							Other->InsertEmptyElement(StartPos2,1,'1');
					}
				}


				for (int k=StartPos;k<=EndPos;k++)
					DeleteElement(StartPos);
				if ((fabs(result-1.0)>1e-100) && (Res==this) && (ResultPos==StartPos))
					GenerateASCIINumber(result,(long long)(result+((result>=0)?0.01:-0.01)),(result-(long long)(result+((result>=0)?0.01:-0.01)))<1e-100?1:0,prec,ResultPos);
				else if (m_pElementList->Type==0)
					InsertEmptyElement(0,1,'1');
				else if ((m_NumElements==1) && (m_pElementList->Type==2) &&
					(GetOperatorLevel(m_pElementList->pElementObject->Data1[0])==PlusLevel))
					InsertEmptyElement(1,1,'1');
				else 
				{
					if ((StartPos>0) && ((m_pElementList+StartPos-1)->Type==2) &&
						(GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0])==MulLevel))
						{StartPos--;DeleteElement(StartPos);}
					if (((m_pElementList+StartPos)->Type==2) && 
						((StartPos==0) || 
						((m_pElementList+StartPos-1)->Type==11) || 
						((m_pElementList+StartPos-1)->Type==12) || 
						(((m_pElementList+StartPos-1)->Type==2) && (GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0])<MulLevel))))
					{
						if ((m_pElementList+StartPos)->pElementObject->Data1[0]==(char)0xD7)
							DeleteElement(StartPos);
						if ((m_pElementList+StartPos)->pElementObject->Data1[0]=='/')
							InsertEmptyElement(StartPos,1,'1');
					}
				}

				xreturn (1);
			}
		}
		else if ((fabs(N1)<1e+9) && (fabs(N2)<1e+9))
		{
			//reduces two pure numbers
			if (ReduceTwoNumbers(&N1,&N2))
			{
				long long t1=(long long)(N1+((N1>=0)?0.01:-0.01));
				long long t2=(long long)(N2+((N2>=0)?0.01:-0.01));
				for (int k=StartPos2;k<=EndPos2;k++)
					Other->DeleteElement(StartPos2);
				Other->GenerateASCIINumber((double)t2,t2,1,0,StartPos2);
				for (int k=StartPos;k<=EndPos;k++)
					DeleteElement(StartPos);
				GenerateASCIINumber((double)t1,t1,1,0,StartPos);
				xreturn (1);
			}
		}
	}



	//we have two expressions that are divided - check if it is posible to divide them
	if ((inv!=inv2) && (Level1==PlusLevel) && (Level2==PlusLevel))
	{
		int chg=0;
		StrikeoutCommonFactors(StartPos,EndPos,1,Other,StartPos2,EndPos2,1,NULL,1);
		if (Other->StrikeoutRemove(StartPos2,EndPos2,1)) chg=1;
		if (StrikeoutRemove(StartPos,EndPos,1)) chg=1;
		if (chg)
		{
			if ((StartPos2) && ((Other->m_pElementList+StartPos2-1)->Type==2) &&
				(GetOperatorLevel((Other->m_pElementList+StartPos2-1)->pElementObject->Data1[0])==MulLevel))
				Other->DeleteElement(--StartPos2);
			if (((Other->m_pElementList)->Type==2) &&
				(Other->m_pElementList)->pElementObject->Data1[0]=='/')
				Other->InsertEmptyElement(0,1,'1');
			if (((Other->m_pElementList)->Type==2) &&
				(Other->m_pElementList)->pElementObject->Data1[0]==(char)0xD7)
				Other->DeleteElement(0);
			if (Other->m_pElementList->Type==0) 
				Other->InsertEmptyElement(0,1,'1');
			if ((StartPos) && ((m_pElementList+StartPos-1)->Type==2) &&
				(GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0])==MulLevel))
				DeleteElement(--StartPos);
			if (((m_pElementList)->Type==2) &&
				(m_pElementList)->pElementObject->Data1[0]=='/')
				InsertEmptyElement(0,1,'1');
			if (((m_pElementList)->Type==2) &&
				(m_pElementList)->pElementObject->Data1[0]==(char)0xD7)
				DeleteElement(0);
			if (m_pElementList->Type==0)
				InsertEmptyElement(0,1,'1');
			xreturn (1);
		}
	}



	//*********************************************************************
	//multiplication with parenthese
	//*********************************************************************
	/*if (ComputationType==3)  //this code is obsolete
	{
		tElementStruct *ts=NULL;
		CExpression *pe=NULL;
		int VeryStart,VeryEnd;
		if (Level1==PlusLevel) {ts=m_pElementList+StartPos;pe=Other;VeryStart=StartPos2;VeryEnd=EndPos2;}
		else if (Level2==PlusLevel) {ts=Other->m_pElementList+StartPos2;pe=this;VeryStart=StartPos;VeryEnd=EndPos;}

		if (ts)
		{
			int pp=0;
			while (1)
			{
				VeryStart--;
				if (VeryStart<0) break;
				if ((pe->m_pElementList+VeryStart)->Type==11) break;
				if ((pe->m_pElementList+VeryStart)->Type==12) break;
				if (((pe->m_pElementList+VeryStart)->Type==2) && ((pe->m_pElementList+VeryStart)->pElementObject) &&
					(GetOperatorLevel((pe->m_pElementList+VeryStart)->pElementObject->Data1[1])<MulLevel)) break;
			}
			VeryStart++;
			if ((VeryStart>0) && ((pe->m_pElementList+VeryStart-1)->Type==2) && ((pe->m_pElementList+VeryStart-1)->pElementObject) &&
				(GetOperatorLevel((pe->m_pElementList+VeryStart-1)->pElementObject->Data1[0])==PlusLevel))
			{
				pp=1;
				VeryStart--;
			}
			while (1)
			{
				VeryEnd++;
				if (VeryEnd>pe->m_NumElements-1) break;
				if ((pe->m_pElementList+VeryEnd)->Type==11) break;
				if ((pe->m_pElementList+VeryEnd)->Type==12) break;
				if (((pe->m_pElementList+VeryEnd)->Type==2) && ((pe->m_pElementList+VeryEnd)->pElementObject) &&
					(GetOperatorLevel((pe->m_pElementList+VeryEnd)->pElementObject->Data1[1])<MulLevel)) break;
			}
			VeryEnd--;

			if (VeryEnd-VeryStart<pe->m_NumElements-1)
			{
				CExpression *test1=new CExpression(NULL,NULL,100);
				CExpression *test2=new CExpression(NULL,NULL,100);
				for (int kk=0;kk<VeryStart;kk++)
					test1->InsertElement(pe->m_pElementList+kk,test1->m_NumElements);
				for (int kk=VeryStart;kk<=VeryEnd;kk++)
					test2->InsertElement(pe->m_pElementList+kk,test2->m_NumElements);
				for (int kk=VeryEnd+1;kk<pe->m_NumElements;kk++)
					test1->InsertElement(pe->m_pElementList+kk,test1->m_NumElements);

				while (test1->Compute(0,test1->m_NumElements-1,0));
				while (test2->Compute(0,test2->m_NumElements-1,0));
				int level=test1->FindLowestOperatorLevel();
				int level2=test2->FindLowestOperatorLevel();


				if ((level==-1) || (level>PlusLevel)) level=PlusLevel;
				if ((level2==PlusLevel) && (level==level2))
				{
					int found_identical_summand=0;
					int pos=0;
					while (!found_identical_summand)
					{
						char et,p;
						int l=test1->GetElementLen(pos,test1->m_NumElements-1,level2,&et,&p);
						if (l==0) break;

						int pos2=0;
						while (!found_identical_summand)
						{
							char et2,p2;
							int l2=test2->GetElementLen(pos2,test2->m_NumElements-1,level2,&et2,&p2);
							if (l2==0) break;

							tPureFactors PF;
							PF.N1=PF.N2=PF.N3=PF.N4=1.0;
							PF.is_frac1=PF.is_frac2=0;
							PF.prec1=PF.prec2=0;
							int rv=test1->StrikeoutCommonFactors(pos+p,pos+l-1,1,test2,pos2+p2,pos2+l2-1,1,&PF);
							if (rv) found_identical_summand=1;
							test1->StrikeoutRemove(pos+p,pos+l-1);
							test2->StrikeoutRemove(pos2+p2,pos2+l2-1);

							pos2+=l2;
							if (pos2>test2->m_NumElements-1) break;
						}

						pos+=l;
						if (pos>test1->m_NumElements-1) break;
					}

					if (found_identical_summand)
					{
						if (test2->m_pElementList->Type==2) pp=0;
						for (int kk=VeryStart+pp;kk<=VeryEnd;kk++)
							pe->DeleteElement(VeryStart+pp);
						for (int kk=0;kk<test2->m_NumElements;kk++)
							pe->InsertElement(test2->m_pElementList+kk,VeryStart+pp+kk);

						xreturn (1);
					}
				}
			}
		}
	}*/
	if (ComputationType==0)
	{
		tElementStruct *ts=NULL;
		CExpression *pe=NULL;
		int at_front=0;
		int start,end;
		int invert;
		if ((Level1==GetOperatorLevel((char)0xFF)) && (Level2==Level1))
		{
			//special case - matrix multiplication
			int rows1=1,rows2=1,columns1=1,columns2=1;
			if (!GetMatrixSize(&rows1,&columns1)) xreturn (0);
			if (!Other->GetMatrixSize(&rows2,&columns2)) xreturn (0);
			if ((columns1!=rows2) || (this->m_ParentheseShape!=Other->m_ParentheseShape) ||
				((this->m_ParentheseShape=='|') || (this->m_ParentheseShape=='\\'))) // not multipy determinants
				xreturn (0);
			int rows=rows1;
			int columns=columns2;
			CExpression *tmp=new CExpression(NULL,NULL,100);
			for (int ii=0;ii<rows;ii++)
			{
				for (int jj=0;jj<columns;jj++)
				{
					for (int kk=0;kk<columns1;kk++)
					{
						if (kk)
							tmp->InsertEmptyElement(tmp->m_NumElements,2,'+');
						tmp->InsertEmptyElement(tmp->m_NumElements,5,'(');
						CExpression *f1=(CExpression*)((tmp->m_pElementList+tmp->m_NumElements-1)->pElementObject->Expression1);
						tmp->InsertEmptyElement(tmp->m_NumElements,5,'(');
						CExpression *f2=(CExpression*)((tmp->m_pElementList+tmp->m_NumElements-1)->pElementObject->Expression1);
						int pos=this->FindMatrixElement(ii,kk,0);
						if (pos<0) pos=0;
						while ((pos<this->m_NumElements) && ((this->m_pElementList+pos)->Type<11))
						{
							f1->InsertElement(this->m_pElementList+pos,f1->m_NumElements);
							pos++;
						}
						int pos2=Other->FindMatrixElement(kk,jj,0);
						if (pos2<0) pos2=0;
						while ((pos2<Other->m_NumElements) && ((Other->m_pElementList+pos2)->Type<11))
						{
							f2->InsertElement(Other->m_pElementList+pos2,f2->m_NumElements);
							pos2++;
						}
					}
					if (jj<columns-1) tmp->InsertEmptyElement(tmp->m_NumElements,11,0);
				}
				if (ii<rows-1) tmp->InsertEmptyElement(tmp->m_NumElements,12,0);
			}
			int pst=this->m_ParenthesesFlags;
			int shp=this->m_ParentheseShape;
			this->CopyExpression(tmp,0);
			this->m_ParenthesesFlags=pst;
			this->m_ParentheseShape=shp;
			Other->Delete();
			Other->InsertEmptyElement(0,1,'1');
			delete tmp;
			xreturn (1);

		}
		if ((Level1<=PlusLevel) && ((inv==1) || (inv==inv2))) 
			{pe=Other;ts=m_pElementList+StartPos;start=StartPos2;end=EndPos2;invert=inv2;}
		else if ((Level2<=PlusLevel) && ((inv2==1) || (inv==inv2)))
			{pe=this;ts=Other->m_pElementList+StartPos2;start=StartPos;end=EndPos;invert=inv;at_front=1;}


		if ((ts) && (start==end) && ((pe->m_pElementList+start)->Type==5))
		{
			CExpression *tt=(CExpression*)((pe->m_pElementList+start)->pElementObject->Expression1);
			if (tt->FindLowestOperatorLevel((char)0xD7)==GetOperatorLevel((char)0xFF))
				ts=NULL;
		}


		if (ts) 
		{
			//first we will expand multiplication
			if (invert==1)
			{
				do
				{
					if (end+1>=pe->m_NumElements) break;
					if ((pe->m_pElementList+end+1)->Type==11) break;
					if ((pe->m_pElementList+end+1)->Type==12) break;
					if (((pe->m_pElementList+end+1)->Type==2) && ((pe->m_pElementList+end+1)->pElementObject) &&
						(GetOperatorLevel((pe->m_pElementList+end+1)->pElementObject->Data1[0])<MulLevel)) break;
					if ((pe->m_pElementList+end+1)->Type==5) break;
					if ((pe->m_pElementList+end+1)->Type==4) break;
					end++;
				} while (1);
			}

			if ((pe->m_pElementList+end)->Type==2) end--;


			CExpression *arg=(pe==this)?Other:this;
			int InsideLevel=arg->FindLowestOperatorLevel();
			if ((InsideLevel==GetOperatorLevel((char)0xFF)) && ((arg->m_ParentheseShape=='|') || (arg->m_ParentheseShape=='\\')))
				InsideLevel=-1; //don't do it for determinants
			if ((InsideLevel!=-1) && (InsideLevel<MulLevel))
			{
				int is_frac;
				if ((start>0) && ((pe->m_pElementList+start-1)->Type==2) &&
					((pe->m_pElementList+start-1)->pElementObject->Data1[0]=='/'))
					is_frac=0;
				else
					is_frac=1;

				int pos=0;
				while (1)
				{
					char p,et;
					int l=arg->GetElementLen(pos,arg->m_NumElements-1,InsideLevel,&et,&p);
					if (l==0) break;
					
					int lv2=arg->FindLowestOperatorLevel(pos+p,pos+l-1,(char)0xD7);
					if (lv2<MulLevel)
					{
						arg->InsertEmptyElement(pos+p,5,'(');
						CExpression *tmp=(CExpression*)((arg->m_pElementList+pos+p)->pElementObject->Expression1);
						for (int iii=pos+p+1;iii<pos+l+1;iii++)
						{
							tmp->InsertElement(arg->m_pElementList+pos+p+1,tmp->m_NumElements);
							arg->DeleteElement(pos+p+1);
						}
						l=1+p;
					}

					if ((at_front) && (inv==inv2))
					{
						int ll=pe->FindLowestOperatorLevel(start,end,(char)0xD7);
						if ((ll<MulLevel) || ((pe->m_pElementList+start)->Type==2))
						{
							arg->InsertEmptyElement(pos+p,5,'(');
							CExpression *tmp=(CExpression*)((arg->m_pElementList+pos+p)->pElementObject->Expression1);
							l++;
							for (int kk=start;kk<=end;kk++)
								tmp->InsertElement(pe->m_pElementList+kk,kk-start);
						}
						else
							for (int kk=start;kk<=end;kk++,l++)
								arg->InsertElement(pe->m_pElementList+kk,pos+p+kk-start);
					}
					else
					{
						int use_inversion=0;
						if ((invert==-1) && (inv!=inv2)) use_inversion=1;

						if ((!use_inversion) || (!is_frac))
						{
							if (use_inversion)
							{
								arg->InsertEmptyElement(pos+l,2,'/');
								l++;
							}

							int ll=pe->FindLowestOperatorLevel(start,end,(char)0xD7);
							if ((ll<MulLevel) || ((pe->m_pElementList+start)->Type==2) ||
								((pe->m_NumElements>1) && (use_inversion)))
							{
								arg->InsertEmptyElement(pos+l,5,'(');
								CExpression *tmp=(CExpression*)((arg->m_pElementList+pos+l)->pElementObject->Expression1);
								l++;
								for (int kk=start;kk<=end;kk++)
									tmp->InsertElement(pe->m_pElementList+kk,kk-start);
							}
							else
								for (int kk=start;kk<=end;kk++,l++)
									arg->InsertElement(pe->m_pElementList+kk,pos+l);							
						}
						else
						{

							arg->InsertEmptyElement(pos+l,4,0);
							CExpression *n=(CExpression*)((arg->m_pElementList+pos+l)->pElementObject->Expression1);
							CExpression *d=(CExpression*)((arg->m_pElementList+pos+l)->pElementObject->Expression2);
							n->InsertEmptyElement(0,1,'1');
							l++;
							for (int kk=start;kk<=end;kk++)
								d->InsertElement(pe->m_pElementList+kk,d->m_NumElements);	
						}
					}

					pos+=l;
					if (pos>arg->m_NumElements-1) break;
				}
				
				for (int kk=start;kk<=end;kk++)
					pe->DeleteElement(start);
				if ((at_front) && (start<pe->m_NumElements) && ((pe->m_pElementList+start)->Type==2) && ((pe->m_pElementList+start)->pElementObject->Data1[0]==(char)0xD7))
				{
					pe->DeleteElement(start); //deleting the multiplication dot
				}
				if ((!at_front) && (start-1<pe->m_NumElements) && (start-1>0) && ((pe->m_pElementList+start-1)->Type==2) && 
					(((pe->m_pElementList+start-1)->pElementObject->Data1[0]==(char)0xD7) || ((pe->m_pElementList+start-1)->pElementObject->Data1[0]=='/')))
				{
					pe->DeleteElement(start-1); //deleting the multiplication dot
				}
				if ((start==1) && ((pe->m_pElementList+start-1)->Type==2) && ((pe->m_pElementList+start-1)->pElementObject) &&
					(GetOperatorLevel((pe->m_pElementList+start-1)->pElementObject->Data1[0])==PlusLevel))
				{
					if ((pe->m_pElementList+start-1)->pElementObject->Data1[0]=='+') 
						pe->DeleteElement(start-1);
					else
						pe->InsertEmptyElement(start,1,'1');
				}
				if (pe->m_pElementList->Type==0)
					pe->InsertEmptyElement(0,1,'1');


				//NOTICE: These two lines uncomented can make computation faster
				//        but the result looks not nice: try: [a/(b+c) + d/(e+f)]^4
				//        one can fix the ComputationType to 1, but then there is no benefit????
				//int cnt=0;
				//while ((arg->Compute(0,arg->m_NumElements-1,ComputationType)) && (cnt<50)) cnt++;
				xreturn (1);
			}
		}
	}



	//jump over + or - preoperator (examples are expressions +a*b*c)
	if (((m_pElementList+StartPos)->Type==2) && (Level1==MulLevel) &&
		((m_pElementList+StartPos)->pElementObject) &&
		(Operators[GetOperatorLevel((m_pElementList+StartPos)->pElementObject->Data1[0])].default_operator=='+'))
	{
		StartPos++;
	}
	if (((Other->m_pElementList+StartPos2)->Type==2) && (Level2==MulLevel) &&
		((Other->m_pElementList+StartPos2)->pElementObject) &&
		(Operators[GetOperatorLevel((Other->m_pElementList+StartPos2)->pElementObject->Data1[0])].default_operator=='+'))
	{
		StartPos2++;
	}

	if ((StartPos<EndPos) && (!is_pure1))
	{
		if (Level1==MulLevel)
		{
			int pos=StartPos;
			while (1)
			{
				char et,p;
				int l=GetElementLen(pos,EndPos,Level1,&et,&p);
				if (l==0) break;

				int rval=MultiplyElements(pos+p,pos+l-1,(et=='/')?-inv:inv,Other,StartPos2,EndPos2,inv2,ComputationType);
				if (rval) xreturn (rval);

				pos+=l;
				if (pos>EndPos) break;
			}
			xreturn (0);
		}
	}


	if ((StartPos2<EndPos2) && (!is_pure2))
	{
		if (Level2==MulLevel)
		{
			int pos=StartPos2;
			while (1)
			{
				char et,p;
				int l=Other->GetElementLen(pos,EndPos2,Level2,&et,&p);
				if (l==0) break;

				int rval=MultiplyElements(StartPos,EndPos,inv,Other,pos+p,pos+l-1,(et=='/')?-inv2:inv2,ComputationType);
				if (rval) xreturn (rval);

				pos+=l;
				if (pos>EndPos2) break;
			}
			xreturn (0);
		}
	}

	if ((StartPos2==EndPos2) && (!is_pure2) && (StartPos==EndPos) && (!is_pure1) && (ComputationType==2))
	{
		tElementStruct *ts=m_pElementList+StartPos;
		tElementStruct *ts2=Other->m_pElementList+StartPos2;

		// multiplication of two roots
		
		if ((ts->Type==8) && (ts2->Type==8))
		{
			CExpression *base1=(CExpression*)(ts->pElementObject->Expression2);
			CExpression *base2=(CExpression*)(ts2->pElementObject->Expression2);
			if (((base1==NULL) && (base2==NULL)) || 
				((base1) && (base2) && (base1->CompareExpressions(0,base1->m_NumElements-1,base2,0,base2->m_NumElements-1))))
			{
				
				CExpression *arg1=(CExpression*)(ts->pElementObject->Expression1);
				CExpression *arg2=(CExpression*)(ts2->pElementObject->Expression1);

				int lvl1=arg1->FindLowestOperatorLevel((char)0xD7);
				int lvl2=arg2->FindLowestOperatorLevel((char)0xD7);

				int neg1=0;
				int neg2=0;

				if (lvl1>=MulLevel)
				{
					tPureFactors PF;
					PF.N1=PF.N2=1.0;
					PF.is_frac1=0;
					PF.prec1=0;
					arg1->StrikeoutCommonFactors(0,arg1->m_NumElements-1,1,NULL,0,0,1,&PF);
					arg1->StrikeoutRemove(0,arg1->m_NumElements-1);
					if (PF.N1*PF.N2<0) neg1=1;
				}
				if (lvl2>=MulLevel)
				{
					tPureFactors PF;
					PF.N1=PF.N2=1.0;
					PF.is_frac1=0;
					PF.prec1=0;
					arg2->StrikeoutCommonFactors(0,arg2->m_NumElements-1,1,NULL,0,0,1,&PF);
					arg2->StrikeoutRemove(0,arg2->m_NumElements-1);
					if (PF.N1*PF.N2<0) neg2=1;
				}
				if ((neg1==0) || (neg2==0)) //don't do it for two negative numbers, for example 'sqrt(-1) * sqrt(-1)' is not equal to 'sqrt(1)'
				{
					if (inv!=inv2)
					{
						arg1->InsertEmptyElement(0,4,0);
						CExpression *n=(CExpression*)(arg1->m_pElementList->pElementObject->Expression1);
						CExpression *d=(CExpression*)(arg1->m_pElementList->pElementObject->Expression2);
						n->InsertSequence('+',0,arg1,1,arg1->m_NumElements-1);
						while (arg1->m_NumElements>1)
							arg1->DeleteElement(1);
						d->InsertSequence('+',0,arg2,0,arg2->m_NumElements-1);
					}
					else
					{
						if (lvl1<MulLevel)
						{
							arg1->InsertEmptyElement(0,5,'(');
							CExpression *a=(CExpression*)((arg1->m_pElementList)->pElementObject->Expression1);
							int ttt=arg1->m_NumElements;
							for (int kk=1;kk<ttt;kk++)
							{
								a->InsertElement(arg1->m_pElementList+1,a->m_NumElements);
								arg1->DeleteElement(1);
							}
						}

						arg1->InsertSequence((char)0xD7,arg1->m_NumElements,arg2,0,arg2->m_NumElements-1);
					}
					Other->DeleteElement(StartPos2);
					if ((StartPos2==1) && (Other->m_pElementList->Type==2) &&
						(GetOperatorLevel(Other->m_pElementList->pElementObject->Data1[0])==PlusLevel))
						Other->InsertEmptyElement(StartPos2,1,'1');
					if ((StartPos2==0) && (Other->m_pElementList->Type==0)) Other->InsertEmptyElement(0,1,'1');
					xreturn (1);
				}
			}
		}

		//multiplication of two exponents 


		if ((ts->Type==3) && (ts2->Type==3))
		{
			CExpression *base1=(CExpression*)(ts->pElementObject->Expression2);
			CExpression *base2=(CExpression*)(ts2->pElementObject->Expression2);
			if ((base1) && (base2) && (base1->CompareExpressions(0,base1->m_NumElements-1,base2,0,base2->m_NumElements-1)))
			{
				CExpression *arg1=(CExpression*)(ts->pElementObject->Expression1);
				CExpression *arg2=(CExpression*)(ts2->pElementObject->Expression1);

				if (inv!=inv2)
				{
					arg1->InsertEmptyElement(0,4,0);
					CExpression *n=(CExpression*)(arg1->m_pElementList->pElementObject->Expression1);
					CExpression *d=(CExpression*)(arg1->m_pElementList->pElementObject->Expression2);
					n->InsertSequence('+',0,arg1,1,arg1->m_NumElements-1);
					while (arg1->m_NumElements>1)
						arg1->DeleteElement(1);
					d->InsertSequence('+',0,arg2,0,arg2->m_NumElements-1);
				}
				else
				{
					if (arg1->FindLowestOperatorLevel((char)0xD7)<MulLevel)
					{
						arg1->InsertEmptyElement(0,5,'(');
						CExpression *a=(CExpression*)((arg1->m_pElementList)->pElementObject->Expression1);
						int ttt=arg1->m_NumElements;
						for (int kk=1;kk<ttt;kk++)
						{
							a->InsertElement(arg1->m_pElementList+1,a->m_NumElements);
							arg1->DeleteElement(1);
						}
					}
					arg1->InsertSequence((char)0xD7,arg1->m_NumElements,arg2,0,arg2->m_NumElements-1);
				}
				Other->RemoveSequence(MulLevel,StartPos2,StartPos2);
				xreturn (1);
			}
		}
	}






	//*********************************************************************
	//try multiplication of identical elements
	//*********************************************************************

	if ((StartPos<EndPos) && (StartPos2<EndPos2))
	{
		if (CompareExpressions(StartPos,EndPos,Other,StartPos2,EndPos2)==0) xreturn (0);
	}
	else
	{
		if (StartPos<EndPos) xreturn (0);
		if (StartPos2<EndPos2) xreturn (0);
	}

	CExpression *arg_first=NULL;
	CExpression *arg_second=NULL;
	CExpression *exp_first=NULL;
	CExpression *exp_second=NULL;

	if (StartPos==EndPos)
	if (((m_pElementList+StartPos)->Type==3) && ((m_pElementList+StartPos)->pElementObject))
	{
		arg_first=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
		exp_first=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);
		if (((arg_first->m_NumElements==1) && (arg_first->m_pElementList->Type==5))
			|| (arg_first->m_NumElements>1))
			if (ComputationType==0) xreturn (0);
	}

	if (StartPos2==EndPos2)
	if (((Other->m_pElementList+StartPos2)->Type==3) && ((Other->m_pElementList+StartPos2)->pElementObject))
	{
		arg_second=(CExpression*)((Other->m_pElementList+StartPos2)->pElementObject->Expression1);
		exp_second=(CExpression*)((Other->m_pElementList+StartPos2)->pElementObject->Expression2);
		if (((arg_second->m_NumElements==1) && (arg_second->m_pElementList->Type==5))
			|| (arg_second->m_NumElements>1))
			if (ComputationType==0) xreturn (0);
	}

	int delete_no_first=0;
	if ((arg_first==NULL) && (arg_second==NULL))
	{
		if ((StartPos==EndPos) && (StartPos2==EndPos2))
		{
			if (CompareElement(m_pElementList+StartPos,Other->m_pElementList+StartPos2)==0) xreturn (0);
			if (((m_pElementList+StartPos)->Type==5) && (inv==inv2) && (ComputationType==0))
			{
				//for ComputationType==0 we never calculate (a+b)(a+b) into (a+b)^2
				CExpression *a=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
				if (a->FindLowestOperatorLevel()==PlusLevel) xreturn (0);
			}
		}
		else
		{
			if (CompareExpressions(StartPos,EndPos,Other,StartPos2,EndPos2)==0) xreturn (0);
		}

		if (((inv==1) && (inv2==-1)) ||
			((inv==-1) && (inv2==1)))
		{
			InsertEmptyElement(StartPos,1,'1');
		}
		else
		{
			InsertEmptyElement(StartPos,3,'2');
			CExpression *arg=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
			CExpression *exp=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);

			for (int k=StartPos;k<=EndPos;k++)
				arg->InsertElement(m_pElementList+k+1,k-StartPos);
		}
	}
	if ((arg_first) && (arg_second==NULL))
	{
		if (ComputationType==1)
		{
			double N;
			int prec;
			if (!exp_first->IsPureNumber(0,exp_first->m_NumElements,&N,&prec)) xreturn (0);
		}

		if ((StartPos2==EndPos2) && (arg_first->m_NumElements==1))
		{
			if (Other->CompareElement(Other->m_pElementList+StartPos2,arg_first->m_pElementList)==0) xreturn (0);
		}
		else
		{
			if (Other->CompareExpressions(StartPos2,EndPos2,arg_first,0,arg_first->m_NumElements-1)==0) xreturn (0);
		}
		CExpression *arg=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
		CExpression *exp=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);

		double N;
		int prec;
		if (exp->IsPureNumber(0,exp->m_NumElements,&N,&prec))
		{
			if (inv!=inv2) N-=1.0; else N+=1.0;
			exp->Delete();
			exp->GenerateASCIINumber(N,(long long)(N+((N>=0)?0.01:-0.01)),(fabs(N-(long long)(N+((N>=0)?0.01:-0.01)))<1e-100)?1:0,prec,0);
		}
		else
		{
			int exp_level=exp->FindLowestOperatorLevel();
			if ((exp_level<PlusLevel) && (exp_level!=-1))
			{
				//we will have to enclose in parentheses
				exp->InsertEmptyElement(0,5,'(');
				int k=0;
				while (exp->m_NumElements>1)
				{
					((CExpression*)(exp->m_pElementList->pElementObject->Expression1))->InsertElement(exp->m_pElementList+1,k++);
					exp->DeleteElement(1);
				}
			}
			
			exp->InsertEmptyElement(exp->m_NumElements,2,(inv2!=inv)?'-':'+');
			exp->InsertEmptyElement(exp->m_NumElements,1,'1');
		}
		StartPos--;EndPos--;
		if ((this==Other) && (StartPos2>StartPos)) {StartPos2--;EndPos2--;}
		delete_no_first=1;
	}
	if ((arg_first==NULL) && (arg_second))
	{
		if (ComputationType==1)
		{
			double N;
			int prec;
			if (!exp_second->IsPureNumber(0,exp_second->m_NumElements,&N,&prec)) xreturn (0);
		}
		if ((StartPos==EndPos) && (arg_second->m_NumElements==1))
		{
			if (CompareElement(m_pElementList+StartPos,arg_second->m_pElementList)==0) xreturn (0);
		}
		else
		{
			if (CompareExpressions(StartPos,EndPos,arg_second,0,arg_second->m_NumElements-1)==0) xreturn (0);
		}
		InsertEmptyElement(StartPos,3,0);
		CExpression *arg=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
		CExpression *exp=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);
		double N;
		int prec;
		if (exp_second->IsPureNumber(0,exp_second->m_NumElements,&N,&prec))
		{
			if (inv!=inv2) N=1.0-N; else N+=1.0;
			exp->Delete();
			exp->GenerateASCIINumber(N,(long long)(N+((N>=0)?0.01:-0.01)),(fabs(N-(long long)(N+((N>=0)?0.01:-0.01)))<1e-100)?1:0,prec,0);
		}
		else
		{
			int exp_level=exp_second->FindLowestOperatorLevel();
			if ((exp_level<PlusLevel) && (exp_level!=-1))
			{
				//we will have to enclose in parentheses
				exp_second->InsertEmptyElement(0,5,'(');
				int k=0;
				while (exp_second->m_NumElements>1)
				{
					((CExpression*)(exp_second->m_pElementList->pElementObject->Expression1))->InsertElement(exp_second->m_pElementList+1,k++);
					exp_second->DeleteElement(1);
				}
			}
			exp->CopyExpression(exp_second,0);
			exp->InsertEmptyElement(0,2,(inv!=inv2)?'-':'+');
			exp->InsertEmptyElement(0,1,'1');
		}
		for (int k=StartPos;k<=EndPos;k++)
			arg->InsertElement(m_pElementList+k+1,k-StartPos);
	}
	if ((arg_first) && (arg_second))
	{
		if (ComputationType==1)
		{
			double N;
			int prec;
			if (!exp_first->IsPureNumber(0,exp_first->m_NumElements,&N,&prec)) xreturn (0);
			if (!exp_second->IsPureNumber(0,exp_second->m_NumElements,&N,&prec)) xreturn (0);
		}

		if ((arg_first->m_NumElements==1) && (arg_second->m_NumElements==1))
		{
			if (arg_first->CompareElement(arg_first->m_pElementList,arg_second->m_pElementList)==0) xreturn (0);
		}
		else
		{
			if (arg_first->CompareExpressions(0,arg_first->m_NumElements-1,arg_second,0,arg_second->m_NumElements-1)==0) xreturn (0);
		}
		int exp_level=exp_first->FindLowestOperatorLevel();
		if ((exp_level<PlusLevel) && (exp_level!=-1))
		{
			//we will have to enclose in parentheses
			exp_first->InsertEmptyElement(0,5,'(');
			int k=0;
			while (exp_first->m_NumElements>1)
			{
				((CExpression*)(exp_first->m_pElementList->pElementObject->Expression1))->InsertElement(exp_first->m_pElementList+1,k++);
				exp_first->DeleteElement(1);
			}
		}
		exp_level=exp_second->FindLowestOperatorLevel();
		if (((exp_level<PlusLevel) && (exp_level!=-1)) || (exp_second->m_pElementList->Type==2))
		{
			//we will have to enclose in parentheses
			exp_second->InsertEmptyElement(0,5,'(');
			int k=0;
			while (exp_second->m_NumElements>1)
			{
				((CExpression*)(exp_second->m_pElementList->pElementObject->Expression1))->InsertElement(exp_second->m_pElementList+1,k++);
				exp_second->DeleteElement(1);
			}
		}
		CExpression *arg=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
		CExpression *exp=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);
		exp->InsertEmptyElement(exp->m_NumElements,2,(inv!=inv2)?'-':'+');
		for (int k=0;k<exp_second->m_NumElements;k++)
			exp->InsertElement(exp_second->m_pElementList+k,exp->m_NumElements);
		StartPos--;EndPos--;
		if ((this==Other) && (StartPos2>StartPos)) {StartPos2--;EndPos2--;}
		delete_no_first=1;
	}

	if ((Other==this) && (StartPos2>StartPos)) {StartPos2++;EndPos2++;}

	Other->RemoveSequence(MulLevel,StartPos2,EndPos2);
	if (!delete_no_first)
		RemoveSequence(MulLevel,StartPos+1,EndPos+1);
	xreturn (1);

	if ((StartPos2>0) &&
		((Other->m_pElementList+StartPos2-1)->Type==2) && 
		(GetOperatorLevel((Other->m_pElementList+StartPos2-1)->pElementObject->Data1[0])==MulLevel))
		StartPos2--;

	for (int k=StartPos2;k<=EndPos2;k++) Other->DeleteElement(StartPos2);
	if (Other->m_pElementList->Type==0) Other->InsertEmptyElement(0,1,'1');
	if (!delete_no_first)
		for (int k=StartPos+1;k<=EndPos+1;k++) DeleteElement(StartPos+1);
	xreturn (1);
}


int CExpression::ExecuteComputation(int StartPos, int EndPos, char element_type, int StartPos2, int EndPos2, char element_type2,int ComputationType)
{
	/*if (StartPos2<StartPos) return 0;
	if (EndPos>StartPos2) return 0;
	if (StartPos>EndPos) return 0;
	if (StartPos2>EndPos2) return 0;*/

	PROFILE_TIME(&PROFILER.ExecuteComputation);


	//**************************************************************************
	//***                                                                    ***
	//***                       M U L T I P L I C A T I O N                  ***
	//***                                                                    ***
	//**************************************************************************
	if (((element_type==(char)0xD7) || (element_type=='/')) && ((element_type2==(char)0xD7) || (element_type2=='/')))
	{
		if (((m_pElementList+StartPos)->Type==2) && 
			(GetOperatorLevel((m_pElementList+StartPos)->pElementObject->Data1[0])==PlusLevel))
			xreturn (MultiplyElements(StartPos+1,EndPos,(element_type=='/')?-1:1,this,StartPos2,EndPos2,(element_type2=='/')?-1:1,ComputationType));
		xreturn (MultiplyElements(StartPos,EndPos,(element_type=='/')?-1:1,this,StartPos2,EndPos2,(element_type2=='/')?-1:1,ComputationType));

	}



	//**************************************************************************
	//***                                                                    ***
	//***                            S U M M A T I O N                       ***
	//***                                                                    ***
	//**************************************************************************
	if (((element_type=='+') || (element_type=='-')) && ((element_type2=='+') || (element_type2=='-')))
	{
		//**********************************************************************
		//try summation of identical elements
		//**********************************************************************

		tPureFactors PureFactors;
		PureFactors.N1=PureFactors.N2=PureFactors.N3=PureFactors.N4=1.0;
		PureFactors.prec1=PureFactors.prec2=0;
		PureFactors.is_frac1=PureFactors.is_frac2=0;

		int rvl=StrikeoutCommonFactors(StartPos,EndPos,1,this,StartPos2,EndPos2,1,&PureFactors);

		double N1=PureFactors.N1;
		double N2=PureFactors.N2;
		double N3=PureFactors.N3;
		double N4=PureFactors.N4;
		char is_fraction=((PureFactors.is_frac1)||(PureFactors.is_frac2));
		char precision=max(PureFactors.prec1,PureFactors.prec2);

		//summing with zero
		if ((N2!=0) && (fabs(N1/N2)<1e-100)) 
		{
			//the first one is pure zero
			StrikeoutRemove(StartPos2,EndPos2);
			if ((StartPos) && ((m_pElementList+StartPos-1)->Type==2) &&
				(GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0])==PlusLevel))
				StartPos--;
			for (int k=StartPos;k<=EndPos;k++) {DeleteElement(StartPos);StartPos2--;}
			xreturn (1);
		}
		if ((N4!=0) && (fabs(N3/N4)<1e-100))
		{
			//the second one is pure zero
			StrikeoutRemove(StartPos,EndPos);
			if ((StartPos2) && ((m_pElementList+StartPos2-1)->Type==2) &&
				(GetOperatorLevel((m_pElementList+StartPos2-1)->pElementObject->Data1[0])==PlusLevel))
				StartPos2--;
			for (int k=StartPos2;k<=EndPos2;k++) DeleteElement(StartPos2);
			xreturn (1);
		}

		if (rvl)
		{
			if (element_type=='-') N1=-N1;
			if (element_type2=='-') N3=-N3;


			//do the math
			//delete second summand and reorganize the first summand
			if (StartPos2<1) xreturn (0);
			if ((m_pElementList+StartPos2-1)->Type!=2) xreturn (0);
			if ((m_pElementList+StartPos2-1)->pElementObject->Data1[0]!=element_type2) xreturn (0);
			for (int k=StartPos2-1;k<=EndPos2;k++) DeleteElement(StartPos2-1);
			StrikeoutRemove(StartPos,EndPos,2);

			//if only '1' was left after the StrikeoutRemove, we will delete it
			if ((m_NumElements==1) && (m_pElementList->Type==1) && (strcmp(m_pElementList->pElementObject->Data1,"1")==0))
				DeleteElement(0);

			//insert first
			double brojnik,nazivnik;
			double pN2=N2;

			if (fabs(N2-N4)<1e-100)
			{
				brojnik=N1+N3;
				nazivnik=N2;
			}
			else if (ReduceTwoNumbers(&N2,&N4))
			{
				nazivnik=N4*pN2;
				brojnik=N1*N4+N2*N3;
			}
			else
			{
				brojnik=N1*N4+N2*N3;
				nazivnik=N2*N4; 
			}
			
			if (nazivnik<0) {nazivnik=-nazivnik;brojnik=-brojnik;}

			if (fabs(brojnik)<1e-100)
			{
				//the calculation equals to zero
				InsertEmptyElement(StartPos,1,'0');
				xreturn (1);
			}

			ReduceTwoNumbers(&brojnik,&nazivnik);


			//delete operator just before
			if ((StartPos) && ((m_pElementList+StartPos-1)->Type==2) &&
				((m_pElementList+StartPos-1)->pElementObject->Data1[0]==element_type))
			{
				DeleteElement(--StartPos);
			}
			if (brojnik<0)
			{
				//adding the minus preoperator sign
				brojnik=-brojnik;
				InsertEmptyElement(StartPos++,2,'-');
			}
			else if (StartPos) 
			{
				if (((m_pElementList+StartPos-1)->Type!=2) && ((m_pElementList+StartPos-1)->Type!=11) && ((m_pElementList+StartPos-1)->Type!=12))
					InsertEmptyElement(StartPos++,2,'+');
			}

			this->GenerateASCIIFraction(StartPos++,brojnik,nazivnik,precision,is_fraction);
			xreturn (1);

		}
		else
		{
			StrikeoutRemove(StartPos,EndPos);
			StrikeoutRemove(StartPos2,EndPos2);
		}


		//***************************************************************************
		//matrix summantion
		//***************************************************************************
		if ((StartPos==EndPos) && (StartPos2==EndPos2) && 
			((m_pElementList+StartPos)->Type==5) &&
			((m_pElementList+StartPos2)->Type==5))
		{
			CExpression *inside1=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
			CExpression *inside2=(CExpression*)((m_pElementList+StartPos2)->pElementObject->Expression1);

			int lvl1=inside1->FindLowestOperatorLevel((char)0xD7);
			int lvl2=inside2->FindLowestOperatorLevel((char)0xD7);

			if ((lvl1==lvl2) && (GetOperatorLevel((char)0xFF)==lvl1))
			{
				//we have two matrices - find rows and columns number
				int rows1=1,rows2=1,columns1=1,columns2=1;
				if (!inside1->GetMatrixSize(&rows1,&columns1)) xreturn (0);
				if (!inside2->GetMatrixSize(&rows2,&columns2)) xreturn (0);

				if ((columns1==columns2) && (rows1==rows2) && 
					(inside1->m_ParentheseShape==inside2->m_ParentheseShape) &&
					((inside1->m_ParentheseShape!='|') && (inside1->m_ParentheseShape!='\\')))  //will not adding determinants
				{
					CExpression *tmp=new CExpression(NULL,NULL,100);
					for (int ii=0;ii<rows1;ii++)
					{
						for (int jj=0;jj<columns1;jj++)
						{
							tmp->InsertEmptyElement(tmp->m_NumElements,5,'(');
							CExpression *a=(CExpression*)((tmp->m_pElementList+tmp->m_NumElements-1)->pElementObject->Expression1);
							int pos=inside1->FindMatrixElement(ii,jj,0);
							if (pos<0) pos=0;
							while (((inside1->m_pElementList+pos)->Type<11) && (pos<inside1->m_NumElements))
							{
								a->InsertElement(inside1->m_pElementList+pos,a->m_NumElements);
								pos++;
							}

							if (element_type=='-')
							{
								char ch='+';
								if (element_type2=='+') ch='-';
								if (element_type2==(char)0xB1) ch=(char)0xB2;
								if (element_type2==(char)0xB2) ch=(char)0xB1;
								tmp->InsertEmptyElement(tmp->m_NumElements,2,ch);
							}
							else
								tmp->InsertEmptyElement(tmp->m_NumElements,2,element_type2);

							tmp->InsertEmptyElement(tmp->m_NumElements,5,'(');
							a=(CExpression*)((tmp->m_pElementList+tmp->m_NumElements-1)->pElementObject->Expression1);
							pos=inside2->FindMatrixElement(ii,jj,0);
							if (pos<0) pos=0;
							while (((inside2->m_pElementList+pos)->Type<11) && (pos<inside2->m_NumElements))
							{
								a->InsertElement(inside2->m_pElementList+pos,a->m_NumElements);
								pos++;
							}

							if (jj<columns1-1) tmp->InsertEmptyElement(tmp->m_NumElements,11,0);
						}
						if (ii<rows1-1) tmp->InsertEmptyElement(tmp->m_NumElements,12,0);
					}
					int pst=inside1->m_ParenthesesFlags;
					int shp=inside1->m_ParentheseShape;
					inside1->CopyExpression(tmp,0);
					inside1->m_ParenthesesFlags=pst;
					inside1->m_ParentheseShape=shp;
					DeleteElement(StartPos2);
					DeleteElement(StartPos2-1);
					delete tmp;
					xreturn (1);
				}
			}



		}



		//***************************************************************************
		//fractions with the same denominator
		//***************************************************************************

		if (ComputationType!=0)
		{
			int fraction_found=0;
			CExpression *fraction_denom;
			{
				int pos=StartPos;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) 
					{
						if (!fraction_found)
						{
							fraction_found=1;
							if (et=='/')
								fraction_denom=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression1);
							else
								fraction_denom=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression2);
						}
						else
						{
							fraction_found=0;
							break;
						}
					}
					pos+=l;
					if (pos>EndPos) break;
				}
			}	

			int fraction_found2=0;
			if (fraction_found)
			{
				int pos=StartPos2;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos2,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) 
					{			
						if (!fraction_found2)
						{
							fraction_found2=1;
							CExpression *d1;
							if (et=='/')
								d1=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression1);
							else
								d1=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression2);
						
							if (d1->CompareExpressions(0,d1->m_NumElements-1,fraction_denom,0,fraction_denom->m_NumElements-1)==0)
							{
								fraction_found=0;
								break;
							}	
						}
						else
						{
							fraction_found=0;
							break;
						}
					}
					pos+=l;
					if (pos>EndPos2) break;
				}
			}


			if ((fraction_found) && (fraction_found2))
			{
				InsertEmptyElement(StartPos,4,0);
				CExpression *num=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
				CExpression *denom=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);
				InsertEmptyElement(StartPos+1,2,element_type);
				StartPos+=2;EndPos+=2;StartPos2+=2;EndPos2+=2;
				denom->CopyExpression(fraction_denom,0);

				int pos=StartPos;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) 
					{
						CExpression *n;
						if (et=='/')
							n=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression2);
						else
							n=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression1);
						num->InsertEmptyElement(num->m_NumElements,5,'(');
						CExpression *a=(CExpression*)((num->m_pElementList+num->m_NumElements-1)->pElementObject->Expression1);
						a->CopyExpression(n,0); a->m_ParenthesesFlags=0x02;
					}
					else
					{
						for (int i=pos;i<pos+l;i++)
							num->InsertElement(m_pElementList+i,num->m_NumElements);
					}
					pos+=l;
					if (pos>EndPos) break;
				}

				if (element_type=='-')
				{
					if (element_type2=='+') num->InsertEmptyElement(num->m_NumElements,2,'-');
					if (element_type2=='-') num->InsertEmptyElement(num->m_NumElements,2,'+');
					if (element_type2==(char)0xB1) num->InsertEmptyElement(num->m_NumElements,2,(char)0xB2);
					if (element_type2==(char)0xB2) num->InsertEmptyElement(num->m_NumElements,2,(char)0xB1);
				}
				else
					num->InsertEmptyElement(num->m_NumElements,2,element_type2);

				pos=StartPos2;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos2,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) 
					{
						CExpression *n;
						if (et=='/')
							n=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression2);
						else
							n=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression1);
						num->InsertEmptyElement(num->m_NumElements,5,'(');
						CExpression *a=(CExpression*)((num->m_pElementList+num->m_NumElements-1)->pElementObject->Expression1);
						a->CopyExpression(n,0); a->m_ParenthesesFlags=0x02;
					}
					else
					{
						for (int i=pos;i<pos+l;i++)
							num->InsertElement(m_pElementList+i,num->m_NumElements);
					}
					pos+=l;
					if (pos>EndPos2) break;
				}
				//delete leftovers and finish
				RemoveSequence(PlusLevel,StartPos2,EndPos2);
				RemoveSequence(PlusLevel,StartPos,EndPos);
				xreturn (1);
			}

		}
		//***************************************************************************
		//fractions with the different denominator
		//***************************************************************************
		
		if (ComputationType==2)
		{
			//first check if there is at least one fraction to do with
			int fraction_found=0;
			{
				int pos=StartPos;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) {fraction_found=1;break;}

					pos+=l;
					if (pos>EndPos) break;
				}
			}	
			if (!fraction_found)
			{
				int pos=StartPos2;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos2,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) {fraction_found=2;break;}

					pos+=l;
					if (pos>EndPos2) break;
				}
			}

			
			if (fraction_found)
			{
				//yes, there is at least one fraction in these two summands so we will continue
				//create the 'summed' fration
				InsertEmptyElement(StartPos,4,0);
				CExpression *num=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
				CExpression *denom=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);
				InsertEmptyElement(StartPos+1,2,element_type);
				StartPos+=2;EndPos+=2;StartPos2+=2;EndPos2+=2;

				//take care about plus/mins sign
				char et2=element_type2;
				if (element_type=='-')
				{
					if (et2=='+') et2='-';
					else if (et2=='-') et2='+';
					else if (et2==(char)0xB1) et2=(char)0xB2;
					else if (et2==(char)0xB2) et2=(char)0xB1;
				}
				num->InsertEmptyElement(0,2,et2);

				int P1=0;int P2=1;  //P1 is insertion position in first numerator summand, and P2 in second

				//now run through first summand and analyze its factors - distribute them to either numerator or denominator
				int pos=StartPos;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) 
					{
						CExpression *n=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression1);
						CExpression *d=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression2);
						if (et=='/') {CExpression *t=n;n=d;d=t;}
						if ((n->FindLowestOperatorLevel((char)0xD7)<MulLevel) ||
							((n->m_pElementList->Type==2) && (GetOperatorLevel(n->m_pElementList->pElementObject->Data1[0])==PlusLevel)))
						{
							num->InsertEmptyElement(P1++,5,'(');P2++;
							CExpression *a=(CExpression*)((num->m_pElementList+P1-1)->pElementObject->Expression1);
							for (int k=0;k<n->m_NumElements;k++)
								a->InsertElement(n->m_pElementList+k,a->m_NumElements);
						}
						else
						{
							for (int k=0;k<n->m_NumElements;k++)
							{num->InsertElement(n->m_pElementList+k,P1++);P2++;}
						}

						if ((d->FindLowestOperatorLevel((char)0xD7)<MulLevel) ||
							((d->m_pElementList->Type==2) && (GetOperatorLevel(d->m_pElementList->pElementObject->Data1[0])==PlusLevel)))
						{
							num->InsertEmptyElement(P2++,5,'(');
							CExpression *a=(CExpression*)((num->m_pElementList+P2-1)->pElementObject->Expression1);
							for (int k=0;k<d->m_NumElements;k++)
								a->InsertElement(d->m_pElementList+k,a->m_NumElements);
							denom->InsertElement(num->m_pElementList+P2-1,denom->m_NumElements);
						}
						else
						{
							for (int k=0;k<d->m_NumElements;k++)
							{
								denom->InsertElement(d->m_pElementList+k,denom->m_NumElements);	
								num->InsertElement(d->m_pElementList+k,P2++);
							}
						}
					}
					else
					{
						for (int k=pos;k<pos+l;k++)
						{num->InsertElement(m_pElementList+k,P1++);P2++;}
					}

					pos+=l;
					if (pos>EndPos) break;
				}

				//also, do the same with the second summand
				pos=StartPos2;
				while (1)
				{
					char et,p;
					int l=GetElementLen(pos,EndPos2,MulLevel,&et,&p);
					if (l==0) break;

					if ((l-p==1) && ((m_pElementList+pos+p)->Type==4)) 
					{
						CExpression *n=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression1);
						CExpression *d=(CExpression*)((m_pElementList+pos+p)->pElementObject->Expression2);
						if (et=='/') {CExpression *t=n;n=d;d=t;}
						if ((n->FindLowestOperatorLevel((char)0xD7)<MulLevel) ||
							((n->m_pElementList->Type==2) && (GetOperatorLevel(n->m_pElementList->pElementObject->Data1[0])==PlusLevel)))
						{
							num->InsertEmptyElement(P2++,5,'(');
							CExpression *a=(CExpression*)((num->m_pElementList+P2-1)->pElementObject->Expression1);
							for (int k=0;k<n->m_NumElements;k++)
								a->InsertElement(n->m_pElementList+k,a->m_NumElements);
						}
						else
						{
							for (int k=0;k<n->m_NumElements;k++)
								num->InsertElement(n->m_pElementList+k,P2++);								
						}

						if ((d->FindLowestOperatorLevel((char)0xD7)<MulLevel) ||
							((d->m_pElementList->Type==2) && (GetOperatorLevel(d->m_pElementList->pElementObject->Data1[0])==PlusLevel)))
						{
							num->InsertEmptyElement(P1++,5,'(');P2++;
							CExpression *a=(CExpression*)((num->m_pElementList+P1-1)->pElementObject->Expression1);
							for (int k=0;k<d->m_NumElements;k++)
								a->InsertElement(d->m_pElementList+k,a->m_NumElements);
							denom->InsertElement(num->m_pElementList+P1-1,denom->m_NumElements);
						}
						else
						{
							for (int k=0;k<d->m_NumElements;k++)
							{
								denom->InsertElement(d->m_pElementList+k,denom->m_NumElements);	
								num->InsertElement(d->m_pElementList+k,P1++);P2++;
							}
						}
					}
					else
					{
						for (int k=pos;k<pos+l;k++)
							num->InsertElement(m_pElementList+k,P2++);
					}

					pos+=l;
					if (pos>EndPos2) break;
				}

				//delete leftovers and finish
				RemoveSequence(PlusLevel,StartPos2,EndPos2);
				RemoveSequence(PlusLevel,StartPos,EndPos);

				int cntr=0;
				while ((this->Compute(StartPos-2,StartPos-2,ComputationType)) && (cntr<50)) cntr++;
				xreturn (1);
			}
		}
	}



	xreturn (0);
}


//checks if the element at StartPos-Len is a pure number - returns the number as double (with precision)
int CExpression::IsPureNumber(const int StartPos,const int Len, double * number,int *precision)
{
	*number=1.0;
	*precision=0;
	tElementStruct *theElement;
	int minus_sign;
	
	if (Len==1)
	{
		minus_sign=0;
		theElement=m_pElementList+StartPos;
	}
	else if (Len==2)
	{
		theElement=m_pElementList+StartPos;
		if (theElement->Type==2)
		{
			char oper=theElement->pElementObject->Data1[0];
			if (oper=='-') minus_sign=1;
			else if (oper=='+') minus_sign=0;
			else return 0;
			theElement++;
		}
		else 
			return 0;
	}
	else
		return 0;

	//if (theElement->pElementObject==NULL) return 0; //this check not needed - removed for speed
	
	if (theElement->Type==1) //the element is an variable
	{
		if (theElement->pElementObject->Expression1) return 0; //no index (TODO what about hex and other bases)
		char *start=theElement->pElementObject->Data1;

		if (*start=='-') {start++;minus_sign=(minus_sign)?0:1;}  //for easier function plotting we support numbers with integrated minus
		if ((*start<'0') || (*start>'9')) return 0;

		char *ch=start+1;

		if ((theElement->pElementObject->Data1[14]==0) && ((theElement->pElementObject->Data1[15]&0x7F)==126)) //if the number already exist in the high precision
		{
			//find out the precision (number of decimals)
			int has_decpoint=0;
			for (;*ch;ch++)
			{
				if (has_decpoint) {(*precision)++;continue;}
				if ((*ch=='.') || (*ch==',')) has_decpoint=1;
			}
			*number=*(double*)(theElement->pElementObject->Data1+16);
			if (minus_sign) *number=-(*number);
			return 1;
		}
		
		if (*ch==0) //one-digit number found (for speed)
		{
			if (minus_sign)
				*number=(double)('0'-*start);
			else
				*number=(double)(*start-'0');
			return 1;
		}

		//find out the precision (number of decimals)
		int has_decpoint=0;
		char *decpoint;
		for (;*ch;ch++)
		{
			if (has_decpoint) {(*precision)++;continue;}
			if (*ch=='.') has_decpoint=1;
			else if (*ch==',') {has_decpoint=2;decpoint=ch;*ch='.';}
		}

		//number found
		*number=atof(start);
		if (has_decpoint==2) *decpoint=',';
		if (minus_sign) *number=-(*number);
		return 1;
	}
	if (theElement->Type==3) //exponent
	{
		double N1;
		double N2;
		int prec1,prec2;

		CExpression *a=(CExpression*)(theElement->pElementObject->Expression1);
		CExpression *e=(CExpression*)(theElement->pElementObject->Expression2);
		if ((a->m_NumElements<=2) && (e->m_NumElements<=2))
		if (a->IsPureNumber(0,a->m_NumElements,&N1,&prec1))
			if (e->IsPureNumber(0,e->m_NumElements,&N2,&prec2))
			{
				long long N2int=(long long)(N2+((N2>=0)?0.01:-0.01));
				if ((N1>=0) || (fabs(N2-(double)N2int)<1e-100))
				{
					if (fabs(N2-(double)N2int)<1e-100) N2=(double)N2int;
					*precision=max(prec1,prec2);
					*number=pow(N1,N2);
					if (minus_sign) *number=-(*number);
					return 1;
				}
			}
	}
	if ((theElement->Type==5)) //parentheses
	{
		double N1;
		CExpression *a=(CExpression*)(theElement->pElementObject->Expression1);
		if ((a->m_NumElements<=2) && (a->IsPureNumber(0,a->m_NumElements,&N1,precision)))
		{
			*number=N1;
			if ((a->m_ParentheseShape=='|') || (a->m_ParentheseShape=='\\')) *number=fabs(*number);
			if (a->m_ParentheseShape=='c') *number=ceil(*number);//(int)((*number>0)?(*number+1):(*number)); //ceiling
			if (a->m_ParentheseShape=='f') *number=floor(*number);//(int)((*number>0)?(*number):(*number-1.0)); //floor
			if (minus_sign) *number=-(*number);
			return 1;
		}
	}
	if (theElement->Type==4)  //fraction
	{
		double N1,N2;
		int prec1,prec2;
		CExpression *nom=(CExpression*)(theElement->pElementObject->Expression1);
		CExpression *denom=(CExpression*)(theElement->pElementObject->Expression2);
		if ((nom->m_NumElements<=2) && (denom->m_NumElements<=2))
		if (nom->IsPureNumber(0,nom->m_NumElements,&N1,&prec1))
		{
			if (denom->IsPureNumber(0,denom->m_NumElements,&N2,&prec2))
			{
				if (N2<0) {N2=-N2;N1=-N1;}
				ReduceTwoNumbers(&N1,&N2);

				if (fabs(N2-1.0)<1e-100)
				{
					*precision=max(prec1,prec2);
					*number=N1;
					if (minus_sign) *number=-(*number);
					return 1;
				}
			}
		}
	}
	
	return 0;
}


//returns number of elements that is added to expression
int CExpression::GenerateASCIINumber(double number_dbl,long long number_int, char is_integer, int precision, int position)
{
	int shortening=0;
	if (precision>=100) {shortening=1;precision-=100;} //shortening means that the value will be trimed for ending zeros

	int NumElems=m_NumElements;
	if (m_pElementList->Type==0) NumElems=0;

	char buffer[32];
	memset(buffer,0,24);

	if (precision<0) precision=0;
	if (precision>15) precision=15;

	if (fabs(number_dbl)>=1000000.0) is_integer=0;
	if (fabs(number_dbl-number_int)>1e-100) is_integer=0;

	if (is_integer)
	{
		if (number_int<0)
		{
			sprintf(buffer,"%I64d",-number_int);
			buffer[23]=0;
			if ((position==0) && (NumElems==0))
			{
				InsertEmptyElement(0,2,'-');
				InsertEmptyElement(1,1,'0');
				memcpy((m_pElementList+1)->pElementObject->Data1,buffer,24);
				memset((m_pElementList+1)->pElementObject->Data2,0,24);
				return 2;
			}
			InsertEmptyElement(position,5,'(');
			CExpression *tmp=(CExpression*)((m_pElementList+position)->pElementObject->Expression1);
			tmp->InsertEmptyElement(0,2,'-');
			tmp->InsertEmptyElement(1,1,'0');
			memcpy((tmp->m_pElementList+1)->pElementObject->Data1,buffer,24);
			memset((tmp->m_pElementList+1)->pElementObject->Data2,0,24);
			return 1;
		}
		sprintf(buffer,"%I64d",number_int);
		buffer[23]=0;
		InsertEmptyElement(position,1,0);
		memcpy((m_pElementList+position)->pElementObject->Data1,buffer,24);
		memset((m_pElementList+position)->pElementObject->Data2,0,24);
		return 1;
	}


	if ((fabs(number_dbl)<10000000.0) && (fabs(number_dbl)>=0.001))
	{		
		char format[10];
		int ln;
		do
		{
			sprintf(format,"%%.%df",precision);
			ln=sprintf(buffer,format,fabs(number_dbl));
			precision++;
		} while ((fabs(number_dbl)>1e-100) && (fabs((atof(buffer)-fabs(number_dbl))/fabs(number_dbl))>0.02));
		precision--;

		if (fabs(atof(buffer)-fabs(number_dbl))>1e-12)
		{
			//if the number is not precise (rounded) then check if by adding single more decimal place it becomes exact
			precision++;
			sprintf(format,"%%.%df",precision);
			char buffer2[32];
			int ln2=sprintf(buffer2,format,fabs(number_dbl));
			if (fabs(atof(buffer2)-fabs(number_dbl))<=1e-12)
			{
				ln=ln2;
				strcpy(buffer,buffer2);
			}
		}

		if ((shortening) && (precision>0))
		{
			while ((ln>1) && (buffer[ln-1]=='0'))
				{buffer[ln-1]=0;ln--;}
			if ((buffer[ln-1]=='.') || (buffer[ln-1]==',')) {buffer[ln-1]=0;ln--;}
		}
		if (ln<15)
		{
			buffer[14]=0;
			buffer[15]=126;  //special flag
			if (fabs(atof(buffer)-fabs(number_dbl))>1e-12)
				buffer[15]|=0x80; //flag that the number is rounded
			(*(double*)(buffer+16))=fabs(number_dbl);
		}
		if (UseCommaAsDecimal)
			for (int gg=0;gg<ln;gg++) if (buffer[gg]=='.') buffer[gg]=',';

		if (number_dbl<0)
		{
			if ((position==0) && (NumElems==0))
			{
				InsertEmptyElement(0,2,'-');
				InsertEmptyElement(1,1,'0');
				memcpy((m_pElementList+1)->pElementObject->Data1,buffer,24);
				memset((m_pElementList+1)->pElementObject->Data2,0,24);	
				
				return 2;
			}
			InsertEmptyElement(position,5,'(');
			CExpression *tmp=(CExpression*)((m_pElementList+position)->pElementObject->Expression1);
			tmp->InsertEmptyElement(0,2,'-');
			tmp->InsertEmptyElement(1,1,'0');
			memcpy((tmp->m_pElementList+1)->pElementObject->Data1,buffer,24);
			memset((tmp->m_pElementList+1)->pElementObject->Data2,0,24);
			return 1;
		}

		InsertEmptyElement(position,1,'0');
		memcpy((m_pElementList+position)->pElementObject->Data1,buffer,24);
		memset((m_pElementList+position)->pElementObject->Data2,0,24);
		return 1;
	}
	else
	{
		//the followng code will write the number in scientific format (a*10^b)

		//first calculate the real part (rr) and the exponent (exxp)
		int exxp=0;
		double rr;
		if (fabs(number_dbl)<1.0)
		{
			while (1)
			{
				rr=number_dbl*pow(10.0,-exxp);
				if (fabs(rr)>=1.0) break; 
				exxp--;
				if (exxp<-100) 	{rr=0.0;exxp=0;break;}
			}
		}
		else
		{
			while (1)
			{
				rr=number_dbl/pow(10.0,exxp);
				if (fabs(rr)<10.0) break;
				exxp++;
				if (exxp>100) {rr=(number_dbl<0)?-1.0:1.0;exxp=100;break;}
			}

		}

		//just check range (in no case the fabs(rr) should be greater than 10.0)
		if (fabs(rr)<1.0) {exxp-=1;rr*=10.0;}
		if (fabs(rr)>=10.0) {exxp+=1;rr/=10.0;}


		long long rr_int;
		int is_int;
		rr_int=(long long)(rr+((rr<0)?-0.5:0.5));
		if (fabs(rr-rr_int)<1e-100) is_int=1; else is_int=0;
		if (is_int)
		{
			//it is integer
			if (abs((long)rr_int)==10) {rr_int/=10;exxp+=1;}
			sprintf(buffer,"%I64d",((rr_int<0)?(-rr_int):rr_int));
			buffer[23]=0;
		}
		else
		{
			//it is not integer - check how high precision we need
			double my_number=rr*pow(10.0,precision);
			if (fabs(my_number)<0x7FFFFFFFFFFFFFF)
			{
				if (fabs(my_number-(long long)my_number)>=0.01) precision+=2;
			}

			char format[10];
			sprintf(format,"%%.%df",precision);
			int ln=sprintf(buffer,format,((rr<0)?(-rr):rr));
			if ((shortening) && (precision>0))
			{
				while ((ln>1) && (buffer[ln-1]=='0'))
					{buffer[ln-1]=0;ln--;}
				if ((buffer[ln-1]=='.') ||(buffer[ln-1]==',')) {buffer[ln-1]=0;ln--;}
			}

			//just check, because it must never be greater than 10
			if (strcmp(buffer,"10")==0) {strcpy(buffer,"1");rr/=10;exxp+=1;}

			if (ln<15)
			{
				buffer[14]=0;
				buffer[15]=126;  //special flag
				if (fabs(atof(buffer)-fabs(number_dbl))>1e-12)
					buffer[15]|=0x80; //flag that the number is rounded
				(*(double*)(buffer+16))=fabs(rr);
			}
			if (UseCommaAsDecimal)
				for (int gg=0;gg<ln;gg++) if (buffer[gg]=='.') buffer[gg]=',';

		}

		{
			CExpression *tmp;
			if (((position==0) && (NumElems==0)) || 
				((exxp==0) && (rr>=0)))
			{
				//if we are placing at the first position
				//or we will place only single number (no exponent, no sign)
				tmp=this;
			}
			else
			{
				//otherwise, generate the number inside parentheses
				InsertEmptyElement(position,5,'(');
				tmp=(CExpression*)((m_pElementList+position)->pElementObject->Expression1);
				position=0;
			}
			if (rr<0) tmp->InsertEmptyElement(position++,2,'-');
			tmp->InsertEmptyElement(position++,1,'0');
			memcpy((tmp->m_pElementList+position-1)->pElementObject->Data1,buffer,24);
			memset((tmp->m_pElementList+position-1)->pElementObject->Data2,0,24);
			if (exxp)
			{
				memset(buffer,0,24);
				tmp->InsertEmptyElement(position++,2,(char)0xD7);
				tmp->InsertEmptyElement(position++,3,5);
				CExpression *tmp2=(CExpression*)((tmp->m_pElementList+position-1)->pElementObject->Expression2);
				tmp2->InsertEmptyElement(0,1,'0');
				itoa(abs(exxp),buffer,10);
				strcpy((tmp2->m_pElementList+0)->pElementObject->Data1,buffer);
				memset((tmp2->m_pElementList+0)->pElementObject->Data2,0,24);
				if (exxp<0) tmp2->InsertEmptyElement(0,2,'-');				
			}
		}
	}
	return m_NumElements-NumElems;
}


//this function is frequently executed, must be very fast
int CExpression::CompareElement(const tElementStruct * ts1,const tElementStruct * ts2)
{
	if (ts1->Type!=ts2->Type) return 0;
	if (ts1->Decoration!=ts2->Decoration) return 0;
	if ((ts1->pElementObject==NULL) && (ts2->pElementObject==NULL)) return 1;
	if ((ts1->pElementObject==NULL) || (ts2->pElementObject==NULL)) return 0;

	if (ts1->Type==1) //variable
	{
		//fast handling - for single character variables without any index
		unsigned short t1=*(unsigned short*)(ts1->pElementObject->Data1);
		if ((t1<256) && (ts1->pElementObject->Expression1==NULL) && (ts2->pElementObject->Expression1==NULL))
		{
			if ((t1==*(unsigned short*)(ts2->pElementObject->Data1)) &&
				(*(ts1->pElementObject->Data2)==*(ts2->pElementObject->Data2))) //font
				return 1;
			else
				return 0;
		}

		//standard handling
		if (strcmp(ts1->pElementObject->Data1,ts2->pElementObject->Data1)) return 0;
		int len1=(int)strlen(ts1->pElementObject->Data1);
		if (memcmp(ts1->pElementObject->Data2,ts2->pElementObject->Data2,len1)) return 0;
	}
	else if (ts1->Type==5) //parenthese
	{
		//if (((CExpression*)(ts1->pElementObject->Expression1))->m_IsText!=((CExpression*)(ts2->pElementObject->Expression1))->m_IsText) return 0;
	}
	else if (ts1->Type==6) //function
	{
		if (strcmp(ts1->pElementObject->Data1,ts2->pElementObject->Data1)) return 0;
	}
	else if (ts1->Type==4) //fraction
	{
		int t1=0;if (ts1->pElementObject->Data1[0]==' ') t1=1;
		int t2=0;if (ts2->pElementObject->Data1[0]==' ') t2=1;
		if (t1!=t2) return 0;
	}
	else if (ts1->Type==7) //sum, pi, integral
	{
		if (ts1->pElementObject->Data1[0]!=ts2->pElementObject->Data1[0]) return 0;

		//for integrals also check the dimension (double, triple integral)
		if ((ts1->pElementObject->Data1[0]=='i') || (ts1->pElementObject->Data1[0]=='I') || 
			(ts1->pElementObject->Data1[0]=='o') || (ts1->pElementObject->Data1[0]=='O'))
			if (ts1->pElementObject->Data2[2]!=ts2->pElementObject->Data2[2]) return 0;
	}
	else if (ts1->Type==2)
	{
		if (ts1->pElementObject->Data1[0]!=ts2->pElementObject->Data1[0]) return 0;
	}


	if ((ts1->pElementObject->Expression1) && (ts2->pElementObject->Expression1))
	{
		if (((CExpression*)(ts1->pElementObject->Expression1))->CompareExpressions(0,-1,((CExpression*)(ts2->pElementObject->Expression1)),0,-1)==0) return 0;
	}
	else if (ts1->pElementObject->Expression1!=ts2->pElementObject->Expression1) return 0;

	if ((ts1->pElementObject->Expression2) && (ts2->pElementObject->Expression2))
	{
		if (((CExpression*)(ts1->pElementObject->Expression2))->CompareExpressions(0,-1,((CExpression*)(ts2->pElementObject->Expression2)),0,-1)==0) return 0;
	}
	else if (ts1->pElementObject->Expression2!=ts2->pElementObject->Expression2) return 0;

	if ((ts1->pElementObject->Expression3) && (ts2->pElementObject->Expression3))
	{
		if (((CExpression*)(ts1->pElementObject->Expression3))->CompareExpressions(0,-1,((CExpression*)(ts2->pElementObject->Expression3)),0,-1)==0) return 0;
	}
	else if (ts1->pElementObject->Expression3!=ts2->pElementObject->Expression3) return 0;


	return 1;
}




int CExpression::ComputeExponent(int Position, char element_type, int ComputationType)
{	
	int retval=0;
	tElementStruct *ts=m_pElementList+Position;
	if (ts->Type!=3) return 0;
	if (ts->pElementObject==NULL) return 0;
	if (ts->pElementObject->Expression1==NULL) return 0;
	if (ts->pElementObject->Expression2==NULL) return 0;

	PROFILE_CNT(&PROFILER.ComputeExponent);

	CExpression *exp=(CExpression*)(ts->pElementObject->Expression2);
	CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);

	//take care about exponent

	int cnt=0;
	//if (ComputationType!=2)
	{
		while ((exp->Compute(0,exp->m_NumElements-1,(ComputationType==10)?10:0)) && (cnt<50)) cnt++;
		if (cnt) retval=1;
	}

	//take care about argument
	if (ComputationType==1)
	{
		cnt=0;
		while ((arg->Compute(0,arg->m_NumElements-1,1)) && (cnt<50)) cnt++;
		if (cnt) retval=1;
		if (arg->FactorizeExpression()) retval=1;
	}
	else if ((ComputationType!=2) && (ComputationType!=3))
	{
		cnt=0;
		while ((arg->Compute(0,arg->m_NumElements-1,(ComputationType==10)?10:0)) && (cnt<50)) cnt++;
		if (cnt) retval=1;
	}

	double ArgVal;
	double ExpVal;
	int is_argument_pure=0;
	int is_exponent_pure=0;
	int arg_prec;
	int exp_prec;
	if (ComputationType==10)
	{
		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;
		PF.prec1=0;
		int ret=arg->StrikeoutCommonFactors(0,arg->m_NumElements-1,1,NULL,0,0,1,&PF);
		arg->StrikeoutRemove(0,arg->m_NumElements-1);
		if (ret) {is_argument_pure=1;ArgVal=PF.N1/PF.N2;arg_prec=PF.prec1;}

		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;
		PF.prec1=0;
		ret=exp->StrikeoutCommonFactors(0,exp->m_NumElements-1,1,NULL,0,0,1,&PF);
		exp->StrikeoutRemove(0,exp->m_NumElements-1);
		if (ret) {is_exponent_pure=1;ExpVal=PF.N1/PF.N2;exp_prec=PF.prec1;}
	}
	else
	{
		if (arg->IsPureNumber(0,arg->m_NumElements,&ArgVal,&arg_prec)) is_argument_pure=1;
		if (exp->IsPureNumber(0,exp->m_NumElements,&ExpVal,&exp_prec)) is_exponent_pure=1;
	}

	if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==1) &&
		(arg->m_pElementList->pElementObject->Data1[0]==ImaginaryUnit) &&
		(arg->m_pElementList->pElementObject->Data1[1]==0) &&
		((arg->m_pElementList->pElementObject->m_VMods)==0) &&
		((arg->m_pElementList->pElementObject->Data2[0]&0xE0)!=0x60))
	{
		//the argument is the imaginary unit
		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;
		PF.prec1=0;
		int ret=exp->StrikeoutCommonFactors(0,exp->m_NumElements-1,1,NULL,0,0,1,&PF);
		if (PF.N2<0) {PF.N1=-PF.N1;PF.N2=-PF.N2;}
		ReduceTwoNumbers(&PF.N1,&PF.N2);
		long long N=(long long)PF.N1;
		if ((N>=2) || (N<0))
		{
			PF.N1=PF.N1/(double)N;
			int n;
			if (N>=0) n=(int)(N%4); else n=(int)((4-((-N)%4))%4);
			{
				if (n==0) InsertEmptyElement(Position,1,'1');
				if (n==1) InsertEmptyElement(Position,1,ImaginaryUnit);
				if (n==2) 
				{
					InsertEmptyElement(Position,5,'(');
					((CExpression*)((m_pElementList+Position)->pElementObject->Expression1))->InsertEmptyElement(0,2,'-');
					((CExpression*)((m_pElementList+Position)->pElementObject->Expression1))->InsertEmptyElement(1,1,'1');
				}
				if (n==3) 
				{
					InsertEmptyElement(Position,5,'(');
					((CExpression*)((m_pElementList+Position)->pElementObject->Expression1))->InsertEmptyElement(0,2,'-');
					((CExpression*)((m_pElementList+Position)->pElementObject->Expression1))->InsertEmptyElement(1,1,ImaginaryUnit);
				}
			}
			if ((ret==0) || (fabs(PF.N1-1.0)>1e-100) || (fabs(PF.N2-1.0)>1e-100))
			{
				exp->StrikeoutRemove(0,exp->m_NumElements,2);
				int p=0;
				if ((exp->m_pElementList->Type==2) && (GetOperatorLevel(exp->m_pElementList->pElementObject->Data1[0])==PlusLevel))
					p=1;
				exp->GenerateASCIIFraction(p,PF.N1,PF.N2,PF.prec1,PF.is_frac1);
				return 1;
			}
			else
			{
				DeleteElement(Position+1);
				return 1;
			}
		}
	}

	if (is_argument_pure)
	{
		if (fabs(ArgVal)<1e-100) // 0^X
		{
			DeleteElement(Position);
			InsertEmptyElement(Position,1,'0');
			return 1;
		}
		if (fabs(ArgVal-1.0)<1e-100) //1^X
		{
			DeleteElement(Position);
			InsertEmptyElement(Position,1,'1');
			return 1;
		}
	}

	if (is_exponent_pure)
	{
		if (fabs(ExpVal)<1e-100) //X^0
		{
			DeleteElement(Position);
			InsertEmptyElement(Position,1,'1');
			return 1;
		}
		if (fabs(ExpVal-1.0)<1e-100)  //X^1
		{
			if (GetOperatorLevel(element_type)!=MulLevel)
				Position=InsertSequence((char)0xD7,Position,arg,0,arg->m_NumElements-1);
			else
				Position=InsertSequence(element_type,Position,arg,0,arg->m_NumElements-1);
			RemoveSequence(MulLevel,Position);
			return 1;
		}

		if (is_argument_pure)
		{
			if ((fabs(ArgVal-10.0)>1e-100) || (fabs(ExpVal-(int)ExpVal)>1e-100))
			{
				double N2=ArgVal;
				int is_int=0;
				int add_imaginary=0;
				int precision2=max(arg_prec,exp_prec);

				//round the exponent value if it is near integer
				if (fabs(ExpVal-(long long)ExpVal)<1e-100) 
				{
					is_int=1;
					ExpVal=(double)((long long)(ExpVal+((ExpVal>=0)?0.01:-0.01)));
				}

				double Re,Im=0;
				if ((N2<0) && (is_int==0))
				{
					//result might be imaginary number
					precision2++;
					N2=-N2;
					Re=cos(3.14159265359*ExpVal);
					Im=sin(3.14159265359*ExpVal);	
					if (fabs(Im)>1e-10)
						add_imaginary=1;
					else
						Im=0.0;
					if (fabs(Re)<1e-10) Re=0.0;
					Re*=pow(N2,ExpVal);
					Im*=pow(N2,ExpVal);	
				}
				else
					Re=pow(N2,ExpVal);


				if (add_imaginary)
				{
					if ((fabs(Im-1.0)<1e-100) && (ComputationType==0))
					{
						DeleteElement(Position);

						if (ImaginaryUnit)
							InsertEmptyElement(Position,1,ImaginaryUnit);
						else
						{
							InsertEmptyElement(Position,8,1);
							CExpression *tmp=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
							tmp->InsertEmptyElement(0,2,'-');
							tmp->InsertEmptyElement(1,1,'1');
						}

						long long N2_int=(long long)(Re+((Re<0)?-0.5:0.5));
						if (fabs(Re-N2_int)<1e-100) is_int=1; else is_int=0;
						GenerateASCIINumber(Re,N2_int,is_int,precision2,Position);

						return 1;
					}
					else if (ComputationType==0)
					{
						DeleteElement(Position);

						InsertEmptyElement(Position,5,'(');
						CExpression *tmp=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
						if (ImaginaryUnit)
							tmp->InsertEmptyElement(0,1,ImaginaryUnit);
						else
						{
							tmp->InsertEmptyElement(0,8,1);
							CExpression *tmp2=(CExpression*)((tmp->m_pElementList)->pElementObject->Expression1);
							tmp2->InsertEmptyElement(0,2,'-');
							tmp2->InsertEmptyElement(1,1,'1');
						}
						long long N2_int=(long long)(Im+((Im<0)?-0.5:0.5));
						if (fabs(Im-N2_int)<1e-100) is_int=1; else is_int=0;
						tmp->GenerateASCIINumber(Im,N2_int,is_int,precision2,0);
						tmp->InsertEmptyElement(0,2,'+');
						N2_int=(long long)(Re+((Re<0)?-0.5:0.5));
						if (fabs(Re-N2_int)<1e-100) is_int=1; else is_int=0;
						tmp->GenerateASCIINumber(Re,N2_int,is_int,precision2,0);
						return 1;
					}
				}
				else
				{
					DeleteElement(Position);

					long long N2_int=(long long)(Re+((Re<0)?-0.5:0.5));
					if (fabs(Re-N2_int)<1e-100) is_int=1; else is_int=0;
					GenerateASCIINumber(Re,N2_int,is_int,precision2,Position);

					return 1;
				}
			}
		}
	}

	if (ComputationType==2) return 0;  //ComputationType==2 -> for fraction summing, root multiplication 
	if (ComputationType==3) return 0;  //ComputationType==3 -> simple calculations only

	int ArgLevel=arg->FindLowestOperatorLevel();

	//inversion of a matrix
	if ((is_exponent_pure) && (fabs(ExpVal-(-1.0))<1e-100))
	{
		CExpression *a=arg;
		if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==5))
			a=(CExpression*)(arg->m_pElementList->pElementObject->Expression1);
		if (a->FindLowestOperatorLevel()==GetOperatorLevel((char)0xFF))
		{
			if (a->MatrixInvert(ComputationType)) 
			{
				exp->Delete();
				exp->InsertEmptyElement(0,1,'1');
				return 1;
			}
		}
	}

	//matrix transpose
	if ((exp->m_NumElements==1) && (exp->m_pElementList->Type==1) &&
		(*(unsigned short*)(exp->m_pElementList->pElementObject->Data1)==0x0054) && //this is "T" string
		((exp->m_pElementList->pElementObject->m_VMods)==0) &&
		((exp->m_pElementList->pElementObject->Data2[0]&0xE0)!=0x60))
	{
		CExpression *a=arg;
		if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==5))
			a=(CExpression*)(arg->m_pElementList->pElementObject->Expression1);
		if (a->FindLowestOperatorLevel()==GetOperatorLevel((char)0xFF))
		{
			int rows,columns;
			a->GetMatrixSize(&rows,&columns);
			if ((rows>1) || (columns>1))
			{
				CExpression *M=new CExpression(NULL,NULL,100);
				for (int ii=0;ii<columns;ii++)
				{
					for (int jj=0;jj<rows;jj++)
					{
						int pos=a->FindMatrixElement(jj,ii,0);
						if (pos<0) pos=0;
						char et,p;
						int l=a->GetElementLen(pos,a->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
						for (int k=pos;k<pos+l;k++)
							M->InsertElement(a->m_pElementList+k,M->m_NumElements);

						if (jj<rows-1) M->InsertEmptyElement(M->m_NumElements,11,0);
					}
					if (ii<columns-1) M->InsertEmptyElement(M->m_NumElements,12,0);
				}

				int ps=a->m_ParentheseShape;
				//int pd=a->m_ParentheseData;
				//int ph=a->m_ParentheseHeightFactor;
				int fp=a->m_ParenthesesFlags;
				a->CopyExpression(M,0);
				a->m_ParentheseShape=ps;
				//a->m_ParentheseData=pd;
				//a->m_ParentheseHeightFactor=ph;
				a->m_ParenthesesFlags=fp;
				delete M;
				exp->Delete();
				exp->InsertEmptyElement(0,1,'1');
				return 1;
			}
		}
	}

	// if minus sign is argument of exponential function 
	// if the sign is plus, just delete the + sign,
	// if the sign is minus and the exponent is pure integer then depends if exp. is odd or even
	if (((ArgLevel==-1) || (ArgLevel>=MulLevel)) &&
		(arg->m_NumElements>1) &&
		(arg->m_pElementList->Type==2))
	{
		char *ch=&(arg->m_pElementList->pElementObject->Data1[0]);
		if (*ch=='+') 
		{
			arg->DeleteElement(0);
		}
		else if ((is_exponent_pure) && (fabs(ExpVal-(long long)ExpVal)<1e-100))
		{
			long long n=(long long)ExpVal;
			if ((n&0x01)==0) 
			{
				arg->DeleteElement(0);
			}
			else
			{
				if ((Position) && ((m_pElementList+Position-1)->Type==2) &&
					((m_pElementList+Position-1)->pElementObject->Data1[0]==element_type)) Position--;
				InsertEmptyElement(Position,5,'(');
				CExpression *tmp=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
				tmp->InsertEmptyElement(0,2,*ch);
				tmp->InsertEmptyElement(1,1,'1');
				arg->DeleteElement(0);
				return 1;
			}
		}
	}



	//exponent of summation (x+y)^n
	if (ComputationType==0)
	if ((ArgLevel==PlusLevel) && (is_exponent_pure))
	{
		if ((fabs(ExpVal-(long long)ExpVal)<1e-100) && (ExpVal>1.0) && (ExpVal<6.0))
		{
			int n=(int)(ExpVal+((ExpVal>=0)?0.01:-0.01));
			for (int kk=0;kk<n;kk++)
			{
				InsertEmptyElement(Position+1,5,'(');
				CExpression *tmp=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
				tmp->CopyExpression(arg,0);tmp->m_ParenthesesFlags=0x02;
				if (kk<n-1)
				if (element_type=='/') InsertEmptyElement(Position+1,2,'/');
			}
			RemoveSequence(MulLevel,Position,Position);
			return 1;
		}
	}



	//exponent of fraction
	if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==4))
	{
		CExpression *nom=(CExpression*)(arg->m_pElementList->pElementObject->Expression1);
		CExpression *denom=(CExpression*)(arg->m_pElementList->pElementObject->Expression2);
		if ((nom) && (denom))
		{
			InsertEmptyElement(Position+1,4,0);
			CExpression *n=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
			CExpression *d=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression2);

			n->InsertEmptyElement(0,3,0);
			CExpression *tmp=(CExpression*)(n->m_pElementList->pElementObject->Expression1);
			CExpression *tmp2=(CExpression*)(n->m_pElementList->pElementObject->Expression2);
			tmp2->CopyExpression(exp,0);
			tmp->CopyExpression(nom,0);tmp->m_ParenthesesFlags=0x02;;

			d->InsertEmptyElement(0,3,0);
			tmp=(CExpression*)(d->m_pElementList->pElementObject->Expression1);
			tmp2=(CExpression*)(d->m_pElementList->pElementObject->Expression2);
			tmp2->CopyExpression(exp,0);
			tmp->CopyExpression(denom,0);tmp->m_ParenthesesFlags=0x02;

			DeleteElement(Position);
			return 1;
		}
	}

	//exponent of exponent
	if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==3))
	{
		CExpression *a=(CExpression*)(arg->m_pElementList->pElementObject->Expression1);
		CExpression *e=(CExpression*)(arg->m_pElementList->pElementObject->Expression2);
		if ((a) && (e))
		{
			int explevel=exp->FindLowestOperatorLevel((char)0xD7);
			if (explevel<MulLevel)
			{
				exp->InsertEmptyElement(0,5,'(');
				CExpression *tmp=(CExpression*)(exp->m_pElementList->pElementObject->Expression1);
				int cc=exp->m_NumElements;
				for (int kk=1;kk<cc;kk++)
				{
					tmp->InsertElement(exp->m_pElementList+1,kk-1);
					exp->DeleteElement(1);
				}
			}
			int exp2level=e->FindLowestOperatorLevel((char)0xD7);
			if ((exp2level<MulLevel) || (e->m_pElementList->Type==2))
			{
				exp->InsertEmptyElement(exp->m_NumElements,5,'(');
				CExpression *tmp=(CExpression*)((exp->m_pElementList+exp->m_NumElements-1)->pElementObject->Expression1);
				tmp->CopyExpression(e,0);tmp->m_ParenthesesFlags=0x02;
			}
			else
			{
				for (int kk=0;kk<e->m_NumElements;kk++)
					exp->InsertElement(e->m_pElementList+kk,exp->m_NumElements);
			}

			for (int kk=0;kk<a->m_NumElements;kk++)
				arg->InsertElement(a->m_pElementList+kk,arg->m_NumElements);

			arg->DeleteElement(0);
			return 1;
		}
	}

	//exponent of logarithm (X^logx(y))
	if ((exp->m_NumElements==1) && (exp->m_pElementList->Type==6))
	{
		int is_log=0;
		int is_ln=0;
		if ((strnicmp(exp->m_pElementList->pElementObject->Data1,"log",3)==0) &&
			(strlen(exp->m_pElementList->pElementObject->Data1)==3)) is_log=1;
		if ((strnicmp(exp->m_pElementList->pElementObject->Data1,"ln",2)==0) &&
			(strlen(exp->m_pElementList->pElementObject->Data1)==2)) is_ln=1;
		if ((is_log) || (is_ln))
		{
			CExpression *a=(CExpression*)(exp->m_pElementList->pElementObject->Expression1);
			CExpression *base=(CExpression*)(exp->m_pElementList->pElementObject->Expression2);
			if ((a) && (base) && (arg->CompareExpressions(0,-1,base,0,-1)))
			{
				InsertEmptyElement(Position+1,5,'(');
				CExpression *tmp=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
				tmp->CopyExpression(a,0);
				DeleteElement(Position);
				return 1;
			}
			else if ((a) && (is_log))
			{
				double N;
				int prec;
				if (arg->IsPureNumber(0,arg->m_NumElements,&N,&prec))
					if (fabs(N-10.0)<1e-100)										
					{
						InsertEmptyElement(Position+1,5,'(');
						CExpression *tmp=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
						tmp->CopyExpression(a,0);
						DeleteElement(Position);
						return 1;
					}
			} 
			else if ((a) && (is_ln))
			{
				if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==1) &&
					(*(unsigned short*)(arg->m_pElementList->pElementObject->Data1)==0x0065) && //this is "e" string
					(((arg->m_pElementList->pElementObject->Data2[0])&0xE4)==0))
				{
					InsertEmptyElement(Position+1,5,'(');
					CExpression *tmp=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
					tmp->CopyExpression(a,0);
					DeleteElement(Position);
					return 1;
				}
			}
		}
	}

	//exponent of root  sqrt(x)^y
	if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==8))
	{
		CExpression *a=(CExpression*)(arg->m_pElementList->pElementObject->Expression1);
		CExpression *base=(CExpression*)(arg->m_pElementList->pElementObject->Expression2);
		if (a)
		{
			if ((base) && (base->CompareExpressions(0,-1,exp,0,-1)))
			{
				InsertEmptyElement(Position+1,5,'(');
				CExpression *tmp=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
				tmp->CopyExpression(a,0);tmp->m_ParenthesesFlags=0x02;
				DeleteElement(Position);
				return 1;
			}
			int prec;
			double N;
			if ((base==NULL) && (exp->IsPureNumber(0,exp->m_NumElements,&N,&prec)))
				if (fabs(N-2.0)<1e-100)
				{
					InsertEmptyElement(Position+1,5,'(');
					CExpression *tmp=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
					tmp->CopyExpression(a,0);tmp->m_ParenthesesFlags=0x02;
					DeleteElement(Position);
					return 1;
				}


			if (base)
				base->IsPureNumber(0,-1,&N,&prec);
			else
				N=2.0;
			if ((N>1.0) && (fabs(N-(long long)N)<1e-100))
			{
				tPureFactors PF;
				PF.N1=PF.N2=1.0;
				PF.prec1=0;
				PF.is_frac1=0;

				int rv=exp->StrikeoutCommonFactors(0,exp->m_NumElements-1,1,NULL,0,0,1,&PF);
				exp->StrikeoutRemove(0,exp->m_NumElements-1);
				if (fabs(N-1.0)>1e-100)
				{
					double n=PF.N1/N;
					if (fabs(n-(long long)n)<1e-100)
					{
						InsertEmptyElement(Position+1,5,'(');
						CExpression *tmp=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
						tmp->InsertEmptyElement(0,3,0);
						CExpression *tmp2=(CExpression*)(tmp->m_pElementList->pElementObject->Expression1);
						CExpression *tmp3=(CExpression*)(tmp->m_pElementList->pElementObject->Expression2);
						tmp2->CopyExpression(a,0);tmp2->m_ParenthesesFlags=0x02;
						tmp3->InsertEmptyElement(0,4,0);
						CExpression *tmp4=(CExpression*)(tmp3->m_pElementList->pElementObject->Expression1);
						CExpression *tmp5=(CExpression*)(tmp3->m_pElementList->pElementObject->Expression2);
						tmp4->CopyExpression(exp,0);
						if (base) 
							tmp5->CopyExpression(base,0);
						else
							tmp5->InsertEmptyElement(0,1,'2');
						DeleteElement(Position);
						retval=1;
					}
				}
			}
			if (retval) return retval;
		}
	}

	//combined argument: (abc)^x  ->  a^x b^x c^x
	if ((ComputationType==1) ||
		((exp->m_pElementList->Type==1) && (exp->m_NumElements==1)) ||
		((exp->m_pElementList->Type==2) && ((exp->m_pElementList+1)->Type==1) && (exp->m_NumElements==2)))
	{
		CExpression *marg=arg;
		int Level=ArgLevel;
		if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==5))
		{
			marg=(CExpression*)(arg->m_pElementList->pElementObject->Expression1);
			Level=marg->FindLowestOperatorLevel();
		}
		if (Level==MulLevel)
		{
			int pos=0;
			int gg=0;
			while (1)
			{
				char et;
				char p;
				int l;
				l=marg->GetElementLen(pos,marg->m_NumElements-1,Level,&et,&p);
				if (l-p==0) break;

				if (pos>0)
					if (((element_type=='/') && (et!='/')) || 
						((element_type!='/') && (et=='/')))
					{
						InsertEmptyElement(Position+1+gg,2,'/');
						gg++;
					}
				InsertEmptyElement(Position+1+gg,3,0);
				CExpression *a=(CExpression*)((m_pElementList+Position+1+gg)->pElementObject->Expression1);
				CExpression *e=(CExpression*)((m_pElementList+Position+1+gg)->pElementObject->Expression2);
				gg++;
				for (int kk=pos+p;kk<pos+l;kk++)
					a->InsertElement(marg->m_pElementList+kk,a->m_NumElements);
				e->CopyExpression(exp,0);

				pos+=l;
				if (pos>marg->m_NumElements-1) break;
			}

			DeleteElement(Position);

			return 1;
		}
	}

	//complex exponent a^(x+y)  ->   a^x a^y
	if (ComputationType==1)
	{
		int lvl=exp->FindLowestOperatorLevel();
		if (lvl==PlusLevel)
		{
			CExpression *tmpb=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
			int pos=0;
			int zz=0;
			while (1)
			{
				char et;
				char p;
				int l=exp->GetElementLen(pos,exp->m_NumElements-1,lvl,&et,&p);
				if (l==0) break;

				zz++;
				InsertEmptyElement(Position+zz,3,0);
				CExpression *tmpa=(CExpression*)((m_pElementList+Position+zz)->pElementObject->Expression1);
				tmpa->CopyExpression(tmpb,0);tmpa->m_ParenthesesFlags=tmpb->m_ParenthesesFlags;
				CExpression *tmp=(CExpression*)((m_pElementList+Position+zz)->pElementObject->Expression2);
				for (int kk=pos+p;kk<pos+l;kk++)
					tmp->InsertElement(exp->m_pElementList+kk,kk-pos-p);
				if (et!='+') tmp->InsertEmptyElement(0,2,et);

				pos+=l;
				if (pos>exp->m_NumElements-1) break;
			}
			DeleteElement(Position);
			return 1;
		}
	}

	return retval;
}



int ExtractVariablesMode=0;

int CExpression::FactorizeExpression(int force_factorization)
{
	//if already factorized we don't try it again because factorization is very slow
	if (m_IsComputed&0x00800000) return 0;
	m_IsComputed|=0x00800000;

	//check if the expression is at all a candidate for factorization
	{
		if ((m_NumElements==1) && (m_pElementList->Type<=2)) return 0;

		int iii;
		tElementStruct *ts=m_pElementList;
		for (iii=0;iii<m_NumElements;iii++,ts++)
			if (ts->Type!=1) break;
		if (iii==m_NumElements) return 0;
	}

	PROFILE_TIME(&PROFILER.FactorizeExpression);
	

	int is_first_pass=1;
	CExpression *original=new CExpression(NULL,NULL,100);
	original->CopyExpression(this,0);

factorizeexpression_try_again:

	{
		//prepare for factorization
		int cnt=0;
		while ((Compute(0,m_NumElements-1,1)) && (cnt<50)) cnt++;
	}

	int Level=FindLowestOperatorLevel((char)0xD7);
	if (Level>MulLevel) goto factorizeexpression_exit;

	
	if (Level==MulLevel)
	{
		int any_change=0;
		int pos=0;
		while (1)
		{
			char et,p;
			int l=GetElementLen(pos,m_NumElements-1,Level,&et,&p);
			if (l==0) break;

			tElementStruct *ts=m_pElementList+pos+p;

			// jump over +/- sign
			if ((l>1) && (ts->Type==2) &&
				(GetOperatorLevel(ts->pElementObject->Data1[0])==PlusLevel))
			{
				ts++;pos++;l--;
			}

			if (l-p==1)
			{
				if (ts->Type==5)
				{
					CExpression *tmp=(CExpression*)(ts->pElementObject->Expression1);
					if (tmp) if (tmp->FactorizeExpression()) any_change=1;
				}
			}

			pos+=l;
			if (pos>m_NumElements-1) break;
		}

		if (any_change)
		{
			delete original;
			xreturn (1);
		}
		else
			goto factorizeexpression_exit;
	}

	if (m_NumElements<=2) 
	{
		goto factorizeexpression_exit;
	}


	
	// *********************************************************************************
	// FACTORIZATION BY GROUPING
	//
	// By calling the 'ExtractVariables' for every summand in expression, the expression
	// is divided (analyzed) to its variables and constants. 
	// All combinations of summands are then checked.
	// *********************************************************************************

	//TODO - ExtractVariables treba preraditi da vraca X^(3.3) -> X^3*X^0.3

	//make some additional checkings (to proceed the expression must be summation of summands)
	if (Level>PlusLevel) Level=PlusLevel;
	if (Level<PlusLevel) goto factorizeexpression_exit;

	//prepare sturcture that will hold list of all variables in this expression
	tVariableList *VarList;
	int summand_no;
	VarList=(tVariableList*)this->GenerateVariableList(0,m_NumElements-1,&summand_no);
	if (!VarList) goto factorizeexpression_exit;


	// try various combinations of groups (there must be integer number of groups and
	// integer number of summands in a group)
	int zz=summand_no;
	while (((double)zz>=sqrt((double)summand_no)-1e-100) && (zz>1))
	{
		if (summand_no%zz) {zz--;continue;}
		int n=zz;  				   //number of summands in group
		int groups=summand_no/n;   //number of groups (how many groups we can make)
		zz--;

		//the following structure is used when calculating various combinations of
		//summands in groups.
		struct
		{
			int summand_pos[MAX_SUMMANDS];  //relative position of summand ('3' means third non-used summand)
			int summand_rpos[MAX_SUMMANDS]; //real possition of summand in expression
			int N;							//number of free summands
		} sstate[10];

		//initially buld the above structure
		for (int s=0;s<groups;s++)
		{
			for (int i=0;i<n;i++)
				sstate[s].summand_pos[i]=i;
			sstate[s].N=summand_no-s*n;
		}

		
		tVariableList *commVarList; //make temporary varibale list - for commons
		tVariableList *tmpVarList; //make temporary variable list - for leftovers
		commVarList=(tVariableList*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,2*sizeof(tVariableList));
		tmpVarList=commVarList+1;

		int try_count=0;
		int finished=0;
		while ((!finished) && (try_count<15000))
		{
			try_count++;
			
			//find real positions of summands that will be grouped (jump over used ones)
			char summand_used[MAX_SUMMANDS];
			memset(&summand_used,0,MAX_SUMMANDS);
			for (int s=0;s<groups;s++)
			{
				int pos=0;
				int frees=0;
				for (int i=0;i<n;i++)
				{
					while ((summand_used[pos]) || (frees<sstate[s].summand_pos[i]))
					{
						if (summand_used[pos]==0) frees++;
						pos++;
					}
					sstate[s].summand_rpos[i]=pos;
					summand_used[pos]=1;
					frees++;
					pos++;
				}
			}

			memcpy(tmpVarList,VarList,sizeof(tVariableList));
			memset(commVarList,0,sizeof(tVariableList));

			//extract all common factors from groups
			for (int s=0;s<groups;s++)
			{				
				for (int i=0;i<VarList->NumVariables;i++)
				{
					int rpos;
					rpos=sstate[s].summand_rpos[0];
					double max_order=tmpVarList->Variables[i].summand[rpos].dorder;
					if (fabs(max_order)>1e-100)
					{
						int k;
						if (max_order>0)
							for (k=1;k<n;k++)
							{
								rpos=sstate[s].summand_rpos[k];
								double d=tmpVarList->Variables[i].summand[rpos].dorder;
								if (d<1e-100) break;
								if (d<max_order) max_order=d;
							}
						else
							for (k=1;k<n;k++)
							{
								rpos=sstate[s].summand_rpos[k];
								double d=tmpVarList->Variables[i].summand[rpos].dorder;
								if (d>-1e-100) break;
								if (d>max_order) max_order=d;
							}

						if (k==n)
						{
							rpos=sstate[s].summand_rpos[0];
							commVarList->Variables[i].summand[rpos].dorder=max_order;
							tmpVarList->Variables[i].summand[rpos].dorder-=max_order;
							for (int k=1;k<n;k++)
							{
								rpos=sstate[s].summand_rpos[k];
								tmpVarList->Variables[i].summand[rpos].dorder-=max_order;
							}
						}
					}

					if (i==0)
					{
						//check constants
						int prec;
						int rpos=sstate[s].summand_rpos[0];
						double N1=tmpVarList->Constants[rpos].N1;
						double N2=tmpVarList->Constants[rpos].N2;
						int order1=0;
						int order2=0;
						if (N1>1e+18) {order1=(int)log10(N1)-10;N1/=pow(10.0,order1);}
						if (N2>1e+18) {order2=(int)log10(N2)-10;N2/=pow(10.0,order2);}
						if (fabs(N1)>=1.0)
							while (fabs(N1/10-(long long)(N1/10))<1e-100) {N1/=10;order1++;}
						else
							while (fabs(N1-(long long)(N1))>1e-100) {N1=N1*10;order1--;}
						if (fabs(N2)>=1.0)
							while (fabs(N2/10-(long long)(N2/10))<1e-100) {N2/=10;order2++;}
						else
							while (fabs(N2-(long long)(N2))>1e-100) {N2=N2*10;order2--;}

						tmpVarList->Constants[rpos].N1=1.0;
						tmpVarList->Constants[rpos].N2=1.0;

						prec=VarList->Constants[rpos].prec;
						for (int k=1;k<n;k++)
						{
							int rpos=sstate[s].summand_rpos[k];
							double N3=tmpVarList->Constants[rpos].N1;
							double N4=tmpVarList->Constants[rpos].N2;
							int order3=0;
							int order4=0;
							if (N3>1e+18) {order3=(int)log10(N3)-10;N3/=pow(10.0,order3);}
							if (N4>1e+18) {order4=(int)log10(N4)-10;N4/=pow(10.0,order4);}
							if (fabs(N3)>=1.0)
								while (fabs(N3/10-(long long)(N3/10))<1e-100) {N3/=10;order3++;}
							else
								while (fabs(N3-(long long)(N3))>1e-100) {N3=N3*10;order3--;}
							if (fabs(N4)>=1.0)
								while (fabs(N4/10-(long long)(N4/10))<1e-100) {N4/=10;order4++;}
							else
								while (fabs(N4-(long long)(N4))>1e-100) {N4=N4*10;order4--;}

							if (VarList->Constants[rpos].prec>prec) prec=VarList->Constants[rpos].prec;

							int steps=0;
							while ((order1>order3) && (order3>=0)) {N1*=10;order1--;steps++;if (steps>6) break;}
							while ((order3>order1) && (order1>=0)) {N3*=10;order3--;steps++;if (steps>6) break;}
							while ((order1>order3) && (order1<0)) {N1*=10;order1--;steps++;if (steps>6) break;}
							while ((order3>order1) && (order3<0)) {N3*=10;order3--;steps++;if (steps>6) break;}
/*
							if (((order1>0) && (order3>0)) || ((order1<0) && (order3<0)))
							{
								double e=1.0;
								if (order1+order3>=0)
								{
									int ord=min(order1,order3);
									e=pow(10.0,ord);
									order1-=ord;
									order3-=ord;
								}
								else
								{
									int ord=max(order1,order3);
									e=pow(10.0,ord);
									order1-=ord;
									order3-=ord;
								}

								if (fabs(e)>1.0e-100)
								{
									double delta=N1/e;
									N1=e;
									for (int kk=0;kk<k;kk++)
										tmpVarList->Constants[sstate[s].summand_rpos[kk]].N1*=delta;
									tmpVarList->Constants[rpos].N1/=N1*pow(10.0,order1+order2);


									int delta=order1;
									order1=((order1+order3)>=0)?min(order1,order3):max(order1,order3);
									order3-=order1;
									double tmp1;
									if (delta>=order1)
										tmp1=pow(10.0,delta-order1);
									else
										tmp1=1/pow(10.0,order1-delta);
									for (int kk=0;kk<k;kk++)
										tmpVarList->Constants[sstate[s].summand_rpos[kk]].N1*=tmp1;
									if (order1>=0)
										tmpVarList->Constants[rpos].N1/=pow(10.0,order1);
									else
										tmpVarList->Constants[rpos].N1*=pow(10.0,-order1);
									
								}
							}
*/

							double e=1.0;
							double oN1=N1;
							double oN3=N3;
							ReduceTwoNumbers(&oN1,&oN3);
							e=N1/oN1;
							if ((N1<0) && (N3<0)) e*=-1.0;
							/*for (int kk=2;kk<40;kk++)
							{
								double t1=oN1/(double)kk;
								double t2=oN3/(double)kk;
								if ((fabs(t1-(long long)t1)<1e-100) && (fabs(t2-(long long)t2)<1e-100))
								{
									oN1=t1;
									oN3=t2;
									e*=kk;
									kk--;
								}
							}*/ 
							//if (e>1.0)
							{

								double delta=N1/e;
								N1=e;
								for (int kk=0;kk<k;kk++)
									tmpVarList->Constants[sstate[s].summand_rpos[kk]].N1*=delta;
								tmpVarList->Constants[rpos].N1/=N1*pow(10.0,order1);
							}

							e=1.0;
							double oN2=N2;
							double oN4=N4;
							ReduceTwoNumbers(&oN2,&oN4);
							e=N2/oN2;
							if ((N2<0) && (N4<0)) e*=-1.0;
							/*
							for (int kk=2;kk<40;kk++)
							{
								double t1=oN2/(double)kk;
								double t2=oN4/(double)kk;
								if ((fabs(t1-(long long)t1)<1e-100) && (fabs(t2-(long long)t2)<1e-100))
								{
									oN2=t1;
									oN4=t2;
									e*=kk;
									kk--;
								}
							}
							*/
							//if (e>1.0)
							{
								double delta=N2/e;
								N2=e;
								for (int kk=0;kk<k;kk++)
									tmpVarList->Constants[sstate[s].summand_rpos[kk]].N2*=delta;
								tmpVarList->Constants[rpos].N2/=N2*pow(10.0,order2);
							}
						}
						double ttmp;
						if (order1>=0) ttmp=pow(10.0,order1); else ttmp=1.0/pow(10.0,-order1);
						commVarList->Constants[rpos].N1=N1*ttmp;
						if (order2>=0) ttmp=pow(10.0,order2); else ttmp=1.0/pow(10.0,-order2);
						commVarList->Constants[rpos].N2=N2*ttmp;
						commVarList->Constants[rpos].prec=prec;
					}
				}
			}

			//now compare if leftovers of all groups are equal
			char checked[MAX_SUMMANDS];

			int found_sollution=1;
			for (int s=1;s<groups;s++)
			{
				memset(checked,0,n);

				int founds=0;
				double ratio=0;
				for (int kk=0;kk<n;kk++)
				{
					int fnd=0;
					int rpos0=sstate[0].summand_rpos[kk];
					for (int k=0;k<n;k++)
					{
						if (checked[k]==0)
						{
							int rpos=sstate[s].summand_rpos[k];
							int i=0;
							for (i=0;i<VarList->NumVariables;i++)
							{
								double ord1=tmpVarList->Variables[i].summand[rpos].dorder;
								double ord2=tmpVarList->Variables[i].summand[rpos0].dorder;
								if (fabs(ord1-ord2)>1e-100) break;
							}
							if (i==VarList->NumVariables)
							{
								double N1=tmpVarList->Constants[rpos].N1;
								double N2=tmpVarList->Constants[rpos].N2;
								double N3=tmpVarList->Constants[rpos0].N1;
								double N4=tmpVarList->Constants[rpos0].N2;
								if ((fabs(N2)>1e-100) && (fabs(N4)>1e-100)) 
								if ((fabs(N1)>1e-100) && (fabs(N3)>1e-100))
								{
									N1/=N2;
									N3/=N4;
									if (ratio==0)
										ratio=(double)N1/(double)N3;
									else 
										if (fabs(ratio*N3-N1)>1e-100) continue;

									//we found the identical element
									fnd=1;
									checked[k]=1;
									founds++;
									break;
								}
							}
						}
					}
					if (!fnd) break;
				}
				if (founds<n) {found_sollution=0;break;}
				if ((founds==n) && (fabs(ratio)>1e-100) && (fabs(ratio-1.0)>1e-100))
				{
					int rpos=sstate[s].summand_rpos[0];
					commVarList->Constants[rpos].N1*=ratio;
					for (int kk=0;kk<n;kk++)
					{
						rpos=sstate[s].summand_rpos[kk];
						tmpVarList->Constants[rpos].N1/=ratio;
					}
				}
			}

			if ((found_sollution) && (commVarList->NumVariables==0) && (force_factorization==0) &&
				(fabs(commVarList->Constants[0].N1+1.0)<1e-100) &&
				(fabs(commVarList->Constants[0].N2-1.0)<1e-100))
			{
				found_sollution=0; //we do not allow extraction of minus 1 (this would not a nice factorization, anyway)
			}

			if (found_sollution) 
			{
				if (groups==1)
				{
					for (int i=0;i<VarList->NumVariables;i++)
					{
						for (int k=0;k<summand_no;k++)
							if (fabs(commVarList->Variables[i].summand[k].dorder)>1e-100) {finished=2;break;}
					}
					if (fabs(commVarList->Constants[0].N1-1.0)>1e-100) finished=2;
					if (fabs(commVarList->Constants[0].N2-1.0)>1e-100) finished=2;
				}
				else
					finished=2;
			}
			
			if (!finished)
			{
				//calculate new positions for next generation
				sstate[groups-1].summand_pos[n-1]++;
				for (int s=groups-1;s>=0;s--)
				{
					for (int i=n-1;i>=1;i--)
					{
						if (sstate[s].summand_pos[i]>sstate[s].N-n+i) 
						{
							if (i==1) 
							{
								if (s==0) {finished=1;break;}
								for (int ii=0;ii<n;ii++) sstate[s].summand_pos[ii]=ii;
								sstate[s-1].summand_pos[n-1]++;
							}
							else
							{
								sstate[s].summand_pos[i-1]++;
								for (int ii=i;ii<n;ii++)
									sstate[s].summand_pos[ii]=sstate[s].summand_pos[ii-1]+1;
								//sstate[s].summand_pos[i]=sstate[s].summand_pos[i-1]+1;
							}
						}
						if (finished) break;
					}
					if (finished) break;
				}
			}
		}

		if (finished==2)
		{
			//print out the sollution
			CExpression *factorized=new CExpression(NULL,NULL,100);
			CExpression *arg;
			if (groups>1)
			{
				factorized->InsertEmptyElement(0,5,'(');
				arg=(CExpression*)((factorized->m_pElementList+0)->pElementObject->Expression1);
			}
			else
				arg=factorized;

			commVarList->NumVariables=VarList->NumVariables;
			for (int kk=0;kk<VarList->NumVariables;kk++)
			{
				commVarList->Variables[kk].exponent=VarList->Variables[kk].exponent;
				commVarList->Variables[kk].len=VarList->Variables[kk].len;
				commVarList->Variables[kk].pos=VarList->Variables[kk].pos;
				commVarList->Variables[kk].variable=VarList->Variables[kk].variable;
			}

			for (int s=0;s<groups;s++)
			{
				int rpos=sstate[s].summand_rpos[0];

				
				int ppos=arg->m_NumElements;if (arg->m_pElementList->Type==0) ppos=0;
				arg->SynthetizeExpression(ppos,(void*)commVarList,rpos);
			}


			factorized->InsertEmptyElement(factorized->m_NumElements,5,'(');
			arg=(CExpression*)((factorized->m_pElementList+factorized->m_NumElements-1)->pElementObject->Expression1);
			for (int k=0;k<n;k++)
			{
				int rpos=sstate[0].summand_rpos[k];

				int ppos=arg->m_NumElements;if (arg->m_pElementList->Type==0) ppos=0;
				arg->SynthetizeExpression(ppos,(void*)tmpVarList,rpos);
			}


			int tmpp=this->m_ParenthesesFlags;
			CopyExpression(factorized,0);this->m_ParenthesesFlags=tmpp;
			delete factorized;
		}

		HeapFree(ProcessHeap,0,commVarList);

		if (finished==2) 
		{
			//delete all temporary created objects
			this->FreeVariableList(VarList);
			goto factorizeexpression_finish;
		}
	}
	//delete all temporary created objects
	this->FreeVariableList(VarList);


	if (is_first_pass)
	{
		is_first_pass=0;
		int cnt=0;
		while ((Compute(0,m_NumElements-1,0)) && (cnt<50)) {cnt++;}
		if (cnt) goto factorizeexpression_try_again;
	}



	//try for quadratic formula


	int retval=0;
	CExpression *tmp=new CExpression(NULL,NULL,100);
	for (int kk=0;kk<=m_NumElements-1;kk++)
		tmp->InsertElement(m_pElementList+kk,tmp->m_NumElements);


	
	int order=tmp->Polynomize(NULL);
	if (order==2)
	{
		CExpression *tmp2=new CExpression(NULL,NULL,100);
		int lvl=tmp->FindLowestOperatorLevel();
		if (lvl==PlusLevel)
		{
			char et,p;
			int l=tmp->GetElementLen(0,tmp->m_NumElements-1,lvl,&et,&p);
			if ((tmp->m_pElementList+l-1)->Type==3)
			{
				tPureFactors aPF;
				aPF.N1=aPF.N2=1.0;
				aPF.is_frac1=0;
				aPF.prec1=aPF.prec2=0;
				if (l>=2)
				{
					//checking if 'a' has some pure-number factor
					//if it has, we will temporarely remove, but will have to add it later (check for aPF variable)
		
					tmp->StrikeoutCommonFactors(0,l-2,1,NULL,0,0,1,&aPF);
					tmp->StrikeoutRemove(0,l-2);
					if (fabs(aPF.N1/aPF.N2-1.00)>1e-100)
					{
						CExpression *arg=(CExpression*)((tmp->m_pElementList+l-1)->pElementObject->Expression1);
						CExpression *variable=new CExpression(NULL,NULL,100);
						variable->CopyExpression(arg,0);

						tmp->InsertEmptyElement(0,5,'(');
						for (int jj=1;jj<tmp->m_NumElements;jj++)
							((CExpression*)tmp->m_pElementList->pElementObject->Expression1)->InsertElement(tmp->m_pElementList+jj,jj-1);
						while (tmp->m_NumElements>1)
							tmp->DeleteElement(1);
						tmp->GenerateASCIIFraction(0,aPF.N2,aPF.N1,max(aPF.prec1,aPF.prec2),1);
						
						int cntr=0;
						while ((tmp->Compute(0,tmp->m_NumElements-1,0)) && (cntr<50)) cntr++;
						tmp->Polynomize(variable);
						l=tmp->GetElementLen(0,tmp->m_NumElements-1,lvl,&et,&p);
						delete variable;
						//this->CopyExpression(tmp,0);
						//goto factorizeexpression_finish;
					}
				}
				CExpression *exp=(CExpression*)((tmp->m_pElementList+l-1)->pElementObject->Expression2);
				CExpression *arg=(CExpression*)((tmp->m_pElementList+l-1)->pElementObject->Expression1);
				double N;
				int prec;
				if ((arg) && (exp) && (exp->IsPureNumber(0,exp->m_NumElements,&N,&prec)) &&
					(fabs(N-2.0)<1e-100))
				{
					char et2,p2;
					int l2=tmp->GetElementLen(l,tmp->m_NumElements-1,lvl,&et2,&p2);
					if (l2-p2>=arg->m_NumElements)
					{
						if (arg->CompareExpressions(0,arg->m_NumElements-1,tmp,l2+l-arg->m_NumElements,l2+l-1))
						{
							//this is factor for x^1
							char et3,p3;
							int l3=tmp->GetElementLen(l+l2,tmp->m_NumElements-1,lvl,&et3,&p3);
							if (l3)
							{
								//build tmp2
								tmp2->InsertEmptyElement(0,5,'(');
								CExpression *factor1=(CExpression*)(tmp2->m_pElementList->pElementObject->Expression1);
								for (int kk=0;kk<arg->m_NumElements;kk++)
									factor1->InsertElement(arg->m_pElementList+kk,factor1->m_NumElements);
								factor1->InsertEmptyElement(factor1->m_NumElements,2,'-');
								factor1->InsertEmptyElement(factor1->m_NumElements,4,0);
								CExpression *nom=(CExpression*)((factor1->m_pElementList+factor1->m_NumElements-1)->pElementObject->Expression1);
								CExpression *denom=(CExpression*)((factor1->m_pElementList+factor1->m_NumElements-1)->pElementObject->Expression2);
								nom->InsertEmptyElement(0,2,'-');
								nom->InsertEmptyElement(1,5,'(');
								CExpression *arg2=(CExpression*)((nom->m_pElementList+1)->pElementObject->Expression1);
								for (int kk=l;kk<l+l2-arg->m_NumElements;kk++)
									arg2->InsertElement(tmp->m_pElementList+kk,arg2->m_NumElements);
								if ((arg2->m_pElementList->Type==0) || 
									((arg2->m_NumElements==1) && (arg2->m_pElementList->Type==2)))
									arg2->InsertEmptyElement(arg2->m_NumElements,1,'1');
								nom->InsertEmptyElement(2,2,'+');
								nom->InsertEmptyElement(3,8,1);
								CExpression *arg3=(CExpression*)((nom->m_pElementList+3)->pElementObject->Expression1);
								arg3->InsertElement(nom->m_pElementList+1,0);
								arg3->InsertElement(nom->m_pElementList+1,1);
								arg3->InsertEmptyElement(2,2,'-');
								arg3->InsertEmptyElement(3,1,'4');
								arg3->InsertEmptyElement(4,5,'(');
								CExpression *arg4=(CExpression*)((arg3->m_pElementList+4)->pElementObject->Expression1);
								for (int kk=0;kk<l-1;kk++)
									arg4->InsertElement(tmp->m_pElementList+kk,arg4->m_NumElements);
								if ((arg4->m_pElementList->Type==0) ||
									((arg4->m_NumElements==1) && (arg4->m_pElementList->Type==2)))
									arg4->InsertEmptyElement(arg4->m_NumElements,1,'1');

								arg3->InsertEmptyElement(5,5,'(');
								CExpression *arg5=(CExpression*)((arg3->m_pElementList+5)->pElementObject->Expression1);
								for (int kk=l+l2;kk<l+l2+l3;kk++)
									arg5->InsertElement(tmp->m_pElementList+kk,arg5->m_NumElements);
								if ((arg5->m_pElementList->Type==0) ||
									((arg5->m_NumElements==1) && (arg5->m_pElementList->Type==2)))
									arg5->InsertEmptyElement(arg5->m_NumElements,1,'1');
								denom->InsertEmptyElement(0,5,'(');
								CExpression *arg6=(CExpression*)((denom->m_pElementList->pElementObject->Expression1));
								arg6->CopyExpression(arg4,0);
								denom->InsertEmptyElement(0,1,'2');
								
								int cntr=0;
								while ((arg3->Compute(0,arg3->m_NumElements-1,0)) && (cntr<50)) cntr++;

								int llv=arg3->FindLowestOperatorLevel((char)0xD7);
								if ((llv>=MulLevel))
								{
									tPureFactors PF;
									PF.N1=PF.N2=1.0;
									PF.is_frac1=0;
									PF.prec1=0;
									int rslt=arg3->StrikeoutCommonFactors(0,arg3->m_NumElements-1,1,NULL,0,0,1,&PF);
									arg3->StrikeoutRemove(0,arg3->m_NumElements-1);
									if (/*(!rslt) || */(PF.N1*PF.N2>-(1e-100)))
									{
										tmp2->InsertEmptyElement(1,5,'(');
										CExpression *factor2=(CExpression*)((tmp2->m_pElementList+1)->pElementObject->Expression1);
										factor2->CopyExpression(factor1,0);
										(nom->m_pElementList+2)->pElementObject->Data1[0]='-';

										int cntr=0;
										while ((factor1->Compute(0,factor1->m_NumElements-1,0)) && (cntr<50)) cntr++;
										cntr=0;
										while ((factor2->Compute(0,factor2->m_NumElements-1,0)) && (cntr<50)) cntr++;
										if (!force_factorization)
										{
											//we don't do it if square root or imaginary unit is found
											char tmpstr[3];
											tmpstr[0]=ImaginaryUnit;
											tmpstr[1]=0;
											for (int iii=0;iii<factor1->m_NumElements;iii++)
												if (((factor1->m_pElementList+iii)->Type==8) ||
													(((factor1->m_pElementList+iii)->Type==1) && 
													 (strcmp((factor1->m_pElementList+iii)->pElementObject->Data1,tmpstr)==0) &&
													 (((factor1->m_pElementList+iii)->pElementObject->m_VMods)==0) &&
													 (((factor1->m_pElementList+iii)->pElementObject->Data2[0]&0xE0)!=0x60)))
												{
													tmp2->Delete();
													break;
												}
										}
									}
									else
										tmp2->Delete();
								}
								else
									tmp2->Delete();
							}
						}
						else
						{
							//this is factor for x^0
							tmp2->InsertEmptyElement(0,5,'(');
							CExpression *factor1=(CExpression*)(tmp2->m_pElementList->pElementObject->Expression1);
							for (int kk=0;kk<arg->m_NumElements;kk++)
								factor1->InsertElement(arg->m_pElementList+kk,factor1->m_NumElements);
							factor1->InsertEmptyElement(factor1->m_NumElements,2,'-');
							factor1->InsertEmptyElement(factor1->m_NumElements,8,1);
							CExpression *arg1=(CExpression*)((factor1->m_pElementList+factor1->m_NumElements-1)->pElementObject->Expression1);
							arg1->InsertEmptyElement(0,4,0);
							CExpression *nom=(CExpression*)(arg1->m_pElementList->pElementObject->Expression1);
							CExpression *denom=(CExpression*)(arg1->m_pElementList->pElementObject->Expression2);
							for (int kk=0;kk<l-1;kk++)
								denom->InsertElement(tmp->m_pElementList+kk,denom->m_NumElements);
							if ((denom->m_pElementList->Type==0) ||
								((denom->m_NumElements==1) && (denom->m_pElementList->Type==2)))
								denom->InsertEmptyElement(denom->m_NumElements,1,'1');
							for (int kk=l;kk<l+l2;kk++)
								nom->InsertElement(tmp->m_pElementList+kk,nom->m_NumElements);
							if ((nom->m_pElementList->Type==0) ||
								((nom->m_NumElements==1) && (nom->m_pElementList->Type==2)))
								nom->InsertEmptyElement(nom->m_NumElements,1,'1');							
							arg1->InsertEmptyElement(0,2,'-');

							int cntr=0;
							while ((arg1->Compute(0,arg1->m_NumElements-1,0)) && (cntr<50)) cntr++;

							int llv=arg1->FindLowestOperatorLevel((char)0xD7);
							if (llv>=MulLevel)
							{
								tPureFactors PF;
								PF.N1=PF.N2=1.0;
								PF.is_frac1=0;
								PF.prec1=0;
								int rslt=arg1->StrikeoutCommonFactors(0,arg1->m_NumElements-1,1,NULL,0,0,1,&PF);
								arg1->StrikeoutRemove(0,arg1->m_NumElements-1);
								if (/*(!rslt) ||*/ (PF.N1*PF.N2>-(1e-100)))
								{
									tmp2->InsertEmptyElement(1,5,'(');
									CExpression *factor2=(CExpression*)((tmp2->m_pElementList+1)->pElementObject->Expression1);
									factor2->CopyExpression(factor1,0);
									(factor2->m_pElementList+factor2->m_NumElements-2)->pElementObject->Data1[0]='+';

									int cntr=0;
									while ((factor1->Compute(0,factor1->m_NumElements-1,0)) && (cntr<50)) cntr++;
									cntr=0;
									while ((factor2->Compute(0,factor2->m_NumElements-1,0)) && (cntr<50)) cntr++;
									if (!force_factorization)
									{
										//we don't do it if square root or imaginary unit is found
										char tmpstr[3];
										tmpstr[0]=ImaginaryUnit;
										tmpstr[1]=0;
										for (int iii=0;iii<factor1->m_NumElements;iii++)
											if (((factor1->m_pElementList+iii)->Type==8) ||
												(((factor1->m_pElementList+iii)->Type==1) && 
													(strcmp((factor1->m_pElementList+iii)->pElementObject->Data1,tmpstr)==0) &&
													(((factor1->m_pElementList+iii)->pElementObject->m_VMods)==0) &&
													(((factor1->m_pElementList+iii)->pElementObject->Data2[0]&0xE0)!=0x60)))
											{
												tmp2->Delete();
												break;
											}
									}
								}
								else
									tmp2->Delete();
							}
							else
								tmp2->Delete();
						}
					}
				}
				if ((fabs(aPF.N1/aPF.N2-1.00)>1e-100) && (tmp2->m_pElementList->Type))
				{
					tmp2->InsertEmptyElement(0,5,'(');
					for (int jj=1;jj<tmp2->m_NumElements;jj++)
						((CExpression*)tmp2->m_pElementList->pElementObject->Expression1)->InsertElement(tmp2->m_pElementList+jj,jj-1);
					while (tmp2->m_NumElements>1)
						tmp2->DeleteElement(1);
					tmp2->GenerateASCIIFraction(0,aPF.N1,aPF.N2,max(aPF.prec1,aPF.prec2),1);
					int cntr=0;
					while ((tmp2->Compute(0,tmp2->m_NumElements-1,1)) && (cntr<50)) cntr++;
				}
				/*if ((a_factor_negative) && (tmp2->m_pElementList->Type))
				{
					tmp2->InsertEmptyElement(0,2,'-');
				}*/
			}
		}
		if (tmp2->m_pElementList->Type!=0)
		{
			int t=m_ParenthesesFlags;
			CopyExpression(tmp2,0);
			m_ParenthesesFlags=t;
			retval=1;
		}
		delete tmp2;
	}
	delete tmp;

	if (retval) 
		goto factorizeexpression_finish;
	else
		goto factorizeexpression_exit;


factorizeexpression_finish:
	delete original;
	if (FindLowestOperatorLevel((char)0xD7)==MulLevel)
		FactorizeExpression();
	{
		int cnt=0;
		while ((Compute(0,m_NumElements-1,1)) && (cnt<50)) cnt++;
	}
	this->m_IsComputed|=0x00800000;
	xreturn (1);

factorizeexpression_exit:
	this->CopyExpression(original,0);
	this->m_IsComputed|=0x00800000;
	delete original;
	xreturn (0);
}

int CExpression::ComputeRoot(int Position, char element_type, int ComputationType)
{
	int retval=0;

	tElementStruct *ts=m_pElementList+Position;
	if (ts->Type!=8) return 0;

	CExpression *base=(CExpression*)(ts->pElementObject->Expression2);
	CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);
	if (arg==NULL) return 0;
	if (ComputationType==2) return 0; //fraction summation, root multiplication
	if (ComputationType==3) return 0; //simple calculations only

	//factorize the root argument and prepare it for calculation
	int cntr=0;
	if (ComputationType!=10)
	{
		cntr=0;
		while ((arg->Compute(0,arg->m_NumElements-1,1)) && (cntr<50)) cntr++;
		if (cntr) retval=1;
		if (arg->FactorizeExpression()) retval=1;
	}
	else
	{
		cntr=0;
		while ((arg->Compute(0,arg->m_NumElements-1,ComputationType)) && (cntr<50)) cntr++;
		if (cntr) retval=1;
	}


	//also prepare the base of root (if exists)
	if ((base) && ((base->m_NumElements>1) || (base->m_pElementList->Type>1)))
	{
		cntr=0;
		while ((base->Compute(0,base->m_NumElements-1,0)) && (cntr<50)) cntr++;
	}
	

	//if the argument is in factorized form, then we can take roots (factor by factor)
	int Level1=arg->FindLowestOperatorLevel((char)0xD7);
	if (Level1==MulLevel)
	{
		int pos=0;
		while (1)
		{
			char et1;
			char p1;
			int l1;
			l1=arg->GetElementLen(pos,arg->m_NumElements-1,Level1,&et1,&p1);
			if (l1==0) break;

			//jump over + or - sign if it exists
			if  ((pos==0) && ((arg->m_pElementList+pos+p1)->Type==2) && 
				 (GetOperatorLevel((arg->m_pElementList+pos+p1)->pElementObject->Data1[0])==PlusLevel))
				{pos++;l1--;} 

			if (l1-p1==1)
			{
				if ((arg->m_pElementList+pos+p1)->Type==4)
				{
					//calculates root of fraction (by calculating root of nominator and denominator)
					CExpression *nom=(CExpression*)((arg->m_pElementList+pos+p1)->pElementObject->Expression1);
					CExpression *denom=(CExpression*)((arg->m_pElementList+pos+p1)->pElementObject->Expression2);

					CExpression *tmp=new CExpression(NULL,NULL,100);
					CExpression *tmp2=new CExpression(NULL,NULL,100);

					tmp->InsertEmptyElement(0,4,0);
					CExpression *n=(CExpression*)(tmp->m_pElementList->pElementObject->Expression1);
					CExpression *d=(CExpression*)(tmp->m_pElementList->pElementObject->Expression2);
					if (et1=='/')
					{
						CExpression *ttt;
						ttt=n;n=d;d=ttt;
					}
					if (base==NULL)
					{
						n->InsertEmptyElement(0,8,1);
						d->InsertEmptyElement(0,8,1);
					}
					else
					{
						n->InsertEmptyElement(0,8,0);
						((CExpression*)(n->m_pElementList->pElementObject->Expression2))->CopyExpression(base,0);
						d->InsertEmptyElement(0,8,0);
						((CExpression*)(n->m_pElementList->pElementObject->Expression2))->CopyExpression(base,0);
					}
					((CExpression*)(n->m_pElementList->pElementObject->Expression1))->CopyExpression(nom,0);
					((CExpression*)(d->m_pElementList->pElementObject->Expression1))->CopyExpression(denom,0);
					
					//make the calculation
					int cnt=0;
					while ((n->Compute(0,n->m_NumElements-1,(ComputationType==10)?10:1)) && (cnt<50)) cnt++;
					cnt=0;
					while ((d->Compute(0,d->m_NumElements-1,(ComputationType==10)?10:1)) && (cnt<50)) cnt++;

					//evaluate the result - separate factors that are now outside of root
					tmp2->InsertEmptyElement(0,4,0);
					nom=(CExpression*)((tmp2->m_pElementList)->pElementObject->Expression1);
					denom=(CExpression*)((tmp2->m_pElementList)->pElementObject->Expression2);

					int found_anything=0;
					for (int iii=0;iii<2;iii++)
					{
						int poss=0;
						while (1)
						{
							char et,p;
							int l=n->GetElementLen(poss,n->m_NumElements-1,MulLevel,&et,&p);
							if (l==0) break;

							if ((l-p==1) && ((n->m_pElementList+poss+p)->Type==8))
							{
								CExpression *a=(CExpression*)((n->m_pElementList+poss+p)->pElementObject->Expression1);
								nom->InsertSequence(et,nom->m_NumElements,a,0,a->m_NumElements-1);
								n->RemoveSequence(MulLevel,poss+p,poss+l-1);
								l=0;
							}
							else if (n->m_NumElements)
							{
								if (n->m_pElementList->Type!=0)
								{
									if ((n->m_pElementList->Type!=1) ||
										(*(unsigned short*)(n->m_pElementList->pElementObject->Data1)!=0x0031)) //this is "1" string
										//(strcmp(n->m_pElementList->pElementObject->Data1,"1")!=0))
										found_anything=1;
								}
							}
							poss+=l;
							if (poss>n->m_NumElements-1) break;
						}
						CExpression *tt;
						tt=n;n=d;d=tt;
						tt=nom;nom=denom;denom=tt;
					}
					if (found_anything)
					{
						if (n->m_pElementList->Type==0) n->InsertEmptyElement(0,1,'1');
						if (d->m_pElementList->Type==0) d->InsertEmptyElement(0,1,'1');
						if (nom->m_pElementList->Type==0) nom->InsertEmptyElement(0,1,'1');
						if (denom->m_pElementList->Type==0) denom->InsertEmptyElement(0,1,'1');
						arg->DeleteElement(pos+p1);
						arg->InsertElement(tmp2->m_pElementList,pos+p1);
						if (GetOperatorLevel(element_type)!=MulLevel)
							Position=InsertSequence((char)0xD7,Position,tmp,0,tmp->m_NumElements-1);
						else
							Position=InsertSequence(element_type,Position,tmp,0,tmp->m_NumElements-1);
						retval=1;
					}
					delete tmp;
					delete tmp2;

				}
				else if ((arg->m_pElementList+pos+p1)->Type==3)
				{
					int make_reduction=0;
					CExpression *e=(CExpression*)((arg->m_pElementList+pos+p1)->pElementObject->Expression2);
					CExpression *a=(CExpression*)((arg->m_pElementList+pos+p1)->pElementObject->Expression1);
					int Level2=e->FindLowestOperatorLevel((char)0xD7);
					if (Level2==MulLevel)
					{			
						CExpression *tmp=new CExpression(NULL,NULL,100);
						if (base)
						{
							tmp->CopyExpression(base,0);
						}
						else
						{
							tmp->InsertEmptyElement(0,1,'2');
						}

						//test if the root can be taken (examine if the exponent of this
						//root-argument factor is divisible by root base )

						tPureFactors PF;
						PF.N1=PF.N2=PF.N3=PF.N4=1.0;
						PF.is_frac1=PF.is_frac2=0;
						PF.prec1=PF.prec2=0;
						int rval=tmp->StrikeoutCommonFactors(0,tmp->m_NumElements-1,1,e,0,e->m_NumElements-1,1,&PF);
						double xx=PF.N3*PF.N2/PF.N1/PF.N4;
						if ((rval) && (fabs(xx-(long long)xx)<1e-100))
						{
							//yes! We managed to take the root, print out the result
							PF.N3=PF.N3*PF.N2;
							PF.N3=PF.N3/PF.N1;
							ReduceTwoNumbers(&PF.N3,&PF.N4);
							e->StrikeoutRemove(0,e->m_NumElements-1,2);
							int pp=0;
							if ((e->m_pElementList->Type==2) &&
								(GetOperatorLevel(e->m_pElementList->pElementObject->Data1[0])==PlusLevel))
								pp=1;
							e->GenerateASCIIFraction(pp,PF.N3,PF.N4,PF.prec2,PF.is_frac2);
							if (GetOperatorLevel(element_type)!=MulLevel)
								Position=InsertSequence(et1,Position,arg,pos+p1,pos+l1-1);
							else
								Position=InsertSequence((et1==element_type)?(char)0xD7:'/',Position,arg,pos+p1,pos+l1-1);
							if (arg->RemoveSequence(Level1,pos+p1,pos+l1-1)) l1=0;							
							retval=1;
						}
						else 
						{
							//we didn't manage to calculate the root - however check two more special cases
							//this is only possible if the root base is pure number (integer that is greater than 1)
							int ok=1;
							for (int kk=0;kk<tmp->m_NumElements;kk++)
								if (((tmp->m_pElementList->IsSelected)&0x40)==0) {ok=0;break;}

							ReduceTwoNumbers(&PF.N1,&PF.N2);
							
							if ((ok) && (PF.N1>=1.0) && (fabs(PF.N1-(long long)PF.N1)<1e-100) && (fabs(PF.N2-1.0)<1e-100))
							{
								//first if exponent has pure number factor that is non-integer
								//then we can take root by dividing this number with root base
								//example: sqrt(x^2.3)=x^1.15    example2: sqrt(x^(3/7))=x^(3/14)
								{
									int pp=0;
									if ((fabs(PF.N3-(long long)PF.N3)>1e-100) || 
										(fabs(PF.N4-1.0)>1e-100))
									{
										e->StrikeoutRemove(0,e->m_NumElements,2);

										PF.N4*=PF.N1;
										if ((e->m_pElementList->Type==2) &&
											(GetOperatorLevel(e->m_pElementList->pElementObject->Data1[0])==PlusLevel))
											pp=1;
										e->GenerateASCIIFraction(pp,PF.N3,PF.N4,PF.prec2,PF.is_frac2);

										if (GetOperatorLevel(element_type)!=MulLevel)
											Position=InsertSequence(et1,Position,arg,pos+p1,pos+l1-1);
										else
											Position=InsertSequence((et1==element_type)?(char)0xD7:'/',Position,arg,pos+p1,pos+l1-1);
										if (arg->RemoveSequence(Level1,pos+p1,pos+l1-1)) l1=0;
										retval=1;
									}
									else if (fabs(PF.N3-(long long)PF.N3)<1e-100)
									{
										//second if the exponent has pure number factor that is integer
										//maybe we can take partial root (  example sqrt(x^3)=x*sqrt(x)  )
										int minus=1;
										long long n=(long long)(PF.N3+((PF.N3>=0)?0.01:-0.01));
										long long p=(long long)(PF.N1+0.01);
										if (n<0) {n=-n;minus=-1;}
										if (n>p)
										{
											e->StrikeoutRemove(0,e->m_NumElements-1,2);
											if ((e->m_pElementList->Type==2) &&
												(GetOperatorLevel(e->m_pElementList->pElementObject->Data1[0])==PlusLevel))
												pp=1;
											e->GenerateASCIINumber((double)(n/p)*minus,(n/p)*minus,1,0,pp);
											if (GetOperatorLevel(element_type)!=MulLevel)
												Position=InsertSequence(et1,Position,arg,pos+p1,pos+l1-1);
											else
												Position=InsertSequence((et1==element_type)?(char)0xD7:'/',Position,arg,pos+p1,pos+l1-1);
											e->Delete();
											e->GenerateASCIINumber((double)(n%p)*minus,(n%p)*minus,1,0,pp);
											l1--;
											retval=1;		
										}
										else
											e->StrikeoutRemove(0,e->m_NumElements-1);
									}
									else
									{
										e->StrikeoutRemove(0,e->m_NumElements-1);
									}
								}
							}
							else
							{
								e->StrikeoutRemove(0,e->m_NumElements-1);
							}
						}
						delete tmp;
					}
				}
			}
			pos+=l1;
			if (pos>arg->m_NumElements-1) break;
			if (arg->m_pElementList->Type==0) break;
		}

		if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==0))
			RemoveSequence(MulLevel,Position,Position);
		if (retval) return retval;
	}



	double N1;
	int prec1;
	if (base==NULL)
	{
		N1=2.0;
		prec1=0;
	}
	if ((base==NULL) || (base->IsPureNumber(0,base->m_NumElements,&N1,&prec1)))
		if ((fabs(N1-(long long)N1)<1e-100) && (N1>0.999))
		{
			N1=(double)((long long)(N1+((N1>=0)?0.01:-0.01)));



			{
				//if the argument of root equlas to 'one' then delete it
				//if it equals to -1, then result is the imaginary unit (when used)
				double N;
				int prec;
				if (arg->IsPureNumber(0,arg->m_NumElements,&N,&prec))
				{
					if (fabs(N-1.0)<1e-100)
					{
						InsertEmptyElement(Position,1,'1');
						DeleteElement(Position+1);
						return 1;
					}
					if ((fabs(N+1.0)<1e-100) && (ImaginaryUnit) && (fabs(N1-2.0)<1e-100))
					{
						InsertEmptyElement(Position,1,ImaginaryUnit);
						DeleteElement(Position+1);
						return 1;
					}
				}

				//if square root of imaginary unit
				if (ImaginaryUnit)
				if (fabs(N1-2.0)<1e-100)
				{
					int p=0;
					int ch='+';
					if ((arg->m_pElementList->Type==2) && (arg->m_pElementList->pElementObject->Data1[0]=='-'))
						{p=1;ch='-';}
					if ((arg->m_pElementList->Type==2) && (arg->m_pElementList->pElementObject->Data1[0]=='+'))
						p=1;
					if ((arg->m_NumElements==1+p) && ((arg->m_pElementList+p)->Type==1) &&
						((arg->m_pElementList+p)->pElementObject->Data1[0]==ImaginaryUnit) &&
						((arg->m_pElementList+p)->pElementObject->Data1[1]==0) &&
						(((arg->m_pElementList+p)->pElementObject->m_VMods)==0) &&
						(((arg->m_pElementList+p)->pElementObject->Data2[0]&0xE0)!=0x60))
					{
						InsertEmptyElement(Position,4,0);
						CExpression *n=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
						CExpression *d=(CExpression*)((m_pElementList+Position)->pElementObject->Expression2);
						d->InsertEmptyElement(0,8,1);
						CExpression *a=(CExpression*)(d->m_pElementList->pElementObject->Expression1);
						a->InsertEmptyElement(0,1,'2');
						n->InsertEmptyElement(0,1,ImaginaryUnit);
						n->InsertEmptyElement(1,2,ch);
						n->InsertEmptyElement(2,1,'1');
						DeleteElement(Position+1);
						return 1;
					}
				}
				
			}

			tPureFactors PF;
			PF.N1=PF.N2=1.0;
			PF.prec1=0;
			PF.is_frac1=0;
			int rv=arg->StrikeoutCommonFactors(0,arg->m_NumElements-1,1,NULL,0,0,1,&PF);
			
			double N2=PF.N1,N3=PF.N2;
			int prec2=PF.prec1;
			char is_frac=PF.is_frac1;

			int retval=0;
			{
				if ((fabs(fabs(N2)-1.0)>1e-100) || (fabs(N3-1.0)>1e-100) || (rv==1))
				{
					if (N3<0) {N2=-N2;N3=-N3;}
					if ((ComputationType==10) && (fabs(N3)>1e-100)) {N2=N2/N3;N3=1.0;}
					double nom=pow(fabs(N2),1.0/N1);
					double denom=pow(N3,1.0/N1);

					if ((prec2>0) && (denom>0))
					{
						//real numers: check if root can be taken; if not, calculate nom/denom;
						double x2=nom*pow(10.0,prec2);
						double x3=denom*pow(10.0,prec2);
						if ((fabs(x3-(long long)x3)>1e-100) || (fabs(x2-(long long)x2)>1e-100))
						{
							nom=nom/denom;
							denom=1.0;
						}
					}

                    long long nom_leftover=1;
					long long denom_leftover=1;

					if (ComputationType!=10)
					{
						long long maxlong=0x7FFFFFFFFFFFFFFF;
						if (fabs(denom-(long long)denom)>1e-100)
						if ((prec2==0) && (fabs(N3)<maxlong))
						{
							//can we partialy take root from 'denom'
							long long i_denom=1;

							long long n=(long long)(fabs(N3)+0.01);
							if (n>0)
							for (int iii=2;iii<11;iii++)
							{
								long long c=(long long)pow((double)iii,(int)(N1+((N1>=0)?0.01:-0.01)));
								if (n%c==0)
								{
									i_denom*=iii;
									n/=c;
									iii--;
								}
							}
							if (i_denom!=1) {denom_leftover=n;denom=(double)i_denom;}
						}

						if (fabs(nom-(long long)nom)>1e-100)
						if ((prec2==0) && (fabs(N2)<maxlong))
						{
							//can we partialy take root from 'nom'
							long long i_nom=1;

							long long n=(long long)(fabs(N2)+0.01);
							if (n>0)
							for (int iii=2;iii<40;iii++)
							{
								long long c=(long long)pow((double)iii,(int)(N1+((N1>=0)?0.01:-0.01)));
								if (c==0) break;
								if (n%c==0)
								{
									i_nom*=iii;
									n/=c;
									iii--;
								}
							}
							if (i_nom!=1.0) {nom_leftover=n;nom=(double)i_nom;}
						}
					}

					
					if ((nom_leftover!=1) || (denom_leftover!=1))
					{
						if ((nom_leftover==1) && (fabs(N2-1.0)>1e-100))
							{nom_leftover=(long long)(fabs(N2)+0.01);nom=1.0;}
						if ((denom_leftover==1) && (fabs(N3-1.0)>1e-100)) 
							{denom_leftover=(long long)(N3+0.01);denom=1.0;}

						int pp=0;
						if ((arg->m_pElementList->Type==2) && 
							(GetOperatorLevel(arg->m_pElementList->pElementObject->Data1[0])==PlusLevel))
							pp=1;

						if (denom_leftover!=1)
						{
							arg->InsertEmptyElement(pp,4,0);
							CExpression *t=(CExpression*)((arg->m_pElementList+pp)->pElementObject->Expression1);
							CExpression *v=(CExpression*)((arg->m_pElementList+pp)->pElementObject->Expression2);
							t->GenerateASCIINumber((double)nom_leftover,nom_leftover,1,0,0);
							v->GenerateASCIINumber((double)denom_leftover,denom_leftover,1,0,0);
						}
						else
							arg->GenerateASCIINumber((double)nom_leftover,nom_leftover,1,0,pp);
					}



					
					if ((((fabs(nom*1000-(long long)(nom*1000))<1e-100) && 
						(fabs(denom*1000-(long long)(denom*1000))<1e-100)) || (ComputationType==10)) &&
						((fabs(denom)>1e-100) && (fabs(nom/denom-1.0)>1e-100)))
					{
						arg->StrikeoutRemove(0,arg->m_NumElements-1,2);
						retval=1;

						if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==0))
						{
							Position-=RemoveSequence(MulLevel,Position,Position);
						}
						else
						{
							if (GetOperatorLevel(element_type)==MulLevel)
							if ((Position) &&
								((m_pElementList+Position-1)->Type==2) &&
								((m_pElementList+Position-1)->pElementObject->Data1[0]==element_type))
								Position--;
						}

						if ((fabs(denom-1.0)<1e-100) || (is_frac==0))
						{
							if (is_frac==0) nom=nom/denom;
							if (N2<0) 
							{
								if ((((int)N1)%2)==1)
								{
									InsertEmptyElement(Position,5,0);
									CExpression *t=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
									t->InsertEmptyElement(0,2,'-');
									t->InsertEmptyElement(1,1,'1');
								}
								else
								{
									if (ImaginaryUnit)
										InsertEmptyElement(Position,1,ImaginaryUnit);
									else
									{
										InsertEmptyElement(Position,8,1);
										CExpression *t=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
										t->InsertEmptyElement(0,2,'-');
										t->InsertEmptyElement(1,1,'1');
									}
								}
								if (element_type=='/') InsertEmptyElement(Position,2,'/');
							}
							GenerateASCIINumber(nom,(long long)nom,(fabs(nom-(long long)nom)<1e-100)?1:0,prec2+2,Position);
							if (element_type=='/') InsertEmptyElement(Position,2,'/');
						}
						else
						{
							if (N2<0) 
							{
								if ((((int)N1)%2)==1)
								{
									InsertEmptyElement(Position,5,0);
									CExpression *t=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
									t->InsertEmptyElement(0,2,'-');
									t->InsertEmptyElement(1,1,'1');
								}
								else
								{
									if (ImaginaryUnit) 
										InsertEmptyElement(Position,1,ImaginaryUnit);
									else
									{
										InsertEmptyElement(Position,8,1);
										CExpression *t=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
										t->InsertEmptyElement(0,2,'-');	
										t->InsertEmptyElement(1,1,'1');
									}
								}
								if (element_type=='/') InsertEmptyElement(Position,2,'/');
							}
							InsertEmptyElement(Position,4,0);
							CExpression *n=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
							CExpression *d=(CExpression*)((m_pElementList+Position)->pElementObject->Expression2);
							n->GenerateASCIINumber(nom,(long long)nom,(fabs(nom-(long long)nom)<1e-100)?1:0,prec2+2,0);
							d->GenerateASCIINumber(denom,(long long)denom,(fabs(denom-(long long)denom)<1e-100)?1:0,prec2+2,0);
							if (element_type=='/') InsertEmptyElement(Position,2,'/');
						}
					}
					else
						arg->StrikeoutRemove(0,arg->m_NumElements-1);
				}
			}

			//delete res;
			if (retval) return retval;

		}

	if (ComputationType==1)
	{
		//root of fraction
		if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==4))
		{
			InsertEmptyElement(Position+1,4,0);
			CExpression *n=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
			CExpression *d=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression2);
			CExpression *cn=(CExpression*)((arg->m_pElementList)->pElementObject->Expression1);
			CExpression *cd=(CExpression*)((arg->m_pElementList)->pElementObject->Expression2);
			if (base==NULL)
			{
				n->InsertEmptyElement(0,8,1);
				n=(CExpression*)(n->m_pElementList->pElementObject->Expression1);
				d->InsertEmptyElement(0,8,1);
				d=(CExpression*)(d->m_pElementList->pElementObject->Expression1);
			}
			else
			{
				n->InsertEmptyElement(0,8,0);
				CExpression *t=(CExpression*)(n->m_pElementList->pElementObject->Expression2);
				t->CopyExpression(base,0);
				n=(CExpression*)(n->m_pElementList->pElementObject->Expression1);
				d->InsertEmptyElement(0,8,0);
				t=(CExpression*)(d->m_pElementList->pElementObject->Expression2);
				t->CopyExpression(base,0);
				d=(CExpression*)(d->m_pElementList->pElementObject->Expression1);
			}
			n->CopyExpression(cn,0);
			d->CopyExpression(cd,0);
			DeleteElement(Position);
			return 1;
		}


		int Level=arg->FindLowestOperatorLevel();
		if (Level==MulLevel)
		{
			int tt=0;
			int pos=0;
			while (1)
			{
				char et,p;
				int l=arg->GetElementLen(pos,arg->m_NumElements-1,Level,&et,&p);
				if (l==0) break;

				if (((element_type=='/') && (et!='/')) ||
					((element_type!='/') && (et=='/')))
					{InsertEmptyElement(Position+1+tt,2,'/');tt++;}
				InsertEmptyElement(Position+1+tt,8,(base)?0:1);
				CExpression *a=(CExpression*)((m_pElementList+Position+1+tt)->pElementObject->Expression1);
				if (base)
				{
					CExpression *b=(CExpression*)((m_pElementList+Position+1+tt)->pElementObject->Expression2);
					b->CopyExpression(base,0);
				}

				a->InsertSequence((char)0xD7,0,arg,pos+p,pos+l-1);

				tt++;

				pos+=l;
				if (pos>arg->m_NumElements-1) break;
			}
			RemoveSequence(MulLevel,Position,Position);
			return 1;
		}
	}
				
	return 0;
}

int CExpression::ComputeFraction(int Position, char element_type, int ComputationType)
{
	int retval=0;
	PROFILE_TIME(&PROFILER.ComputeFraction);
	tElementStruct *ts=m_pElementList+Position;

	//reduce fraction
	CExpression *nom=(CExpression*)(ts->pElementObject->Expression1);
	CExpression *denom=(CExpression*)(ts->pElementObject->Expression2);

	int Level1=nom->FindLowestOperatorLevel((char)0xD7);
	int Level2=denom->FindLowestOperatorLevel((char)0xD7);
	
	if (ComputationType!=10) //if not pure number only calculation (for function plotting)
	{
		//check if this is derivation: d(f(x))/d(x) 
		if ((nom->m_NumElements==1) && (denom->m_NumElements==1) &&
			(nom->m_pElementList->Type==6) &&
			(denom->m_pElementList->Type==6) &&
			(*(unsigned short*)(nom->m_pElementList->pElementObject->Data1)==0x0064) && //this is "d" string
			((nom->m_pElementList->pElementObject->Data2[0]&0xE0)!=0x60) &&
			(*(unsigned short*)(denom->m_pElementList->pElementObject->Data1)==0x0064) && //this is "d" string
			((denom->m_pElementList->pElementObject->Data2[0]&0xE0)!=0x60))
		{
			CExpression *arg=(CExpression*)(nom->m_pElementList->pElementObject->Expression1);
			CExpression *var=(CExpression*)(denom->m_pElementList->pElementObject->Expression1);
			if ((arg) && (var))
			if (arg->ContainsVariable(0,arg->m_NumElements-1,var,0,var->m_NumElements))
			{
				if (arg->Derivate(var))
				{
					InsertEmptyElement(Position,5,'(');
					CExpression *a=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
					a->CopyExpression(arg,0); a->m_ParenthesesFlags=0x02;
					DeleteElement(Position+1);
					xreturn (1);
				}
			}
		}


		//quick check if there are common factors betwen nom and denom
		//the simple method: compare every factor with every factor
		if ((Level1==MulLevel) && (Level2==MulLevel))
		{
			int pos=0;
			while (1)
			{
				char et,p;
				int l=nom->GetElementLen(pos,nom->m_NumElements-1,Level1,&et,&p);
				if (l==0) break;

				tElementStruct *ts1=nom->m_pElementList+pos+p;
				int pos2=0;
				while (1)
				{
					char et2,p2;
					int l2=denom->GetElementLen(pos2,denom->m_NumElements-1,Level2,&et2,&p2);
					if (l2==0) break;

					if (et==et2) 
					if (nom->CompareExpressions(pos+p,pos+l-1,denom,pos2+p2,pos2+l2-1))
					{
						tElementStruct *ts2=denom->m_pElementList+pos2+p2;
						if ((l-p==1) && (l2-p2==1) && 
							(ts1->Type==1) && (*(unsigned short*)(ts1->pElementObject->Data1)==0x0031) && //this is "1" string (strcmp((nom->m_pElementList+pos+p)->pElementObject->Data1,"1")==0) &&
							(ts2->Type==1) && (*(unsigned short*)(ts2->pElementObject->Data1)==0x0031)) //this is "1" string (strcmp((denom->m_pElementList+pos2+p2)->pElementObject->Data1,"1")==0))
						{
							//do nothing - we dont reduce two pure ones:   1/1
						}
						else
						{
							nom->RemoveSequence(MulLevel,pos,pos+l-1);
							denom->RemoveSequence(MulLevel,pos2,pos2+l2-1);
							pos=0;l=0;retval=-1;
							break;
						}
					}
					pos2+=l2;
					if (pos2>denom->m_NumElements-1) break;
				}
				pos+=l;
				if (pos>nom->m_NumElements-1) break;
			}
		}
	}



	if (ComputationType!=2)  //not fraction summation (for speed)
	{
		if ((ComputationType!=10) && (denom->FactorizeExpression())) //ComputationType==10 -> Pure Numbers calculation
			retval=-1;
		else if ((Level2==PlusLevel) || (ComputationType==1) || (ComputationType==10)) //without this filter it works extremely slow
		{
			int cntr=0;
			while ((denom->Compute(0,denom->m_NumElements-1,ComputationType)) && (cntr<50)) cntr++;
			if (cntr) 
			{	
				retval=-1;
				if (ComputationType!=10) denom->FactorizeExpression();
			}
		} 
		else
		{
			int cntr=0;
			while ((denom->Compute(0,denom->m_NumElements-1,3)) && (cntr<50)) cntr++;
			if (cntr) retval=-1;
		}

		if ((ComputationType!=10) && (nom->FactorizeExpression()))
			retval=-1;
		else if ((Level1==PlusLevel) || (ComputationType==1) || (ComputationType==10))
		{
			int cntr=0;
			while ((nom->Compute(0,nom->m_NumElements-1,ComputationType)) && (cntr<50)) cntr++;
			if (cntr) 
			{
				retval=-1;
				if (ComputationType!=10) nom->FactorizeExpression();
			}
		}
		else
		{
			int cntr=0;
			while ((nom->Compute(0,nom->m_NumElements-1,3)) && (cntr<50)) cntr++;
			if (cntr) retval=-1;
		}
	}
	else
	{
		if ((ImaginaryUnit) && (Level2==PlusLevel) && (this->m_pPaternalExpression==NULL))
		{
			//if there is a Imaginary Unit in the denominator - try to move it to numerator
			char tmpstr[3];
			tmpstr[0]=ImaginaryUnit;
			tmpstr[1]=0;
			if (denom->ContainsVariable(0,denom->m_NumElements-1,NULL,0,0,tmpstr,0))
			{
				int order=denom->Polynomize(NULL,tmpstr,0);
				if (order==1)
				{
					char et,p;
					int l=denom->GetElementLen(0,denom->m_NumElements-1,PlusLevel,&et,&p);
					if ((l<denom->m_NumElements) && ((et=='+') || (et=='-')))
					{
						char et2,p2;
						int l2=denom->GetElementLen(l,denom->m_NumElements-1,PlusLevel,&et2,&p2);
						if ((l2+l==denom->m_NumElements) && ((et2=='+') || (et2=='-')))
						{
							denom->InsertEmptyElement(0,5,'(');
							CExpression *tmp=(CExpression*)(denom->m_pElementList->pElementObject->Expression1);

							if (et2!='+')
								tmp->InsertEmptyElement(0,2,et2);
							for (int k=l+1+p2;k<=l+l2;k++)
								tmp->InsertElement(denom->m_pElementList+k,tmp->m_NumElements);
							int sign_pos=tmp->m_NumElements;
							tmp->InsertEmptyElement(tmp->m_NumElements,2,et);
							for (int k=1+p;k<l+1;k++)
								tmp->InsertElement(denom->m_pElementList+k,tmp->m_NumElements);
							for (int k=1;k<=l+l2;k++)
								denom->DeleteElement(1);

							nom->InsertEmptyElement(0,5,'(');
							tmp=(CExpression*)(nom->m_pElementList->pElementObject->Expression1);
							int ccc=nom->m_NumElements;
							for (int k=1;k<ccc;k++)
							{
								tmp->InsertElement(nom->m_pElementList+1,tmp->m_NumElements);
								nom->DeleteElement(1);
							}

							nom->InsertElement(denom->m_pElementList,1);
							tmp=(CExpression*)((nom->m_pElementList+1)->pElementObject->Expression1);
							if (((tmp->m_pElementList+sign_pos)->Type==2) && ((tmp->m_pElementList+sign_pos)->pElementObject->Data1[0]==et))
							{
								if (et=='+') (tmp->m_pElementList+sign_pos)->pElementObject->Data1[0]='-';
								if (et=='-') (tmp->m_pElementList+sign_pos)->pElementObject->Data1[0]='+';
							}

							denom->InsertElement(nom->m_pElementList+1,1);

							int cntr=0;
							while ((nom->Compute(0,nom->m_NumElements-1,0)) && (cntr<50)) cntr++;
							cntr=0;
							while ((denom->Compute(0,denom->m_NumElements-1,0)) && (cntr<50)) cntr++;
							
							retval=-1;
						}					
					}
				}
			}
		}
		
		int cnt=0;
		while ((denom->Compute(0,denom->m_NumElements-1,2)) && (cnt<50)) cnt++;
		if (cnt) retval=-1;
		cnt=0;
		while ((nom->Compute(0,nom->m_NumElements-1,2)) && (cnt<50)) cnt++;
		if (cnt) retval=-1;
	}



	{
		tPureFactors PureFactors;
		PureFactors.N1=PureFactors.N2=PureFactors.N3=PureFactors.N4=1.0;
		PureFactors.prec1=PureFactors.prec2=0;
		PureFactors.is_frac1=PureFactors.is_frac2=0;
		int force_calc=0;
		if ((nom->StrikeoutCommonFactors(0,nom->m_NumElements-1,1,denom,0,denom->m_NumElements-1,1,&PureFactors,1)) &&
			(ComputationType==10))
		{
			PureFactors.N1*=PureFactors.N4/PureFactors.N3/PureFactors.N2;;
			PureFactors.N2=PureFactors.N3=PureFactors.N4=1.0;
			force_calc=1;
		}
		int sign_change=0;
		if (PureFactors.N2<0) {PureFactors.N2=-PureFactors.N2;PureFactors.N1=-PureFactors.N1;sign_change=1;}
		if (PureFactors.N3<0) {PureFactors.N3=-PureFactors.N3;PureFactors.N1=-PureFactors.N1;sign_change=1;}
		if (PureFactors.N4<0) {PureFactors.N4=-PureFactors.N4;PureFactors.N1=-PureFactors.N1;sign_change=1;}
		if ((sign_change) || 
			((PureFactors.N2==PureFactors.N4) && (ReduceTwoNumbers(&PureFactors.N1,&PureFactors.N3))) ||
			(force_calc))
		{
			//remove all common factors and pure numbers
			nom->StrikeoutRemove(0,nom->m_NumElements-1,1);
			denom->StrikeoutRemove(0,denom->m_NumElements-1,1);

			//if (nom->m_pElementList->Type==0) nom->InsertEmptyElement(0,1,'1');
			//if (denom->m_pElementList->Type==0) denom->InsertEmptyElement(0,1,'1');

			if ((nom->m_NumElements==1) && (nom->m_pElementList->Type==1) && (strcmp(nom->m_pElementList->pElementObject->Data1,"1")==0))
				nom->DeleteElement(0);
			if ((denom->m_NumElements==1) && (denom->m_pElementList->Type==1) && (strcmp(denom->m_pElementList->pElementObject->Data1,"1")==0))
				denom->DeleteElement(0);

			int l1=nom->FindLowestOperatorLevel((char)0xD7);
			int l2=denom->FindLowestOperatorLevel((char)0xD7);

			//re-insert pure numbers (after these were reduced)
			if (l1<MulLevel)
			{
				nom->InsertEmptyElement(0,5,'(');
				CExpression *tmp=(CExpression*)(nom->m_pElementList->pElementObject->Expression1);
				for (int kk=1;kk<nom->m_NumElements;kk++)
					tmp->InsertElement(nom->m_pElementList+kk,tmp->m_NumElements);
				while (nom->m_NumElements>1) nom->DeleteElement(1);
			}
			int pp=0;
			if ((nom->m_pElementList->Type==2) &&
				(GetOperatorLevel(nom->m_pElementList->pElementObject->Data1[0])==PlusLevel))
				pp=1;
			nom->GenerateASCIIFraction(pp,PureFactors.N1,PureFactors.N2,PureFactors.prec1,PureFactors.is_frac1);
			if (l2<MulLevel)
			{
				denom->InsertEmptyElement(0,5,'(');
				CExpression *tmp=(CExpression*)(denom->m_pElementList->pElementObject->Expression1);
				for (int kk=1;kk<denom->m_NumElements;kk++)
					tmp->InsertElement(denom->m_pElementList+kk,tmp->m_NumElements);
				while (denom->m_NumElements>1) denom->DeleteElement(1);					
			}
			if ((denom->m_pElementList->Type==2) &&
				(GetOperatorLevel(denom->m_pElementList->pElementObject->Data1[0])==PlusLevel))
				pp=1;
			denom->GenerateASCIIFraction(pp,PureFactors.N3,PureFactors.N4,PureFactors.prec2,PureFactors.is_frac2);
			retval=-1;
		}
		else
		{
	 		//remove only common factors that are not pure numbers
	 		if (nom->StrikeoutRemove(0,nom->m_NumElements-1,3)) retval=-1;
			if (denom->StrikeoutRemove(0,denom->m_NumElements-1,3)) retval=-1;

			if (nom->m_pElementList->Type==0) nom->InsertEmptyElement(0,1,'1');
			if (denom->m_pElementList->Type==0) denom->InsertEmptyElement(0,1,'1');
		}
	}


	Level1=nom->FindLowestOperatorLevel((char)0xD7);
	Level2=denom->FindLowestOperatorLevel((char)0xD7);

	
	//some special handling for speed - if pure numbers only calculation (function plotting) change negative numbers into handier form with integrated minus sign
	if (is_call_from_ploter)
	if ((ComputationType==10) && (nom->m_NumElements==2) &&
		(nom->m_pElementList->Type==2) && (nom->m_pElementList->pElementObject->Data1[0]=='-') &&
		((nom->m_pElementList+1)->Type==1))
	{
		nom->DeleteElement(0);
		memmove(nom->m_pElementList->pElementObject->Data1+1,nom->m_pElementList->pElementObject->Data1,11);
		nom->m_pElementList->pElementObject->Data1[0]='-';
	}


	//if denominator is equal to one then convert into non-fraction
	if (((denom->m_NumElements==1) && (denom->m_pElementList->Type==1)) ||
		((denom->m_NumElements==2) && (denom->m_pElementList->Type==2) && ((denom->m_pElementList+1)->Type==1)))
	{
		double N;
		int prec;
		if (denom->IsPureNumber(0,denom->m_NumElements,&N,&prec))
		{
			if (fabs(N-1.0)<1e-100)  //+1
			{
				if (nom->m_NumElements==1)
				{
					InsertElement(nom->m_pElementList,Position+1);
					DeleteElement(Position);
				}
				else
				{
					InsertEmptyElement(Position+1,5,'(');
					CExpression *arg=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
					arg->CopyExpression(nom,0);arg->m_ParenthesesFlags=0x02;
					DeleteElement(Position);
				}
				xreturn (1);
			}
			if (fabs(N+1.0)<1e-100) //-1
			{
				InsertEmptyElement(Position+1,5,'(');
				CExpression *arg=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
				arg->CopyExpression(nom,0);arg->m_ParenthesesFlags=0x02;
				InsertEmptyElement(Position+1,5,'(');
				arg=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);
				arg->InsertEmptyElement(0,2,'-');
				arg->InsertEmptyElement(0,1,'1');
				DeleteElement(Position);
				xreturn (1);
			}
		}
	}

	//if numerator is equal to zero, then the fraction is zero
	if (((nom->m_NumElements==1) && (nom->m_pElementList->Type==1)) ||
		((nom->m_NumElements==2) && (nom->m_pElementList->Type==2) && ((nom->m_pElementList+1)->Type==1)))
	{
		double N;
		int prec;
		if (nom->IsPureNumber(0,nom->m_NumElements,&N,&prec))
			if (fabs(N)<1e-100)
			{
				InsertEmptyElement(Position+1,1,'0');
				DeleteElement(Position);
				xreturn (1);
			}
	}

	//make fraction beautiful (exchange factors between nominator and denominator to
	//look more beautiful - this only can be done if nom and denom are in form of product)
	for (int iii=0;iii<2;iii++)
	{
		int n_pos=0;
		if (Level1==MulLevel)
		while (1)
		{
			char et1;
			char p1;
			int l_nom;
			l_nom=nom->GetElementLen(n_pos,nom->m_NumElements-1,Level1,&et1,&p1);
			if (l_nom-p1==0) break;

			if ((n_pos==0) && (l_nom>1) && (nom->m_pElementList->Type==2) &&
				(GetOperatorLevel(nom->m_pElementList->pElementObject->Data1[0])==PlusLevel))
			{
				l_nom--;
				n_pos++;
			}

			//put the Imaginary Unit to the numerator side
			if ((iii==1) && (ImaginaryUnit))
			if ((l_nom==1) && ((nom->m_pElementList+n_pos)->Type==1) &&
				((nom->m_pElementList+n_pos)->pElementObject->Data1[0]==ImaginaryUnit) &&
				((nom->m_pElementList+n_pos)->pElementObject->Data1[1]==0) &&
				(((nom->m_pElementList+n_pos)->pElementObject->m_VMods)==0) &&
				(((nom->m_pElementList+n_pos)->pElementObject->Data2[0]&0xE0)!=0x60))
			{
				if (Level2<Level1) //put denominator into parentheses
				{
					denom->InsertEmptyElement(0,5,'(');
					CExpression *tmp=(CExpression*)((denom->m_pElementList)->pElementObject->Expression1);
					int kk=0;
					while (denom->m_NumElements>1)
					{
						tmp->InsertElement(denom->m_pElementList+1,kk++);
						denom->DeleteElement(1);
					}
				}
				denom->InsertEmptyElement(denom->m_NumElements,5,'(');
				CExpression *tmp=(CExpression*)((denom->m_pElementList+denom->m_NumElements-1)->pElementObject->Expression1);
				tmp->InsertEmptyElement(0,2,'-');
				tmp->InsertEmptyElement(1,1,ImaginaryUnit);
				for (int kk=n_pos;kk<n_pos+l_nom;kk++)
					nom->DeleteElement(n_pos);
				if ((nom->m_pElementList->Type==0) || ((nom->m_NumElements==1) && (nom->m_pElementList->Type==2)))
					nom->InsertEmptyElement(nom->m_NumElements,1,'1');
				xreturn (-1);
			}

			//put elements with '/' to the other side of fraction
			if (et1=='/')
			{
				if (Level2<Level1) //put denominator into parentheses
				{
					denom->InsertEmptyElement(0,5,'(');
					CExpression *tmp=(CExpression*)((denom->m_pElementList)->pElementObject->Expression1);
					int kk=0;
					while (denom->m_NumElements>1)
					{
						tmp->InsertElement(denom->m_pElementList+1,kk++);
						denom->DeleteElement(1);
					}
				}

				for (int kk=n_pos+p1;kk<n_pos+l_nom;kk++)
					denom->InsertElement(nom->m_pElementList+kk,denom->m_NumElements);

				for (int kk=n_pos;kk<n_pos+l_nom;kk++)
					nom->DeleteElement(n_pos);		
				if ((nom->m_pElementList->Type==0) || ((nom->m_NumElements==1) && (nom->m_pElementList->Type==2)))
					nom->InsertEmptyElement(nom->m_NumElements,1,'1');
				xreturn (-1);
			}

			//put elements with negtive exponents to the other side of fraction
			if ((l_nom-p1==1) && (et1==(char)0xD7) && ((nom->m_pElementList+n_pos+p1)->Type==3))
			{
				CExpression *exp=(CExpression*)((nom->m_pElementList+n_pos+p1)->pElementObject->Expression2);
				tPureFactors PF;
				PF.N1=PF.N2=PF.N3=PF.N4=1.0;
				PF.is_frac1=PF.is_frac2=0;
				PF.prec1=PF.prec2=0;
				exp->StrikeoutCommonFactors(0,exp->m_NumElements-1,1,NULL,0,0,1,&PF);
				if (PF.N2<0) {PF.N1=-PF.N1;PF.N2=-PF.N2;}
				if (PF.N1<0)
				{
					double N1=-PF.N1;
					double N2=PF.N2;
					int is_fraction=PF.is_frac1;
					int precision=PF.prec1;
					exp->StrikeoutRemove(0,exp->m_NumElements-1,2);
					int pp=0;
					if ((exp->m_pElementList->Type==2) && (GetOperatorLevel((exp->m_pElementList->pElementObject->Data1[0])==PlusLevel)))
						pp=1;
					exp->GenerateASCIIFraction(pp,N1,N2,precision,is_fraction);

					if (Level2<Level1) //put denominator into parentheses
					{
						denom->InsertEmptyElement(0,5,'(');
						CExpression *tmp=(CExpression*)((denom->m_pElementList)->pElementObject->Expression1);
						int kk=0;
						while (denom->m_NumElements>1)
						{
							tmp->InsertElement(denom->m_pElementList+1,kk++);
							denom->DeleteElement(1);
						}
					}

					for (int kk=n_pos+p1;kk<n_pos+l_nom;kk++)
						denom->InsertElement(nom->m_pElementList+kk,denom->m_NumElements);

					for (int kk=n_pos;kk<n_pos+l_nom;kk++)
						nom->DeleteElement(n_pos);	
					if ((nom->m_pElementList->Type==0) || ((nom->m_NumElements==1) && (nom->m_pElementList->Type==2)))
						nom->InsertEmptyElement(nom->m_NumElements,1,'1');
					
					xreturn (-1);
				}
				else
					exp->StrikeoutRemove(0,exp->m_NumElements-1);

			}

			//if there are subfractions
			if ((l_nom-p1==1) && (et1==(char)0xD7) && ((nom->m_pElementList+n_pos+p1)->Type==4))
			{
				CExpression *nn=(CExpression*)((nom->m_pElementList+n_pos+p1)->pElementObject->Expression1);
				CExpression *dd=(CExpression*)((nom->m_pElementList+n_pos+p1)->pElementObject->Expression2);
				int nnl=nn->FindLowestOperatorLevel();
				if (nnl==-1) nnl=Level1;
				int ddl=dd->FindLowestOperatorLevel();
				if (ddl==-1) ddl=Level1;

				{
					nom->InsertEmptyElement(nom->m_NumElements,5,'(');
					CExpression *tmp=(CExpression*)((nom->m_pElementList+nom->m_NumElements-1)->pElementObject->Expression1);
					for (int kk=0;kk<nn->m_NumElements;kk++)
						tmp->InsertElement(nn->m_pElementList+kk,tmp->m_NumElements);
				}

				if (Level2<Level1) //put denominator into parentheses
				{
					denom->InsertEmptyElement(0,5,'(');
					CExpression *tmp=(CExpression*)((denom->m_pElementList)->pElementObject->Expression1);
					int kk=0;
					while (denom->m_NumElements>1)
					{
						tmp->InsertElement(denom->m_pElementList+1,kk++);
						denom->DeleteElement(1);
					}
				}

				{
					denom->InsertEmptyElement(denom->m_NumElements,5,'(');
					CExpression *tmp=(CExpression*)((denom->m_pElementList+denom->m_NumElements-1)->pElementObject->Expression1);
					for (int kk=0;kk<dd->m_NumElements;kk++)
						tmp->InsertElement(dd->m_pElementList+kk,tmp->m_NumElements);
				}

				nom->RemoveSequence(Level1,n_pos,n_pos+l_nom-1); 
				//for (int kk=n_pos;kk<n_pos+l_nom;kk++)
				//	nom->DeleteElement(n_pos);
				xreturn (-1);
			}
			n_pos+=l_nom;
			if (n_pos>nom->m_NumElements-1) break;
		}

		CExpression *ttmp;
		int ttmpl;
		ttmp=nom;nom=denom;denom=ttmp;
		ttmpl=Level2;Level2=Level1;Level1=ttmpl;
	}


	//if nominator has 'plus level' then we transform the fraction into sum of fractions
	//example: (a+b)/c  ->   a/c + b/c
	if ((ComputationType==0) && (nom->m_NumElements>2) &&
		(GetOperatorLevel(element_type)==PlusLevel))
	{
		while (nom->Compute(0,nom->m_NumElements-1,0));

		int lvl=nom->FindLowestOperatorLevel();
		if (lvl==PlusLevel)
		{
			int pos=0;
			int jj=1;
			while (1)
			{
				char et,p;
				int l=nom->GetElementLen(pos,nom->m_NumElements-1,lvl,&et,&p);
				if (l==0) break;

				
				char net=et;
				if (element_type=='-')
				{
					if (et=='+') net='-';
					if (et=='-') net='+';
				}

				InsertEmptyElement(Position+jj,2,net);
				jj++;
				
				InsertEmptyElement(Position+jj,4,0);
				CExpression *n=(CExpression*)((m_pElementList+Position+jj)->pElementObject->Expression1);
				CExpression *d=(CExpression*)((m_pElementList+Position+jj)->pElementObject->Expression2);
				d->CopyExpression(denom,0);
				for (int kk=pos+p;kk<pos+l;kk++)
					n->InsertElement(nom->m_pElementList+kk,n->m_NumElements);


				jj++;
				pos+=l;
				if (pos>nom->m_NumElements-1) break;
			}

			DeleteElement(Position);
			if ((Position>0) && ((m_pElementList+Position-1)->Type==2) &&
				(GetOperatorLevel((m_pElementList+Position-1)->pElementObject->Data1[0])==PlusLevel))
				DeleteElement(--Position);
			if (((m_pElementList+Position)->Type==2) && ((m_pElementList+Position)->pElementObject->Data1[0]=='+'))
			{
				if (Position==0) DeleteElement(Position);
				else if ((m_pElementList+Position-1)->Type==11) DeleteElement(Position);
				else if ((m_pElementList+Position-1)->Type==12) DeleteElement(Position);
				else if ((m_pElementList+Position-1)->Type==2)
				{
					if (GetOperatorLevel((m_pElementList+Position-1)->pElementObject->Data1[0])<PlusLevel) DeleteElement(Position);
				}
			}

			xreturn (1);
		}
	}
	
	xreturn (retval);
}


//returns 1 if the exponent has to be kept, or 0 if it can be deleted
int CExpression::ExtractVariables(int StartPos, int EndPos, double order,int summand_no,tVariableList *VarList,CExpression *exponent,char style)
{	
	if (summand_no>=MAX_SUMMANDS) return 0;

	PROFILE_TIME(&PROFILER.ExtractVariables);

	int retval=0;
	int Level=FindLowestOperatorLevel(StartPos,EndPos,(char)0xD7);

	int pos=StartPos;
	while (1)
	{
		char et,p;
		int l;
		double ord=order;
		int stl=style;
		if (Level>=MulLevel)
		{
			l=GetElementLen(pos,EndPos,Level,&et,&p);
			if (l==0) break;

			//jump over +/- sign
			if ((pos==0) && (m_pElementList->Type==2) &&
				(GetOperatorLevel(m_pElementList->pElementObject->Data1[0])==PlusLevel))
			{
				if (m_pElementList->pElementObject->Data1[0]=='-') VarList->Constants[summand_no].N1*=-1;
				pos++;
				l--;
				if (l==0) break;
			}

			if (et=='/')  {ord=-ord;stl|=0x02;}
		}
		else
		{
			l=EndPos-StartPos+1;
			et=(char)0xD7;
			p=0;
		}

		tElementStruct *ts=m_pElementList+pos+p;

		double N;
		int prec;
		if ((exponent==NULL) && (IsPureNumber(pos+p,l-p,&N,&prec)))
		{
			if (ord>0) VarList->Constants[summand_no].N1*=pow(N,(double)ord);
			if (ord<0) VarList->Constants[summand_no].N2*=pow(N,-(double)ord);
			if (VarList->Constants[summand_no].prec<prec) VarList->Constants[summand_no].prec=prec;
		}
		else if ((ts->Type==5) && (l-p==1))
		{
			CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);
			if (arg->ExtractVariables(0,arg->m_NumElements-1,ord,summand_no,VarList,exponent,stl))
				retval=1;
		}
		else if ((ts->Type==4) && (l-p==1))
		{
			stl|=0x01;
			CExpression *nom=(CExpression*)(ts->pElementObject->Expression1);
			CExpression *denom=(CExpression*)(ts->pElementObject->Expression2);
			if (nom->ExtractVariables(0,nom->m_NumElements-1,ord,summand_no,VarList,exponent,stl))
				retval=1;
			if (denom->ExtractVariables(0,denom->m_NumElements-1,-ord,summand_no,VarList,exponent,stl))
				retval=1;
		}
		else if ((ts->Type==3) && (l-p==1))
		{
			int pure_order=0;
			CExpression *a=(CExpression*)(ts->pElementObject->Expression1);	
			CExpression *e=(CExpression*)(ts->pElementObject->Expression2);
			tPureFactors PF;
			PF.N1=PF.N2=1.0;
			PF.prec1=0;
			PF.is_frac1=0;
			int rval;
			if (e->IsPureNumber(0,e->m_NumElements,&PF.N1,&PF.prec1))
				rval=1;
			else
			{
				rval=e->StrikeoutCommonFactors(0,e->m_NumElements-1,1,NULL,0,0,1,&PF);
				e->StrikeoutRemove(0,e->m_NumElements-1);
				ReduceTwoNumbers(&PF.N1,&PF.N2);
			}

			if (ExtractVariablesMode==0)
			{
				int pure_order=0;
				pure_order=(int)(PF.N1+((PF.N1>0)?0.01:-0.01));
				if (pure_order==0) pure_order=(PF.N1>=0)?1:-1;
				PF.N1/=(double)pure_order;
				ord*=pure_order;
			}
			else
			{
				ord*=PF.N1/PF.N2;
				PF.N1=1.0;PF.N2=1.0;
			}


			CExpression *var=NULL;
			if ((fabs(PF.N1-1.0)>1e-100) || (fabs(PF.N2-1.0)>1e-100) || (rval==0))
			{
				//we have to create a temporary exponent variable

				tPureFactors PF2;
				PF2.N1=PF2.N2=1.0;

				var=new CExpression(NULL,NULL,100);
				var->CopyExpression(e,0);
				var->StrikeoutCommonFactors(0,var->m_NumElements-1,1,NULL,0,0,1,&PF2);
				var->StrikeoutRemove(0,var->m_NumElements-1,2);

				if (exponent)
				{
					var->InsertEmptyElement(var->m_NumElements,5,'(');
					CExpression *tmp=(CExpression*)((var->m_pElementList+var->m_NumElements-1)->pElementObject->Expression1);
					tmp->CopyExpression(exponent,0);tmp->m_ParenthesesFlags=0x02;
				}

				int pp=0;
				if ((var->m_pElementList->Type==2) && 
					(GetOperatorLevel(var->m_pElementList->pElementObject->Data1[0])==PlusLevel))
					pp=1;
				var->GenerateASCIIFraction(pp,PF.N1,PF.N2,PF.prec1,PF.is_frac1);
			}
			if (!a->ExtractVariables(0,a->m_NumElements-1,ord,summand_no,VarList,var,stl))
			{
				if (var) delete var;
			}
			// will not set retval to 1 because the exponent is not used

		}
		else
		{
			//new variable found - updating the variable list
			tVariable *tvar=VarList->Variables;
			int i=0;
			for (i=0;i<VarList->NumVariables;i++,tvar++)
			{
				int var_sign=0;
				for (int kk=0;kk<=summand_no;kk++) 
				{
					double O=tvar->summand[kk].dorder;
					if (O>1e-100) {var_sign=1;break;}
					else if (O<-1e-100) {var_sign=-1;break;}
				}

				if (((ord>0) && (var_sign>=0)) ||
					((ord<0) && (var_sign<=0)))
					if (CompareExpressions(pos+p,pos+l-1,tvar->variable,tvar->pos,tvar->pos+tvar->len-1))
						if (((exponent==NULL) && (tvar->exponent==NULL)) ||
							((exponent) && (tvar->exponent) &&
							(exponent->CompareExpressions(0,exponent->m_NumElements-1,tvar->exponent,0,tvar->exponent->m_NumElements-1))))
							break;
			}
			if (i<VarList->NumVariables)
			{
				tSummand *tsum=&(tvar->summand[summand_no]);
				tsum->dorder+=ord;
				tsum->order+=(int)(ord+((ord>0)?0.01:-0.01));
				tsum->style|=stl;
			}
			else if (VarList->NumVariables<MAX_VARIABLES)
			{
				tSummand *tsum=&(tvar->summand[summand_no]);
				tvar->exponent=exponent;
				tvar->len=l-p;
				tsum->dorder=ord;
				tsum->order=(int)(ord+((ord>0)?0.01:-0.01));
				tvar->pos=pos+p;
				tvar->variable=this;
				tsum->style=stl;
				VarList->NumVariables++;
				retval=1;
			}		
		}

		pos+=l;
		if (pos>EndPos) break;
	}

	xreturn (retval);
}

//changes this expression into standard polinomia form
//it uses the given variable to make the polinomization. If the variable is NULL or
//is an empty expression it autodetects the variable. If variable is non-NULL, but is
//empty, it copies the autodetected variable into 'variable'
int CExpression::Polynomize(CExpression * variable,char *alternative_variable,char is_greek)
{
	int polynome_order=-1;

	if (m_IsComputed>>24) 
		return (m_IsComputed>>24);

	PROFILE_TIME(&PROFILER.Polynomize);

	//prepare the expression for polynomization
	{
		int cnt=0;
		while ((Compute(0,m_NumElements-1,0)) && (cnt<50)) cnt++;
	}
	
	//make some additional checkings (to proceed the expression must be summation of summands)
	int Level=FindLowestOperatorLevel('+');
	if (Level>PlusLevel) Level=PlusLevel;
	if (Level<PlusLevel) xreturn (-1);

	//prepare sturcture that will hold list of all variables in this expression
	tVariableList *VarList;
	VarList=(tVariableList*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,sizeof(tVariableList));
	for (int i=0;i<MAX_SUMMANDS;i++) VarList->Constants[i].N1=VarList->Constants[i].N2=1.0;

	//create list of all variables (run through all summands and call 'ExtractVariables')
	int pos=0;
	int summand_no=0;
	while (1)
	{
		char et,p;
		int l=GetElementLen(pos,m_NumElements-1,Level,&et,&p);
		if (l==0) break;

		if (et=='-') VarList->Constants[summand_no].N1=-VarList->Constants[summand_no].N1;
		ExtractVariables(pos+p,pos+l-1,1.0,summand_no,VarList);

		summand_no++;
		pos+=l;
		if (pos>m_NumElements-1) break;
	}


	//if not even a single variable found - return error
	if (VarList->NumVariables==0) 
	{
		HeapFree(ProcessHeap,0,VarList);
		xreturn (-1);
	}


	int reduction=1;
	int var_order=-1;
	int max_found=0;
	int the_highest_level=0;
	if (((variable==NULL) || (variable->m_pElementList->Type==0)) && (alternative_variable==NULL))
	{
		//the polynome variable was not defined, so we will find most suitable one.
		//Decide what variable to use for polynome development - 
		//the one that is used in large number of diffrent orders (powers)
		for (int i=0;i<VarList->NumVariables;i++)
		{
			int the_lowest_style=0x7F;
			int num_found=0;
			int highest_level=0;
			char lowest_style=0;
			for (int j=0;j<20;j++)
				for (int kk=0;kk<summand_no;kk++)
					if (abs(VarList->Variables[i].summand[kk].order)==j) 
					{
						lowest_style|=VarList->Variables[i].summand[kk].style;
						highest_level=j;
						num_found++;
						break;
					}

			if ((num_found>max_found) || 
				((num_found==max_found) && (highest_level>the_highest_level)) ||
				((num_found==max_found) && (highest_level==the_highest_level) && (lowest_style<the_lowest_style)))
			{
				the_lowest_style=lowest_style;
				the_highest_level=highest_level;
				max_found=num_found;
				var_order=i;
			}			 
		}
	}
	else 
	{
		//the polynome variable is defined, so search throught the list of variables
		//and find it
		for (int kk=0;kk<VarList->NumVariables;kk++)
		{
			int fnd=0;
			if ((variable) && (variable->m_pElementList->Type))
			{
				if (variable->CompareExpressions(0,variable->m_NumElements-1,
					VarList->Variables[kk].variable,
					VarList->Variables[kk].pos,
					VarList->Variables[kk].pos+VarList->Variables[kk].len-1)) 
					fnd=1;
			}
			else
			{
				tElementStruct *ts=VarList->Variables[kk].variable->m_pElementList+VarList->Variables[kk].pos;

				if ((VarList->Variables[kk].len==1) &&
					(strcmp(ts->pElementObject->Data1,alternative_variable)==0) &&
					((ts->pElementObject->m_VMods)==0) &&
					((((ts->pElementObject->Data2[0]&0xE0)!=0x60) && (!is_greek)) ||
					(((ts->pElementObject->Data2[0]&0xE0)==0x60) && (is_greek))))
					fnd=1;
			}


			if (fnd)
			{
				var_order=kk;
				for (int j=0;j<summand_no;j++)
				{
					if (abs(VarList->Variables[kk].summand[j].order)>the_highest_level)
						the_highest_level=abs(VarList->Variables[kk].summand[j].order);
					if (VarList->Variables[kk].summand[j].order) max_found++;
				}
				break;
			}
		}
	}

	//error - the polynome variable was not found
	if (var_order==-1)
	{
		goto polynomize_end;
	}

	//check if we can reduce orders (example: x^6+x^4+x^2 -> (x^2)^3+(x^2)^2+(x^2)
	//if ((the_highest_level>0) && (max_found>2))
	for (int i=2;i<20;i++)
	{
		int founds=0;
		int reducabile=1;
		for (int j=0;j<summand_no;j++)
		{
			if (VarList->Variables[var_order].summand[j].order) founds++;
			double N=(double)VarList->Variables[var_order].summand[j].order/(double)i/(double)reduction;
			if (fabs(N-(long long)(N+((N>=0)?0.01:-0.01)))>1e-100)
			{
				reducabile=0;
			}
		}
		if (reducabile)
		{
			reduction*=i;
			i--;
		}
		if (founds<=1) {reduction=1;break;}
	} 

	//now find if any other variable has constant ratio with the choosen variable.
	//mark all such variables as polynome variables
	for (int i=0;i<VarList->NumVariables;i++)
	{
		double ratio=0;
		int j=0;
		for (j=0;j<summand_no;j++)
		{
			if ((VarList->Variables[var_order].summand[j].order==0) &&
				(VarList->Variables[i].summand[j].order==0)) continue;

			if ((VarList->Variables[var_order].summand[j].order!=0) &&
				(VarList->Variables[i].summand[j].order==0)) break;

			if ((VarList->Variables[var_order].summand[j].order==0) &&
				(VarList->Variables[i].summand[j].order!=0)) break;

			if (fabs(ratio)<1e-100)
			{
				ratio=(double)VarList->Variables[i].summand[j].order*reduction/(double)VarList->Variables[var_order].summand[j].order;
				if (fabs(ratio-(long long)ratio)>1e-100) break;
				if (fabs(ratio)<0.9999) break;
			}
			else 
			{
				if (fabs((double)VarList->Variables[var_order].summand[j].order*ratio-(double)VarList->Variables[i].summand[j].order*reduction)>1e-100) break;
			}					
		}
		VarList->Variables[i].summand[summand_no].order=0;
		if ((j==summand_no) && (fabs(ratio)>0.999))
		{
			//mark this as polynome variable
			VarList->Variables[i].summand[summand_no].order=(int)(ratio+((ratio>=0)?0.01:-0.01));
		}
	}

	//at last, build the polynome
	CExpression *polynome=new CExpression(NULL,NULL,100);
	for (int order=20;order>=0;order--)
	{
		CExpression *arg=NULL;  //inside of parenthese
		CExpression *a;    //variable argument
		CExpression *e;    //variable exponent
		CExpression *numerator2=NULL;
		CExpression *denominator2=NULL;	

		int summands_found=0;
		for (int j=0;j<summand_no;j++)
			if (abs(VarList->Variables[var_order].summand[j].order)==order*reduction)
				summands_found++;

		int found_any=0;
		int residuum_added=0;
		int residuum_pos=0;
		for (int j=0;j<summand_no;j++)
		{
			CExpression *numerator=NULL;
			CExpression *denominator=NULL;					
			if (abs(VarList->Variables[var_order].summand[j].order)==order*reduction)
			{
				if (polynome_order==-1) polynome_order=order;

				if (!found_any)
				{


					if (summands_found>1)
					{
						if (polynome->m_pElementList->Type!=0)
						{
						if (((polynome->m_pElementList+polynome->m_NumElements-1)->Type!=2) && 
							((polynome->m_pElementList+polynome->m_NumElements-1)->Type!=11) && 
							((polynome->m_pElementList+polynome->m_NumElements-1)->Type!=12))
							polynome->InsertEmptyElement(polynome->m_NumElements,2,'+');
						}

						polynome->InsertEmptyElement(polynome->m_NumElements,5,'(');
						arg=(CExpression*)((polynome->m_pElementList+polynome->m_NumElements-1)->pElementObject->Expression1);
						residuum_pos=0;
					}
					else
					{
						arg=polynome;
						if (polynome->m_pElementList->Type==0)
							residuum_pos=0;
						else
							residuum_pos=polynome->m_NumElements;
					}

					if (order==1)
					{
						a=polynome;
					}
					else if (order)
					{
						polynome->InsertEmptyElement(polynome->m_NumElements,3,0);
						a=(CExpression*)((polynome->m_pElementList+polynome->m_NumElements-1)->pElementObject->Expression1);
						e=(CExpression*)((polynome->m_pElementList+polynome->m_NumElements-1)->pElementObject->Expression2);

						e->GenerateASCIINumber((double)order,order,1,0,0);
					}
				}


				{

					int minus=1;
					if (VarList->Constants[j].N1<0) {VarList->Constants[j].N1=-VarList->Constants[j].N1;minus=-minus;}
					if (VarList->Constants[j].N2<0) {VarList->Constants[j].N1=-VarList->Constants[j].N2;minus=-minus;}
					double N1=VarList->Constants[j].N1;
					double N2=VarList->Constants[j].N2;

					if (minus==-1)
						arg->InsertEmptyElement(residuum_pos++,2,'-');
					else if ((residuum_pos) && ((arg->m_pElementList+residuum_pos-1)->Type!=2))
						arg->InsertEmptyElement(residuum_pos++,2,'+');

					residuum_added=0;

					int prec=VarList->Constants[j].prec;
					if (fabs(N2-1.0)>1e-100)
					{
						arg->InsertEmptyElement(residuum_pos++,4,0);
						CExpression *n=(CExpression*)((arg->m_pElementList+residuum_pos-1)->pElementObject->Expression1);
						CExpression *d=(CExpression*)((arg->m_pElementList+residuum_pos-1)->pElementObject->Expression2);
						n->GenerateASCIINumber(N1,(long long)(N1+((N1>0)?0.01:-0.01)),(fabs(N1-(long long)N1)<1e-100)?1:0,prec,0);
						d->GenerateASCIINumber(N2,(long long)(N2+((N2>0)?0.01:-0.01)),(fabs(N2-(long long)N2)<1e-100)?1:0,prec,0);
						residuum_added=1;
					} 
					else if (fabs(N1-1.0)>1e-100)
					{
						int pos;
						pos=arg->m_NumElements;
						if (arg->m_pElementList->Type==0) pos=0;
						residuum_pos+=arg->GenerateASCIINumber(N1,(long long)(N1+((N1>0)?0.01:-0.01)),(fabs(N1-(long long)N1)<1e-100)?1:0,prec,residuum_pos);
						residuum_added=1;
					}

				}
				
				for (int i=0;i<VarList->NumVariables;i++)
				if (VarList->Variables[i].summand[j].order)
				{
					if (VarList->Variables[i].summand[summand_no].order)
					{
						if (VarList->Variables[i].summand[summand_no].style!=order)
						{
							VarList->Variables[i].summand[summand_no].style=order; //mark that we already used this one for this order

							CExpression *a2=a;
							int order2=VarList->Variables[i].summand[j].order/order;
							if (VarList->Variables[i].summand[j].style&0x01)
							{
								if (numerator2==NULL)
								{
									a->InsertEmptyElement(a->m_NumElements,4,0);
									numerator2=(CExpression *)((a->m_pElementList+a->m_NumElements-1)->pElementObject->Expression1);
									denominator2=(CExpression *)((a->m_pElementList+a->m_NumElements-1)->pElementObject->Expression2);
								}
								if (order2>0) a2=numerator2;
								if (order2<0) {a2=denominator2;order2=-order2;}
							}
							if ((VarList->Variables[i].summand[j].style&0x02) && (order2<0))
							{
								if (a2->m_pElementList->Type==0) a2->InsertEmptyElement(0,1,'1');
								a2->InsertEmptyElement(a2->m_NumElements,2,'/');
								order2=-order2;
							}

							if ((VarList->Variables[i].exponent) || 
								(order2!=1))
							{
								a2->InsertEmptyElement(a2->m_NumElements,3,0);
								CExpression *aa=(CExpression*)((a2->m_pElementList+a2->m_NumElements-1)->pElementObject->Expression1);
								CExpression *ee=(CExpression*)((a2->m_pElementList+a2->m_NumElements-1)->pElementObject->Expression2);
								if (VarList->Variables[i].exponent)
									ee->CopyExpression(VarList->Variables[i].exponent,0);
								int pp=0;
								if ((ee->m_pElementList->Type==2) && (GetOperatorLevel(ee->m_pElementList->pElementObject->Data1[0])==PlusLevel))
									pp=1;
								if (order2!=1)
									ee->GenerateASCIINumber((double)order2,order2,1,0,pp);
								for (int kk=0;kk<VarList->Variables[i].len;kk++)
									aa->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,aa->m_NumElements);
							}
							else if (VarList->Variables[i].variable->FindLowestOperatorLevel(VarList->Variables[i].pos,VarList->Variables[i].pos+VarList->Variables[i].len-1,(char)0xD7)<MulLevel)
							{
								a2->InsertEmptyElement(a2->m_NumElements,5,'(');
								CExpression *tmp=(CExpression*)((a2->m_pElementList+a2->m_NumElements-1)->pElementObject->Expression1);
								for (int kk=0;kk<VarList->Variables[i].len;kk++)
									tmp->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,tmp->m_NumElements);
							}
							else
							{
								for (int kk=0;kk<VarList->Variables[i].len;kk++)
									a2->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,a2->m_NumElements);
							}
						}
					}
					else
					{
						int copyback=1;
						residuum_added=1;
						int xresiduum_pos=residuum_pos;
						CExpression *arg2=arg;
						int order2=VarList->Variables[i].summand[j].order;
						if (VarList->Variables[i].summand[j].style&0x01)
						{
							if (numerator==NULL)
							{
								arg->InsertEmptyElement(residuum_pos,4,0);
								numerator=(CExpression *)((arg->m_pElementList+residuum_pos)->pElementObject->Expression1);
								denominator=(CExpression *)((arg->m_pElementList+residuum_pos)->pElementObject->Expression2);
								residuum_pos++;
							}
							if (order2>0) {arg2=numerator;}
							if (order2<0) {arg2=denominator;order2=-order2;}

							xresiduum_pos=arg2->m_NumElements;
							if (arg2->m_pElementList->Type==0) xresiduum_pos=0;
							copyback=0;
						}
						if ((VarList->Variables[i].summand[j].style&0x02) && (order2<0))
						{
							if ((xresiduum_pos==0) || (((arg2->m_pElementList+xresiduum_pos-1)->Type==2) &&
								(GetOperatorLevel((arg2->m_pElementList+xresiduum_pos-1)->pElementObject->Data1[0])<MulLevel)))
								arg2->InsertEmptyElement(xresiduum_pos++,1,'1');
							arg2->InsertEmptyElement(xresiduum_pos++,2,'/');
							order2=-order2;
							
						}

						if ((VarList->Variables[i].exponent) || 
							(order2!=1))
						{
							arg2->InsertEmptyElement(xresiduum_pos,3,0);
							CExpression *aa=(CExpression*)((arg2->m_pElementList+xresiduum_pos)->pElementObject->Expression1);
							CExpression *ee=(CExpression*)((arg2->m_pElementList+xresiduum_pos)->pElementObject->Expression2);
							xresiduum_pos++;
							if (VarList->Variables[i].exponent)
								ee->CopyExpression(VarList->Variables[i].exponent,0);
							if (order2!=1)
								ee->GenerateASCIINumber((double)order2,order2,1,0,0);
							for (int kk=0;kk<VarList->Variables[i].len;kk++)
								aa->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,aa->m_NumElements);

						}
						else if (VarList->Variables[i].variable->FindLowestOperatorLevel(VarList->Variables[i].pos,VarList->Variables[i].pos+VarList->Variables[i].len-1,(char)0xD7)<MulLevel)
						{
							arg2->InsertEmptyElement(xresiduum_pos,5,'(');
							CExpression *tmp=(CExpression*)((arg2->m_pElementList+xresiduum_pos)->pElementObject->Expression1);
							xresiduum_pos++;
							for (int kk=0;kk<VarList->Variables[i].len;kk++)
								tmp->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,tmp->m_NumElements);
						}
						else
						{
							for (int kk=0;kk<VarList->Variables[i].len;kk++)
								arg2->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,xresiduum_pos++);
						}
						if (copyback) residuum_pos=xresiduum_pos;
					}
				} //for all variables
				found_any=1;
			} //if this summand contains the polynome variable at the exact level
			if ((numerator) && (numerator->m_pElementList->Type==0)) numerator->InsertEmptyElement(0,1,'1');
			if ((denominator) && (denominator->m_pElementList->Type==0)) denominator->InsertEmptyElement(0,1,'1');
			if ((residuum_added==0) && (arg) && ((arg!=polynome) || (order==0)))
			{
				arg->InsertEmptyElement(residuum_pos++,1,'1');
				residuum_added=1;
			}
		} //for every summand in original expression

		if ((numerator2) && (numerator2->m_pElementList->Type==0)) numerator2->InsertEmptyElement(0,1,'1');
		if ((denominator2) && (denominator2->m_pElementList->Type==0)) denominator2->InsertEmptyElement(0,1,'1');
	} //for every polynome order




	//if the variable is empty (but existing) then copy the polynome variable int it
	if ((variable) && (variable->m_pElementList->Type==0))
	{
		for (int kk=0;kk<VarList->Variables[var_order].len;kk++)
			variable->InsertElement(VarList->Variables[var_order].variable->m_pElementList+VarList->Variables[var_order].pos+kk,variable->m_NumElements);
	}

	//copy the bult polynome int this variable
	CopyExpression(polynome,0);
	delete polynome;

polynomize_end:
	//delete all temporary created objects
	for (int i=0;i<MAX_VARIABLES;i++)
		if (VarList->Variables[i].exponent)
			delete VarList->Variables[i].exponent;
	HeapFree(ProcessHeap,0,VarList);

	m_IsComputed|=polynome_order<<24;
	xreturn (polynome_order);
}

//divides this polynome with polynome Q and places the result into 'result' ('result's previous content is deleted)
//polynome variable is in 'variable'. if 'variable' is NULL, the variable will be autodetected
//'this', 'Q', and 'result' are changed
int CExpression::DividePolynome(CExpression *Q, int orderQ, CExpression * result, CExpression * variable)
{
	int retval=0;
	if (variable==NULL) return 0;
	if (result==NULL) return 0;
	if (Q==NULL) return 0;
	if (orderQ<=0) return 0;

	PROFILE_TIME(&PROFILER.DividePolynome);

	CExpression *tmp=NULL;
	CExpression *P=this;

	//firs extract factors from 'P' into factor array

	tmp=new CExpression(NULL,NULL,100);
	result->Delete();


	CExpression *factors[16];
	char factors_et[16];
	for (int k=0;k<16;k++)
		factors[k]=NULL;

	int pnum_factors=0;
	int pos=0;
	while (1)
	{
		char et,p;
		int l=P->GetElementLen(pos,P->m_NumElements-1,PlusLevel,&et,&p);
		if (l==0) goto divide_polynome_exit2;

		int fnd=0;
		tElementStruct *ts=P->m_pElementList+pos+l-1;
		if (ts->Type==3) 
		{
			CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);
			CExpression *exp=(CExpression*)(ts->pElementObject->Expression2);
			double N;
			int prec;
			if ((exp->IsPureNumber(0,exp->m_NumElements,&N,&prec)) && (N>0) && (fabs(N-(long long)N)<1e-100))
			{
				int ord=(int)(N+0.01);
				if (variable->CompareExpressions(0,variable->m_NumElements-1,arg,0,arg->m_NumElements-1))
				{
					if (factors[ord]==NULL) 
						factors[ord]=new CExpression(NULL,NULL,100);
					for (int k=pos+p;k<pos+l-1;k++)
						factors[ord]->InsertElement(P->m_pElementList+k,factors[ord]->m_NumElements);
					if (factors[ord]->m_pElementList->Type==0) factors[ord]->InsertEmptyElement(0,1,'1');
					factors_et[ord]=et;
					if (ord>pnum_factors) pnum_factors=ord;
					fnd=1;
				}
			}
		}
		if (!fnd)
		{
			if ((l>=variable->m_NumElements) &&
				(variable->CompareExpressions(0,variable->m_NumElements-1,P,pos+l-variable->m_NumElements,pos+l-1)))
			{
				if (factors[1]==NULL) 
					factors[1]=new CExpression(NULL,NULL,100);
				for (int k=pos+p;k<pos+l-variable->m_NumElements;k++)
					factors[1]->InsertElement(P->m_pElementList+k,factors[1]->m_NumElements);
				if (factors[1]->m_pElementList->Type==0) factors[1]->InsertEmptyElement(0,1,'1');
				factors_et[1]=et;
				if (pnum_factors<1) pnum_factors=1;
				fnd=1;
			}
		}
		if (!fnd)
		{
			if (factors[0]==NULL)
				factors[0]=new CExpression(NULL,NULL,100);
			for (int k=pos+p;k<=pos+l-1;k++)
				factors[0]->InsertElement(P->m_pElementList+k,factors[0]->m_NumElements);
			factors_et[0]=et;
			fnd=1;
		}

		pos+=l;
		if (pos>=P->m_NumElements) break;
	}
	if (pnum_factors==0) goto divide_polynome_exit2;
	if (pnum_factors<orderQ) goto divide_polynome_exit2;

	for (int k=0;k<pnum_factors;k++)
		if (factors[k]==NULL)
		{
			factors[k]=new CExpression(NULL,NULL,100);
			factors[k]->InsertEmptyElement(0,1,'0');
		}
	int num_factors=pnum_factors;


	//now we have factors extracted into array, begin dividing
	char p2,et2;
	int LevelQ=Q->FindLowestOperatorLevel();
	if ((LevelQ==-1) || (LevelQ>PlusLevel)) LevelQ=PlusLevel;
	if (LevelQ<PlusLevel) goto divide_polynome_exit2; //strange error - should not happen
	int l2=Q->GetElementLen(0,Q->m_NumElements-1,LevelQ,&et2,&p2);
	int l2f=l2-1;
	if (orderQ==1)
	{
		if ((l2>=variable->m_NumElements) &&
			(variable->CompareExpressions(0,variable->m_NumElements-1,Q,l2-variable->m_NumElements,l2-1)))
		{
			l2f=l2-variable->m_NumElements;
		}
	}

	int security_cntr=0;
	while (security_cntr<20)
	{
		security_cntr++;

		tmp->Delete();
		tmp->InsertEmptyElement(0,4,0);
		CExpression *num=(CExpression*)(tmp->m_pElementList->pElementObject->Expression1);
		CExpression *denom=(CExpression*)(tmp->m_pElementList->pElementObject->Expression2);
		num->CopyExpression(factors[num_factors],0);
		for (int kk=p2;kk<l2f;kk++)
			denom->InsertElement(Q->m_pElementList+kk,denom->m_NumElements);
		if (l2f-p2==0)
			denom->InsertEmptyElement(0,1,'1');


		int cnt=0;
		while ((tmp->Compute(0,tmp->m_NumElements-1,1)) && (cnt<50)) cnt++;

		//now the 'tmp' holds the multyplying factor
		char et=factors_et[num_factors];
		if (et2=='-')
		{
			if (et=='+') result->InsertEmptyElement(result->m_NumElements,2,et='-');
			else if (et=='-') result->InsertEmptyElement(result->m_NumElements,2,et='+');
		}
		if (et2=='+')
		{
			if (et=='+') result->InsertEmptyElement(result->m_NumElements,2,et='+');
			else if (et=='-') result->InsertEmptyElement(result->m_NumElements,2,et='-');
		}
		for (int kk=0;kk<tmp->m_NumElements;kk++)
			result->InsertElement(tmp->m_pElementList+kk,result->m_NumElements);
		if (num_factors>orderQ)
		{
			result->InsertEmptyElement(result->m_NumElements,3,0);
			CExpression *arg=(CExpression*)((result->m_pElementList+result->m_NumElements-1)->pElementObject->Expression1);
			CExpression *exp=(CExpression*)((result->m_pElementList+result->m_NumElements-1)->pElementObject->Expression2);
			arg->CopyExpression(variable,0);
			exp->GenerateASCIINumber((double)(num_factors-orderQ),num_factors-orderQ,1,0,0);
		}
		num_factors--;

		int tmpf=num_factors;
		int pos=l2;
		if (pos<=Q->m_NumElements-1)
		while (1)
		{
			if (tmpf<0) goto divide_polynome_exit2; //should never happen

			char et2,p2;
			int l2=Q->GetElementLen(pos,Q->m_NumElements-1,LevelQ,&et2,&p2);
			if (l2==0) break;

			char ee='+';
			if (et2=='-')
			{
				if (et=='+') ee='+';
				if (et=='-') ee='-';
			}
			if (et2=='+')
			{
				if (et=='+') ee='-';
				if (et=='-') ee='+';
			}		
			factors[tmpf]->InsertEmptyElement(factors[tmpf]->m_NumElements,2,ee);
			for (int kk=pos+p2;kk<pos+l2;kk++)
				factors[tmpf]->InsertElement(Q->m_pElementList+kk,factors[tmpf]->m_NumElements);
			for (int kk=0;kk<tmp->m_NumElements;kk++)
				factors[tmpf]->InsertElement(tmp->m_pElementList+kk,factors[tmpf]->m_NumElements);

			tmpf--;
			pos+=l2;
			if (pos>Q->m_NumElements-1) break;
		}


		int all_zero=1;
		for (int k=0;k<=num_factors;k++)
		{
			cnt=0;
			while ((factors[k]->Compute(0,factors[k]->m_NumElements-1,0)) && (cnt<50)) cnt++;

			double N;
			int prec;
			if (!factors[k]->IsPureNumber(0,factors[k]->m_NumElements,&N,&prec)) 
			{
				all_zero=0;
			}
			else
			{
				if (fabs(N)>1e-100) all_zero=0;
			}
		}
		if (all_zero) {retval=1;goto divide_polynome_exit2;}


		//check if finished - 'P/Q' does not exist
		if (orderQ>num_factors) goto divide_polynome_exit2; 
	}

divide_polynome_exit2:
	delete tmp;
	for (int i=0;i<=pnum_factors;i++)
		if (factors[i]) delete factors[i];
	xreturn (retval);

}

const int PrimeNumbers[25]=
{
	11,13,17,19,23,29,31,37,41,43,47,53,59,61,67,71,73,79,83,89,97,101,103,107,113
};

//divides N1 and N2 by common factor
int CExpression::ReduceTwoNumbers(double * N1, double * N2)
{
	//first check if N1 and N2 are round numbers
	
	long long t1=(long long)(*N1+((*N1>=0)?0.01:-0.01));
	if (fabs(*N1-(double)t1)>1e-100) return 0;
	long long t2=(long long)(*N2+((*N2>=0)?0.01:-0.01));
	if (fabs(*N2-(double)t2)>1e-100) return 0;

	if ((t1==0) || (t2==0)) return 0;
	if ((t1==1) || (t1==-1)) return 0;
	if ((t2==1) || (t2==-1)) return 0;

	if ((*(((unsigned long*)&t1)+1)==0xFFFFFFFF) || (*(((unsigned long*)&t1)+1)==0))
	if ((*(((unsigned long*)&t2)+1)==0xFFFFFFFF) || (*(((unsigned long*)&t2)+1)==0))
	{
		//faster verzion of algorithm - works with longs
		long st1=(long)t1;
		long st2=(long)t2;

		if (st1==st2) {*N1=1.0;*N2=1.0;return 1;}

		long tt=st1;
		while (((st1&1)==0) && ((st2%2)==0)) {st1/=2;st2/=2;} //cannot make bit shift (negative numbers)
		while (((st1%3)==0) && ((st2%3)==0)) {st1/=3;st2/=3;}
		while (((st1%5)==0) && ((st2%5)==0)) {st1/=5;st2/=5;}
		while (((st1%7)==0) && ((st2%7)==0)) {st1/=7;st2/=7;}
		if (((st1<=10) && (st1>=0)) || ((st1>=-10) && (st1<0))) goto end_reduce_two_numbers;
		if (((st2<=10) && (st2>=0)) || ((st2>=-10) && (st2<0))) goto end_reduce_two_numbers;
		for (int i=0;i<25;i++)
		{
			long p=(long)PrimeNumbers[i];
			while (((st1%p)==0) && ((st2%p)==0)) {st1/=p;st2/=p;}
		}
	end_reduce_two_numbers:
		if (tt!=st1) {*N1=(double)st1;*N2=(double)st2;return 1;}
		return 0;
	}


	//slower version of algorithm - works with long longs
	if (t1==t2) {*N1=1.0;*N2=1.0;return 1;}

	long long tt=t1;

	while (((t1&1)==0) && ((t2%2)==0)) {t1/=2;t2/=2;} //cannot make bit shift (negative numbers)
	while (((t1%3)==0) && ((t2%3)==0)) {t1/=3;t2/=3;}
	while (((t1%5)==0) && ((t2%5)==0)) {t1/=5;t2/=5;}
	while (((t1%7)==0) && ((t2%7)==0)) {t1/=7;t2/=7;}
	if (((t1<=10) && (t1>=0)) || ((t1>=-10) && (t1<0))) goto end_reduce_two_numbers_s;
	if (((t2<=10) && (t2>=0)) || ((t2>=-10) && (t2<0))) goto end_reduce_two_numbers_s;
	for (int i=0;i<25;i++)
	{
		long long p=(long long)PrimeNumbers[i];
		while (((t1%p)==0) && ((t2%p)==0)) {t1/=p;t2/=p;}
	}

end_reduce_two_numbers_s:
	if (tt!=t1) {*N1=(double)t1;*N2=(double)t2;return 1;}
	return 0;
}

//removes given mathematical sequence from mathematical expression
//taking care that math formula remains well-formed
int CExpression::RemoveSequence(int Level, int StartPos, int EndPos)
{ 
	int sStartPos=StartPos;
	if (StartPos<0) return 0;
	if (EndPos>=m_NumElements) return 0;
	if (EndPos==-1)
	{
		if (Level==0) 
			EndPos=m_NumElements-1;
		else
		{
			char p,et;
			int l=GetElementLen(StartPos,m_NumElements-1,Level,&et,&p);
			EndPos=StartPos+l-1;
		}
	}

	for (int kk=StartPos;kk<=EndPos;kk++)
		DeleteElement(StartPos);

	//remove the operator in front of this element
	if (StartPos)
	{
		if (((m_pElementList+StartPos-1)->Type==11) && (Level==GetOperatorLevel((char)0xFF)))
			DeleteElement(--StartPos);
		else if (((m_pElementList+StartPos-1)->Type==12) && (Level==GetOperatorLevel((char)0xFE)))
			DeleteElement(--StartPos);
		else if (((m_pElementList+StartPos-1)->Type==2) && (Level==GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0])))
			DeleteElement(--StartPos);
	}

	//remove operators that are now at very first position
	int FrontLevel=MulLevel;
	if (StartPos==0) FrontLevel=-1;
	else if ((m_pElementList+StartPos-1)->Type==11) FrontLevel=GetOperatorLevel((char)0xFF);
	else if ((m_pElementList+StartPos-1)->Type==12) FrontLevel=GetOperatorLevel((char)0xFE);
	else if ((m_pElementList+StartPos-1)->Type==2) FrontLevel=GetOperatorLevel((m_pElementList+StartPos-1)->pElementObject->Data1[0]);
	if (FrontLevel<Level)
	{
		if (((m_pElementList+StartPos)->Type==11) && (Level==GetOperatorLevel((char)0xFF)))
			DeleteElement(StartPos);
		else if (((m_pElementList+StartPos)->Type==12) && (Level==GetOperatorLevel((char)0xFE)))
			DeleteElement(StartPos);
		else if (((m_pElementList+StartPos)->Type==2) && (Level==GetOperatorLevel((m_pElementList+StartPos)->pElementObject->Data1[0])))
		{
			char ch=(m_pElementList+StartPos)->pElementObject->Data1[0];
			if (ch=='/')
				InsertEmptyElement(StartPos,1,'1'); //special handling
			else if ((ch=='-') || (ch==(char)0xB2) || (ch==(char)0xB1)) //minus-plus and plus-minus
			{
				//do nothing
			}
			else 
				DeleteElement(StartPos);		
		}
	} 

	//if the expression is left empty (or only with one + or - opertor
	if ((m_pElementList->Type==0) ||
		((m_pElementList->Type==2) && (m_NumElements==1) && 
		(GetOperatorLevel(m_pElementList->pElementObject->Data1[0])==PlusLevel)))
	{
		if (Level==PlusLevel) InsertEmptyElement(m_NumElements,1,'0');
		if (Level==MulLevel) InsertEmptyElement(m_NumElements,1,'1');
	}

	return sStartPos-StartPos;
}

int CExpression::InsertSequence(char element_type, int Position, CExpression * Source, int StartPos, int EndPos)
{
	int Level=-1;
	if ((element_type=='+') || (element_type=='-')) Level=PlusLevel;
	else if ((element_type=='/') || (element_type==(char)0xD7)) Level=MulLevel;
	else Level=GetOperatorLevel(element_type);
	if (Level==-1) return 0;

	if (StartPos<0) return 0;
	if (Source==NULL) return 0;
	if (Position>m_NumElements) Position=m_NumElements;
	if (Position<0) Position=0;
	if ((Position) && ((m_pElementList+Position-1)->Type==0)) Position--;
	if (EndPos==-1)
	{
		char et,p;
		EndPos=StartPos+Source->GetElementLen(StartPos,Source->m_NumElements-1,Level,&et,&p)-1;
	}
	if (EndPos<StartPos) return 0;


	int is_first=0;
	//find the beginning of sequence of this level
	//if the position is the first in the sequence of this level, then set the 'is_first' variable
	{
		if ((element_type==(char)0xFF) || (element_type==(char)0xFE)) //row or column separator
		{
			while (Position>=0)
			{
				if (Position==m_NumElements) break;
				if ((m_pElementList+Position)->Type==12) break;
				if ((m_pElementList+Position)->Type==11) break;
				Position--;
			}
			if (Position<0) {Position=0;is_first=1;}
		}
		else
		{
			int armed=0;
			while (Position>=0)
			{
				if (Position>0)
				{
					if ((m_pElementList+Position-1)->Type==12) {is_first=1;break;}
					else if ((m_pElementList+Position-1)->Type==11) {is_first=1;break;}
					else if ((m_pElementList+Position-1)->Type==2)
					{
						int lvl=GetOperatorLevel((m_pElementList+Position-1)->pElementObject->Data1[0]);
						if (lvl<Level) {is_first=1;break;}
					}
				}


				if (Position<m_NumElements)
				{
					if ((m_pElementList+Position)->Type==12) break;
					else if ((m_pElementList+Position)->Type==11) break;
					else if ((m_pElementList+Position)->Type==2)
					{
						int lvl=GetOperatorLevel((m_pElementList+Position)->pElementObject->Data1[0]);
						if (lvl<=Level) break;
					}
					else if ((m_pElementList+Position)->Type!=2)
					{
						if ((MulLevel<=Level) && (Position==0)) break;
						if ((MulLevel<=Level) && (Position) && ((m_pElementList+Position-1)->Type!=2)) break;
						if ((MulLevel<=Level) && (Position) && ((m_pElementList+Position-1)->Type==2) &&
							(GetOperatorLevel((m_pElementList+Position-1)->pElementObject->Data1[0])<=Level)) break;
					}
				}

				if (Position==m_NumElements) break;

				Position--;
				armed=1;
			}
			if (Position<=0) {Position=0;is_first=1;}
		}

	}

	//now we have starting position of our copy-into point

	int use_dot=0;
	if ((!is_first) && (Position>0))
	{
		//clear garbage - there should be no operator (with lower or equal level)
		//to the left of the inserting position.
		if ((((m_pElementList+Position-1)->Type==11) || ((m_pElementList+Position-1)->Type==12)) &&
			(GetOperatorLevel((char)0xFF)<=Level))
		{
			Position--;
			DeleteElement(Position);
		}
		else if (((m_pElementList+Position-1)->Type==2) && 
			(GetOperatorLevel((m_pElementList+Position-1)->pElementObject->Data1[0])<=Level))
		{
			Position--;
			DeleteElement(Position);
		}
		if (Position==0) is_first=1;
	}
	

	int lvl=Source->FindLowestOperatorLevel(StartPos,EndPos);

	if (lvl==-1) 
	{
		if (((Source->m_pElementList+StartPos)->Type==2) && 
			(GetOperatorLevel((Source->m_pElementList+StartPos)->pElementObject->Data1[0])==PlusLevel))
			lvl=PlusLevel;
		else
			lvl=max(Level,MulLevel);
	}

	if ((lvl<Level) ||
		((lvl==MulLevel) && ((Source->m_pElementList+StartPos)->Type==2) && (GetOperatorLevel((Source->m_pElementList+StartPos)->pElementObject->Data1[0])==PlusLevel)))
	{
		char pt='(';
		if ((StartPos==0) && (EndPos==Source->m_NumElements-1) && (Source->m_ParenthesesFlags) &&
			(Source->m_ParentheseShape)) pt=Source->m_ParentheseShape;
		if (element_type!=(char)0xD7) 			
		{
			if (element_type==(char)0xFF) InsertEmptyElement(Position++,11,0);
			else if (element_type==(char)0xFE) InsertEmptyElement(Position++,12,0);
			else InsertEmptyElement(Position++,2,element_type);
		}
		InsertEmptyElement(Position++,5,pt);
		CExpression *tmp=(CExpression*)((m_pElementList+Position-1)->pElementObject->Expression1);
		for (int kk=StartPos;kk<=EndPos;kk++)
			tmp->InsertElement(Source->m_pElementList+kk,tmp->m_NumElements);
	}
	else
	{
		int pos=StartPos;
		while (1)
		{
			char et,p;
			int l=Source->GetElementLen(pos,EndPos,Level,&et,&p);
			if (l==0) break;
			
			char ch=et;
			if (Level<lvl) ch=element_type;
			if ((Level==PlusLevel) && (element_type!='+'))
			{
				if ((et=='+') &&			 (element_type=='-'))		 ch='-';
				else if ((et=='+') &&		 (element_type==(char)0xB1)) ch=(char)0xB1;
				else if ((et=='+') &&		 (element_type==(char)0xB2)) ch=(char)0xB2;
				else if ((et=='-') &&		 (element_type=='-'))		 ch='+';
				else if ((et=='-') &&		 (element_type==(char)0xB1)) ch=(char)0xB2;
				else if ((et=='-') &&		 (element_type==(char)0xB2)) ch=(char)0xB1;
				else if ((et==(char)0xB1) && (element_type=='-'))		 ch=(char)0xB2;
				else if ((et==(char)0xB1) && (element_type==(char)0xB1)) ch='+';
				else if ((et==(char)0xB1) && (element_type==(char)0xB2)) ch='-';
				else if ((et==(char)0xB2) && (element_type=='-'))		 ch=(char)0xB1;
				else if ((et==(char)0xB2) && (element_type==(char)0xB1)) ch='-'; 
				else if ((et==(char)0xB2) && (element_type==(char)0xB2)) ch='+';
			}
			if ((Level==MulLevel) && (element_type!=(char)0xD7))
			{
				if ((et==(char)0xD7) &&		 (element_type=='/'))		 ch='/';
				else if ((et=='/') &&		 (element_type=='/'))		 ch=(char)0xD7;
			}

			if ((is_first) && (ch=='/'))
			{
				InsertEmptyElement(Position++,1,'1');
				is_first=0;
			}

			if ((p) || (ch!=(char)0xD7))
			{
				if ((!is_first) || ((Level==PlusLevel) && (ch!='+')))
				{
					if (ch==(char)0xFF) InsertEmptyElement(Position++,11,0);
					else if (ch==(char)0xFE) InsertEmptyElement(Position++,12,0);
					else InsertEmptyElement(Position++,2,ch);
				}
			}
			is_first=0;

			for (int kk=pos+p;kk<pos+l;kk++)
				InsertElement(Source->m_pElementList+kk,Position++);

			pos+=l;
			if (pos>EndPos) break;
		}
	}

	return Position;
}

#ifdef PROFILE_ON
DWORD profiler_overall_start;
#endif
int CExpression::PROFILERClear(void)
{
#ifdef PROFILE_ON
	memset(&PROFILER,0,sizeof(PROFILER));
	profiler_overall_start=GetTickCount();
	PROFILE_TIME(&PROFILER.OVERALL);
#endif
	return 0;
}

int CExpression::PROFILEREnd(void)
{
#ifdef PROFILE_ON
	tProfiler *profilerid=&PROFILER.OVERALL;
	DWORD profiler_start=profiler_overall_start;
	tProfiler *profiler_caller=NULL;
	xreturn (0);
#endif
	return 0;
}

//Strikes out (flags) all common factors in two expressions - returns: 0-not all factors striked out; 1-all factors striked out
//For example, expression1: 'abc'; expression2: 'abd' - strikes out factors 'a' and 'b' in both expressions
//This is used when comparing expressions - if all factors are striked out, then these two are equal
//Function doesn't remove stikeout flag after it finishes (to make possible for recursive call)
//Primary caller MUST call 'StrikeoutRemove' after it uses this function to delete strikeout flags
//If the 'PureFactors' structure is given, it is filled (in this case all pure-number factors are striked out)
int CExpression::StrikeoutCommonFactors(int StartPos, int EndPos, int inv, CExpression * Other, int StartPos2, int EndPos2, int inv2, tPureFactors *PureFactors,int UseDeepCalculation)
{
	PROFILE_TIME(&PROFILER.StrikeoutCommonFactors);

	int Level2;
	int Level=FindLowestOperatorLevel(StartPos,EndPos,(char)0xD7);
	tElementStruct *firstElement1=m_pElementList+StartPos;
	tElementStruct *firstElement2;
	if (Other) 
	{
		Level2=Other->FindLowestOperatorLevel(StartPos2,EndPos2,(char)0xD7); 
		firstElement2=Other->m_pElementList+StartPos2;
	}
	else 
		Level2=-1;

	//check for flags 0x04 - if yes, redirect
	if ((Level==PlusLevel) && (firstElement1->IsSelected&0x04))
	{
		CExpression *tmp1=*(CExpression**)&(firstElement1->pElementObject->Data3[0]);
		if (tmp1)
		{
			int rval=tmp1->StrikeoutCommonFactors(0,tmp1->m_NumElements-1,inv,Other,StartPos2,EndPos2,inv2,PureFactors,UseDeepCalculation);
			int all_pures=1;
			tElementStruct *ts=tmp1->m_pElementList;
			int kk;
			for (kk=0;kk<tmp1->m_NumElements;kk++,ts++)
			{
				if ((ts->IsSelected&0x40)==0) break;
				if ((ts->IsSelected&0x20)==0) all_pures=0;
			}
			if (kk==tmp1->m_NumElements)
			{
				for (int kk=StartPos;kk<=EndPos;kk++,firstElement1++) 
					(firstElement1->IsSelected)|=0x40|((all_pures)?0x20:0x00);
			}
			xreturn (rval);
		}
		else 
			xreturn (0);
	}
	if ((Level2==PlusLevel) && (firstElement2->IsSelected&0x04))
	{
		CExpression *tmp1=*(CExpression**)&(firstElement2->pElementObject->Data3[0]);
		if (tmp1)
		{
			int rval=StrikeoutCommonFactors(StartPos,EndPos,inv,tmp1,0,tmp1->m_NumElements-1,inv2,PureFactors,UseDeepCalculation);
			int all_pures=1;
			tElementStruct *ts=tmp1->m_pElementList;
			int kk;
			for (kk=0;kk<tmp1->m_NumElements;kk++,ts++)
			{
				if ((ts->IsSelected&0x40)==0) break;
				if ((ts->IsSelected&0x20)==0) all_pures=0;
			}
			if (kk==tmp1->m_NumElements)
			{
				for (int kk=StartPos2;kk<=EndPos2;kk++,firstElement2++) 
					(firstElement2->IsSelected)|=0x40|((all_pures)?0x20:0x00);
			}
			xreturn (rval);
		}
		else 
			xreturn (0);
	}

	if (UseDeepCalculation)
	{
		//we have to do with expression that are not in factorized form - we will try to factorize
		//them or divide them as polynomes. If we succed, the result will be stored in temporary
		//CExpression variable, and an element that will hold pointer to this variable will be
		//flagged with 0x04 bit.
		if ((Level==PlusLevel) && ((firstElement1->IsSelected&0x44)==0))
		{
			//try to factorize frist expression
			if ((StartPos>0) || (EndPos<m_NumElements-1) || ((m_IsComputed&0x00800000)==0))
			{
				CExpression *tmp1=new CExpression(NULL,NULL,100);
				tElementStruct *ts=firstElement1;
				for (int kk=StartPos;kk<=EndPos;kk++,ts++)
					tmp1->InsertElement(ts,tmp1->m_NumElements);

				tmp1->FactorizeExpression();
				if ((StartPos==0) && (EndPos==m_NumElements-1)) m_IsComputed|=0x00800000;

				Level=tmp1->FindLowestOperatorLevel((char)0xD7);
				if (Level>PlusLevel)
				{
					firstElement1->IsSelected|=0x04;
					*(CExpression**)&(firstElement1->pElementObject->Data3[0])=tmp1;
					xreturn (StrikeoutCommonFactors(StartPos,EndPos,inv,Other,StartPos2,EndPos2,inv2,PureFactors,UseDeepCalculation));
				}
				delete tmp1;
			}
		}
		if ((Level2==PlusLevel) && ((firstElement2->IsSelected&0x44)==0))
		{
			//try to factorize second expression
			if ((StartPos2>0) || (EndPos2<Other->m_NumElements-1) || ((Other->m_IsComputed&0x00800000)==0))
			{
				CExpression *tmp1=new CExpression(NULL,NULL,100);
				tElementStruct *ts=firstElement2;
				for (int kk=StartPos2;kk<=EndPos2;kk++,ts++)
					tmp1->InsertElement(ts,tmp1->m_NumElements);

				tmp1->FactorizeExpression();
				if ((StartPos2==0) && (EndPos2==Other->m_NumElements-1)) Other->m_IsComputed|=0x00800000;

				Level2=tmp1->FindLowestOperatorLevel((char)0xD7);
				if (Level2>PlusLevel)
				{
					firstElement2->IsSelected|=0x04;
					*(CExpression**)&(firstElement2->pElementObject->Data3[0])=tmp1;
					xreturn (StrikeoutCommonFactors(StartPos,EndPos,inv,Other,StartPos2,EndPos2,inv2,PureFactors,UseDeepCalculation));
				}
				delete tmp1;
			}
		}

		if ((Level2==PlusLevel) && ((firstElement2->IsSelected&0x44)==0) &&
			 (Level==PlusLevel) && ((firstElement1->IsSelected&0x44)==0))
		{
			//neither expression can be factorized 
			//we are going to try convert to polynomes and divide
			if (inv==inv2)
			if ((StartPos>0) || (EndPos<m_NumElements-1) || ((m_IsComputed&0x00800000)!=0) ||
				(StartPos2>0) || (EndPos2<Other->m_NumElements-1) || ((Other->m_IsComputed&0x00800000)!=0))
			{
				//first we check if both expressions are the same
				tElementStruct *ts;
				if (CompareExpressions(StartPos,EndPos,Other,StartPos2,EndPos2))
				{
					ts=firstElement1;
					for (int ii=StartPos;ii<=EndPos;ii++,ts++)
						ts->IsSelected|=0x40;
					ts=firstElement2;
					for (int ii=StartPos2;ii<=EndPos2;ii++,ts++)
						ts->IsSelected|=0x40;
					xreturn (1);
				}


				//then check if these two expressions are similar ( A=-B )

				CExpression *res=new CExpression(NULL,NULL,100);
				int rval=0;

				ts=firstElement1;
				int no_first_sign=1;
				for (int ii=StartPos;ii<=EndPos;ii++,ts++)
					if (ts->Type==2)
					{
						char *ch=ts->pElementObject->Data1;
						if ((ii==0) && (GetOperatorLevel(*ch)==PlusLevel)) no_first_sign=0;
						if (*ch=='+') *ch='-';
						else if (*ch=='-') *ch='+';
						else if (*ch==(char)0xB1) *ch=(char)0xB2;
						else if (*ch==(char)0xB2) *ch=(char)0xB1;
					}
				int IsComputedFlags;
				if (no_first_sign) {IsComputedFlags=this->m_IsComputed;InsertEmptyElement(0,2,'-');firstElement1=m_pElementList+StartPos;EndPos++;}
				rval=CompareExpressions(StartPos,EndPos,Other,StartPos2,EndPos2);
				ts=firstElement1;
				for (int ii=StartPos;ii<=EndPos;ii++,ts++)
					if (ts->Type==2)
					{
						char *ch=ts->pElementObject->Data1;
						if (*ch=='+') *ch='-';
						else if (*ch=='-') *ch='+';
						else if (*ch==(char)0xB1) *ch=(char)0xB2;
						else if (*ch==(char)0xB2) *ch=(char)0xB1;
					}
				if (no_first_sign) {DeleteElement(0);EndPos--;this->m_IsComputed=IsComputedFlags;}

				if (rval)
				{
					//yes, A=-B, so we replace the first one with -1, and strikeout the other one
					res->InsertEmptyElement(0,2,'-');
					res->InsertEmptyElement(1,1,'1');
					firstElement1->IsSelected|=0x04;
					*(CExpression**)&(firstElement1->pElementObject->Data3[0])=res;
					ts=firstElement2;
					for (int kk=StartPos2;kk<=EndPos2;kk++,ts++)
						ts->IsSelected|=0x40;
					xreturn (StrikeoutCommonFactors(StartPos,EndPos,inv,Other,StartPos2,EndPos2,inv2,PureFactors,UseDeepCalculation));
				}

				//finally, convert them to polynomes and try to divide

				int is_first_complex=0,is_second_complex=0;
				CExpression *first=new CExpression(NULL,NULL,100);
				ts=firstElement1;

				for (int kk=StartPos;kk<=EndPos;kk++,ts++)
					first->InsertElement(ts,first->m_NumElements);					
				CExpression *second=new CExpression(NULL,NULL,100);
				ts=firstElement2;
				for (int kk=StartPos2;kk<=EndPos2;kk++,ts++)
					second->InsertElement(ts,second->m_NumElements);

				char tmpstr[3];
				tmpstr[0]=ImaginaryUnit;
				tmpstr[1]=0;
				if (first->ContainsVariable(0,first->m_NumElements-1,NULL,0,0,tmpstr,0))
					is_first_complex=1;
				if (second->ContainsVariable(0,second->m_NumElements-1,NULL,0,0,tmpstr,0))
					is_second_complex=1;

				CExpression *variable=new CExpression(NULL,NULL,100);

				rval=0;
				if (!is_second_complex)
				{
					int orderQ=second->Polynomize(variable);
					if ((orderQ>=1) && (orderQ<=first->Polynomize(variable)))
						rval=first->DividePolynome(second,orderQ,res,variable);
				}

				if (rval)
				{
					firstElement1->IsSelected|=0x04;
					*(CExpression**)&(firstElement1->pElementObject->Data3[0])=res;
					ts=firstElement2;
					for (int kk=StartPos2;kk<=EndPos2;kk++,ts++)
						ts->IsSelected|=0x40;
					delete first;
					delete second;
					delete variable;
					xreturn (StrikeoutCommonFactors(StartPos,EndPos,inv,Other,StartPos2,EndPos2,inv2,PureFactors,UseDeepCalculation));
				}
				else
				{
					rval=0;
					if (!is_first_complex)
					{
						variable->Delete();
						int orderQ=first->Polynomize(variable);
						if ((orderQ>=1) && (orderQ<=second->Polynomize(variable)))
							rval=second->DividePolynome(first,orderQ,res,variable);
					}

					if (rval)
					{
						firstElement2->IsSelected|=0x04;
						*(CExpression**)&(firstElement2->pElementObject->Data3[0])=res;
						ts=firstElement1;
						for (int kk=StartPos;kk<=EndPos;kk++,ts++)
							ts->IsSelected|=0x40;
						delete first;
						delete second;
						delete variable;
						xreturn (StrikeoutCommonFactors(StartPos,EndPos,inv,Other,StartPos2,EndPos2,inv2,PureFactors,UseDeepCalculation));

					}
				}

				//polynome division not successfull
				delete first;
				delete second;
				delete res;
				delete variable;
				xreturn (0);
			}
		}
	}




	//jump over +/- sign
	int minus_sign=0,jumpover=0;
	int minus_sign2=0,jumpover2=0;
	if ((Level>=MulLevel) && (firstElement1->Type==2))
	{
		if (firstElement1->pElementObject->Data1[0]=='+') 
		{
			jumpover=1;
			(firstElement1->IsSelected)|=0x60;
		}
		if (firstElement1->pElementObject->Data1[0]=='-') 
		{
			jumpover=1;minus_sign=1;
			if ((PureFactors) && ((firstElement1->IsSelected&0x40)==0))
			{
				PureFactors->N1=-PureFactors->N1;
				(firstElement1->IsSelected)|=0x60;
			}
		}
	}
	if ((Other) && (Level2>=MulLevel) && (firstElement2->Type==2))
	{
		if (firstElement2->pElementObject->Data1[0]=='+') 
		{
			jumpover2=1;
			(firstElement2->IsSelected)|=0x60;
		}
		if (firstElement2->pElementObject->Data1[0]=='-') 
		{
			jumpover2=1;minus_sign2=1;
			if ((PureFactors) && ((firstElement2->IsSelected&0x40)==0))
			{
				PureFactors->N3=-PureFactors->N3;
				(firstElement2->IsSelected)|=0x60;
			}
		}
	}
	if ((minus_sign) && (minus_sign2) && (PureFactors==NULL))
	{
		(firstElement1->IsSelected)|=0x40;
		(firstElement2->IsSelected)|=0x40;
	}



	int pos=StartPos+jumpover;
	while (1)
	{
		char et,p;
		int l;
		int invert=inv;
		if (Level>=MulLevel)
		{
			l=GetElementLen(pos,EndPos,Level,&et,&p);
			if (l==0) break;
			if (et=='/') invert=-invert;
		}
		else
		{
			l=EndPos-StartPos+1;
			et=(char)0xD7;
			p=0;
		}

		firstElement1=m_pElementList+pos+p;
		if ((l-p==1) && ((firstElement1->IsSelected&0x40)==0))
		{
			if (PureFactors)
			{
				double N;
				int prec;
				if (IsPureNumber(pos+p,l-p,&N,&prec))
				{
					if (invert==1) PureFactors->N1*=N; else PureFactors->N2*=N;
					if (prec>PureFactors->prec1) PureFactors->prec1=prec;
					if (firstElement1->Type==4) PureFactors->is_frac1=1;
					for (int kk=pos;kk<pos+l;kk++) ((m_pElementList+kk)->IsSelected)|=0x60;
				}
			}
			else if ( (firstElement1->Type==1) &&
				(*(unsigned short*)(firstElement1->pElementObject->Data1)==0x0031)) //this is "1" string
				for (int kk=pos;kk<pos+l;kk++) ((m_pElementList+kk)->IsSelected)|=0x40;
		}

		int pos2=StartPos2+jumpover2;

		while (1)
		{
			int invert2;
			char et2,p2;
			int l2;
			if (Other)
			{
				invert2=inv2;
				if (Level2>=MulLevel)
				{
					l2=Other->GetElementLen(pos2,EndPos2,Level2,&et2,&p2);
					if (l2==0) break;
					if (et2=='/') invert2=-invert2;
				}
				else
				{
					l2=EndPos2-StartPos2+1;
					et2=(char)0xD7;
					p2=0;
				}

				firstElement2=Other->m_pElementList+pos2+p2;

				if ((l2-p2==1) && ((firstElement2->IsSelected&0x40)==0))
				{
					if (PureFactors)
					{
						double N;
						int prec;
						if (Other->IsPureNumber(pos2+p2,l2-p2,&N,&prec))
						{
							if (invert2==1) PureFactors->N3*=N; else PureFactors->N4*=N;
							if (prec>PureFactors->prec2) PureFactors->prec2=prec;
							if (firstElement2->Type==4) PureFactors->is_frac2=1;
							for (int kk=pos2;kk<pos2+l2;kk++) ((Other->m_pElementList+kk)->IsSelected)|=0x60;
						}
					}
					else if ((firstElement2->Type==1) &&
						(*(unsigned short*)(firstElement2->pElementObject->Data1)==0x0031)) //this is "1" string
						for (int kk=pos2;kk<pos2+l2;kk++) ((Other->m_pElementList+kk)->IsSelected)|=0x40;
				}

				if ((firstElement1->IsSelected&0x40)==0)
				if ((firstElement2->IsSelected&0x40)==0)
				{
					//int fnd=0;
					if ((l-p>1) && (l2-p2>1) && (invert==invert2) && 
						(CompareExpressions(pos+p,pos+l-1,Other,pos2+p2,pos2+l2-1)))
					{
						for (int kk=pos;kk<pos+l;kk++) ((m_pElementList+kk)->IsSelected)|=0x40;
						for (int kk=pos2;kk<pos2+l2;kk++) ((Other->m_pElementList+kk)->IsSelected)|=0x40;
						//fnd=1;
					} 
					else
					{
						int type1=firstElement1->Type;
						int type2=firstElement2->Type;
						if ((invert==invert2) && (l-p==1) && (l2-p2==1) && (type1!=4) && (type1!=5) && (type2!=4) && (type2!=5) &&
							(CompareElement(firstElement1,firstElement2)))
						{
							for (int kk=pos;kk<pos+l;kk++) ((m_pElementList+kk)->IsSelected)|=0x40;
							for (int kk=pos2;kk<pos2+l2;kk++) ((Other->m_pElementList+kk)->IsSelected)|=0x40;
							//fnd=1;
						}
						else
						{
							CExpression *first=NULL;
							CExpression *second=NULL;
							if ((type1==3) && (l-p==1))
								first=(CExpression*)(firstElement1->pElementObject->Expression1);
							if ((type2==3) && (l2-p2==1))
								second=(CExpression*)(firstElement2->pElementObject->Expression1);
							if (((type1==4) || (type1==5)) && (l-p==1)) second=NULL; //we skip if fraction or parenthese
							if (((type2==4) || (type2==5)) && (l2-p2==1)) first=NULL;
							if ((first) || (second))
							{
								int start1,end1,start2,end2;
								if (first) {start1=0;end1=first->m_NumElements-1;} else {first=this;start1=pos+p;end1=pos+l-1;}
								if (second){start2=0;end2=second->m_NumElements-1;}else	{second=Other;start2=pos2+p2;end2=pos2+l2-1;}

								if (first->CompareExpressions(start1,end1,second,start2,end2))
								{
									CExpression *exp1=NULL;
									CExpression *exp2=NULL;
									tPureFactors PF;
									PF.N1=PF.N2=PF.N3=PF.N4=1.0;
									PF.prec1=PF.prec2=0;
									PF.is_frac1=PF.is_frac2=0;
									if (first!=this)  exp1=(CExpression*)(firstElement1->pElementObject->Expression2);
									if (second!=Other) exp2=(CExpression*)(firstElement2->pElementObject->Expression2);

									int rval=0;
									if ((exp1) && (exp2))
									{
										rval=exp1->StrikeoutCommonFactors(0,exp1->m_NumElements-1,1,exp2,0,exp2->m_NumElements-1,1,&PF);
										exp1->StrikeoutRemove(0,exp1->m_NumElements-1);
										exp2->StrikeoutRemove(0,exp2->m_NumElements-1);
									}
									else if (exp1)
									{
										rval=exp1->StrikeoutCommonFactors(0,exp1->m_NumElements-1,1,NULL,0,0,1,&PF);
										exp1->StrikeoutRemove(0,exp1->m_NumElements-1);
									}
									else if (exp2)
									{
										rval=exp2->StrikeoutCommonFactors(0,exp2->m_NumElements-1,1,NULL,0,0,1,&PF);
										exp2->StrikeoutRemove(0,exp2->m_NumElements-1);
										PF.is_frac2=PF.is_frac1;
										PF.prec2=PF.prec1;
										PF.N3=PF.N1;PF.N4=PF.N2;
										PF.is_frac1=0;PF.prec1=0;PF.N1=1.0;PF.N2=1.0;
									}
									
									if (rval)
									{
										double N1t=1.0;
										double N2t=1.0;
										double N3t=1.0;
										double N4t=1.0;
										double *N1=&N1t;
										double *N2=&N2t;
										double *N3=&N3t;
										double *N4=&N4t;
										if (first!=this) 
										{
											N1=(double*)&(firstElement1->pElementObject->Data3[4]);
											N2=(double*)&(firstElement1->pElementObject->Data3[8]);
											if ((firstElement1->IsSelected&0x10)==0) {*N1=PF.N1;*N2=PF.N2;}
										}
										if (second!=Other) 
										{
											N3=(double*)&(firstElement2->pElementObject->Data3[4]);
											N4=(double*)&(firstElement2->pElementObject->Data3[8]);
											if ((firstElement2->IsSelected&0x10)==0) {*N3=PF.N3;*N4=PF.N4;}
										}
										if (*N2<0) {*N2=-*N2;*N1=-*N1;}
										if (*N4<0) {*N4=-*N4;*N3=-*N3;}
										if (invert==-1) *N1=-*N1;
										if (invert2==-1) *N3=-*N3;

										//TODO - vjerojatno treba napraviti da se razlièito
										//ponasa pri skracivanju razlomaka i extrahiranju varijabli
										if ((((*N1)>=0) && ((*N3)>=0)) || (((*N1)<=0) && ((*N3)<=0)))
										{
											if ((second!=Other) && (fabs((*N1)/(*N2))<=fabs((*N3)/(*N4))))
											{
												*N3=(*N3)*(*N2)-(*N1)*(*N4);
												*N4=(*N2)*(*N4);
												*N1=0;
												*N2=1.0;
												if (invert2==-1) *N3=-*N3;
												(firstElement2->IsSelected)|=0x10;
												if (fabs((*N3)/(*N4))<1e-100) 
													for (int kk=pos2;kk<pos2+l2;kk++) 
														((Other->m_pElementList+kk)->IsSelected)|=0x40;
												for (int kk=pos;kk<pos+l;kk++) ((m_pElementList+kk)->IsSelected)|=0x40;
												//fnd=1;
											}
											else if ((first!=this) && (fabs((*N1)/(*N2))>=fabs((*N3)/(*N4))))
											{
												*N1=(*N1)*(*N4)-(*N3)*(*N2);
												*N2=(*N2)*(*N4);
												*N3=0;
												*N4=1.0;
												if (invert==-1) *N1=-*N1;
												(firstElement1->IsSelected)|=0x10;
												if (fabs((*N1)/(*N2))<1e-100) 
													for (int kk=pos;kk<pos+l;kk++) 
														((m_pElementList+kk)->IsSelected)|=0x40;
												for (int kk=pos2;kk<pos2+l2;kk++) ((Other->m_pElementList+kk)->IsSelected)|=0x40;
												//fnd=1;
											}
										}
									}
								}
							}
						}
					}
				}
				if ((firstElement2->IsSelected&0x40)==0)
				{
					if ((Level2>=MulLevel) && (l2-p2==1))
					{
						if ((firstElement2->Type==5) && (invert==invert2))
						{
							CExpression *tmp=(CExpression*)(firstElement2->pElementObject->Expression1);
							StrikeoutCommonFactors(pos+p,pos+l-1,invert,tmp,0,tmp->m_NumElements-1,invert2,PureFactors,UseDeepCalculation);
							int all_pures=1;
							tElementStruct *ts=tmp->m_pElementList;
							int kk;
							for (kk=0;kk<tmp->m_NumElements;kk++,ts++)
							{
								if ((ts->IsSelected&0x40)==0) break;
								if ((ts->IsSelected&0x20)==0) all_pures=0;
							}
							if (kk==tmp->m_NumElements)
							{
								ts=Other->m_pElementList+pos2;
								for (int kk=0;kk<l2;kk++,ts++) (ts->IsSelected)|=0x40|((all_pures)?0x20:0x00);
							}
						}
						if (firstElement2->Type==4)
						{
							if (PureFactors) PureFactors->is_frac2=1;
							CExpression *tmp=(CExpression*)(firstElement2->pElementObject->Expression1);
							CExpression *tmp2=(CExpression*)(firstElement2->pElementObject->Expression2);
							StrikeoutCommonFactors(pos+p,pos+l-1,invert,tmp,0,tmp->m_NumElements-1,invert2,PureFactors,UseDeepCalculation);
							StrikeoutCommonFactors(pos+p,pos+l-1,invert,tmp2,0,tmp2->m_NumElements-1,-invert2,PureFactors,UseDeepCalculation);

							int all_pures=1;
							tElementStruct *ts=tmp->m_pElementList;
							int kk;
							for (kk=0;kk<tmp->m_NumElements;kk++,ts++)
							{
								if ((ts->IsSelected&0x40)==0) break;
								if ((ts->IsSelected&0x20)==0) all_pures=0;
							}
							if (kk==tmp->m_NumElements)
							{
								ts=tmp2->m_pElementList;
								int kk2;
								for (kk2=0;kk2<tmp2->m_NumElements;kk2++,ts++)
								{
									if ((ts->IsSelected&0x40)==0) break;
									if ((ts->IsSelected&0x20)==0) all_pures=0;
								}
								if (kk2==tmp2->m_NumElements)
								{
									ts=Other->m_pElementList+pos2;
									for (int kk=0;kk<l2;kk++,ts++) (ts->IsSelected)|=0x40|((all_pures)?0x20:0x00);
								}
							}
						}
					}
				}
			}
			else
			{
				invert2=1;
				l2=0;
				et2=(char)0xD7;
				p2=0;
			}
			if ((firstElement1->IsSelected&0x40)==0)
			{
				if ((Level>=MulLevel) && (l-p==1))
				{
					if ((firstElement1->Type==5) && (invert==invert2))
					{
						CExpression *tmp=(CExpression*)(firstElement1->pElementObject->Expression1);
						tmp->StrikeoutCommonFactors(0,tmp->m_NumElements-1,invert,Other,pos2+p2,pos2+l2-1,invert2,PureFactors,UseDeepCalculation);
						int all_pures=1;

						tElementStruct *ts=tmp->m_pElementList;
						int kk;
						for (kk=0;kk<tmp->m_NumElements;kk++,ts++)
						{
							if ((ts->IsSelected&0x40)==0) break;
							if ((ts->IsSelected&0x20)==0) all_pures=0;
						}
						if (kk==tmp->m_NumElements)
						{
							ts=m_pElementList+pos;
							for (int kk=0;kk<l;kk++,ts++) (ts->IsSelected)|=0x40|((all_pures)?0x20:0x00);
						}
					}

					if (firstElement1->Type==4)
					{
						if (PureFactors) PureFactors->is_frac1=1;
						CExpression *tmp=(CExpression*)(firstElement1->pElementObject->Expression1);
						CExpression *tmp2=(CExpression*)(firstElement1->pElementObject->Expression2);

						tmp->StrikeoutCommonFactors(0,tmp->m_NumElements-1,invert,Other,pos2+p2,pos2+l2-1,invert2,PureFactors,UseDeepCalculation);
						tmp2->StrikeoutCommonFactors(0,tmp2->m_NumElements-1,-invert,Other,pos2+p2,pos2+l2-1,invert2,PureFactors,UseDeepCalculation);
						
						int all_pures=1;
						tElementStruct *ts=tmp->m_pElementList;
						int kk;
						for (kk=0;kk<tmp->m_NumElements;kk++,ts++)
						{
							if ((ts->IsSelected&0x40)==0) break;
							if ((ts->IsSelected&0x20)==0) all_pures=0;
						}
						if (kk==tmp->m_NumElements)
						{
							ts=tmp2->m_pElementList;
							int kk2;
							for (kk2=0;kk2<tmp2->m_NumElements;kk2++,ts++)
							{
								if ((ts->IsSelected&0x40)==0) break;
								if ((ts->IsSelected&0x20)==0) all_pures=0;
							}
							if (kk2==tmp2->m_NumElements)
							{
								ts=m_pElementList+pos;
								for (int kk=0;kk<l;kk++,ts++) (ts->IsSelected)|=0x40|((all_pures)?0x20:0x00);
							}
						}
					}
				}
			}
			if (Other==NULL) break;
			pos2+=l2;
			if (pos2>EndPos2) break;
		}

		pos+=l;
		if (pos>EndPos) break;
	}


	tElementStruct *ts=m_pElementList+StartPos;
	if (Level>=MulLevel)
	{
		for (int kk=StartPos;kk<=EndPos;kk++,ts++)
			if (((ts->IsSelected&0x40)==0) &&
				((ts->Type!=2) || (GetOperatorLevel(ts->pElementObject->Data1[0])!=MulLevel)))
				xreturn (0);
	}
	else if ((ts->IsSelected&0x40)==0) xreturn (0);

	if (Other)
	{
		ts=Other->m_pElementList+StartPos2;
		if (Level2>=MulLevel)
		{
			for (int kk=StartPos2;kk<=EndPos2;kk++,ts++)
				if (((ts->IsSelected&0x40)==0) &&
					((ts->Type!=2) || (GetOperatorLevel(ts->pElementObject->Data1[0])!=MulLevel)))
					xreturn (0);
		}
		else if ((ts->IsSelected&0x40)==0) xreturn (0);
	}

	xreturn (1);
}

//clears strikeout flags - however check the strikeout flags (according to the test_value)
//to decide wheter the element will actually be removed
int CExpression::StrikeoutRemove(int StartPos, int EndPos, char test_value)
{
	int retval=0;

	PROFILE_TIME(&PROFILER.StrikeoutRemove);
	//test_value -> 0 - only remove strikeout flags
	//              1 - remove every factor that is striked out
	//              2 - only remove factors that are pure number (also delete all strikeout flags)
	//              3 - only remove factors that are not pure numbers (also delete all strikeout flags)


	if ((EndPos<0)|| (EndPos>=m_NumElements)) EndPos=m_NumElements-1;
	if (StartPos<0) StartPos=0;
	if (StartPos>=m_NumElements) xreturn(0);
	tElementStruct *theElement=m_pElementList+StartPos;

	if (theElement->IsSelected&0x04)
	{
		//special flag - we have to redirect
		CExpression *tmp1=*(CExpression**)&(theElement->pElementObject->Data3[0]);
		if (tmp1)
		{
			if (tmp1->StrikeoutRemove(0,tmp1->m_NumElements-1,test_value))
				retval=1;
			if ((test_value==1) || (test_value==3))
			{
				for (int kk=StartPos;kk<=EndPos;kk++)
					DeleteElement(StartPos);
				for (int kk=0;kk<tmp1->m_NumElements;kk++)
					InsertElement(tmp1->m_pElementList+kk,StartPos+kk);
				EndPos=StartPos+tmp1->m_NumElements-1;
			}
			delete tmp1;
		}
	}


	for (int i=StartPos;i<=EndPos;i++)
	{
		if (((test_value==1) && (theElement->IsSelected&0x40)) ||
			 ((test_value==2) && (theElement->IsSelected&0x20)) ||
			 ((test_value==3) && ((theElement->IsSelected&0x20)==0) && (theElement->IsSelected&0x40)))
		{
			DeleteElement(i);
			retval=1;
			i--;
			theElement--;
			EndPos--;
		}
		else
		{
			if ((theElement->IsSelected&0x10) && (theElement->Type==3) && ((test_value==1) || (test_value==3)))
			{
				//this exponent is marked as 'partially striked-out'
				double N1=*(double*)&(theElement->pElementObject->Data3[4]);
				double N2=*(double*)&(theElement->pElementObject->Data3[8]);
				ReduceTwoNumbers(&N1,&N2);
				tPureFactors PF;
				PF.prec1=PF.prec2=0;
				PF.is_frac1=PF.is_frac2=0;
				CExpression *exp=(CExpression*)(theElement->pElementObject->Expression2);
				exp->StrikeoutCommonFactors(0,exp->m_NumElements-1,1,NULL,0,0,1,&PF);
				exp->StrikeoutRemove(0,exp->m_NumElements-1,2);
				int pp=0;
				if ((exp->m_pElementList->Type==2) &&
					(GetOperatorLevel(exp->m_pElementList->pElementObject->Data1[0])==PlusLevel)) 
					pp=1;
				exp->GenerateASCIIFraction(pp,N1,N2,PF.prec1,PF.is_frac1);
				retval=1;
			}
			(theElement->IsSelected)&=0x01;
			if ((theElement->Type==4) || (theElement->Type==5))
			{
				CExpression *E1=(CExpression*)(theElement->pElementObject->Expression1);
				CExpression *E2=(CExpression*)(theElement->pElementObject->Expression2);

				if (E1) if (E1->StrikeoutRemove(0,-1,test_value)) retval=1;
				if (E2) if (E2->StrikeoutRemove(0,-1,test_value)) retval=1;

				if ((theElement->Type==5) && (E1->m_pElementList->Type==0))
				{
					DeleteElement(i);
					i--;
					theElement--;
					EndPos--;
					retval=1;
				}
				else if (theElement->Type==4) 
				{
					if ((E1->m_pElementList->Type==0) && (E2->m_pElementList->Type==0))
					{
						DeleteElement(i);
						i--;
						theElement--;
						EndPos--;
						retval=1;
					}
					else if (E1->m_pElementList->Type==0)
					{
						E1->InsertEmptyElement(0,1,'1');
						retval=1;
					}
					else if (E2->m_pElementList->Type==0)
					{
						E2->InsertEmptyElement(0,1,'1');
						retval=1;
					}
				}
			}
		}
		theElement++;
	}

	if (test_value)
	{
		if ((StartPos==EndPos) && ((m_pElementList+StartPos)->Type==2) &&
			(GetOperatorLevel((m_pElementList+StartPos)->pElementObject->Data1[0])==PlusLevel))
			InsertEmptyElement(StartPos+1,1,'1');

		if ((StartPos==0) && (m_NumElements==1) && (m_pElementList->Type==0))
			InsertEmptyElement(0,1,'1');
	}

	xreturn (retval);
}



// can be called only once, before any symbolic-calculator function is used
int CExpression::InitCalculator(void)
{
	memset(OperatorLevelTable,127,256);
	int i=0;
	while (Operators[i].default_operator)
	{
		int j=0;
		while (Operators[i].operator_list[j])
		{
			OperatorLevelTable[(unsigned char)(Operators[i].operator_list[j])]=i;
			j++;
		}
		if (Operators[i].default_operator=='+') PlusLevel=i;
		if (Operators[i].default_operator==(char)0xD7) MulLevel=i;
		if (Operators[i].default_operator=='=') EqLevel=i;

		i++;
	}

	return 0;
}

// changes the expression so it becomes more beautiful (adds '*' between constants...)
int CExpression::MakeExpressionBeautiful(void)
{
	int retval=0;

	//remove parenthese if the whole expression is inside it: (a+b+c)
	if ((this->m_pPaternalElement==NULL) && (this->m_NumElements==1) && (this->m_pElementList->Type==5) &&
		(m_pElementList->pElementObject->Expression2==NULL) &&
		(((CExpression*)m_pElementList->pElementObject->Expression1)->m_ParentheseShape!='c') && //not for ceiling
		(((CExpression*)m_pElementList->pElementObject->Expression1)->m_ParentheseShape!='f') && //not for floor
		((((CExpression*)m_pElementList->pElementObject->Expression1)->m_ParenthesesFlags&0x1C)==0))
	{
		CExpression *arg=(CExpression*)m_pElementList->pElementObject->Expression1;
		int istable=0;
		for (int j=0;j<arg->m_NumElements;j++)
			if ((arg->m_pElementList+j)->Type>8) {istable=1;break;}
		if (!istable)
		{
			for (int i=0;i<arg->m_NumElements;i++)
				InsertElement(arg->m_pElementList+i,i+1);
			DeleteElement(0);
		}
	}

	//if any single element within parentheses, remove the parentheses
	for (int i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if ((ts->Type==5) && (ts->pElementObject) && (ts->pElementObject->Expression2==NULL) &&
			(((CExpression*)ts->pElementObject->Expression1)->m_NumElements==1) &&
			(((CExpression*)ts->pElementObject->Expression1)->m_ParentheseShape!='c') && //not for ceiling
			(((CExpression*)ts->pElementObject->Expression1)->m_ParentheseShape!='f') && //not for floor
			((((CExpression*)ts->pElementObject->Expression1)->m_ParenthesesFlags&0x1C)==0))
		{
			CExpression *arg=(CExpression*)ts->pElementObject->Expression1;
			int istable=0;
			for (int j=0;j<arg->m_NumElements;j++)
				if ((arg->m_pElementList+j)->Type>8) {istable=1;break;}
			if (!istable)
			{
				InsertElement(((CExpression*)ts->pElementObject->Expression1)->m_pElementList,i);
				DeleteElement(i+1);
			}
		}
	}

	//move constants at the front
	for (int i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;

		if ((ts->Type!=0) && (ts->Type!=11) && (ts->Type!=12) && (ts->Type!=2) && (ts->Type!=1))
		{
			if (ts->pElementObject->Expression1) ((CExpression*)(ts->pElementObject->Expression1))->MakeExpressionBeautiful();
			if (ts->pElementObject->Expression2) ((CExpression*)(ts->pElementObject->Expression2))->MakeExpressionBeautiful();
			if (ts->pElementObject->Expression3) ((CExpression*)(ts->pElementObject->Expression3))->MakeExpressionBeautiful();
		}
		if ((i==0) || 
			((i>0) && ((ts-1)->Type==11)) ||
			((i>0) && ((ts-1)->Type==12)) ||
			((i>0) && ((ts-1)->Type==2) && (GetOperatorLevel((ts-1)->pElementObject->Data1[0])<PlusLevel))) //start of an expression (higher than plus level)
		{
			if ((ts->Type==2) && (ts->pElementObject->Data1[0]=='+'))
			{
				//removes '+' operator when at the beginning (like in 'a=+b' or '+b+a')
				DeleteElement(i);
				i--;
				continue;
			}
			if ((ts->Type==2) && (ts->pElementObject->Data1[0]=='-'))
				if ((m_NumElements>i+1) && ((ts+1)->Type==1)) 
				{
					char et,p;
					if (GetElementLen(i,m_NumElements-1,PlusLevel,&et,&p)==2)
					{
						double N;
						int prec;
						if ((IsPureNumber(i+1,1,&N,&prec)) && (fabs(N)<1e-100))
						{
							//removes '-' operator when expression is '-0'
							DeleteElement(i);
							i--;
							continue;
						}
					}
				}
		}
		if (i==0) continue;

		double N;
		int prec;
		if (IsPureNumber(i,1,&N,&prec))
		if ((i>=m_NumElements-1) || ((ts+1)->Type!=2) || (GetOperatorLevel((ts+1)->pElementObject->Data1[0])<=MulLevel))
		{
			int has_preop=0;
			if (((ts-1)->Type==2) && (GetOperatorLevel((ts-1)->pElementObject->Data1[0])==MulLevel))
			{
				if ((ts-1)->pElementObject->Data1[0]=='/') has_preop=-1; else has_preop=1;
			}

			if (has_preop>=0)
			{
				int j;
				int add_dot=0;
				for (j=i-1;j>=0;j--)
				{
					tElementStruct *ts2=m_pElementList+j;
					if (ts2->Type==11) {break;}
					if (ts2->Type==12) {break;}
					if ((ts2->Type==2) && (GetOperatorLevel(ts2->pElementObject->Data1[0])<MulLevel)) {break;}
					if (/*(ts2->Type==1) &&*/ (IsPureNumber(j,1,&N,&prec))) {add_dot=1;break;}
				}

				j++;

				if (j<i)
				{
					CExpression *tmp=new CExpression(NULL,NULL,100);
					tmp->InsertElement(ts,0);
					InsertElement(tmp->m_pElementList,j);
					delete tmp;
					DeleteElement(i+1);
					if (has_preop) DeleteElement(i);
					retval=1;
				}
				if ((j<=i) && (add_dot)) {InsertEmptyElement(j,2,(char)0xD7);retval=1;}

			}
			else
			{
				int j;
				for (j=i+1;j<m_NumElements;j++)
				{
					tElementStruct *ts2=m_pElementList+j;
					if (ts2->Type==11) {break;}
					if (ts2->Type==12) {break;}
					if ((ts2->Type==2) && (GetOperatorLevel(ts2->pElementObject->Data1[0])<MulLevel)) {break;}
					//if (/*(ts2->Type==1) &&*/ (IsPureNumber(j,1,&N,&prec))) {break;}
				}

				if (j>i-1)
				{
					
					CExpression *tmp=new CExpression(NULL,NULL,100);
					tmp->InsertElement(ts,0);
					InsertElement(tmp->m_pElementList,j);
					delete tmp;
					InsertEmptyElement(j,2,'/');
					DeleteElement(i);
					DeleteElement(i-1);
					//i--;
					retval=1;
				}
			}
		}
	}


	//now check if any summand is zero - if yes,delete it
	int lvl=FindLowestOperatorLevel((char)0xD7);
	if (lvl==PlusLevel)
	{
		int pos=0;
		while (1)
		{
			char et,p;
			int l=GetElementLen(pos,m_NumElements-1,lvl,&et,&p);
			if (l==0) break;

			double N;
			int prec;
			if ((IsPureNumber(pos+p,l-p,&N,&prec)) && (fabs(N)<1e-100))
			{
				RemoveSequence(PlusLevel,pos,pos+l-1);
				l=0;
				retval=1;
			}
			pos+=l;
			if (pos>=m_NumElements) break;
		}
	}

	//check if there is multiplication of a constants with fraction that has constant numerator (like: 2*3/5 )but without multiplication sign in between
	//this is to prevent confustion where the result looks like a mixed fraction
	for (int i=0;i<m_NumElements-1;i++)
	{
		tElementStruct *ts1=m_pElementList+i;
		tElementStruct *ts2=m_pElementList+i+1;

		if ((ts1->Type==1) && (ts2->Type==4) && 
			((i+2==m_NumElements) || ((ts2+1)->Type!=2) || ((ts2+1)->pElementObject->Data1[0]!='!'))) //not a factoriel behind fraction
		{
			double N1,N2;
			int p1,p2;
			if (IsPureNumber(i,1,&N1,&p1)) //only if the first number is an integer
			{
				CExpression *num=((CExpression*)(ts2->pElementObject->Expression1));
				if ((num->m_NumElements>=1) && (num->m_NumElements<=2) && (num->m_pElementList->Type>=1) && (num->m_pElementList->Type<=2) && (num->IsPureNumber(0,num->m_NumElements,&N2,&p2)))
				{
					if (fabs(N1-(int)N1)<1e-100)
					{
						//the first number is an integer so we will multiply and put everything into the numerator
						N1=N1*N2;
						int iii=num->m_NumElements;
						for (int ii=0;ii<iii;ii++)
						num->DeleteElement(0);
						
						num->GenerateASCIINumber(N1,0,0,max(p1,p2),0);
						DeleteElement(i);
						continue;
					}
					else
					{
						//the first number is not an integer, we will put a multiplying dot in between
						InsertEmptyElement(i+1,2,(char)0xD7);
						i++;
						continue;
					}
				}
			}
		}
	}
	

	return retval;
}


//returns 0 if not suitable for computation; 1 - if suitable; 2 - if suitable and only contains pure numbers
//this function MUST NOT change the expression unless the autocorrect is set!
int CExpression::IsSuitableForComputation(int autocorrect)
{
#ifdef TEACHER_VERSION
	if (TheFileType=='r')
	{
		if (TheMathFlags&0x01) return 0;
	}
#endif
	int PrevOperLevel=-1;
	int non_operator_found=0;
	int non_pure_number_found=0;

	int text_var_counter=0;
	int math_var_counter=0;
	//if (m_IsText) return 0;

	for (int i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;

		ts->IsSelected&=0x01;

		if (ts->Type==0) return 0;
		if ((ts->Type!=11) && (ts->Type!=12) && (ts->pElementObject==NULL)) return 0;
		if ((ts->pElementObject) && (ts->pElementObject->m_Text) && (ts->Type!=1)) //we allow some variables as text
			return 0;

		if (ts->Type==1)
		{
			if (ts->pElementObject->m_Text) text_var_counter++; else math_var_counter++;
			if (text_var_counter>8) return 0;

			if (ts->pElementObject->Data1[0]<=32) 
			{
				if (autocorrect) {DeleteElement(i);i--;continue;}
				return 0;
			}
			double N;
			int prec;
			if (!IsPureNumber(i,1,&N,&prec)) non_pure_number_found=1; 

			//check if there are suspicious characters in variable names
			char ch;
			int iii=0;
			while (ch=ts->pElementObject->Data1[iii])
			{
				if ((ch=='+') || (ch=='-') || (ch==(char)0xD7) || (ch=='/') ||
					(ch=='=') || (ch=='<') || (ch=='>')) return 0;
				iii++;
			}
		}

		if (ts->Type==2)
		{
			char ch=ts->pElementObject->Data1[0];
			int lvl=-1;
			if ((ch=='+') || (ch=='-')) lvl=PlusLevel;
			if ((ch=='/') || (ch==(char)0xD7)) lvl=MulLevel;
			if (lvl==-1)
			{
				int k=0;
				while ((lvl==-1) && (Operators[k].default_operator))
				{
					int j=0;
					while (Operators[k].operator_list[j])
					{
						if (Operators[k].operator_list[j]==ch) {lvl=k;break;}
						j++;
					}
					k++;
				}
				if (lvl==-1) return 0; //operator was not found in our list
			}

			if ((lvl==PlusLevel) || (lvl==MulLevel))
			{
				if (PrevOperLevel==lvl) return 0; //not two operators of the plus level nor mul level
				if (i==m_NumElements-1) return 0; //should not end with plus level or mul level operator
			}

			PrevOperLevel=lvl;
		}
		else
			PrevOperLevel=-1;

		if (ts->Type==7) return 0;  //sigma, pi, integral
		if (ts->Type==9) return 0;  //condition list
		if (ts->Type==10) return 0; // condition list

		if ((ts->Type!=0) && (ts->Type!=11) && (ts->Type!=12) && (ts->Type!=2))
		{
			non_operator_found=1;
			if (ts->pElementObject->Expression1) 
			{
				int rv=((CExpression*)(ts->pElementObject->Expression1))->IsSuitableForComputation();
				if (rv==0) return 0;
				if (rv==1) non_pure_number_found=1;
			}
			if (ts->pElementObject->Expression2) 
			{
				int rv=((CExpression*)(ts->pElementObject->Expression2))->IsSuitableForComputation();
				if (rv==0) return 0;
				if (rv==1) non_pure_number_found=1;
			}
			if (ts->pElementObject->Expression3) 
			{
				int rv=((CExpression*)(ts->pElementObject->Expression3))->IsSuitableForComputation();
				if (rv==0) return 0;
				if (rv==1) non_pure_number_found=1;
			}
		}
	}
	if (text_var_counter>math_var_counter) return 0;
	
#ifdef TEACHER_VERSION
	if (TheFileType=='r')
	{
		if (TheMathFlags&0x01) return 0;
		if ((TheMathFlags&0x02) && (non_pure_number_found)) return 0;
	}
#endif
	if (!non_operator_found) return 0;
	return (non_pure_number_found)?1:2;
}

int CExpression::ComputeLog(int Position, char element_type, int ComputationType)
{
	tElementStruct *ts=m_pElementList+Position;
	if (ts->Type!=6) return 0;

	PROFILE_CNT(&PROFILER.ComputeLog);

	int is_log=0;
	int is_ln=0;
	if (strncmp(ts->pElementObject->Data1,"log",3)==0) is_log=1;
	if (strncmp(ts->pElementObject->Data1,"ln",2)==0) is_ln=1;
	if ((is_log==0) && (is_ln==0)) return 0;

	//TODO - logaritam razlomka, logaritam potencije, logaritam korjiena

	CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);
	CExpression *base=(CExpression*)(ts->pElementObject->Expression2);

	if (arg)
	{
		int cnt=0;
		while ((arg->Compute(0,arg->m_NumElements-1,ComputationType)) && (cnt<50)) cnt++;
		if (cnt) return -1;
	}
	if (base)
	{
		int cnt=0;
		while ((base->Compute(0,base->m_NumElements-1,(ComputationType==10)?10:0)) && (cnt<50)) cnt++;
		if (cnt) return -1;
	}
	//logarithm of pure number
	{
		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;
		PF.prec1=0;
		double NN;
		int pr;
		int ret=arg->StrikeoutCommonFactors(0,arg->m_NumElements-1,1,NULL,0,0,1,&PF);
		arg->StrikeoutRemove(0,arg->m_NumElements-1);
		//if (arg->IsPureNumber(0,arg->m_NumElements,&NN,&pr))
		if (ret)
		{
			//logarithm of 1
			NN=PF.N1/PF.N2;
			pr=PF.prec1;
			if (fabs(NN-1.0)<1e-100)
			{
				DeleteElement(Position);
				InsertEmptyElement(Position,1,'0');
				return 1;
			}
		
			if (NN>0)
			{
				double baseN;
				int base_prec;
				if ((base==NULL) || (base->IsPureNumber(0,base->m_NumElements,&baseN,&base_prec)))
				{
					if ((base==NULL) && (is_log)) NN=log10(NN);
					if ((base==NULL) && (is_ln)) NN=log(NN);
					if (base) NN=log(NN)/log(baseN);

					//calculating log that gives not very round result
					if ((fabs(NN*1000-(long long)(NN*1000))<1e-100) || (ComputationType==2) || (ComputationType==10))
					{
						DeleteElement(Position);
						if (fabs(NN-(long long)NN)>1e-100) pr++;
						if (fabs(NN*10-(long long)(NN*10))>1e-100) pr++;
						GenerateASCIINumber(NN,(long long)(NN+((NN>0)?0.01:-0.01)),(fabs(NN-(long long)NN)<1e-100)?1:0,pr,Position);
						return 1;
					}
				}
			}
		}
	}



	if (ComputationType==2) return 0;
	if (ComputationType==3) return 0;

	//make blind compare of logharitm base and argument
	if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==3))
	{
		CExpression *a=(CExpression*)((arg->m_pElementList)->pElementObject->Expression1);
		CExpression *e=(CExpression*)((arg->m_pElementList)->pElementObject->Expression2);
		if (((base) && (base->CompareExpressions(0,base->m_NumElements-1,a,0,a->m_NumElements-1))) ||
			((is_log) && (a->m_NumElements==1) && (a->m_pElementList->Type==1) && (strcmp(a->m_pElementList->pElementObject->Data1,"10")==0)) ||
			((is_ln) && (a->m_NumElements==1) && (a->m_pElementList->Type==1) && (strcmp(a->m_pElementList->pElementObject->Data1,"e")==0) && ((a->m_pElementList->pElementObject->Data2[0]&0xE0)!=0x60)))
		{
			InsertEmptyElement(Position,5,'(');
			a=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
			a->CopyExpression(e,0);a->m_ParenthesesFlags=0x02;
			DeleteElement(Position+1);
			return 1;
		}
	}
	if (((base) && (base->CompareExpressions(0,base->m_NumElements-1,arg,0,arg->m_NumElements-1))) ||
		((is_log) && (arg->m_NumElements==1) && (arg->m_pElementList->Type==1) && (strcmp(arg->m_pElementList->pElementObject->Data1,"10")==0)) ||
		((is_ln) && (arg->m_NumElements==1) && (arg->m_pElementList->Type==1) && (strcmp(arg->m_pElementList->pElementObject->Data1,"e")==0) && ((arg->m_pElementList->pElementObject->Data2[0]&0xE0)!=0x60)))
	{
		DeleteElement(Position);
		InsertEmptyElement(Position,1,'1');
		return 1;
	}

	int Level=arg->FindLowestOperatorLevel((char)0xD7);
	if ((Level==MulLevel) && (ComputationType==0))
	{
		int retval=0;

		//prepare sturcture that will hold list of all variables in this expression
		tVariableList *VarList;
		int summand_no;
		VarList=(tVariableList*)arg->GenerateVariableList(0,arg->m_NumElements-1,&summand_no);

		/*VarList=(tVariableList*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,sizeof(tVariableList));
		for (int i=0;i<MAX_SUMMANDS;i++) VarList->Constants[i].N1=VarList->Constants[i].N2=1.0;

		char has_sign=0;
		if ((arg->m_pElementList->Type==2) && (GetOperatorLevel(arg->m_pElementList->pElementObject->Data1[0])==PlusLevel))
			has_sign=arg->m_pElementList->pElementObject->Data1[0];

		//creating the varible list
		ExtractVariablesMode=1;
		arg->ExtractVariables((has_sign)?1:0,arg->m_NumElements-1,1.0,0,VarList);
		ExtractVariablesMode=0;*/

		CExpression *solution=NULL;
		if (VarList)
		if ((VarList->NumVariables>1) ||
			((VarList->NumVariables==1) && ((fabs(VarList->Constants[0].N1-1.0)>1e-100) || (fabs(VarList->Constants[0].N2-1.0)>1e-100))))
		{
			InsertEmptyElement(Position+1,5,'(');
			solution=(CExpression*)((m_pElementList+Position+1)->pElementObject->Expression1);

			for (int i=-1;i<VarList->NumVariables;i++)
			{
				if (i==-1)
				{
					//adding the constant
				
					if ((fabs(VarList->Constants[0].N1-1.0)<1e-100) && (fabs(VarList->Constants[0].N2-1.0)<1e-100)) continue;
					double N=VarList->Constants[0].N1/VarList->Constants[0].N2;

					if (base)
						solution->InsertEmptyElement(solution->m_NumElements,6,18); //log10
					else
						solution->InsertEmptyElement(solution->m_NumElements,6,19); //log
					tElementStruct *t=solution->m_pElementList+solution->m_NumElements-1;
					tElementStruct *t2=m_pElementList+Position;

					memcpy(t->pElementObject->Data1,t2->pElementObject->Data1,4);
					memcpy(t->pElementObject->Data2,t2->pElementObject->Data2,4);
					if (base)
					{
						CExpression *b=(CExpression*)(t->pElementObject->Expression2);
						b->CopyExpression(base,0);
					}
					CExpression *a=(CExpression*)(t->pElementObject->Expression1);

					a->GenerateASCIINumber(N,(long long)(N+((N>0)?0.01:-0.01)),(fabs(N-(long long)N)<1e-100)?1:0,VarList->Constants[0].prec,0);
					
					continue;
				}

				double x=VarList->Variables[i].summand[0].dorder;

				if ((solution->m_pElementList->Type) || (x<0))
				{
					solution->InsertEmptyElement(solution->m_NumElements,2,(x<0)?'-':'+');
				}

				int anything_added=0;
				x=fabs(x);
				if (fabs(x-1.0)>1e-100)
				{
					int prec=0;
					double xx=x;
					while (fabs(xx-(long long)xx)>1e-100) {prec++;xx*=10;if (prec>8) break;}
					int pp=solution->m_NumElements;
					if (solution->m_pElementList->Type==0) pp=0;
					solution->GenerateASCIINumber(x,(long long)(x+((x>0)?0.01:-0.01)),(fabs(x-(long long)x)<1e-100)?1:0,prec,pp);
					anything_added=1;
				}

				if (VarList->Variables[i].exponent)
				{
					solution->InsertSequence((char)0xD7,solution->m_NumElements,VarList->Variables[i].exponent,0,VarList->Variables[i].exponent->m_NumElements-1);
					anything_added=1;
				}

				CExpression *var=VarList->Variables[i].variable;
				int varlen=VarList->Variables[i].len;
				int varpos=VarList->Variables[i].pos;

				int add_log=1;

				if ((base==NULL) && (varlen==1) && (is_ln) &&
					((var->m_pElementList+varpos)->Type==1) && 
					(*(unsigned short*)((var->m_pElementList+varpos)->pElementObject->Data1)==0x0065) && //this is "e" string
					//(strcmp((var->m_pElementList+varpos)->pElementObject->Data1,"e")==0) &&
					(((var->m_pElementList+varpos)->pElementObject->Data2[0]&0xE0)!=0x60))
					add_log=0;

				
				if ((base==NULL) && (is_log))
				{
					double N;
					int prec;
					if ((var->IsPureNumber(varpos,varlen,&N,&prec)) && (fabs(N-10.0)<1e-100))
						add_log=0;
				}

				if ((base) && (base->CompareExpressions(0,base->m_NumElements-1,var,varpos,varpos+varlen-1)))
					add_log=0;

				if (add_log)
				{
					if (base)
						solution->InsertEmptyElement(solution->m_NumElements,6,18); //log10
					else
						solution->InsertEmptyElement(solution->m_NumElements,6,19); //log
					tElementStruct *t=solution->m_pElementList+solution->m_NumElements-1;
					tElementStruct *t2=m_pElementList+Position;

					memcpy(t->pElementObject->Data1,t2->pElementObject->Data1,4);
					memcpy(t->pElementObject->Data2,t2->pElementObject->Data2,4);
					if (base)
					{
						CExpression *b=(CExpression*)(t->pElementObject->Expression2);
						b->CopyExpression(base,0);
					}
					CExpression *a=(CExpression*)(t->pElementObject->Expression1);


					for (int k=VarList->Variables[i].pos;k<VarList->Variables[i].pos+VarList->Variables[i].len;k++)
						a->InsertElement(VarList->Variables[i].variable->m_pElementList+k,a->m_NumElements);

				}
				else if (!anything_added)
				{
					solution->InsertEmptyElement(solution->m_NumElements,1,'1');
				}

			}	
		}

		//delete all temporary created objects
		arg->FreeVariableList(VarList);
		/*for (int i=0;i<MAX_VARIABLES;i++)
			if (VarList->Variables[i].exponent)
				delete VarList->Variables[i].exponent;
		HeapFree(ProcessHeap,0,VarList);*/

		if (solution)
		{
			retval=1;
			DeleteElement(Position);
		}
		if (retval) return retval;

	}


	return 0;
}

int CExpression::ContainsVariable(int StartPos, int EndPos, CExpression * variable, int VarPos,int VarLen, char *alternative_variable,char is_greek)
{
	if ((variable==NULL) && (alternative_variable==NULL)) return 0;
	if (StartPos<0) return 0;
	if (EndPos<0) return 0;
	if (EndPos<StartPos) return 0;
	if (EndPos>=m_NumElements) return 0;
	if ((variable) && (VarPos<0)) return 0;
	if ((variable) && (VarPos+VarLen>variable->m_NumElements)) return 0;
	if ((variable) && (VarLen==0) && ((m_pElementList->pElementObject+VarPos)->Data1[0]<='9')) return 0;

	for (int i=StartPos;i<=EndPos;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if ((ts->Type==2) || (ts->Type==11) || (ts->Type==12) || (ts->Type==0)) continue;

		if (variable)
		{
			if ((VarLen==1) && ((variable->m_pElementList+VarPos)->Type==1))
			{
				if (CompareExpressions(i,i,variable,VarPos,VarPos)) return 1;
			}
			else
			{
				if (ts->Type==1)
				{
					double N;
					int prec;
					if (!IsPureNumber(i,1,&N,&prec))
						if (variable->ContainsVariable(VarPos,VarPos+VarLen-1,this,i,1))
							return 1;
				}
			}
		}
		else if (ts->Type==1)
		{
			if ((strcmp(ts->pElementObject->Data1,alternative_variable)==0) &&
				((ts->pElementObject->m_VMods)==0) &&
				((((ts->pElementObject->Data2[0]&0xE0)!=0x60) && (!is_greek)) ||
				 (((ts->pElementObject->Data2[0]&0xE0)==0x60) && (is_greek))))
			{
				return 1;
			}
		}

		if (ts->pElementObject->Expression1)
		{
			if (((CExpression*)(ts->pElementObject->Expression1))->ContainsVariable(0,((CExpression*)(ts->pElementObject->Expression1))->m_NumElements-1,variable,VarPos,VarLen,alternative_variable,is_greek)) 
				return 1;
		}
		if (ts->pElementObject->Expression2)
		{
			if (((CExpression*)(ts->pElementObject->Expression2))->ContainsVariable(0,((CExpression*)(ts->pElementObject->Expression2))->m_NumElements-1,variable,VarPos,VarLen,alternative_variable,is_greek)) 
				return 1;
		}
		if (ts->pElementObject->Expression3)
		{
			if (((CExpression*)(ts->pElementObject->Expression3))->ContainsVariable(0,((CExpression*)(ts->pElementObject->Expression3))->m_NumElements-1,variable,VarPos,VarLen,alternative_variable,is_greek)) 
				return 1;
		}
	}

	return 0;
}

int CExpression::ExtractVariable(CExpression* variable, int VarPos, int VarLen, int ComputationLevel)
{

	//first check if the level is 'equality'
	int lvl=this->FindLowestOperatorLevel();
	if (lvl!=EqLevel) return 0;

	int Start1;
	int End1;
	int Start2;
	int End2;

	//now find the first part of the equation (Start1 ... End1)
	char et,p;
	int l=GetElementLen(0,m_NumElements-1,EqLevel,&et,&p);
	Start1=p;
	End1=l-1;
	if (End1>=m_NumElements) return 0;

	//find the last part of the equation (Start2 ... End2)
	int pos=l;
	while (1)
	{
		l=GetElementLen(pos,m_NumElements-1,EqLevel,&et,&p);
		if (l==0) return 0;

		Start2=pos+p;
		End2=pos+l-1;

		pos+=l;
		if (pos>m_NumElements-1) break;
	}

	if (ComputationLevel<1) ComputationLevel=1;

	if (ComputationLevel==1)  //first level handling - knowns to the right, unknowns to the left
	{		
		if (Start2-1>End1+1)
		{
			//there are several equations 'exp1=exp2=exp3'
			
			char c=(m_pElementList+End1+1)->pElementObject->Data1[0];
			for (int i=End1+1;i<Start2;i++)
			{
				if (((m_pElementList+i)->Type==2) && (GetOperatorLevel((m_pElementList+i)->pElementObject->Data1[0])==EqLevel))
				{
					const char equality[10][10]={
						//               non-eqaul   <=            <<         >=              >>        approx.
						{0,         '=',(char)0xB9,(char)0xA3,'<',(char)0x01,(char)0xB3,'>',(char)0x02,(char)0xBB,},
						{'=',       0,  1,         1,         1,  1,         1,         1,  1,         1},
						{(char)0xB9,0,  0,         0,         0,  0,         0,         0,  0,         0},
						{(char)0xA3,0,  1,         0,         1,  1,         2,         2,  2,         0},
						{'<',       0,  1,         0,         0,  1,         2,         2,  2,         0},
						{(char)0x01,0,  1,         0,         0,  0,         2,         2,  2,         0},
						{(char)0xB3,0,  1,         2,         2,  2,         0,         1,  1,         0},
						{'>',       0,  1,         2,         2,  2,         0,         0,  1,         0},
						{(char)0x02,0,  1,         2,         2,  2,         0,         0,  0,         0},
						{(char)0xBB,0,  1,         1,         1,  1,         1,         1,  1,         0}
					};
					char c2=(m_pElementList+i)->pElementObject->Data1[0];
					int l=1;
					while (l<10) 
						if (equality[l++][0]==c) break;
					int k=1;
					while (k<10)
						if (equality[0][k++]==c2) break;
					if ((k<10) && (l<10))
					{
						if (equality[k][l]==1) c=c2;
						if (equality[k][l]==2) return 0;
					}
				}
			}
			for (int i=End1+1;i<Start2;i++)
			{
				DeleteElement(End1+1);
			}

			InsertEmptyElement(End1+1,2,c);
			return 1;
		}


		//now we have only the simple equations A=B (or A<B or A<<B or A>C...)

		//go through all summands and calculate ones that contain the given variable

		int lvl1=FindLowestOperatorLevel(Start1,End1,'+');
		int lvl2=FindLowestOperatorLevel(Start2,End2,'+');

		if (lvl1>=PlusLevel)
		{
			//move knowns to right, and unknowns to left
			int pos=Start1;
			if ((End1>Start1) || (m_pElementList->Type!=1) || (strcmp(m_pElementList->pElementObject->Data1,"0")))
			while (1)
			{
				char p,et;
				int l=GetElementLen(pos,End1,PlusLevel,&et,&p);
				if (l==0) return 0;

				if (!ContainsVariable(pos+p,pos+l-1,variable,VarPos,VarLen))
				{
					if (et=='+') et='-';
					else if (et=='-') et='+';
					else if (et==(char)0xB2) et=(char)0xB1;
					else if (et==(char)0xB1) et=(char)0xB2;

					CExpression *tmp=new CExpression(NULL,NULL,100);
					tmp->InsertEmptyElement(0,2,et);

					for (int ii=pos+p;ii<pos+l;ii++)
					{
						tmp->InsertElement(m_pElementList+ii,tmp->m_NumElements);
					}
					for (int ii=pos;ii<pos+l;ii++)
						{DeleteElement(pos);End1--;}
					if (End1<0) InsertEmptyElement(0,1,'0');

					double N;
					int prec;
					if ((!tmp->IsPureNumber(0,tmp->m_NumElements,&N,&prec)) || (fabs(N)>1e-100))
						for (int ii=0;ii<tmp->m_NumElements;ii++)
							InsertElement(tmp->m_pElementList+ii,m_NumElements);

					delete tmp;
					return 1;
				}
				pos+=l;
				if (pos>End1) break;
			}
		}

		if (lvl2>=PlusLevel)
		{

			int pos=Start2;
			if ((End2>Start2) || ((m_pElementList+Start2)->Type!=1) || (strcmp((m_pElementList+Start2)->pElementObject->Data1,"0")))
			while (1)
			{
				char p,et;
				int l=GetElementLen(pos,End2,PlusLevel,&et,&p);
				if (l==0) return 0;

				if (ContainsVariable(pos+p,pos+l-1,variable,VarPos,VarLen))
				{
					if (et=='+') et='-';
					else if (et=='-') et='+';
					else if (et==(char)0xB2) et=(char)0xB1;
					else if (et==(char)0xB1) et=(char)0xB2;
					
					CExpression *tmp=new CExpression(NULL,NULL,100);
					tmp->InsertEmptyElement(0,2,et);

					for (int ii=pos+p;ii<pos+l;ii++)
					{
						tmp->InsertElement(m_pElementList+ii,tmp->m_NumElements);
					}
					for (int ii=pos;ii<pos+l;ii++)
						{DeleteElement(pos);End2--;}
					if (End2<Start2) InsertEmptyElement(Start2,1,'0');

					double N;
					int prec;
					if ((!tmp->IsPureNumber(0,tmp->m_NumElements,&N,&prec)) || (fabs(N)>1e-100))
						for (int ii=0;ii<tmp->m_NumElements;ii++)
							InsertElement(tmp->m_pElementList+ii,End1+1+ii);

					delete tmp;
					return 1;
				}
				pos+=l;
				if (pos>End2) break;
			}
		}

		//still here? - three is no more level 1 operations, increase levele to level 2
		return 2;
	}



	if (ComputationLevel==2) //the second level - divide
	{
		int lvl1=FindLowestOperatorLevel(Start1,End1,(char)0xD7);

		if (lvl1>=MulLevel)
		{
			int found_any=0;

			//prepare sturcture that will hold list of all variables in this expression
			tVariableList *VarList;
			int summand_no;
			VarList=(tVariableList*)this->GenerateVariableList(Start1,End1,&summand_no);

			if ((VarList) && (summand_no==1))
			{
				for (int i=0;i<VarList->NumVariables;i++)
				{
					VarList->Variables[i].summand[1]=VarList->Variables[i].summand[0];
					VarList->Variables[i].summand[2]=VarList->Variables[i].summand[0];
					int contains_variable=0;
					if ((VarList->Variables[i].variable->ContainsVariable(VarList->Variables[i].pos,VarList->Variables[i].pos+VarList->Variables[i].len-1,variable,VarPos,VarLen)) ||
						((VarList->Variables[i].exponent) && (VarList->Variables[i].exponent->ContainsVariable(0,VarList->Variables[i].exponent->m_NumElements-1,variable,VarPos,VarLen))))
						contains_variable=1;
					if ((contains_variable) && (VarList->Variables[i].summand[2].dorder>0))
					{
						VarList->Variables[i].summand[2].dorder=0;
					}
					else
					{
						VarList->Variables[i].summand[2].dorder=-VarList->Variables[i].summand[2].dorder;
						VarList->Variables[i].summand[2].style|=0x01;
						VarList->Variables[i].summand[1].dorder=0;
						found_any|=1;
						if (contains_variable) found_any|=2;
					}
				}

				VarList->Constants[2].N1=VarList->Constants[0].N2;
				VarList->Constants[2].N2=VarList->Constants[0].N1;

				if (fabs(VarList->Constants[0].N1/VarList->Constants[0].N2-1.0)>1e-100)
					found_any|=1;

				if (found_any)
				{
					CExpression *tmp=new CExpression(NULL,NULL,100);
					tmp->InsertElement(m_pElementList+End1+1,0);
					tmp->InsertEmptyElement(1,5,'(');
					CExpression *a=(CExpression*)((tmp->m_pElementList+1)->pElementObject->Expression1);

					for (int i=Start2;i<=End2;i++)
						a->InsertElement(m_pElementList+i,a->m_NumElements);

					tmp->SynthetizeExpression(1,VarList,2);

					tmp->SynthetizeExpression(0,VarList,1);

					CopyExpression(tmp,0);
					delete tmp;
				}

			}

			//delete all temporary created objects
			this->FreeVariableList(VarList);

			if (found_any&0x02) return 1;
			if (found_any) return 2;
		}


		//still here - go to third level
		return 3;
	}



	if ((ComputationLevel==3) || (ComputationLevel==4))//the third level - inverse functions
	{
		//take care about leading sign
		if (((m_pElementList+Start1)->Type==2) && ((m_pElementList+Start1)->pElementObject->Data1[0]=='+'))
		{
			DeleteElement(Start1);
			return 3;
		}
		if (((m_pElementList+Start1)->Type==2) && ((m_pElementList+Start1)->pElementObject->Data1[0]=='-'))
		{
			InsertEmptyElement(Start2,5,'(');
			CExpression *tmp=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
			for (int ii=Start2+1;ii<=End2+1;ii++)
			{
				tmp->InsertElement(m_pElementList+Start2+1,tmp->m_NumElements);
				DeleteElement(Start2+1);
			}
			InsertEmptyElement(Start2,2,'-');

			for (int ii=Start1;ii<=End1;ii++)
			{
				if ((m_pElementList+ii)->Type==2)
				{
					char *ch=(m_pElementList+ii)->pElementObject->Data1;
					if (*ch=='+') *ch='-';
					else if (*ch=='-') *ch='+';
					else if (*ch==(char)0xB1) *ch=(char)0xB2;
					else if (*ch==(char)0xB2) *ch=(char)0xB1;
				}
			}
			return 3;
		}




		//check if there is only single function at the left side
		if (Start1==End1)
		{
			tElementStruct *ts=m_pElementList+Start1;

			if (ts->Type==6) //logarithm
			{
				int is_log=0;
				if (strcmp(ts->pElementObject->Data1,"log")==0) is_log=1;
				if (strcmp(ts->pElementObject->Data1,"ln")==0) is_log=2;
				if (is_log)
				{
					CExpression *b=(CExpression*)(ts->pElementObject->Expression2);
					CExpression *a=(CExpression*)(ts->pElementObject->Expression1);
					if ((a->ContainsVariable(0,a->m_NumElements-1,variable,VarPos,VarLen)) &&
						((b==NULL) || (!b->ContainsVariable(0,b->m_NumElements-1,variable,VarPos,VarLen))))
					{
						if (ComputationLevel==3) goto extract_variable_midstep_exit;

						if (b)
							InsertEmptyElement(Start2,3,0);
						else if (is_log==2)
							InsertEmptyElement(Start2,3,4);
						else
							InsertEmptyElement(Start2,3,5);
						CExpression *aa=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
						CExpression *ee=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression2);
						if (b) aa->CopyExpression(b,0);

						for (int ii=Start2+1;ii<=End2+1;ii++)
						{
							ee->InsertElement(m_pElementList+Start2+1,ee->m_NumElements);
							DeleteElement(Start2+1);
						}
						for (int ii=0;ii<a->m_NumElements;ii++)
							InsertElement(a->m_pElementList+ii,Start1+ii+1);
						DeleteElement(Start1);
						return 1;

					}
				}
			}

			if (ts->Type==8) //root
			{
				CExpression *b=(CExpression*)(ts->pElementObject->Expression2);
				CExpression *a=(CExpression*)(ts->pElementObject->Expression1);
				if ((a->ContainsVariable(0,a->m_NumElements-1,variable,VarPos,VarLen)) &&
					((b==NULL) || (!b->ContainsVariable(0,b->m_NumElements-1,variable,VarPos,VarLen))))
				{
					if (ComputationLevel==3) goto extract_variable_midstep_exit;

					InsertEmptyElement(Start2,3,0);
					CExpression *aa=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
					CExpression *ee=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression2);
					if (b==NULL)
						ee->InsertEmptyElement(0,1,'2');
					else
						ee->CopyExpression(b,0);

					for (int ii=Start2+1;ii<=End2+1;ii++)
					{
						aa->InsertElement(m_pElementList+Start2+1,aa->m_NumElements);
						DeleteElement(Start2+1);
					}
					for (int ii=0;ii<a->m_NumElements;ii++)
						InsertElement(a->m_pElementList+ii,Start1+ii+1);
					DeleteElement(Start1);
					return 1;

				}


			}
			if (ts->Type==4) //fraction
			{
				CExpression *d=(CExpression*)(ts->pElementObject->Expression2);
				CExpression *n=(CExpression*)(ts->pElementObject->Expression1);

				//variable is in denominator
				if ((d->ContainsVariable(0,d->m_NumElements-1,variable,VarPos,VarLen)) &&
					(!n->ContainsVariable(0,n->m_NumElements-1,variable,VarPos,VarLen)))
				{
					if (ComputationLevel==3) goto extract_variable_midstep_exit;

					InsertEmptyElement(Start2,4,0);
					CExpression *nn=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
					CExpression *dd=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression2);

					for (int ii=Start2+1;ii<=End2+1;ii++)
					{
						dd->InsertElement(m_pElementList+Start2+1,dd->m_NumElements);
						DeleteElement(Start2+1);
					}
					nn->CopyExpression(n,0);
					for (int ii=0;ii<d->m_NumElements;ii++)
						InsertElement(d->m_pElementList+ii,Start1+ii+1);
					DeleteElement(Start1);
					return 1;

				}
			}

			if (ts->Type==3) //exponent
			{
				CExpression *e=(CExpression*)(ts->pElementObject->Expression2);
				CExpression *a=(CExpression*)(ts->pElementObject->Expression1);

				if (e->ContainsVariable(0,a->m_NumElements-1,variable,VarPos,VarLen))
				{
					if (ComputationLevel==3) goto extract_variable_midstep_exit;

					int p;
					double N;
					int type=18;
					if ((a->IsPureNumber(0,a->m_NumElements,&N,&p)) && (fabs(N-10.0)<1e-100))
						type=19;
					if ((a->m_NumElements==1) && (a->m_pElementList->Type==1) && 
						(strcmp(a->m_pElementList->pElementObject->Data1,"e")==0) &&
						((a->m_pElementList->pElementObject->Data2[0]&0xE0)!=0x60))
						type=17;

					InsertEmptyElement(Start2,6,type);
					CExpression *tmp=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
					for (int ii=Start2+1;ii<=End2+1;ii++)
					{
						tmp->InsertElement(m_pElementList+Start2+1,tmp->m_NumElements);
						DeleteElement(Start2+1);
					}
					if (type==18)
					{
						CExpression *b=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression2);
						b->CopyExpression(a,0);
					}
					InsertEmptyElement(Start1,6,type);
					if (type==18)
					{
						CExpression *b=(CExpression*)((m_pElementList+Start1)->pElementObject->Expression2);
						b->CopyExpression(a,0);
					}
					tmp=(CExpression*)((m_pElementList+Start1)->pElementObject->Expression1);
					for (int ii=Start1+1;ii<=End1+1;ii++)
					{
						tmp->InsertElement(m_pElementList+Start1+1,tmp->m_NumElements);
						DeleteElement(Start1+1);
					}

					return 1;
				}
				if (a->ContainsVariable(0,a->m_NumElements-1,variable,VarPos,VarLen))
				{
					//if exponent is negative ( a^(-b) )
					if (e->FindLowestOperatorLevel((char)0xD7)==MulLevel)
					{
						if ((e->m_pElementList->Type==2) && (e->m_pElementList->pElementObject->Data1[0]=='-'))
						{
							if (ComputationLevel==3) goto extract_variable_midstep_exit;

							e->DeleteElement(0);
							InsertEmptyElement(Start2,4,0);
							CExpression *n=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
							CExpression *d=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression2);
							n->InsertEmptyElement(0,1,'1');
							for (int ii=Start2+1;ii<=End2+1;ii++)
							{
								d->InsertElement(m_pElementList+Start2+1,d->m_NumElements);
								DeleteElement(Start2+1);
							}
							return 1;
						}
					}

					int p;
					double N;
					if ((e->IsPureNumber(0,e->m_NumElements,&N,&p)) && (N>0) &&
						(fabs(N-(long long)N)<1e-100))
					{
						if (ComputationLevel==3) goto extract_variable_midstep_exit;

						if (fabs(N-2.0)<1e-100)
							InsertEmptyElement(Start2,8,1);
						else
						{
							InsertEmptyElement(Start2,8,0);
							((CExpression*)((m_pElementList+Start2)->pElementObject->Expression2))->CopyExpression(e,0);
						}
						CExpression *t=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
						for (int ii=Start2+1;ii<=End2+1;ii++)
						{
							t->InsertElement(m_pElementList+Start2+1,t->m_NumElements);
							DeleteElement(Start2+1);
						}
						for (int ii=0;ii<a->m_NumElements;ii++)
							InsertElement(a->m_pElementList+ii,Start1+ii+1);
						DeleteElement(Start1);
						return 1;

					}
					else
					{
						if (ComputationLevel==3) goto extract_variable_midstep_exit;

						InsertEmptyElement(Start2,3,0);
						CExpression *aa=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression1);
						CExpression *ee=(CExpression*)((m_pElementList+Start2)->pElementObject->Expression2);
						ee->InsertEmptyElement(0,4,0);
						CExpression *n=(CExpression*)((ee->m_pElementList)->pElementObject->Expression1);
						CExpression *d=(CExpression*)((ee->m_pElementList)->pElementObject->Expression2);
						n->InsertEmptyElement(0,1,'1');
						d->CopyExpression(e,0);

						for (int ii=Start2+1;ii<=End2+1;ii++)
						{
							aa->InsertElement(m_pElementList+Start2+1,aa->m_NumElements);
							DeleteElement(Start2+1);
						}
						for (int ii=0;ii<a->m_NumElements;ii++)
							InsertElement(a->m_pElementList+ii,Start1+ii+1);
						DeleteElement(Start1);
						return 1;
					}
				}
			}
		}

		//if (ComputationLevel==4)
		{
			int lvl1=FindLowestOperatorLevel(Start1,End1,(char)0xD7);
			if (lvl1<MulLevel)
			{
				CExpression *tmp=new CExpression(NULL,NULL,100);
				for (int ii=Start1;ii<=End1;ii++)
					tmp->InsertElement(m_pElementList+ii,tmp->m_NumElements);


				int was_done=0;
				if (tmp->FactorizeExpression())
				{
					was_done=1;
				}

				if (!was_done)
				{
					int cnt=0;
					while ((tmp->Compute(0,tmp->m_NumElements-1,1)) && (cnt<50)) cnt++;					
					if (tmp->FindLowestOperatorLevel((char)0xD7)>=MulLevel)
					{
						was_done=2;
					}
				}
				if (was_done)
				{
					//we managed to convert the left side into mutiplication level expression
					//now we will check if any of the multiplication factors doesn't contain the variable
					int summand_no;
					tVariableList *VarList=(tVariableList*)tmp->GenerateVariableList(0,tmp->m_NumElements-1,&summand_no);
					if ((VarList) /*&& (was_done==2)*/)  //removed 08.09.2010.
					{
						int kkk=0;
						if (was_done==1)
						if ((fabs(VarList->Constants->N1-1.0)<1e-100) &&
							(fabs(VarList->Constants->N2-1.0)<1e-100))
						for (kkk=0;kkk<VarList->NumVariables;kkk++)
						{
							if (VarList->Variables[kkk].variable->ContainsVariable(	VarList->Variables[kkk].pos,
								VarList->Variables[kkk].pos+VarList->Variables[kkk].len-1,
								variable,VarPos,VarLen)==0) break;

						}
						if (kkk<VarList->NumVariables)
						{
							tmp->FreeVariableList(VarList);
							for (int ii=Start1;ii<=End1;ii++) DeleteElement(0);

							for (int ii=0;ii<tmp->m_NumElements;ii++)
								InsertElement(tmp->m_pElementList+ii,Start1+ii);
							delete tmp;
							return 2;
						}
					}
					tmp->FreeVariableList(VarList);
				}
				
				delete tmp;
			}
			

			{
				pos=Start1;
				while (1)
				{
					char p,et;
					int l=GetElementLen(pos,End1,PlusLevel,&et,&p);
					if (l==0) return 0;

					if (ContainsVariable(pos+p,pos+l-1,variable,VarPos,VarLen))
					{
						int prev=m_NumElements;
						if (Compute(pos+p,pos+l-1,0)) 
						{
							//change sign if needed
							l+=m_NumElements-prev;
							if (et=='-')
							for (int ii=pos+p;ii<pos+l;ii++)
								if ((m_pElementList+ii)->Type==2)
								{
									if ((m_pElementList+ii)->pElementObject->Data1[0]=='-') ((m_pElementList+ii)->pElementObject->Data1[0])='+';
									else if ((m_pElementList+ii)->pElementObject->Data1[0]=='+') ((m_pElementList+ii)->pElementObject->Data1[0])='-';
									else if ((m_pElementList+ii)->pElementObject->Data1[0]==(char)0xB1) ((m_pElementList+ii)->pElementObject->Data1[0])=(char)0xB2;
									else if ((m_pElementList+ii)->pElementObject->Data1[0]==(char)0xB2) ((m_pElementList+ii)->pElementObject->Data1[0])=(char)0xB1;
								}
							return 1;
						}
					}
					pos+=l;
					if (pos>End1) break;
				}
			}
		}




		int cnt=0;
		while ((Compute(Start2,m_NumElements-1,3)) && (cnt<50)) cnt++;
		if (((m_pElementList+Start2)->Type==2) && ((m_pElementList+Start2)->pElementObject->Data1[0]=='+'))
		{
			DeleteElement(Start2);
		}
		//still here? - we finished
		return 0;
	}
	

extract_variable_midstep_exit:

	int cnt=0;
	while ((Compute(Start2,m_NumElements-1,3)) && (cnt<50)) cnt++;
	if (((m_pElementList+Start2)->Type==2) && ((m_pElementList+Start2)->pElementObject->Data1[0]=='+'))
	{
		DeleteElement(Start2);
	}
	return 4;
}

int CExpression::SynthetizeExpression(int Position, void * VList, int summand_no)
{
	int orgPosition=Position;
	tVariableList *VarList=(tVariableList*)VList;

	double N1=VarList->Constants[summand_no].N1;
	double N2=VarList->Constants[summand_no].N2;

	int anyfound=0;

	if (N1*N2<0)
	{
		this->InsertEmptyElement(Position++,2,'-');
		if (N1<0) N1=-N1;
		if (N2<0) N2=-N2;
	}
	else if (Position)
	{
		if (((this->m_pElementList+Position-1)->Type!=2) && 
			((this->m_pElementList+Position-1)->Type!=11) && 
			((this->m_pElementList+Position-1)->Type!=12))
			this->InsertEmptyElement(Position++,2,'+');
	}

	CExpression *numerator=NULL,*denominator=NULL;

	if (fabs(N2-1.0)>1e-100)
	{
		this->InsertEmptyElement(Position++,4,0);
		numerator=(CExpression*)((this->m_pElementList+Position-1)->pElementObject->Expression1);
		denominator=(CExpression*)((this->m_pElementList+Position-1)->pElementObject->Expression2);
		numerator->GenerateASCIINumber(N1,(long long)(N1+((N1>0)?0.01:-0.01)),(fabs(N1-(long long)N1)<1e-100)?1:0,VarList->Constants[summand_no].prec,0);
		denominator->GenerateASCIINumber(N2,(long long)(N2+((N2>0)?0.01:-0.01)),(fabs(N2-(long long)N2)<1e-100)?1:0,VarList->Constants[summand_no].prec,0);
		anyfound=1;
	}
	else if (fabs(N1-1.0)>1e-100)
	{
		this->GenerateASCIINumber(N1,(long long)(N1+((N1>0)?0.01:-0.01)),(fabs(N1-(long long)N1)<1e-100)?1:0,VarList->Constants[summand_no].prec,Position++);
		anyfound=1;
	}

	for (int i=0;i<VarList->NumVariables;i++)
		if (fabs(VarList->Variables[i].summand[summand_no].dorder)>1e-100)
		{
			CExpression *dest=this;
			int tmpPos=0;
			int *destpos;
			destpos=&Position;

			double ord=VarList->Variables[i].summand[summand_no].dorder;
			if (VarList->Variables[i].summand[summand_no].style&0x01)
			{
				//quick check if there is anything for the denominator
				int fndit=0;
				for (int j=0;j<VarList->NumVariables;j++)
					if (VarList->Variables[j].summand[summand_no].dorder<0) {fndit=1;break;}

				if (fndit)
				{
					if (numerator==NULL)
					{
						this->InsertEmptyElement(Position++,4,0);
						numerator=(CExpression*)((this->m_pElementList+Position-1)->pElementObject->Expression1);
						denominator=(CExpression*)((this->m_pElementList+Position-1)->pElementObject->Expression2);
					}
					destpos=&tmpPos;
					if (ord>=0)
						dest=numerator;
					else
						{dest=denominator;ord=-ord;}
				}
			}
			if ((VarList->Variables[i].summand[summand_no].style&0x02) && (ord<0))
			{
				//if (dest->m_pElementList->Type==0) dest->InsertEmptyElement(0,1,'1');
				dest->InsertEmptyElement(*destpos,2,'/');(*destpos)++;
				ord=-ord;
			}
			if ((fabs(ord-1.0)>1e-100) || (VarList->Variables[i].exponent))
			{
				dest->InsertEmptyElement(*destpos,3,0);(*destpos)++;
				CExpression *aa=(CExpression*)((dest->m_pElementList+(*destpos)-1)->pElementObject->Expression1);
				CExpression *ee=(CExpression*)((dest->m_pElementList+(*destpos)-1)->pElementObject->Expression2);
				for (int kk=0;kk<VarList->Variables[i].len;kk++)
					aa->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,aa->m_NumElements);
				if (VarList->Variables[i].exponent)
					ee->CopyExpression(VarList->Variables[i].exponent,0);
				if (fabs(ord-1.0)>1e-100)
				{
					int pp=0;
					if ((ee->m_pElementList->Type==2) && (GetOperatorLevel(ee->m_pElementList->pElementObject->Data1[0])==PlusLevel))
						pp=1;
					ee->GenerateASCIINumber((double)ord,(int)(ord+((ord>0)?0.01:-0.01)),(fabs(ord-(int)ord)<1e-100)?1:0,0,pp);
				}
				anyfound=1;
			}
			else
			{
				CExpression *var=VarList->Variables[i].variable;
				if (var->FindLowestOperatorLevel(VarList->Variables[i].pos,VarList->Variables[i].pos+VarList->Variables[i].len-1,(char)0xD7)<MulLevel)
				{
					dest->InsertEmptyElement((*destpos),5,'(');(*destpos)++;
					CExpression *aa=(CExpression*)((dest->m_pElementList+(*destpos)-1)->pElementObject->Expression1);
					for (int kk=0;kk<VarList->Variables[i].len;kk++)
						aa->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,aa->m_NumElements);

				}
				else
					for (int kk=0;kk<VarList->Variables[i].len;kk++)
					{
						dest->InsertElement(VarList->Variables[i].variable->m_pElementList+VarList->Variables[i].pos+kk,*destpos);
						(*destpos)++;
					}
				anyfound=1;
			}
		}

	if ((numerator) && (numerator->m_pElementList->Type==0)) numerator->InsertEmptyElement(0,1,'1');
	if ((denominator) && (denominator->m_pElementList->Type==0)) denominator->InsertEmptyElement(0,1,'1');

	if (anyfound==0)
		this->InsertEmptyElement(Position++,1,'1');

	return Position-orgPosition;
}

int CExpression::ComputeMatrixDeterminant(int ComputationType)
{
	int rows,cols;


	if (ComputationType!=2) return 0;

	if (!this->GetMatrixSize(&rows,&cols)) return 0;
	if (rows!=cols) return 0;
	if (rows<2) return 0;
	

	if (rows==2)
	{
		//2x2 determinant;
		CExpression *a=new CExpression(NULL,NULL,100);

		a->InsertEmptyElement(0,5,'(');
		CExpression *aa=(CExpression*)(a->m_pElementList->pElementObject->Expression1);

		int pos=FindMatrixElement(0,0,0);
		while ((pos<m_NumElements) && ((m_pElementList+pos)->Type<11))
		{
			aa->InsertElement(m_pElementList+pos,aa->m_NumElements);
			pos++;
		}
		a->InsertEmptyElement(1,5,'(');
		aa=(CExpression*)((a->m_pElementList+1)->pElementObject->Expression1);
		pos=FindMatrixElement(1,1,0);
		while ((pos<m_NumElements) && ((m_pElementList+pos)->Type<11))
		{
			aa->InsertElement(m_pElementList+pos,aa->m_NumElements);
			pos++;
		}
		a->InsertEmptyElement(2,2,'-');
		a->InsertEmptyElement(3,5,'(');
		aa=(CExpression*)((a->m_pElementList+3)->pElementObject->Expression1);
		pos=FindMatrixElement(0,1,0);
		while ((pos<m_NumElements) && ((m_pElementList+pos)->Type<11))
		{
			aa->InsertElement(m_pElementList+pos,aa->m_NumElements);
			pos++;
		}
		a->InsertEmptyElement(4,5,'(');
		aa=(CExpression*)((a->m_pElementList+4)->pElementObject->Expression1);
		pos=FindMatrixElement(1,0,0);
		while ((pos<m_NumElements) && ((m_pElementList+pos)->Type<11))
		{
			aa->InsertElement(m_pElementList+pos,aa->m_NumElements);
			pos++;
		}

		CopyExpression(a,0);this->m_ParenthesesFlags=0x02;this->m_ParentheseShape='(';
		delete a;
		return 1;
	}


	CExpression *a=new CExpression(NULL,NULL,100);
	for (int i=0;i<rows;i++)
	{

		if (i%2) 
			a->InsertEmptyElement(a->m_NumElements,2,'-');
		else if (i)
			a->InsertEmptyElement(a->m_NumElements,2,'+');

		a->InsertEmptyElement(a->m_NumElements,5,'(');
		CExpression *aa=(CExpression*)((a->m_pElementList+a->m_NumElements-1)->pElementObject->Expression1);
		int pos=FindMatrixElement(0,i,0);
		while ((pos<m_NumElements) && ((m_pElementList+pos)->Type<11))
		{
			aa->InsertElement((m_pElementList+pos),aa->m_NumElements);
			pos++;
		}

		a->InsertEmptyElement(a->m_NumElements,5,'|');
		aa=(CExpression*)((a->m_pElementList+a->m_NumElements-1)->pElementObject->Expression1);
		for (int ii=1;ii<rows;ii++)
		{
			for (int jj=0;jj<cols;jj++)
			{
				if (jj!=i)
				{
					if ((aa->m_pElementList->Type) && ((aa->m_pElementList+aa->m_NumElements-1)->Type!=12))
						aa->InsertEmptyElement(aa->m_NumElements,11,0);
					pos=FindMatrixElement(ii,jj,0);
					while ((pos<m_NumElements) && ((m_pElementList+pos)->Type<11))
					{
						aa->InsertElement((m_pElementList+pos),aa->m_NumElements);
						pos++;
					}
				}
			}
			if (ii<rows-1) aa->InsertEmptyElement(aa->m_NumElements,12,0);
		}

	}

	CopyExpression(a,0);this->m_ParenthesesFlags=0x02;this->m_ParentheseShape='(';
	delete a;
	return 1;	


	return 0;
}

//calculates the invert matrix
int CExpression::MatrixInvert(int ComputationType)
{
	int rows;
	int columns;
	if (!GetMatrixSize(&rows,&columns)) return 0;

	if ((rows<=0) || (columns<=0)) return 0;
	if ((rows+columns)<=2) return 0;

	if (ComputationType!=2)
		if (rows!=columns) return 0;

	//only for round or square parentheses (vertical, both brackets)
	if ((this->m_ParentheseShape!='[') && (this->m_ParentheseShape!='(')) return 0;
	if ((this->m_ParenthesesFlags&0x1C)!=0) return 0;


	if (rows==columns)
	{
		CExpression *det=new CExpression(NULL,NULL,100);
		det->CopyExpression(this,0);
		det->m_ParentheseShape='|';
		//det->m_ParentheseData=0;
		det->m_ParenthesesFlags=0x03;

		det->ComputeMatrixDeterminant(2);

		int cntr=0;
		while ((det->Compute(0,det->m_NumElements-1,2)) &&  (cntr<50)) cntr++;

		CExpression *C=new CExpression(NULL,NULL,100);

		for (int i=0;i<rows;i++)
		{
			if (i!=0) C->InsertEmptyElement(C->m_NumElements,12,0);
			for (int j=0;j<columns;j++)			
			{
				if (j!=0) C->InsertEmptyElement(C->m_NumElements,11,0);
				if ((i+j)%2) C->InsertEmptyElement(C->m_NumElements,2,'-');
				C->InsertEmptyElement(C->m_NumElements,4,0);
				CExpression *n=(CExpression*)((C->m_pElementList+C->m_NumElements-1)->pElementObject->Expression1);
				CExpression *d=(CExpression*)((C->m_pElementList+C->m_NumElements-1)->pElementObject->Expression2);
				n->InsertEmptyElement(0,5,(columns>2)?'|':'(');
				CExpression *subdet=(CExpression*)(n->m_pElementList->pElementObject->Expression1);
				d->CopyExpression(det,0);
				int first_row=1;
				for (int ii=0;ii<rows;ii++)
				if (ii!=j)
				{
					if (!first_row) {subdet->InsertEmptyElement(subdet->m_NumElements,12,0);first_row=0;}
					int first_col=1;
					for (int jj=0;jj<columns;jj++)
						if ((ii!=j) && (jj!=i))
						{
							if (!first_col) {subdet->InsertEmptyElement(subdet->m_NumElements,11,0);first_col=0;}
							first_col=0;
							first_row=0;
							int pos=this->FindMatrixElement(ii,jj,0);
							char et,p;
							int l=this->GetElementLen(pos,this->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
							for (int k=pos;k<pos+l;k++)
								subdet->InsertElement(this->m_pElementList+k,subdet->m_NumElements);
						}
				}

				cntr=0;

				while ((n->Compute(0,n->m_NumElements-1,2)) && (cntr<50)) cntr++;

			}
		}

		cntr=0;
		while ((C->Compute(0,C->m_NumElements-1,2)) && (cntr<50)) cntr++;




		int ps=this->m_ParentheseShape;
		//int ph=this->m_ParentheseHeightFactor;
		//int pd=this->m_ParentheseData;
		int fp=this->m_ParenthesesFlags;
		CopyExpression(C,0);
		this->m_ParentheseShape=ps;
		//this->m_ParentheseHeightFactor=ph;
		//this->m_ParentheseData=pd;
		this->m_ParenthesesFlags=fp;
		delete C;
		delete det;

		return 1;
	}

	/*
	//create copy of this matrix
	CExpression *M=new CExpression(NULL,NULL,100);
	M->CopyExpression(this,0);

	//expand matrix M with diagonal matrix I
	for (int i=0;i<rows;i++)
	{
		int pos=M->m_NumElements;
		if (i<rows-1) pos=M->FindMatrixElement(i+1,0)-1;

		for (int j=0;j<columns;j++)
		{
			M->InsertEmptyElement(pos++,11,0);
			if (i==j)
				M->InsertEmptyElement(pos++,1,'1');
			else
				M->InsertEmptyElement(pos++,1,'0');
		}
	}
	columns*=2;


	for (int i=0;i<rows;i++)
	{
		//check if the diagonal element is non-zero, if it is zero then exchange rows
		int pos=M->FindMatrixElement(i,i);
		if (pos<0) goto matrix_invert_end;

		char et;
		char p;
		int len=M->GetElementLen(pos,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
		if (len<=0) goto matrix_invert_end;

		int prec;
		double N;
		if ((M->IsPureNumber(pos,len,&N,&prec)) && (fabs(N)<1e-100))
		{
			//yes, the diagonal element is zero - we will try to find a row that has non-zero
			//element at this column, and exchange these two rows

			int ii;
			for (ii=i+1;ii<rows;ii++)
			{
				int pos2=M->FindMatrixElement(ii,i);
				if (pos2<0) goto matrix_invert_end;
				int len2=M->GetElementLen(pos2,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
				if (len2<=0) goto matrix_invert_end;
				if ((!M->IsPureNumber(pos2,len2,&N,&prec)) || (fabs(N)>1e-100))
					break;
			}
			if (ii<rows)
			{
				//exchange rows
				CExpression *tmpa=new CExpression(NULL,NULL,100);
				CExpression *tmpb=new CExpression(NULL,NULL,100);

				int posa=M->FindMatrixElement(i,0);
				for (int jj=posa;jj<M->m_NumElements;jj++)
				{
					tmpa->InsertElement((M->m_pElementList+posa),tmpa->m_NumElements);
					M->DeleteElement(posa);
					if ((M->m_pElementList+posa)->Type==12) break;
				}

				int posb=M->FindMatrixElement(ii-1,0);
				for (int jj=posb;jj<M->m_NumElements;jj++)
				{
					tmpb->InsertElement((M->m_pElementList+posb),tmpb->m_NumElements);
					M->DeleteElement(posb);
					if ((M->m_pElementList+posb)->Type==12) break;
				}

				for (int jj=0;jj<tmpa->m_NumElements;jj++)
					M->InsertElement(tmpa->m_pElementList+jj,posb++);

				for (int jj=0;jj<tmpb->m_NumElements;jj++)
					M->InsertElement(tmpb->m_pElementList+jj,posa++);

				delete tmpa;
				delete tmpb;
			}
			else
			{
				if (ComputationType!=2) goto matrix_invert_end;
				goto matrix_invert_finish;
			}
		}

		//check if the diagonal element is one, if it is not one then divide the row by the diagonal element
		pos=M->FindMatrixElement(i,i);
		if (pos<0) goto matrix_invert_end;

		len=M->GetElementLen(pos,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
		if (len<=0) goto matrix_invert_end;

		if ((!M->IsPureNumber(pos,len,&N,&prec)) || (fabs(N-1.0)>1e-100))
		{
			//the diagonal element is non-one, so we will divide the row whith it

			//store the diagonal element into the 'tmp' variable
			CExpression *tmp=new CExpression(NULL,NULL,100);

			for (int jj=pos;jj<pos+len;jj++)
				tmp->InsertElement(M->m_pElementList+jj,tmp->m_NumElements);

			for (int jj=0;jj<columns;jj++)
			{
				int pos2=M->FindMatrixElement(i,jj);
				if (pos2<0) goto matrix_invert_end;
				int len2=M->GetElementLen(pos2,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
				if (len2<=0) goto matrix_invert_end;

				if (jj==i)
				{
					for (int kk=pos2;kk<pos2+len2;kk++)
						M->DeleteElement(pos2);
					M->InsertEmptyElement(pos2,1,'1');
				}
				else if ((len2!=1) || ((M->m_pElementList+pos2)->Type!=1) || 
					(strcmp((M->m_pElementList+pos2)->pElementObject->Data1,"0")))
				{

					M->InsertEmptyElement(pos2,4,0);
					CExpression *n=(CExpression*)((M->m_pElementList+pos2)->pElementObject->Expression1);
					CExpression *d=(CExpression*)((M->m_pElementList+pos2)->pElementObject->Expression2);

					for (int kk=pos2+1;kk<pos2+1+len2;kk++)
					{
						n->InsertElement((M->m_pElementList+pos2+1),n->m_NumElements);
						M->DeleteElement(pos2+1);
					}
					d->CopyExpression(tmp,0);
					int cntr=0;
					int len3,pos3;
					do 
					{
						cntr++;
						pos3=M->FindMatrixElement(i,jj);
						len3=M->GetElementLen(pos3,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
					} while ((M->Compute(pos3,pos3+len3-1,1)) && (cntr<50));
				}
			}

			delete tmp;
		}


		//finally go down-column and try to set every member to zero (by
		//substracting the current row multiplied with member)


		for (int j=0;j<rows;j++)
		{
			if (j!=i)
			{
				int pos2=M->FindMatrixElement(j,i);
				if (pos2<0) goto matrix_invert_end;
				int len2=M->GetElementLen(pos2,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
				if (len2<=0) goto matrix_invert_end;

				if ((!M->IsPureNumber(pos2,len2,&N,&prec)) || (fabs(N)>1e-100))
				{
					CExpression *tmp=new CExpression(NULL,NULL,100);
					tmp->InsertEmptyElement(0,5,'(');
					CExpression *a=(CExpression*)(tmp->m_pElementList->pElementObject->Expression1);
					for (int kk=pos2;kk<pos2+len2;kk++)
					{
						a->InsertElement(M->m_pElementList+pos2,a->m_NumElements);
						M->DeleteElement(pos2);
					}
					M->InsertEmptyElement(pos2,1,'0');

					for (int k=i+1;k<columns;k++)
					{
						tmp->InsertEmptyElement(0,5,'(');
						a=(CExpression*)(tmp->m_pElementList->pElementObject->Expression1);
						int pos3=M->FindMatrixElement(i,k);
						int len3=M->GetElementLen(pos3,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
						for (int kk=pos3;kk<pos3+len3;kk++)
							a->InsertElement(M->m_pElementList+kk,a->m_NumElements);

						pos3=M->FindMatrixElement(j,k);
						len3=M->GetElementLen(pos3,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
						M->InsertEmptyElement(pos3+len3,2,'-');
						M->InsertElement(tmp->m_pElementList,pos3+len3+1);
						M->InsertElement(tmp->m_pElementList+1,pos3+len3+2);
						tmp->DeleteElement(0);

						int cntr=0;
						do 
						{
							cntr++;
							pos3=M->FindMatrixElement(j,k);
							len3=M->GetElementLen(pos3,M->m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);
						} while ((M->Compute(pos3,pos3+len3-1,2)) && (cntr<50));
					
					}
					delete tmp;
				}

			}
		}
	}

matrix_invert_finish:

	//delete the diagonal I matrix (now on left side)
	columns/=2;
	for (i=0;i<rows;i++)
	{
		int pos=M->FindMatrixElement(i,0);
		int j=columns;
		while (j)
		{
			if ((M->m_pElementList+pos)->Type==11) j--;
			M->DeleteElement(pos);
		}
	}

	int ps=this->m_ParentheseShape;
	int hf=this->m_ParentheseHeightFactor;
	this->CopyExpression(M,0);
	this->m_ParentheseShape=ps;
	this->m_ParentheseHeightFactor=hf;
	delete M;
	return 1;

matrix_invert_end:
	delete M;

	*/


	return 0;
}

// //returns zero if matrix is non-regular (different number of columns per row)
int CExpression::GetMatrixSize(int* rows, int* columns)
{
	*rows=1;
	*columns=1;
	int retval=1;
	int first_columns=0;
	tElementStruct *ts=m_pElementList;
	for (int ii=0;ii<m_NumElements;ii++,ts++)
	{
		//tElementStruct *ts=m_pElementList+ii;
		if (ts->Type==11) (*columns)++;
		if ((ts->Type==12) && (ii<m_NumElements-1))
		{
			(*rows)++;
			if ((first_columns) && (first_columns!=(*columns))) retval=0;
			first_columns=*columns;
			*columns=1;
		}
	}
	return retval;
}


int CExpression::ComputeParentheses(int Position, char element_type, int ComputationType,int Level)
{
	int retval=0;

	CExpression *argument=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);

	if (((argument->m_ParentheseShape=='|') || (argument->m_ParentheseShape=='\\')) && ((argument->m_ParenthesesFlags&0x1C)==0))
	if (argument->FindLowestOperatorLevel()==GetOperatorLevel((char)0xFF))
	{
		//determinant		
		return argument->ComputeMatrixDeterminant(ComputationType);
		
	}

	//we are not considering certain types of parentheses
	if ((argument->m_ParentheseShape=='/') || (argument->m_ParentheseShape=='<') ||
		(argument->m_ParentheseShape=='b') || (argument->m_ParentheseShape=='x')) return 0;
	
	//also, not horizontal parentheses
	if (argument->m_ParenthesesFlags&0x04) return 0;

	//calculate parenthese content
	int cntr=0;
	while ((argument->Compute(0,argument->m_NumElements-1,ComputationType)) && (cntr<50)) cntr++;
	if (cntr>0) retval=-1;

	//for parentheses where single bracket is missing, we are finished
	if ((argument->m_ParenthesesFlags&0x1C)!=0) return retval;



	//finally, we are going to remove brackets if it is possible

	int InsideLevel=argument->FindLowestOperatorLevel();

	if ((InsideLevel==-1) || (InsideLevel>PlusLevel))
	{
		//if minus sign is inside, like: (-a)
		if ((argument->m_pElementList->Type==2) && (argument->m_pElementList->pElementObject->Data1[0]=='-') &&
			(argument->m_ParentheseShape!='c') && (argument->m_ParentheseShape!='f') && (argument->m_ParentheseShape!='|'))
		{
			argument->DeleteElement(0);
			if ((argument->m_ParentheseShape=='|') || (argument->m_ParentheseShape=='\\')) return 1; //the absolute value
			int p=Position;
			do
			{
				if ((m_pElementList+p)->Type==11) {InsertEmptyElement(p+1,2,'-');return 1;}
				if ((m_pElementList+p)->Type==12) {InsertEmptyElement(p+1,2,'-');return 1;}
				if ((m_pElementList+p)->Type==2)
				{
					char *ch=(m_pElementList+p)->pElementObject->Data1;
					int ll=GetOperatorLevel(*ch);
					if (ll<PlusLevel) {InsertEmptyElement(p+1,2,'-');return 1;}
					if (ll==PlusLevel) 
					{
						if (*ch=='+') *ch='-';
						else if (*ch=='-') *ch='+';
						else if (*ch==(char)0xB1) *ch=(char)0xB2;
						else if (*ch==(char)0xB2) *ch=(char)0xB1;
						return 1;
					}
				}
				if (p==0) {InsertEmptyElement(p,2,'-');return 1;}
				p--;
			} while (1);
		}

		//if the plus sign is inside, like (+a)
		if ((argument->m_pElementList->Type==2) && (argument->m_pElementList->pElementObject->Data1[0]=='+'))
		{
			argument->DeleteElement(0);
			retval=1;
		}
	}


	//for absolute-value we go no further
	if ((argument->m_ParentheseShape=='|') || (argument->m_ParentheseShape=='\\'))
	{
		if ((InsideLevel<MulLevel) && (InsideLevel!=-1)) return 1;

		//check if there is pure number factor inside. if yes, take it out
		tPureFactors PF;
		PF.N1=1.0;PF.N2=1.0;
		PF.is_frac1=0;
		PF.prec1=0;
		int ret=argument->StrikeoutCommonFactors(0,argument->m_NumElements-1,1,NULL,0,0,1,&PF);
	
		if ((fabs(PF.N1-1.0)>1e-100) || (fabs(PF.N2-1.0)>1e-100))
		{
			argument->StrikeoutRemove(0,argument->m_NumElements-1,2);
			PF.N1=fabs(PF.N1);
			PF.N2=fabs(PF.N2);
			ReduceTwoNumbers(&PF.N1,&PF.N2);
			this->GenerateASCIIFraction(Position,PF.N1,PF.N2,PF.prec1,PF.is_frac1);
			return 1;

		}
		argument->StrikeoutRemove(0,argument->m_NumElements-1);
		return retval;
	}

	//ceiling and floor functions
	if ((argument->m_ParentheseShape=='c') || (argument->m_ParentheseShape=='f'))
	{
		if ((InsideLevel<MulLevel) && (InsideLevel!=-1)) return 1;

		double N=1.0;
		int p=0;
		if (argument->IsPureNumber(0,argument->m_NumElements,&N,&p))
		{
			if (argument->m_ParentheseShape=='c')
				N=ceil(N);//(int)((N>0)?(N+1):(N));
			else
				N=floor(N);//(int)((N>0)?(N):(N-1));
			DeleteElement(Position);
			this->GenerateASCIINumber(N,(int)N,1,p,Position);
			return 1;
		}
	}

	//we can drop the parentheses if the level inside is higher than the outside level
	{
		if (InsideLevel==-1) InsideLevel=Level;

		if ((InsideLevel>Level) || 
			((InsideLevel==Level) && (element_type!='/') && (element_type!='-')))
		if (argument->m_pElementList->Type!=2)
		{
			CElement *element=(m_pElementList+Position)->pElementObject;
			int num_units=argument->m_NumElements;
			m_NumElements+=num_units-1;
			if (m_ElementListReservations<m_NumElements)
			{
				m_ElementListReservations=m_NumElements;
				m_pElementList=(tElementStruct*)HeapReAlloc(ProcessHeap,0,(void*)m_pElementList,m_ElementListReservations*sizeof(tElementStruct));
				if (m_pElementList==NULL) {AfxMessageBox("Cannot alloc memory (3)!!!",MB_OK,0);return 0;}
			}
			memmove(m_pElementList+Position+num_units-1,
				m_pElementList+Position,
				(m_NumElements-Position-num_units+1)*sizeof(tElementStruct));
			for (int ii=0;ii<argument->m_NumElements;ii++)
			{
				if ((argument->m_pElementList+ii)->pElementObject)
				{
					(argument->m_pElementList+ii)->pElementObject->m_pPaternalExpression=(CObject*)this;
					if ((argument->m_pElementList+ii)->pElementObject->Expression1)
						((CExpression*)((argument->m_pElementList+ii)->pElementObject->Expression1))->m_pPaternalExpression=this;
					if ((argument->m_pElementList+ii)->pElementObject->Expression2)
						((CExpression*)((argument->m_pElementList+ii)->pElementObject->Expression2))->m_pPaternalExpression=this;
					if ((argument->m_pElementList+ii)->pElementObject->Expression3)
						((CExpression*)((argument->m_pElementList+ii)->pElementObject->Expression3))->m_pPaternalExpression=this;
				}
				*(m_pElementList+ii+Position)=*(argument->m_pElementList+ii);
			}
			((CExpression*)(element->Expression1))->m_NumElements=0; //to suppres deletion of sub-elements
			delete element;
			this->m_IsComputed=0;
			return 1;
		}

		if ((InsideLevel>Level) ||
			((InsideLevel==Level) && (Level>=PlusLevel) && ((ComputationType!=1) || (argument->m_NumElements==1))))
		{
			int pos=0;
			int jj=1;
			while (1)
			{
				char et,p;
				int l=argument->GetElementLen(pos,argument->m_NumElements-1,InsideLevel,&et,&p);
				if (l==0) break;

				if (element_type==(char)0xD7)
				{
					if (p) InsertEmptyElement(Position+(jj++),2,et);
				}
				else if (element_type=='/')
				{
					if (et==(char)0xD7) InsertEmptyElement(Position+(jj++),2,'/');
				}
				else if (element_type=='+')
				{
					if (p) InsertEmptyElement(Position+(jj++),2,et);
				}
				else if (element_type=='-')
				{
					if (et=='+') InsertEmptyElement(Position+(jj++),2,'-');
					else if (et=='-') InsertEmptyElement(Position+(jj++),2,'+');
					else if (et==(char)0xB1) InsertEmptyElement(Position+(jj++),2,(char)0xB2); //plus-minus -> minus-plus
					else if (et==(char)0xB2) InsertEmptyElement(Position+(jj++),2,(char)0xB1);
					else if (p) InsertEmptyElement(Position+(jj++),2,et);
				}
				else
					InsertElement(argument->m_pElementList+pos,Position+(jj++));

				for (int kk=pos+p;kk<pos+l;kk++)
				{
					InsertElement(argument->m_pElementList+kk,Position+jj);
					jj++;
				}


				pos+=l;
				if (pos>argument->m_NumElements-1) break;
			}
			
			DeleteElement(Position); //delete the parenthese element

			if (Position>0)
				if ((m_pElementList+Position-1)->Type==2)
				if ((m_pElementList+Position-1)->pElementObject->Data1[0]==element_type)
					if ((m_pElementList+Position)->Type==2)
						DeleteElement(Position-1);

			return 1;
		}
	}

	return retval;
}



int CExpression::GenerateASCIIFraction(int Position,double num, double denom, int precision , int is_fraction)
{
	if ((is_fraction) && (fabs(denom)>1e-100))
	{
		InsertEmptyElement(Position,4,0);
		CExpression *n=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
		CExpression *d=(CExpression*)((m_pElementList+Position)->pElementObject->Expression2);

		n->GenerateASCIINumber(num,(long long)(num+(num>0)?0.01:-0.01),(fabs(num-(long long)num)<1e-100)?1:0,precision,0);
		d->GenerateASCIINumber(denom,(long long)(denom+(denom>0)?0.01:-0.01),(fabs(denom-(long long)denom)<1e-100)?1:0,precision,0);
	}
	else 
	{
		int level=PlusLevel;
		if (Position)
		{
			tElementStruct *ts=m_pElementList+Position-1;
			if ((ts->Type!=11) && (ts->Type!=12) && (ts->Type!=0) &&
				((ts->Type!=2) || (GetOperatorLevel(ts->pElementObject->Data1[0])>=MulLevel)))
				level=MulLevel;
		}
		if (Position<m_NumElements)
		{
			tElementStruct *ts=m_pElementList+Position;
			if ((ts->Type!=11) && (ts->Type!=12) && (ts->Type!=0) &&
				((ts->Type!=2) || (GetOperatorLevel(ts->pElementObject->Data1[0])>=MulLevel)))
				level=MulLevel;
		}

		if ((fabs(num-1.0)>1e-100) || (level<MulLevel))
			GenerateASCIINumber(num,(long long)(num+(num>0)?0.01:-0.01),(fabs(num-(long long)num)<1e-100)?1:0,precision,Position);
		if (fabs(denom-1.0)>1e-100)
		{
			//serch for the last position
			while (1)
			{
				if (Position>=m_NumElements) {Position=m_NumElements;break;}
				if ((this->m_pElementList+Position)->Type==11) break;
				if ((this->m_pElementList+Position)->Type==12) break;
				if (((this->m_pElementList+Position)->Type==2) &&
					(GetOperatorLevel((this->m_pElementList+Position)->pElementObject->Data1[0])<MulLevel))
					break;
				Position++;
			}
			if ((Position==0) || 
				((m_pElementList+Position-1)->Type==11) ||
				((m_pElementList+Position-1)->Type==12) ||
				(((m_pElementList+Position-1)->Type==2) && (GetOperatorLevel((m_pElementList+Position-1)->pElementObject->Data1[0])<MulLevel)))
				InsertEmptyElement(Position++,1,'1');
			
			InsertEmptyElement(Position++,2,'/');
			GenerateASCIINumber(denom,(long long)(denom+(denom>0)?0.01:-0.01),(fabs(denom-(long long)denom)<1e-100)?1:0,precision,Position);
		}
	}

	return 0;
}

int CExpression::ComputeSinCos(int Position, char element_type, int ComputationType)
{
	int retval=0;
	if (Position<0) return 0;
	if (Position>m_NumElements-1) return 0;
	if ((m_pElementList+Position)->Type!=6) return 0;

	int function_type=0;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"sin")==0) function_type=1;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"cos")==0) function_type=2;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"tg")==0) function_type=3;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"tan")==0) function_type=3;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"cot")==0) function_type=4;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"ctg")==0) function_type=4;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"sec")==0) function_type=5;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"cosec")==0) function_type=6;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"csc")==0) function_type=6;

	CExpression *arg=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
	if (!arg) return 0;

	{
		int cnt=0;
		while ((arg->Compute(0,arg->m_NumElements-1,(ComputationType==10)?10:0)) && (cnt<50)) cnt++;
		if (cnt) retval=-1;
	}

	int lvl=arg->FindLowestOperatorLevel((char)0xD7);
	if (lvl>=MulLevel)
	{
		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;PF.prec1=0;
		arg->StrikeoutCommonFactors(0,arg->m_NumElements-1,1,NULL,0,0,1,&PF);
		if (PF.N1*PF.N2<0)
		{
			arg->StrikeoutRemove(0,arg->m_NumElements-1,2);
			if ((arg->m_NumElements==1) && (arg->m_pElementList->Type==1) && (strcmp(arg->m_pElementList->pElementObject->Data1,"1")==0))
				arg->DeleteElement(0); //if the StrikeoutRemove left only '1' then we are deleting it
			arg->GenerateASCIIFraction(0,-PF.N1,PF.N2,PF.prec1,PF.is_frac1);
			if ((function_type==1) || (function_type==3) || (function_type==4))
			{
				InsertEmptyElement(Position,5,'(');
				CExpression *a=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
				a->InsertEmptyElement(0,2,'-');
				a->InsertElement(m_pElementList+Position+1,1);
				DeleteElement(Position+1);
			}
			return 1;
		}
		else
			arg->StrikeoutRemove(0,arg->m_NumElements-1);
	}

	if (lvl>=PlusLevel)
	{

		//prepare sturcture that will hold list of all variables in this expression
		tVariableList *VarList;
		VarList=(tVariableList*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,sizeof(tVariableList));
		for (int i=0;i<MAX_SUMMANDS;i++) VarList->Constants[i].N1=VarList->Constants[i].N2=1.0;

		//create list of all variables (run through all summands and call 'ExtractVariables')
		int pos=0;
		int summand_no=0;
		while (1)
		{
			char et,p;
			int l=arg->GetElementLen(pos,arg->m_NumElements-1,PlusLevel,&et,&p);
			if (l==0) break;

			if (arg->ContainsVariable(pos+p,pos+l-1,NULL,0,0,"p",1))
			{
				if (et=='-') VarList->Constants[summand_no].N1=-VarList->Constants[summand_no].N1;
				ExtractVariablesMode=1;
				arg->ExtractVariables(pos+p,pos+l-1,1.0,summand_no,VarList);
				ExtractVariablesMode=0;
			}

			VarList->Constants[summand_no].summand_pos=pos;

			summand_no++;
			if (summand_no>=MAX_SUMMANDS) break;

			pos+=l;
			if (pos>arg->m_NumElements-1) break;
		}

		if ((VarList) && (VarList->NumVariables))
		{
			for (int i=0;i<VarList->NumVariables;i++)
			{
				int len=VarList->Variables[i].len;
				int pos=VarList->Variables[i].pos;
				CExpression *var=VarList->Variables[i].variable;
				if ((VarList->Variables[i].exponent==NULL) && (len==1) && 
					((var->m_pElementList+pos)->Type==1) &&
					(strcmp((var->m_pElementList+pos)->pElementObject->Data1,"p")==0) &&
					(((var->m_pElementList+pos)->pElementObject->Data2[0]&0xE0)==0x60))
				{
					int done=0;

					//this variable is 'pi' - go throught summands and find where order is 1
					for (int j=0;j<summand_no;j++)
					{
						if (fabs(VarList->Variables[i].summand[j].dorder-1.00)<1e-100)
						{
							//now check that this summand has no other variable than this 'pi'
							int k;
							for (k=0;k<VarList->NumVariables;k++)
							if (k!=i)
							{
								if (fabs(VarList->Variables[k].summand[j].dorder)>1e-100) 
									break;
							}

							if (k==VarList->NumVariables)
							{
								//yes, we found a summand that only has 'pi' and constants

								double N1=VarList->Constants[j].N1;					
								double N2=VarList->Constants[j].N2;

								if (summand_no==1)
								{
									int up=-1,down;
									int is_sqrt=0;
									int is_minus=0;
									double N=N1;
									if ((function_type==1) && (fabs(N1/N2)<1+1e-100))
									{
										if (N<0) {is_minus=1;N=-N;}
										if (N/N2>0.5+1e-100) N=N2-N;
										if (fabs(N/N2-1.0/6.0)<1e-100) {up=1;down=2;}
										if (fabs(N/N2-1.0/4.0)<1e-100) {up=2;down=2;is_sqrt=1;}
										if (fabs(N/N2-1.0/3.0)<1e-100) {up=3;down=2;is_sqrt=1;}
										if (fabs(N/N2-1.0/2.0)<1e-100) {up=1;down=1;}
									}
									if ((function_type==2) && (fabs(N1/N2)<1+1e-100))
									{
										if (N<0) {N=-N;}
										if (N/N2>0.5+1e-100) {N=N2-N;is_minus=1;}
										if (fabs(N/N2-1.0/6.0)<1e-100) {up=3;down=2;is_sqrt=1;}
										if (fabs(N/N2-1.0/4.0)<1e-100) {up=2;down=2;is_sqrt=1;}
										if (fabs(N/N2-1.0/3.0)<1e-100) {up=1;down=2;}
										if (fabs(N/N2-1.0/2.0)<1e-100) {up=0;down=1;}
									}
									if ((function_type==3) && (fabs(N1/N2)<1+1e-100))
									{
										if (N<0) {N=-N;is_minus=1;}
										if (N/N2>0.5+1e-100) {N=N2-N;is_minus=!is_minus;}
										if (fabs(N/N2-1.0/6.0)<1e-100) {up=1;down=3;is_sqrt=1;}
										if (fabs(N/N2-1.0/4.0)<1e-100) {up=1;down=1;}
										if (fabs(N/N2-1.0/3.0)<1e-100) {up=3;down=1;is_sqrt=1;}
										//if (fabs(N/N2-1.0/2.0)<1e-100) {up=0;down=1;}
									}
									if ((function_type==4) && (fabs(N1/N2)<1+1e-100))
									{
										if (N<0) {N=-N;is_minus=1;}
										if (N/N2>0.5+1e-100) {N=N2-N;is_minus=!is_minus;}
										if (fabs(N/N2-1.0/6.0)<1e-100) {up=3;down=1;is_sqrt=1;}
										if (fabs(N/N2-1.0/4.0)<1e-100) {up=1;down=1;}
										if (fabs(N/N2-1.0/3.0)<1e-100) {up=1;down=3;is_sqrt=1;}
										if (fabs(N/N2-1.0/2.0)<1e-100) {up=0;down=1;}
									}
									if (up>=0)
									{
										InsertEmptyElement(Position,4,0);
										CExpression *n=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
										CExpression *d=(CExpression*)((m_pElementList+Position)->pElementObject->Expression2);
										if (is_minus)
											n->InsertEmptyElement(0,2,'-');
										if ((is_sqrt) && (up>1))
										{
											n->InsertEmptyElement(n->m_NumElements,8,1);
											CExpression *a=(CExpression*)((n->m_pElementList+n->m_NumElements-1)->pElementObject->Expression1);
											a->InsertEmptyElement(0,1,'0'+up);
										}
										else
											n->InsertEmptyElement(n->m_NumElements,1,'0'+up);
										if ((is_sqrt) && (up==1))
										{
											d->InsertEmptyElement(d->m_NumElements,8,1);
											CExpression *a=(CExpression*)((d->m_pElementList+n->m_NumElements-1)->pElementObject->Expression1);
											a->InsertEmptyElement(0,1,'0'+down);
										}
										else
											d->InsertEmptyElement(0,1,'0'+down);
										DeleteElement(Position+1);
										retval=1;
										goto computesincos_end;
									}
								}

								if (function_type)
								{
									int changed=0;
									int sign=0;
									double step=2.0*fabs(N2);
									if (fabs(N1)>2*step)
									{
										double tmp=((long long)fabs(N1/step)-1)*step;
										if (N1>0) N1-=tmp; else N1+=tmp;
										changed=1;
									}

									while (N1>=step-1e-100) {N1-=step;changed=1;}
									while (N1<=-step+1e-100) {N1+=step;changed=1;}
									step/=2.0;
									while (N1>=step-1e-100) {N1-=step;changed=1;sign=1;}
									while (N1<=-step+1e-100) {N1+=step;changed=1;sign=1;}
									if ((function_type==3) || (function_type==4)) sign=0;

									if (changed)
									{
										if (fabs(N1)<1e-100)
										{
											int pos2=VarList->Constants[j].summand_pos;
											arg->RemoveSequence(PlusLevel,pos2);
											if (arg->m_pElementList->Type==0)
												arg->InsertEmptyElement(0,1,'0');
											retval=-1;
											done=1;
										}
										else 
										{
											if (N1+N2<0) 
												arg->InsertEmptyElement(arg->m_NumElements,2,'-');
											else
												arg->InsertEmptyElement(arg->m_NumElements,2,'+');
											arg->GenerateASCIIFraction(arg->m_NumElements,fabs(N1),fabs(N2),VarList->Constants[j].prec,(fabs(N2-1.0)>0)?1:0);
											arg->InsertEmptyElement(arg->m_NumElements,1,5);

											int pos2=VarList->Constants[j].summand_pos;
											arg->RemoveSequence(PlusLevel,pos2);
											retval=-1;
											done=1;
										}
										if (sign)
										{
											InsertEmptyElement(Position,5,'(');
											CExpression *a=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
											a->InsertEmptyElement(0,2,'-');
											a->InsertElement(m_pElementList+Position+1,1);
											DeleteElement(Position+1);
											retval=1;
											goto computesincos_end;
										}
									}
								}
							}
						}
						if (done) break;
					}
					if (done) break;
				}
			}
computesincos_end:
			for (int i=0;i<MAX_VARIABLES;i++)
				if (VarList->Variables[i].exponent)
					delete VarList->Variables[i].exponent;
			HeapFree(ProcessHeap,0,VarList);

			if (retval>0) return 1;
		}
		else
			HeapFree(ProcessHeap,0,VarList);

	}


	if (lvl>=MulLevel)
	{
		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;PF.prec1=0;
		int rval=arg->StrikeoutCommonFactors(0,arg->m_NumElements-1,1,NULL,0,0,1,&PF);
		if (rval)
		{
			double N=PF.N1/PF.N2;
			int prec=PF.prec1;
			{
				if (fabs(N)<1e-100)
				{
					//the argument is pure zero
					if ((function_type==1) || (function_type==3)) //sinus or tangens
					{
						InsertEmptyElement(Position,1,'0');
						DeleteElement(Position+1);
						return 1;
					}
					if ((function_type==2) || (function_type==5)) //cosinus, secant
					{
						InsertEmptyElement(Position,1,'1');
						DeleteElement(Position+1);
						return 1;
					}
				}

				double res;
				if (function_type)
				{
					int is_ok=0;
					if (function_type==1) {res=sin(N);is_ok=1;}
					if (function_type==2) {res=cos(N);is_ok=1;}
					if (function_type==3) {res=tan(N);is_ok=1;}
					if ((function_type==4) && (fabs(N)>1e-100)) {res=1.0/tan(N);is_ok=1;}
					if (function_type==5) {res=1.0/cos(N);is_ok=1;} //secant
					if (function_type==6) {res=1.0/sin(N);is_ok=1;} //cosecant

					if (is_ok)
					{
						if (prec<2) prec=2;
						DeleteElement(Position);
						GenerateASCIINumber(res,(long long)(res+((res>0)?0.01:-0.01)),(fabs(res-(long long)res)<1e-100)?1:0,prec,Position);
						return 1;
					}
				}
			}
		}
	}

	return retval;
}


int CExpression::ComputeASinCos(int Position, char element_type, int ComputationType)
{
	int retval=0;
	if (Position<0) return 0;
	if (Position>m_NumElements-1) return 0;
	if ((m_pElementList+Position)->Type!=6) return 0;

	int function_type=0;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arcsin")==0) function_type=1;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arccos")==0) function_type=2;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arctg")==0) function_type=3;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arctan")==0) function_type=3;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arccot")==0) function_type=4;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arcctg")==0) function_type=4;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arcsec")==0) function_type=5;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"arccsc")==0) function_type=6;

	CExpression *arg=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
	if (!arg) return 0;

	{
		int cnt=0;
		while ((arg->Compute(0,arg->m_NumElements-1,(ComputationType==10)?10:0)) && (cnt<50)) cnt++;
		if (cnt) retval=-1;
	}

	int lvl=arg->FindLowestOperatorLevel((char)0xD7);

	if (lvl>=MulLevel)
	{
		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;PF.prec1=0;
		int rval=arg->StrikeoutCommonFactors(0,arg->m_NumElements-1,1,NULL,0,0,1,&PF);
		if (rval)
		{
			double N=PF.N1/PF.N2;
			int prec=PF.prec1;
			{
				if ((fabs(N)>1.00) && (function_type<=2))
					return 0; //arccos, arcsin not defined
				if ((fabs(N)<1.00) && ((function_type==5) || (function_type==6)))
					return 0; //arcsec, arccsc not defined

				double res;
				if (function_type)
				{

					int is_ok=0;
					if (function_type==1) {res=asin(N);is_ok=1;} //arcsin
					if (function_type==2) {res=acos(N);is_ok=1;} //arccos
					if (function_type==3) {res=atan(N);is_ok=1;} //arctan
					if (function_type==4) {res=atan(1/N);is_ok=1;} //arccot
					if (function_type==5) {res=acos(1/N);is_ok=1;} //arcsecant
					if (function_type==6) {res=asin(1/N);is_ok=1;} //arccsc
					if (is_ok)
					{
						if (prec<2) prec=2;
						DeleteElement(Position);
						GenerateASCIINumber(res,(long long)(res+((res>0)?0.01:-0.01)),(fabs(res-(long long)res)<1e-100)?1:0,prec,Position);
						return 1;
					}
				}
			}
		}
	}

	return retval;
}


int CExpression::ComputeHSinCos(int Position, char element_type, int ComputationType)
{
	int retval=0;
	if (Position<0) return 0;
	if (Position>m_NumElements-1) return 0;
	if ((m_pElementList+Position)->Type!=6) return 0;

	int function_type=0;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"sh")==0) function_type=1;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"ch")==0) function_type=2;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"th")==0) function_type=3;
	if (strcmp((m_pElementList+Position)->pElementObject->Data1,"cth")==0) function_type=4;

	CExpression *arg=(CExpression*)((m_pElementList+Position)->pElementObject->Expression1);
	if (!arg) return 0;

	{
		int cnt=0;
		while ((arg->Compute(0,arg->m_NumElements-1,(ComputationType==10)?10:0)) && (cnt<50)) cnt++;
		if (cnt) retval=-1;
	}

	int lvl=arg->FindLowestOperatorLevel((char)0xD7);

	if (lvl>=MulLevel)
	{
		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=0;PF.prec1=0;
		int rval=arg->StrikeoutCommonFactors(0,arg->m_NumElements-1,1,NULL,0,0,1,&PF);
		if (rval)
		{
			double N=PF.N1/PF.N2;
			int prec=PF.prec1;
			{
				/*if (fabs(N)<1e-100)
				{
					//the argument is pure zero
					if ((function_type==1) || (function_type==3)) //arcsinus or tangens
					{
						InsertEmptyElement(Position,1,'0');
						DeleteElement(Position+1);
						return 1;
					}
					if ((function_type==2) || (function_type==5)) //cosinus, secant
					{
						InsertEmptyElement(Position,1,'1');
						DeleteElement(Position+1);
						return 1;
					}
				}*/

				double res;
				if (function_type)
				{

					int is_ok=0;
					if (function_type==1) {res=sinh(N);is_ok=1;} //arcsin
					if (function_type==2) {res=cosh(N);is_ok=1;} //arccos
					if (function_type==3) {res=tanh(N);is_ok=1;} //arctan
					if (function_type==4) {res=1/tanh(N);is_ok=1;} //arccot
					if (is_ok)
					{
						if (prec<2) prec=2;
						DeleteElement(Position);
						GenerateASCIINumber(res,(long long)(res+((res>0)?0.01:-0.01)),(fabs(res-(long long)res)<1e-100)?1:0,prec,Position);
						return 1;
					}
				}
			}
		}
	}

	return retval;
}


//derivates the expression with the given variable
int CExpression::Derivate(CExpression * variable, int internal_call)
{
	//if not function of the 'variable' then the derivation is zero
	if (ContainsVariable(0,m_NumElements-1,variable,0,variable->m_NumElements)==0)
	{
		Delete();
		InsertEmptyElement(0,1,'0');
		return 1;
	}

	int level=FindLowestOperatorLevel();
	if (level==-1)
	{
		int pos=0;
		int minus_sign=0;
		if ((m_pElementList->Type==2) && (GetOperatorLevel(m_pElementList->pElementObject->Data1[0])==PlusLevel))
		{
			if (m_pElementList->pElementObject->Data1[0]=='-') minus_sign=1;
			pos=1;
		}

		if (m_NumElements-pos==1)
		{
			//single element

			tElementStruct *ts=m_pElementList+pos;

			if ((ts->Type==1) && (CompareExpressions(pos,pos,variable,0,variable->m_NumElements-1)))
			{
				//derivation of the 'variable' (dx/dx)
				Delete();
				InsertEmptyElement(0,1,'1');
				return 1;
			}

			if (ts->Type==3)
			{
				CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);
				CExpression *exp=(CExpression*)(ts->pElementObject->Expression2);

				if (exp->ContainsVariable(0,exp->m_NumElements-1,variable,0,variable->m_NumElements)==0)
				{
					//derivation of exponent f(x)^y

					InsertEmptyElement(pos,5,'(');
					CExpression *a2=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
					a2->CopyExpression(exp,0); a2->m_ParenthesesFlags=0x02;
					exp->InsertEmptyElement(exp->m_NumElements,2,'-');
					exp->InsertEmptyElement(exp->m_NumElements,1,'1');
					CExpression *tmp=new CExpression(NULL,NULL,100);
					tmp->CopyExpression(arg,0);
					tmp->Derivate(variable,1);
					InsertEmptyElement(m_NumElements,5,'(');
					CExpression *a=(CExpression*)((m_pElementList+m_NumElements-1)->pElementObject->Expression1);
					a->CopyExpression(tmp,0); a->m_ParenthesesFlags=0x02;
					delete tmp;
					return 1;
				}

			}
			if (ts->Type==4)
			{
				//derivation of fraction
				CExpression *n=(CExpression*)(ts->pElementObject->Expression1);
				CExpression *d=(CExpression*)(ts->pElementObject->Expression2);

				InsertEmptyElement(pos,4,0);
				CExpression *n2=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
				CExpression *d2=(CExpression*)((m_pElementList+pos)->pElementObject->Expression2);
				n2->InsertEmptyElement(0,5,'(');
				CExpression *a1=(CExpression*)((n2->m_pElementList+0)->pElementObject->Expression1);
				n2->InsertEmptyElement(1,5,'(');
				CExpression *a2=(CExpression*)((n2->m_pElementList+1)->pElementObject->Expression1);
				n2->InsertEmptyElement(2,2,'-');
				n2->InsertEmptyElement(3,5,'(');
				CExpression *a3=(CExpression*)((n2->m_pElementList+3)->pElementObject->Expression1);
				n2->InsertEmptyElement(4,5,'(');
				CExpression *a4=(CExpression*)((n2->m_pElementList+4)->pElementObject->Expression1);
				d2->InsertEmptyElement(0,3,'2'); //square
				CExpression *a5=(CExpression*)((d2->m_pElementList+0)->pElementObject->Expression1);
				a5->CopyExpression(d,0); a5->m_ParenthesesFlags=0x02;
				a2->CopyExpression(d,0); a2->m_ParenthesesFlags=0x02;
				a4->CopyExpression(n,0); a4->m_ParenthesesFlags=0x02;

				CExpression *tmp=new CExpression(NULL,NULL,100);

				tmp->CopyExpression(n,0);
				tmp->Derivate(variable,1);
				a1->CopyExpression(tmp,0); a1->m_ParenthesesFlags=0x02;
				tmp->CopyExpression(d,0);
				tmp->Derivate(variable,1);
				a3->CopyExpression(tmp,0); a3->m_ParenthesesFlags=0x02;

				DeleteElement(pos+1);
				delete tmp;
				return 1;
			}

			if (ts->Type==5)
			{
				//derivation of parentheses
				CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);
				arg->Derivate(variable,1);
				return 1;
			}

			if (ts->Type==6)
			{
				//derivation of function
				int done=0;
				CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);
				CExpression *tmp=new CExpression(NULL,NULL,100);
				tmp->CopyExpression(arg,0);
				tmp->Derivate(variable,1);

				if ((ts->pElementObject->Data2[0]&0xE0)!=0x60) //not greek font
				{
					if ((strnicmp(ts->pElementObject->Data1,"log",3)==0) ||
						(strnicmp(ts->pElementObject->Data1,"ln",2)==0))
					{
						CExpression *base=(CExpression*)(ts->pElementObject->Expression2);
						int is_base_null=0;
						if (base==NULL)
						{
							is_base_null=1;
							base=new CExpression(NULL,NULL,100);
							if (strnicmp(ts->pElementObject->Data1,"ln",2)==0)
								base->InsertEmptyElement(0,1,4);  //the 'e' (natural number)
							else
							{
								base->InsertEmptyElement(0,1,0);
								strcpy(base->m_pElementList->pElementObject->Data1,"10");
								base->m_pElementList->pElementObject->Data2[1]=base->m_pElementList->pElementObject->Data2[0];
							}
						}
						InsertEmptyElement(pos,4,0);
						CExpression *n=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
						CExpression *d=(CExpression*)((m_pElementList+pos)->pElementObject->Expression2);
						n->InsertEmptyElement(0,6,17); //ln  (the natural logarithm)
						CExpression *a1=(CExpression*)(n->m_pElementList->pElementObject->Expression1);
						a1->CopyExpression(base,0); a1->m_ParenthesesFlags=0x02;
						d->CopyExpression(arg,0); d->m_ParenthesesFlags=0x02;
						DeleteElement(pos+1);

						if (is_base_null) delete base;
						done=1;
					}
					else if (strnicmp(ts->pElementObject->Data1,"sin",3)==0)
					{
						InsertEmptyElement(pos,6,2); //cos
						CExpression *a1=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
						a1->CopyExpression(arg,0); a1->m_ParenthesesFlags=0x02;
						DeleteElement(pos+1);
						done=1;
					}
					else if (strnicmp(ts->pElementObject->Data1,"cos",3)==0)
					{
						InsertEmptyElement(pos,5,'(');
						CExpression *a1=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
						a1->InsertEmptyElement(1,2,'-');
						a1->InsertEmptyElement(1,6,1); //sin
						CExpression *a3=(CExpression*)((a1->m_pElementList+1)->pElementObject->Expression1);
						a3->CopyExpression(arg,0); a3->m_ParenthesesFlags=0x02;
						DeleteElement(pos+1);
						done=1;
					}
					else if ((strnicmp(ts->pElementObject->Data1,"tg",2)==0) ||
						(strnicmp(ts->pElementObject->Data1,"tan",3)==0))
					{
						InsertEmptyElement(pos,5,'(');
						CExpression *a1=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
						a1->InsertEmptyElement(1,2,'-');
						a1->InsertEmptyElement(1,6,4); //ctg
						CExpression *a3=(CExpression*)((a1->m_pElementList+1)->pElementObject->Expression1);
						a3->CopyExpression(arg,0); a3->m_ParenthesesFlags=0x02;
						DeleteElement(pos+1);
						done=1;
					}
					else if (strnicmp(ts->pElementObject->Data1,"cot",3)==0)
					{
						InsertEmptyElement(pos,5,'(');
						CExpression *a1=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
						a1->InsertEmptyElement(1,2,'-');
						a1->InsertEmptyElement(1,6,3); //tg
						CExpression *a3=(CExpression*)((a1->m_pElementList+1)->pElementObject->Expression1);
						a3->CopyExpression(arg,0); a3->m_ParenthesesFlags=0x02;
						DeleteElement(pos+1);
						done=1;
					}
				}
				if (done)
				{
					InsertEmptyElement(pos,5,'(');
					CExpression *a2=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
					a2->CopyExpression(tmp,0); a2->m_ParenthesesFlags=0x02;
				}
				delete tmp;
				if (done) return 1;
			}

			if (ts->Type==8)
			{
				//derivation of root
				CExpression *base=(CExpression*)(ts->pElementObject->Expression2);
				CExpression *arg=(CExpression*)(ts->pElementObject->Expression1);

				if ((base==NULL) || (base->ContainsVariable(0,base->m_NumElements-1,variable,0,variable->m_NumElements)==0))
				{
					int is_base_null=0;
					if (base==NULL)
					{
						is_base_null=1;
						base=new CExpression(NULL,NULL,100);
						base->InsertEmptyElement(0,1,'2');
					}
					CExpression *tmp=new CExpression(NULL,NULL,100);
					
					InsertEmptyElement(pos,4,0);
					CExpression *n=(CExpression*)((m_pElementList+pos)->pElementObject->Expression1);
					CExpression *d=(CExpression*)((m_pElementList+pos)->pElementObject->Expression2);
					tmp->CopyExpression(arg,0);
					tmp->Derivate(variable,1);
					n->CopyExpression(tmp,0);

					d->InsertEmptyElement(0,5,'(');
					CExpression *a1=(CExpression*)((d->m_pElementList+0)->pElementObject->Expression1);
					a1->CopyExpression(base,0); a1->m_ParenthesesFlags=0x02;
					if (is_base_null)
						d->InsertEmptyElement(1,8,1);
					else
						d->InsertEmptyElement(1,8,0);
					CExpression *a2=(CExpression*)((d->m_pElementList+1)->pElementObject->Expression1);
					CExpression *a3=(CExpression*)((d->m_pElementList+1)->pElementObject->Expression2);
					if (a3)
					{
						a3->CopyExpression(base,0);
					}
					a2->InsertEmptyElement(0,3,0);
					CExpression *a4=(CExpression*)(a2->m_pElementList->pElementObject->Expression1);
					CExpression *a5=(CExpression*)(a2->m_pElementList->pElementObject->Expression2);
					a4->CopyExpression(arg,0); a4->m_ParenthesesFlags=0x02;
					a5->CopyExpression(base,0);
					a5->InsertEmptyElement(a5->m_NumElements,2,'-');
					a5->InsertEmptyElement(a5->m_NumElements,1,'1');

					if (is_base_null) delete base;
					delete tmp;
					DeleteElement(pos+1);
					return 1;
				}
			}
		}
	}
	else if (level==MulLevel)
	{
		char et,p;
		int l=GetElementLen(0,m_NumElements-1,MulLevel,&et,&p);
		CExpression *tmp1=new CExpression(NULL,NULL,100);
		CExpression *tmp2=new CExpression(NULL,NULL,100);
		for (int k=0;k<l;k++)
			tmp1->InsertElement(m_pElementList+k,tmp1->m_NumElements);
		for (int k=l;k<m_NumElements;k++)
			tmp2->InsertElement(m_pElementList+k,tmp2->m_NumElements);
		
		Delete();
		InsertEmptyElement(0,5,'(');
		CExpression *a1=(CExpression*)((m_pElementList+0)->pElementObject->Expression1);
		InsertEmptyElement(1,5,'(');
		CExpression *a2=(CExpression*)((m_pElementList+1)->pElementObject->Expression1);
		InsertEmptyElement(2,2,'+');
		InsertEmptyElement(3,5,'(');
		CExpression *a3=(CExpression*)((m_pElementList+3)->pElementObject->Expression1);
		InsertEmptyElement(4,5,'(');
		CExpression *a4=(CExpression*)((m_pElementList+4)->pElementObject->Expression1);

		a2->CopyExpression(tmp2,0); a2->m_ParenthesesFlags=0x02;
		a3->CopyExpression(tmp1,0); a3->m_ParenthesesFlags=0x02;

		tmp1->Derivate(variable,1);
		tmp2->Derivate(variable,1);

		a1->CopyExpression(tmp1,0); a1->m_ParenthesesFlags=0x02;
		a4->CopyExpression(tmp2,0); a4->m_ParenthesesFlags=0x02;

		int ccc=m_NumElements;
		for (int k=5;k<ccc;k++)
			DeleteElement(5);
		
		delete tmp1;
		delete tmp2;
		return 1;
	}
	else if (level==PlusLevel)
	{
		CExpression *res=new CExpression(NULL,NULL,100);

		int pos=0;
		while (1)
		{
			char et,p;
			int l=GetElementLen(pos,m_NumElements-1,level,&et,&p);
			if (l==0) break;

			CExpression *tmp=new CExpression(NULL,NULL,100);
			for (int k=pos+p;k<pos+l;k++)
				tmp->InsertElement(m_pElementList+k,tmp->m_NumElements);

			tmp->Derivate(variable,1);
			if (p)
				res->InsertEmptyElement(res->m_NumElements,2,et);
			res->InsertEmptyElement(res->m_NumElements,5,'(');
			CExpression *a=(CExpression*)((res->m_pElementList+res->m_NumElements-1)->pElementObject->Expression1);
			a->CopyExpression(tmp,0); a->m_ParenthesesFlags=0x02;

			delete tmp;

			pos+=l;
			if (pos>m_NumElements-1) break;
		}

		CopyExpression(res,0);
		delete res;
		return 1;
	}

	if (!internal_call) return 0;

	InsertEmptyElement(0,4,1); //derivation
	CExpression *n=(CExpression *)(m_pElementList->pElementObject->Expression1);
	CExpression *d=(CExpression *)(m_pElementList->pElementObject->Expression2);
	CExpression *narg=(CExpression *)(n->m_pElementList->pElementObject->Expression1);
	CExpression *darg=(CExpression *)(d->m_pElementList->pElementObject->Expression1);
	int ccc=m_NumElements;
	for (int kk=1;kk<ccc;kk++)
	{
		narg->InsertElement(m_pElementList+1,narg->m_NumElements);
		DeleteElement(1);
	}
	darg->CopyExpression(variable,0); darg->m_ParenthesesFlags=0x02;

	return 1;
}


//Functions and structures to support function plotting
typedef struct
{
	int NumPositions;
	struct
	{
		CExpression *expr;
		short position;
		char variable_type;
	} positions[50];
	int starting_point;  //where the right side of expression actually starts
	char equation_type; //type of equation ('=', '<', '>'...)
} tVariablePositions;

CRITICAL_SECTION section3;
int wwwwxxxx=0;
int CExpression::PlotterGetEquationInfo(CExpression **variable,int *position,int *starting_point,char *equation_type)
{
	//this function gets the variable out


	int sp=0;
	if ((equation_type) && (starting_point))
	{
		*equation_type='=';
		*starting_point=0;
		int level=this->FindLowestOperatorLevel('+');
		if (level==EqLevel)
		{
			char et,p;
			int l=GetElementLen(0,m_NumElements-1,level,&et,&p);
			if (l==0) {return 0;}
			if (p==1) l=0; //in the case the equation starts with '='  (example:  =x^2)
			if (l>=m_NumElements-1) {return 0;}
			*starting_point=l+1;
			*equation_type=et;
		}
		else if (level<PlusLevel)
			{return 0;}
		sp=*starting_point;
	}

	if ((variable==NULL) || (position==NULL)) {return 1;}

	for (int i=sp;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if (ts->Type==1)
		{
			double N;
			int prec;
			if (ts->pElementObject->Data1[0])
			if (!IsPureNumber(i,1,&N,&prec))
			{
				if ((ts->pElementObject->Data1[1]!=0) ||
					((ts->pElementObject->Data1[0]!='e') && ((ts->pElementObject->Data2[0]&0xE0)!=0x60)) ||
					((ts->pElementObject->Data1[0]!='p') && ((ts->pElementObject->Data2[0]&0xE0)==0x60)))
				{
					*position=i;
					*variable=this;
					return 1;
				}
			}
		}
		if ((ts->Type!=0) && (ts->Type!=2) && (ts->Type!=11) && (ts->Type!=12))
		{
			if (ts->pElementObject->Expression1)
				if (((CExpression*)(ts->pElementObject->Expression1))->PlotterGetEquationInfo(variable,position,NULL,NULL)) {return 1;}
			if (ts->pElementObject->Expression2)
				if (((CExpression*)(ts->pElementObject->Expression2))->PlotterGetEquationInfo(variable,position,NULL,NULL)) {return 1;}
			if (ts->pElementObject->Expression3)
				if (((CExpression*)(ts->pElementObject->Expression3))->PlotterGetEquationInfo(variable,position,NULL,NULL)) {return 1;}
		}
	}

	return 0;
}

void *CExpression::PlotterPrepareVariablePositions(void *VP)
{
	if (wwwwxxxx==0) {InitializeCriticalSection(&section3);wwwwxxxx=1;}
	int cntrr=0;
	while (!TryEnterCriticalSection(&section3))
	{
		Sleep(10);cntrr++;if (cntrr>300) {return NULL;}		
	}
	tVariablePositions *VarPos=(tVariablePositions*)VP;

	try
	{
		int starting_point=0;
		if (VarPos==NULL)
		{
			//check the structure of expression
			char type;
			if (!PlotterGetEquationInfo(NULL,NULL,&starting_point,&type)) {LeaveCriticalSection(&section3);return NULL;}

			//reserve memory
			//VarPos=(tVariablePositions*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,sizeof(tVariablePositions));
			VarPos=new tVariablePositions; memset(VarPos,0,sizeof(tVariablePositions));
			VarPos->NumPositions=0;

			//store the original (will be needed during calculation)
			//VarPos->original=new CExpression(NULL,NULL,100);
			//VarPos->original->CopyExpression(this,0);
			VarPos->starting_point=starting_point;
			VarPos->equation_type=type;
		}

		for (int i=starting_point;i<m_NumElements;i++)
		{
			tElementStruct *ts=m_pElementList+i;
			if (ts->Type==1)
			{
				if ((ts->pElementObject->Data1[1]==0) && (ts->pElementObject->Data1[0]=='e') && ((ts->pElementObject->Data2[0]&0xE0)!=0x60))
				{
					VarPos->positions[VarPos->NumPositions].position=i;
					VarPos->positions[VarPos->NumPositions].expr=this;
					VarPos->positions[VarPos->NumPositions].variable_type=1;
					if (VarPos->NumPositions<50) VarPos->NumPositions++;
				}
				else if ((ts->pElementObject->Data1[1]==0) && (ts->pElementObject->Data1[0]=='p') && ((ts->pElementObject->Data2[0]&0xE0)==0x60))
				{
					VarPos->positions[VarPos->NumPositions].position=i;
					VarPos->positions[VarPos->NumPositions].expr=this;
					VarPos->positions[VarPos->NumPositions].variable_type=2;
					if (VarPos->NumPositions<50) VarPos->NumPositions++;
				}
				else
				{
					double N;
					int prec;
					if (!IsPureNumber(i,1,&N,&prec))
					{
						VarPos->positions[VarPos->NumPositions].position=i;
						VarPos->positions[VarPos->NumPositions].expr=this;
						VarPos->positions[VarPos->NumPositions].variable_type=0;
						if (VarPos->NumPositions<50) VarPos->NumPositions++;
					}
				}
			}
			if ((ts->Type!=0) && (ts->Type!=2) && (ts->Type!=11) && (ts->Type!=12))
			{
				if (ts->pElementObject->Expression1)
					((CExpression*)(ts->pElementObject->Expression1))->PlotterPrepareVariablePositions(VarPos);
				if (ts->pElementObject->Expression2)
					((CExpression*)(ts->pElementObject->Expression2))->PlotterPrepareVariablePositions(VarPos);
				if (ts->pElementObject->Expression3)
					((CExpression*)(ts->pElementObject->Expression3))->PlotterPrepareVariablePositions(VarPos);
			}
		}
	}
	catch(...)
	{
		LeaveCriticalSection(&section3);return NULL;
	}
	LeaveCriticalSection(&section3);
	return (void*)VarPos;
}

int CExpression::PlotterReleaseVariablePositions(void *VarPos)
{
	if (wwwwxxxx==0) {InitializeCriticalSection(&section3);wwwwxxxx=1;}
	int cntrr=0;
	while (!TryEnterCriticalSection(&section3))
	{
		Sleep(10);cntrr++;if (cntrr>300) {return 0;}		
	}

	try
	{
	//this->CopyExpression(((tVariablePositions*)VarPos)->original,0);
	//delete ((tVariablePositions*)VarPos)->original;
	//HeapFree(ProcessHeap,0,VarPos);

	delete VarPos;
	}
	catch(...)
	{
		LeaveCriticalSection(&section3);return 0;
	}
	LeaveCriticalSection(&section3);
	return 1;
}
//int sshit=0;
double CExpression::PlotterCalculateFunctionValue(double X,void *VP)
{
	if (wwwwxxxx==0) {InitializeCriticalSection(&section3);wwwwxxxx=1;}
	int cntrr=0;
	while (!TryEnterCriticalSection(&section3))
	{
		Sleep(10);cntrr++;if (cntrr>300) {return sqrt(-1.0);}		
	}

	tVariablePositions *VarPos=(tVariablePositions*)VP;

	//first replace all variables with the given value

	is_call_from_ploter=1;

	try
	{
		char ASCIIx[50];
		//sprintf(ASCIIx,"%.12lf",X);
		sprintf(ASCIIx,"%.1lf",X); //we don't need very high precision because numbers are actually writen as floats
		ASCIIx[14]=0;


		for (int i=0;i<VarPos->NumPositions;i++)
		{
			tElementStruct *ts=(VarPos->positions[i].expr)->m_pElementList+VarPos->positions[i].position;
			memset(ts->pElementObject->Data2,0,24);
			ts->pElementObject->Data1[14]=0; 
			ts->pElementObject->Data1[15]=126;
			if (VarPos->positions[i].variable_type==0)
			{
				strcpy(ts->pElementObject->Data1,ASCIIx);
				(*((double*)&(ts->pElementObject->Data1[16])))=fabs(X);
			}
			else if (VarPos->positions[i].variable_type==1)
			{
				strcpy(ts->pElementObject->Data1,"2.71");
				(*((double*)&(ts->pElementObject->Data1[16])))=2.71828182845904523;
			}
			else if (VarPos->positions[i].variable_type==2)
			{
				strcpy(ts->pElementObject->Data1,"3.14");
				(*((double*)&(ts->pElementObject->Data1[16])))=3.141592653589793238;
			}
		}
	}
	catch(...)
	{
		is_call_from_ploter=0;
		LeaveCriticalSection(&section3);return sqrt(-1.0);
	}

	CExpression *tmp;
	try
	{
		tmp=new CExpression(NULL,NULL,100);
		if (VarPos->starting_point==0) {tmp->m_ParenthesesFlags=this->m_ParenthesesFlags;tmp->m_ParentheseShape=this->m_ParentheseShape;}
		for (int i=VarPos->starting_point;i<m_NumElements;i++)
			tmp->InsertElement(this->m_pElementList+i,tmp->m_NumElements);
	}
	catch(...) 
	{
		is_call_from_ploter=0;
		LeaveCriticalSection(&section3);return sqrt(-1.0);
	}

	try
	{
		int cntr=0;
		while ((tmp->Compute(0,tmp->m_NumElements-1,10)) && (cntr<50)) cntr++;
	}
	catch(...)
	{
		is_call_from_ploter=0;
		LeaveCriticalSection(&section3);return sqrt(-1.0);
	}

	tPureFactors PF;
	PF.N1=PF.N2=1.0;
	PF.is_frac1=0;
	PF.prec1=0;

	int rval=0;
	try
	{
		rval=tmp->StrikeoutCommonFactors(0,tmp->m_NumElements-1,1,NULL,0,0,1,&PF);
		delete tmp;
	}
	catch(...)
	{
		is_call_from_ploter=0;
		LeaveCriticalSection(&section3);return sqrt(-1.0);

	}

	double retval=0;

	try
	{
	if (!rval)
	{
		//found no unique solution
		double f=sqrt(-1.0);
		is_call_from_ploter=0;
		LeaveCriticalSection(&section3);
		return f; //intentionally returning NaN
	}

	retval=PF.N1/PF.N2;
	if (_finite(retval))
	{
		if (retval<-1e+48) retval=-1e+48;
		if (retval>1e+48) retval=1e+48;
		is_call_from_ploter=0;
		LeaveCriticalSection(&section3);
		return retval;
	}
	if (_isnan(retval)) {is_call_from_ploter=0;return retval;}
	//infinite numbers
	if (PF.N1*PF.N2<0)
	{is_call_from_ploter=0;LeaveCriticalSection(&section3);return -1e+48;}
	else if (PF.N1*PF.N2>0)
	{is_call_from_ploter=0;LeaveCriticalSection(&section3);return 1e+48;}
	else
	{
		is_call_from_ploter=0;
		if (PF.N1<0) 
		{LeaveCriticalSection(&section3);return -1e+48;}
		else
		{LeaveCriticalSection(&section3);return 1e+48;}
	}
	}
	catch(...)
	{
		is_call_from_ploter=0;
		LeaveCriticalSection(&section3);return sqrt(-1.0);
	}

	is_call_from_ploter=0;
	LeaveCriticalSection(&section3);
	return retval;
}


//this functions substitutes into Base from the Substitute 
//Base - the base expression into which it will be substitutetd
//Substitute - expression or equation from where substitution will be made (extracted)
//Variable - the variable (if defined) that will be used for substittion
int CExpression::MakeSubstitution(CExpression *Substitute, CExpression *Variable)
{
	//validate input parameters
	if (Substitute==NULL) return 0;
	if (this->m_pElementList->Type==0) return 0;
	if (Substitute->m_pElementList->Type==0) return 0;

	if (!this->IsSuitableForComputation()) return 0;
	if (!Substitute->IsSuitableForComputation()) return 0;
	if ((Variable) && (Variable->m_pElementList->Type))
		if (!Variable->IsSuitableForComputation()) return 0;
	if (Substitute->FindLowestOperatorLevel((char)0xD7)<EqLevel) return 0;

	if (Substitute->FindLowestOperatorLevel()!=EqLevel) return 0;
	
	//transform the Substitute into simple equation - delete all medium elements (leave first and last only)
	int first_end=0;
	while (first_end<Substitute->m_NumElements)
	{
		if ((((Substitute->m_pElementList)+first_end)->Type==2) &&
			(GetOperatorLevel((Substitute->m_pElementList+first_end)->pElementObject->Data1[0])==EqLevel))
			break;
		first_end++;
	}
	if (first_end>=Substitute->m_NumElements) {return 0;} //strange error
	int last_start=Substitute->m_NumElements-1;
	while (last_start>=0)
	{
		if ((((Substitute->m_pElementList)+last_start)->Type==2) &&
			(GetOperatorLevel((Substitute->m_pElementList+last_start)->pElementObject->Data1[0])==EqLevel))
			break;
		last_start--;
	}
	if (last_start<first_end) {return 0;} //strange error

	for (int i=0;i<last_start-first_end+1;i++)
		Substitute->DeleteElement(first_end);

	//force it into equation (even if it was non-equation). This is questionable
	Substitute->InsertEmptyElement(first_end,2,'=');
	

	CExpression *var=new CExpression(NULL,NULL,100);

	//if the Variable is not defined, try to conclude what variable to be used for substitution
	if ((Variable) && (Variable->m_pElementList->Type))
	{
		//variable must be of appropriate level
		if (Variable->FindLowestOperatorLevel((char)0xD7)<PlusLevel) {delete var;return 0;}

		tPureFactors PF;
		PF.N1=PF.N2=1.0;
		PF.is_frac1=PF.prec1=0;
		if (!Variable->StrikeoutCommonFactors(0,Variable->m_NumElements-1,1,NULL,0,0,1,&PF))
		{
			//we are going to use the variable as defined
			Variable->StrikeoutRemove(0,Variable->m_NumElements-1);
			var->CopyExpression(Variable,0);
		}
		else
		{
			//the variable is useless (only pure numbers), we will try to determine our own (down latter)
			delete var;
			return 0;
		}
	}
	else
	{
		//the variable is not defined (or is empty) so we are going
		//to try to determine if there is a suitable varaibles

		if (Substitute->FindLowestOperatorLevel(0,first_end-1,(char)0xD7)<PlusLevel) {delete var;return 0;} //strange error
		if (Substitute->FindLowestOperatorLevel(first_end+1,Substitute->m_NumElements-1,(char)0xD7)<PlusLevel) {delete var; return 0;} //strange error

		//create list of all variables of the Substitute, then try for every 
		//variable if it is also present in the Base
		int summand_no=0;
		tVariableList *VarList=(tVariableList*)Substitute->GenerateVariableList(0,Substitute->m_NumElements-1,&summand_no);
		if (VarList==NULL) {delete var;return 0;} //unexpected error

		//now go throught list of all variables and check if it exists in the Base
		int founds=0;
		int fnd=0;
		for (int i=0;i<VarList->NumVariables;i++)
		{
			if (this->ContainsVariable(0,this->m_NumElements-1,VarList->Variables[i].variable,VarList->Variables[i].pos,VarList->Variables[i].len))
			{
				founds++;
				fnd=i;
			}
		}
		if (founds==1)
		{
			//we found one and only one variable shared between Base and Substitute
			//we will use it
			for (int i=0;i<VarList->Variables[fnd].len;i++)
				var->InsertElement(VarList->Variables[fnd].variable->m_pElementList+VarList->Variables[fnd].pos+i,var->m_NumElements);
		}

		//we can now delete the variable list
		FreeVariableList(VarList);

		//if still the variable is not defined, define it as the left side
		//of the Substitute equation
		if (var->m_pElementList->Type==0)
		{
			for (int i=0;i<first_end;i++)
				var->InsertElement(Substitute->m_pElementList+i,var->m_NumElements);
		}
		
		if (var->m_pElementList->Type==0) {delete var; return 0;} //we were unable to determine the variable
	}


	//now we have:
	//Base
	//Substitute (in form of equation)
	//var (the variable that is used in substitution)


	//We proceed by extracting the variable 'var' from 'Substitute' onto the left side
	int cnt=0;
	try
	{
		int retval=0;
		int ret=1;
		int prev_ret=1;
		while (cnt<50)
		{
			if (cnt)
			{
				ret=Substitute->ExtractVariable(var,0,var->m_NumElements,ret);
				if (Substitute->ContainsVariable(0,Substitute->m_NumElements-1,var,0,var->m_NumElements)==0)
				{
					//an error - variable cannot be extracted
					delete var;
					return 0;
				}
			}
			else
			{
				//if there are no variables on the right side, try substitution
				//(otherwise, extract)
				char et,p;
				int l=Substitute->GetElementLen(0,Substitute->m_NumElements-1,EqLevel,&et,&p);
				if (Substitute->ContainsVariable(l+1,Substitute->m_NumElements-1,var,0,var->m_NumElements))
				{
					cnt++;
					continue;
				}
			}
			
			if ((ret==0) || (cnt==0) || ((ret==4) && (prev_ret!=ret)))
			{
				char et,p;
				int l=Substitute->GetElementLen(0,Substitute->m_NumElements-1,EqLevel,&et,&p);
				if ((l==0) || (l==Substitute->m_NumElements)) {delete var; return 0;} //strange error
				int l2=Substitute->GetElementLen(l+1,Substitute->m_NumElements-1,EqLevel,&et,&p);
				if ((l2==0) || (l2+l+1!=Substitute->m_NumElements)) {delete var;return 0;} //strange error
			
				CExpression *Find=new CExpression(NULL,NULL,100);
				for (int i=0;i<l;i++)
					Find->InsertElement(Substitute->m_pElementList+i,Find->m_NumElements);

				CExpression *Replace=new CExpression(NULL,NULL,100);
				for (int i=l+1;i<Substitute->m_NumElements;i++)
					Replace->InsertElement(Substitute->m_pElementList+i,Replace->m_NumElements);

				//we will try to find the left part of the Substitute
				if (this->FindReplace(0,this->m_NumElements-1,Find,Replace))
					retval=1;

				delete Find;
				delete Replace;

				if (ret==0) break; //we finished
			}
			prev_ret=ret;
			cnt++;
		}

		delete var;
		return retval;
	}
	catch(...)
	{
		delete var;
		return 0;
	}


	return 0;
}



void *CExpression::GenerateVariableList(int StartPos,int EndPos,int *summand_no, tVariableList *VarList)
{
	int prim_level=0;
	if (VarList==NULL)
	{
		prim_level=1;
		VarList=(tVariableList*)HeapAlloc(ProcessHeap,HEAP_ZERO_MEMORY,sizeof(tVariableList));
		if (VarList==NULL) return NULL;
		for (int i=0;i<MAX_SUMMANDS;i++) VarList->Constants[i].N1=VarList->Constants[i].N2=1.0;
		*summand_no=0;
	}

	int Level=FindLowestOperatorLevel(StartPos,EndPos,'+');
	if (Level<PlusLevel)
	{
		int pos=StartPos;
		while (1)
		{
			char et,p;
			int l=GetElementLen(pos,EndPos,Level,&et,&p);
			if (l==0) break;

			//recursively call
			VarList=(tVariableList*)GenerateVariableList(pos+p,pos+l-1,summand_no,VarList);
			if (VarList==NULL) return NULL;
			
			pos+=l;
			if (pos>EndPos) break;
		}
		return VarList;
	}


	//create list of all variables (run through all summands and call 'ExtractVariables')
	int pos=StartPos;
	while (1)
	{
		char et,p;
		int l=GetElementLen(pos,EndPos,PlusLevel,&et,&p);
		if (l==0) break;

		if (et=='-') VarList->Constants[*summand_no].N1=-VarList->Constants[*summand_no].N1;
		ExtractVariablesMode=1;
		ExtractVariables(pos+p,pos+l-1,1.0,*summand_no,VarList);
		ExtractVariablesMode=0;

		(*summand_no)++;
		if ((*summand_no)>=MAX_SUMMANDS)
		{
			FreeVariableList(VarList);
			return NULL;
		}

		pos+=l;
		if (pos>EndPos) break;
	}

	//if not even a single variable found - return error
	if ((VarList->NumVariables==0) && (prim_level))
	{
		HeapFree(ProcessHeap,0,VarList);
		return NULL;
	}

	return (void*)VarList;
}


void CExpression::FreeVariableList(tVariableList *VarList)
{
	if (VarList==NULL) return;
	for (int i=0;i<MAX_VARIABLES;i++)
		if (VarList->Variables[i].exponent)
			delete VarList->Variables[i].exponent;
	HeapFree(ProcessHeap,0,VarList);
}

//find and replace (if 'Replace==NULL' then find only)
int CExpression::FindReplace(int StartPos,int EndPos,CExpression *Find, CExpression *Replace)
{
	int occr=0;
	int BaseLvl=FindLowestOperatorLevel(StartPos,EndPos,(char)0xD7);
	int FindLvl=Find->FindLowestOperatorLevel((char)0xD7);
	if (Replace)
	{
		if (this->m_pPaternalElement)
		{
			if (((this->m_pPaternalElement->m_Type==1) && (this==(CExpression*)this->m_pPaternalElement->Expression1)) ||
				((this->m_pPaternalElement->m_Type==6) && (this==(CExpression*)this->m_pPaternalElement->Expression2)) ||
				((this->m_pPaternalElement->m_Type==5) && (this==(CExpression*)this->m_pPaternalElement->Expression2)))
				return 0; //we do not replace in indexes
		}
		//the find shuld not have leading minus or plus (for MulLevel)
		if ((FindLvl>=MulLevel) && (Find->m_pElementList->Type==2))
		{
			char ch=Find->m_pElementList->pElementObject->Data1[0];
			if ((ch=='+') || (ch=='-') || (ch==(char)0xD7))
			{
				Find->DeleteElement(0);
				if (ch=='-')
				{
					if ((Replace->FindLowestOperatorLevel((char)0xD7)<MulLevel) || (Replace->m_pElementList->Type==2))
					{
						Replace->InsertEmptyElement(0,5,'(');
						CExpression *a=(CExpression*)(Replace->m_pElementList->pElementObject->Expression1);
						while (Replace->m_NumElements>1)
						{
							a->InsertElement(Replace->m_pElementList+1,a->m_NumElements);
							Replace->DeleteElement(1);
						}
					}
					Replace->InsertEmptyElement(0,2,'-');
				}
			}
		}
	}
	

	if (BaseLvl<FindLvl)
	{
		int pos=StartPos;
		while(1)
		{
			char et,p;
			int l=GetElementLen(pos,EndPos,BaseLvl,&et,&p);
			if (l==0) break;

			CExpression *tmp=new CExpression(NULL,NULL,100);
			for (int i=pos+p;i<pos+l;i++)
				tmp->InsertElement(m_pElementList+i,tmp->m_NumElements);

			int tt=tmp->FindReplace(0,tmp->m_NumElements-1,Find,Replace);
			occr+=tt;
			if ((tt) && (Replace))
			{
				int delta=m_NumElements;
				for (int i=pos;i<pos+l;i++)
					DeleteElement(pos);
				pos=InsertSequence(et,pos,tmp,0,tmp->m_NumElements-1);
				EndPos+=m_NumElements-delta;
				l=0;
			}

			delete tmp;

			pos+=l;
			if (pos>EndPos) break;
		}

		return occr;
	}


	//check every element and test its subexpressions
	for (int i=StartPos;i<=EndPos;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if ((ts->pElementObject) && (ts->Type))
		{
			if (ts->pElementObject->Expression1)
				occr+=((CExpression*)ts->pElementObject->Expression1)->FindReplace(0,((CExpression*)ts->pElementObject->Expression1)->m_NumElements-1,Find,Replace);
			if (ts->pElementObject->Expression2)
				occr+=((CExpression*)ts->pElementObject->Expression2)->FindReplace(0,((CExpression*)ts->pElementObject->Expression2)->m_NumElements-1,Find,Replace);
			if (ts->pElementObject->Expression3)
				occr+=((CExpression*)ts->pElementObject->Expression3)->FindReplace(0,((CExpression*)ts->pElementObject->Expression3)->m_NumElements-1,Find,Replace);
		}
	}

	if (BaseLvl==FindLvl)
	{

		//first try if it is possible to make substitution the simple way
		//this way, we can place replacement at proper position
		if (Replace)
		{
			//first make markings on Replace variables, beacuse we don't want to
			//make infinite loop by replacing already replaced variables
			for (int i=0;i<Replace->m_NumElements;i++)
				(Replace->m_pElementList+i)->Decoration|=0x40;


			int pos=StartPos;
			while (1)
			{
				char et,p;
				int l=GetElementLen(pos,EndPos,BaseLvl,&et,&p);
				if (l==0) break;

				if (BaseLvl>PlusLevel)
				{
					if ((p==0) && ((this->m_pElementList+pos)->Type==2) &&
						(GetOperatorLevel((this->m_pElementList+pos)->pElementObject->Data1[0])==PlusLevel))
						{pos++;l--;}
				}

				int pos2=0;
				int pos3=pos;
				int inverted=-1;
				while (1)
				{
					char et2,p2,et3,p3;
					int l2=Find->GetElementLen(pos2,Find->m_NumElements-1,BaseLvl,&et2,&p2);
					if (l2==0) break;
					int l3=GetElementLen(pos3,EndPos,BaseLvl,&et3,&p3);
					if (l3==0) break;

					if (inverted==-1)
					{
						if (BaseLvl==MulLevel)
						{
							if ((et2==(char)0xD7) && (et3=='/')) inverted=1;
							else if ((et2=='/') && (et3==(char)0xD7)) inverted=1;
							else inverted=0;
						}
						else if (BaseLvl==PlusLevel)
						{
							if (((et2=='+') && (et3=='-')) ||
								((et2=='-') && (et3=='+')) ||
								((et2==(char)0xB1) && (et3==(char)0xB2)) ||
								((et2==(char)0xB2) && (et3==(char)0xB3))) inverted=1;
							else inverted=0;
						}
						else
							inverted=0;
					}
					
					if (inverted)
					{
						if (et3=='+') et3='-';
						else if (et3=='-') et3='+';
						else if (et3==(char)0xB2) et3=(char)0xB1;
						else if (et3==(char)0xB1) et3=(char)0xB2;
						else if (et3=='/') et3=(char)0xD7;
						else if (et3==(char)0xD7) et3='/';
					}

					if (et2!=et3) break;
					if (CompareExpressions(pos3+p3,pos3+l3-1,Find,pos2+p2,pos2+l2-1)==0) break;

					pos2+=l2;
					if (pos2>Find->m_NumElements-1)
					{
						if (Replace)
						{
							int delta=m_NumElements;
							for (int i=pos;i<pos3+l3;i++)
								DeleteElement(pos);
							char ett=et;
							if (BaseLvl==MulLevel) ett=(inverted)?'/':(char)0xD7;
							if (BaseLvl==PlusLevel) ett=(inverted)?'-':'+';
							pos=InsertSequence(ett,pos,Replace,0,Replace->m_NumElements-1);
							delta=m_NumElements-delta;
							EndPos+=delta;
							l=0;
						}
						occr++;
						break;
					}
					pos3+=l3;
					if (pos3>EndPos) break;
				}
				pos+=l;
				if (pos>EndPos) break;
			}
		}


		if (BaseLvl==PlusLevel)
		{
			CExpression *fnd=new CExpression(NULL,NULL,100);
			fnd->CopyExpression(Find,0);
			CExpression *base=new CExpression(NULL,NULL,100);
			for (int i=StartPos;i<=EndPos;i++)
				base->InsertElement(m_pElementList+i,base->m_NumElements);

			int cnt=0;
			while ((base->Compute(0,base->m_NumElements-1,0)) && (cnt<50)) cnt++;

			cnt=0;
			while ((fnd->Compute(0,fnd->m_NumElements-1,0)) && (cnt<50)) cnt++;

			int is_factor_defined=0;
			double factorN,factorD;
			int factorPrec=0,factorFrac=0;
			int pos=0;
			while (1)
			{
				char et,p;
				int l=fnd->GetElementLen(pos,fnd->m_NumElements-1,PlusLevel,&et,&p);
				if (l==0) break;


				int found=0;
				int pos2=0;
				while (1)
				{
					char et2,p2;
					int l2=base->GetElementLen(pos2,base->m_NumElements-1,PlusLevel,&et2,&p2);
					if (l2==0) break;

					tPureFactors PF;
					PF.N1=PF.N2=PF.N3=PF.N4=1.0;
					PF.is_frac1=PF.is_frac2=0;
					PF.prec1=PF.prec2=0;
					int res=base->StrikeoutCommonFactors(pos2+p2,pos2+l2-1,1,fnd,pos+p,pos+l-1,1,&PF);
					base->StrikeoutRemove(pos2+p2,pos2+l2-1);
					fnd->StrikeoutRemove(pos+p,pos+l-1);
					if ((et2=='+') && (et=='-')) {PF.N3=-PF.N3;et2=et;}
					if ((et2=='-') && (et=='+')) {PF.N3=-PF.N3;et2=et;}
					if ((et2==(char)0xB1) && (et==(char)0xB2)) {PF.N3=-PF.N3;et2=et;}
					if ((et2==(char)0xB2) && (et==(char)0xB1)) {PF.N3=-PF.N3;et2=et;}

					if ((res) && (et2==et))
					{
						if (PF.prec1>factorPrec) factorPrec=PF.prec1;
						if (PF.prec2>factorPrec) factorPrec=PF.prec2;
						if ((PF.is_frac1) || (PF.is_frac2)) factorFrac=1;
						double fN=PF.N1*PF.N4;
						double fD=PF.N2*PF.N3;
						if (!is_factor_defined)
							{factorN=fN;factorD=fD;found=1;is_factor_defined=1;}
						else
							if (fabs(fN/fD-factorN/factorD)<1e-100) {found=1;}
						if (found)
						{
							for (int ii=pos2;ii<pos2+l2;ii++)
								(base->m_pElementList+ii)->IsSelected|=0x01;
							break;
						}
					}

					pos2+=l2;
					if (pos2>base->m_NumElements-1) break;
				}

				if (found==0) break;

				pos+=l;
				if (pos>fnd->m_NumElements-1)
				{
					if (Replace)
					{
						int minus=0;
						if (factorD<0) {factorD=-factorD;factorN=-factorN;}
						if (factorN<0) {minus=1;factorN=-factorN;}

						base->InsertEmptyElement(base->m_NumElements,2,(minus)?'-':'+');
						int t=base->GenerateASCIIFraction(base->m_NumElements,factorN,factorD,factorPrec,factorFrac);
						base->InsertSequence((char)0xD7,base->m_NumElements,Replace,0,Replace->m_NumElements-1);

						for (int i=0;i<base->m_NumElements;i++)
							if ((base->m_pElementList+i)->IsSelected&0x01)
							{
								base->DeleteElement(i);
								i--;
							}

						for (int i=StartPos;i<=EndPos;i++)
							DeleteElement(StartPos);
						InsertSequence('+',StartPos,base,0,base->m_NumElements-1);
					}

					occr++;
					break;
				}
			}

			delete fnd;
			delete base;			
		}
		else if (BaseLvl==MulLevel)
		{
			//check if there is any variable in 'Find' (the VarList will be generated only when there is)
			int summand_no;
			tVariableList *VarList=(tVariableList*)Find->GenerateVariableList(0,Find->m_NumElements-1,&summand_no);
			if (VarList)
			{
				Find->FreeVariableList(VarList);
				CExpression *fnd=new CExpression(NULL,NULL,100);
				CExpression *base=new CExpression(NULL,NULL,100);
				for (int i=StartPos;i<=EndPos;i++)
					base->InsertElement(m_pElementList+i,base->m_NumElements);

				int powert=0;
				double N1=1.0;
				double N2=1.0;
				int maxprec=0;
				int isfrac=0;
				int done=0;
				while (1)
				{
					fnd->CopyExpression(Find,0);
					tPureFactors PF;
					PF.N1=PF.N2=PF.N3=PF.N4=1.0;
					PF.is_frac1=PF.is_frac2=0;
					PF.prec1=PF.prec2=0;
					int res=base->StrikeoutCommonFactors(0,base->m_NumElements-1,1,fnd,0,fnd->m_NumElements-1,1,&PF);
					fnd->StrikeoutRemove(0,fnd->m_NumElements-1,1);
					double N;
					int prec;
					if ((fnd->m_pElementList->Type==0) || (fnd->IsPureNumber(0,fnd->m_NumElements,&N,&prec)))
					{

						base->StrikeoutRemove(0,base->m_NumElements-1,1);
						N1*=PF.N1*PF.N4;
						N2*=PF.N2*PF.N3;
						if ((PF.is_frac1) || (PF.is_frac2)) isfrac=1;
						if (PF.prec1>maxprec) maxprec=PF.prec1;
						if (PF.prec2>maxprec) maxprec=PF.prec2;
						occr++;
						powert++;
						done=1;
					}
					else
					{
						base->StrikeoutRemove(0,base->m_NumElements-1);
						break;
					}
				}

				while (1)
				{
					fnd->CopyExpression(Find,0);
					tPureFactors PF;
					PF.N1=PF.N2=PF.N3=PF.N4=1.0;
					PF.is_frac1=PF.is_frac2=0;
					PF.prec1=PF.prec2=0;
					int res=base->StrikeoutCommonFactors(0,base->m_NumElements-1,1,fnd,0,fnd->m_NumElements-1,-1,&PF);
					fnd->StrikeoutRemove(0,fnd->m_NumElements-1,1);
					double N;
					int prec;
					if ((fnd->m_pElementList->Type==0) || (fnd->IsPureNumber(0,fnd->m_NumElements,&N,&prec)))
					{
						base->StrikeoutRemove(0,base->m_NumElements-1,1);
						N1*=PF.N1*PF.N4;
						N2*=PF.N2*PF.N3;
						if ((PF.is_frac1) || (PF.is_frac2)) isfrac=1;
						if (PF.prec1>maxprec) maxprec=PF.prec1;
						if (PF.prec2>maxprec) maxprec=PF.prec2;
						occr++;
						powert--;
						done=1;
					}
					else
					{
						base->StrikeoutRemove(0,base->m_NumElements-1);
						break;
					}
				}
				if ((done) && (Replace))
				{
					for (int i=StartPos;i<=EndPos;i++)
						DeleteElement(StartPos);
					if (powert!=1)
					{
						InsertEmptyElement(StartPos,3,0);
						CExpression *b=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression1);
						CExpression *e=(CExpression*)((m_pElementList+StartPos)->pElementObject->Expression2);
						b->CopyExpression(Replace,0);
						b->m_ParenthesesFlags=0x02;
						b->m_ParentheseShape='(';
						e->GenerateASCIINumber((double)powert,(long long)powert,1,0,0);
						if (base->m_pElementList->Type)
							for (int i=0;i<base->m_NumElements;i++)
								InsertElement(base->m_pElementList+i,StartPos+1+i);
						GenerateASCIIFraction(StartPos,N1,N2,maxprec,isfrac);
					}
					else
					{
						base->InsertSequence(GetDefaultElementType(MulLevel),0,Replace,0,Replace->m_NumElements-1);
						base->GenerateASCIIFraction(0,N1,N2,maxprec,isfrac);
						InsertSequence(GetDefaultElementType(MulLevel),StartPos,base,0,base->m_NumElements-1);
					}
				}
				delete fnd;
				delete base;
			}
		}
		else if (CompareExpressions(StartPos,EndPos,Find,0,Find->m_NumElements-1))
		{
			if (Replace)
			{
				for (int i=StartPos;i<=EndPos;i++)
					DeleteElement(StartPos);
				for (int i=0;i<Replace->m_NumElements;i++)
					InsertElement((Replace->m_pElementList+i),StartPos+i);
			}
		}

		//delete markings from replace variables
		if (Replace)
		{
			for (int i=0;i<Replace->m_NumElements;i++)
				(Replace->m_pElementList+i)->Decoration&=0x3F;
			for (int i=0;i<m_NumElements;i++)
			{
				(m_pElementList+i)->Decoration&=0x3F;
				if ((m_pElementList+i)->Type==5)
				{
					CExpression *a=(CExpression*)((m_pElementList+i)->pElementObject->Expression1);
					for (int j=0;j<a->m_NumElements;j++)
						(a->m_pElementList+j)->Decoration&=0x3F;
				}
			}
		}
	}

	return occr;
}



typedef struct 
{
	char name[24];
	char font[24];
} tRawVariableStorage;

int CExpression::SolveSystemOfEquations(CExpression *System[],int *NumEquations, CObject *ThePopupMenu)
{
	//we have a system of equations, we are going to suppose that
	//every variable is an unknown - we try for each variable in every equation
	//and make substitutions to others
	for (int i=0;i<*NumEquations;i++)
		System[i]->CodeDecodeUnitsOfMeasurement(0,-1);

	tRawVariableStorage *VS=(tRawVariableStorage*)calloc(sizeof(tRawVariableStorage),24);
	int num_variables=CountVariablesInSystem(System,*NumEquations,(void*)VS);
	free(VS);
	if (num_variables<0) return 0;

	int prefer_singles=1;
	int ReducedNEq=*NumEquations;
	for (int i=0;i<ReducedNEq;i++)
	{
		if (System[i]->FindLowestOperatorLevel((char)0xD7)==EqLevel)
		{
			tRawVariableStorage *VS=(tRawVariableStorage*)calloc(sizeof(tRawVariableStorage),24);
			int num_variables=CountVariablesInSystem(&System[i],1,(void*)VS);
			
			if (num_variables==0)
			{
				//strange, we delete this variable from list
				free(VS);
				delete System[i];
				for (int kk=i+1;kk<*NumEquations;kk++) System[kk-1]=System[kk];
				(*NumEquations)--;
				ReducedNEq--;
				i--;
				continue;
			}

			// if there is only one signle variable, then we have one of sollutions
			if (num_variables==1)
			{
				CExpression *variable=new CExpression(NULL,NULL,100);
				variable->InsertEmptyElement(0,1,'a');
				strcpy(variable->m_pElementList->pElementObject->Data1,VS->name);
				memcpy(variable->m_pElementList->pElementObject->Data2,VS->font,strlen(VS->name));
				free(VS);

				for (int j=0;j<*NumEquations;j++)
					if (j!=i) System[j]->MakeSubstitution(System[i],variable);
				

				if (ThePopupMenu)
				{
					int cnt=0;
					int ret=1;
					while (cnt<50)
					{
						ret=System[i]->ExtractVariable(variable,0,variable->m_NumElements,ret);
						if (ret==0) break;
						cnt++;
					}
					System[i]->MakeExpressionBeautiful();
					if (!((PopupMenu*)ThePopupMenu)->AddMathMenuOption(System[i]))
						delete System[i];

				}
				else
					delete System[i];

				delete variable;

				//delete this equation, as it is used now
				for (int kk=i+1;kk<*NumEquations;kk++) System[kk-1]=System[kk];
				(*NumEquations)--;
				ReducedNEq=*NumEquations;
				i=-1;
				continue;
			}

			//for every variable in variable list, we will try substitution
			//if we manage to make successfull substitution, then we will accept it
			//the successfull substitution means that we completely eliminated at least one variable
			if ((ReducedNEq>1) && (prefer_singles==0))
			for (int j=0;j<num_variables;j++)
			{
				CExpression *variable=new CExpression(NULL,NULL,100);
				variable->InsertEmptyElement(0,1,'a');
				strcpy(variable->m_pElementList->pElementObject->Data1,VS[j].name);
				memcpy(variable->m_pElementList->pElementObject->Data2,VS[j].font,strlen(VS[j].name));

				//for (int k=0;k<VarList->Variables[j].len;k++)
				//	variable->InsertElement(VarList->Variables[j].variable->m_pElementList+VarList->Variables[j].pos+k,variable->m_NumElements);


				//make copy of current equations - the temporary system
				CExpression *S[24];
				int NEq=0;
				for (int k=0;k<ReducedNEq;k++)
				if (k!=i)
				{
					S[NEq]=new CExpression(NULL,NULL,100);
					S[NEq]->CopyExpression(System[k],0);
					NEq++;
				}

				//try substitution
				for (int k=0;k<NEq;k++)
				{
					CExpression *Substitute=new CExpression(NULL,NULL,100);
					Substitute->CopyExpression(System[i],0);

					S[k]->MakeSubstitution(Substitute,variable);

					delete Substitute;
				}

				//check if any variable is reduced
				tRawVariableStorage *VS2=(tRawVariableStorage*)calloc(sizeof(tRawVariableStorage),24);
				int tmp_cnt=CountVariablesInSystem(S,NEq,VS2);
				free(VS2);
				if (tmp_cnt<num_variables)
				{
					//Yes, there is reduced number of variables
					//accept the temporary system for the next step

					S[NEq]=System[i];				

					//delete the old system
					for (int k=0;k<ReducedNEq;k++)
						if (i!=k) delete System[k];

					//copy new system
					for (int k=0;k<NEq;k++)
					{
						int cnt=0;
						while ((S[k]->Compute(0,S[k]->m_NumElements-1,0)) && (cnt<50)) cnt++;
						System[k]=S[k];
					}
					System[NEq]=S[NEq];
					ReducedNEq=NEq;


					num_variables=tmp_cnt;
					prefer_singles=1;

					delete variable;
					
					i=-1; //this will restart outer for/next
					break;
				}
				else
				{
					//delete the temporary system
					for (int k=0;k<NEq;k++)
						delete S[k];
					delete variable;
				}
			}

			free(VS);

		}
		if ((prefer_singles) && (i==ReducedNEq-1))
		{
			//try once more, but now don't prefer singles any more
			prefer_singles=0;
			i=-1;
		}
	}

	if (*NumEquations<1) return 0; //that's all

	if (ThePopupMenu)
	{
		//add the rest in the popup menu

		for (int i=0;i<*NumEquations;i++)
		{
			int cnt=0;
			
			tRawVariableStorage *VS2=(tRawVariableStorage*)calloc(sizeof(tRawVariableStorage),24);
			int tmp_cnt=CountVariablesInSystem(&System[i],1,VS2);
			if ((tmp_cnt==1) && (System[i]->ContainsVariable(0,System[i]->m_NumElements-1,NULL,0,0,VS2->name,((VS2->font[0]&0xE0)==0x60)?1:0)))
			{
				CExpression *var=new CExpression(NULL,NULL,100);
				var->InsertEmptyElement(0,1,'a');
				strcpy(var->m_pElementList->pElementObject->Data1,VS2->name);
				memcpy(var->m_pElementList->pElementObject->Data2,VS2->font,strlen(VS2->name));

				int ret=1;
				while (cnt<50)
				{
					ret=System[i]->ExtractVariable(var,0,1,ret);
					if (ret==0) break;
					cnt++;
				}
				delete var;

			}
			free(VS2);

			cnt=0;
			while ((System[i]->Compute(0,System[i]->m_NumElements-1,0)) && (cnt<50)) cnt++;
			if (!((PopupMenu*)ThePopupMenu)->AddMathMenuOption(System[i]))
				delete System[i];
		}
		*NumEquations=0;
	}
	else
		CopyExpression(System[0],0);
	return 1;

}

int CExpression::CountVariablesInSystem(CExpression *System[],int NumEquations, void *VariableStorage)
{
	int ret=0;


	if (NumEquations>1)
	{
		for (int i=0;i<NumEquations;i++)
		{
			int t=CountVariablesInSystem(&System[i],1,VariableStorage);
			if (t<0) return t;
			ret+=t;
		}
		return ret;
	}
	else if (NumEquations==1)
	{
		CExpression *tmp=System[0];
		for (int i=0;i<tmp->m_NumElements;i++)
		{
			tElementStruct *ts=tmp->m_pElementList+i;

			if ((ts->Type==0) || (ts->Type==11) || (ts->Type==12) || (ts->pElementObject==NULL)) continue;

			if (ts->Type==1)
			{
				double N;
				int prec;
				if (tmp->IsPureNumber(i,1,&N,&prec)) continue;

				int fnd=1;
				tRawVariableStorage *VS=(tRawVariableStorage*)VariableStorage;
				int cnt=0;
				while (VS->name[0])
				{
					if ((strcmp(VS->name,ts->pElementObject->Data1)==0) && 
						(memcmp(VS->font,ts->pElementObject->Data2,strlen(VS->name))==0)) 
						{fnd=0;break;}
					VS++;
					cnt++;if (cnt>=24) return -1;
				}
				if (fnd) 
				{
					strcpy(VS->name,ts->pElementObject->Data1);
					memcpy(VS->font,ts->pElementObject->Data2,strlen(VS->name));
					ret++;
				}
				continue;

			}

			int t;
			if (ts->pElementObject->Expression1)
			{
				t=((CExpression*)(ts->pElementObject->Expression1))->CountVariablesInSystem((CExpression**)&(ts->pElementObject->Expression1),1,VariableStorage);
				if (t<0) return t;
				ret+=t;
			}
			if (ts->pElementObject->Expression2)
			{
				t=((CExpression*)(ts->pElementObject->Expression2))->CountVariablesInSystem((CExpression**)&(ts->pElementObject->Expression2),1,VariableStorage);
				if (t<0) return t;
				ret+=t;
			}
			if (ts->pElementObject->Expression3)
			{
				t=((CExpression*)(ts->pElementObject->Expression3))->CountVariablesInSystem((CExpression**)&(ts->pElementObject->Expression3),1,VariableStorage);
				if (t<0) return t;
				ret+=t;
			}

		}
	}

	return ret;
}


//this function is called beffore any computation (with code_decode=0) and
//after the last computation (with code_decode=1). It must always be used in pair.
//
//This translates physical units so they can be used in computtion engine
//For example, it translates (5kg/3s) into (5kg/3/s)
//
//returns the change in length of the expression
int CExpression::CodeDecodeUnitsOfMeasurement(int StartPos,int EndPos)
{
	int retval=0;
	if (EndPos==-1) EndPos=m_NumElements-1;
	int lvl=FindLowestOperatorLevel(StartPos,EndPos);
	if ((lvl==-1) || (lvl>MulLevel)) return retval;


	if (lvl<MulLevel)
	{
		int pos=StartPos;
		while (1)
		{
			char et,p;
			int l=GetElementLen(pos,EndPos,lvl,&et,&p);
			int tt=CodeDecodeUnitsOfMeasurement(pos+p,pos+l-1);
			retval+=tt;
			l+=tt;
			pos+=l;
			if (pos>EndPos) break;
		}

		return retval;
	}

	//jump over the unary operator (leading plus or minus)
	if (((m_pElementList+StartPos)->Type==2) && (GetOperatorLevel((m_pElementList+StartPos)->pElementObject->Data1[0])==PlusLevel))
		StartPos++;

	char prev_op=(char)0xD7;
	int pos=StartPos;
	while (1)
	{
		char et,p;
		int l=GetElementLen(pos,EndPos,MulLevel,&et,&p);
		if (l-p==1)
		{
			tElementStruct *ts=m_pElementList+pos+p;
			if (ts->pElementObject->IsMeasurementUnit())
			{
				if (prev_op=='/')
				{
					if (p) 
						(m_pElementList+pos)->pElementObject->Data1[0]=(et=='/')?(char)0xD7:'/';
					else 
					{
						InsertEmptyElement(pos,2,'/');
						retval++;
						p=1;
						l++;
					}
				}
			}
			else 
			{
				prev_op=et;
				if (ts->pElementObject)
				{
				if (ts->pElementObject->Expression1)
					((CExpression*)(ts->pElementObject->Expression1))->CodeDecodeUnitsOfMeasurement(0,-1);
				if (ts->pElementObject->Expression2)
					((CExpression*)(ts->pElementObject->Expression2))->CodeDecodeUnitsOfMeasurement(0,-1);
				if (ts->pElementObject->Expression3)
					((CExpression*)(ts->pElementObject->Expression3))->CodeDecodeUnitsOfMeasurement(0,-1);
				}
			}
		}
		else prev_op=et;

		pos+=l;
		if (pos>EndPos) break;
	}

	return retval;
}
