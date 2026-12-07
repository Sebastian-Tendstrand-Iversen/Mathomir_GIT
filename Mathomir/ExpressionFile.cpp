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

#pragma optimize("s",on)
int CExpression::XML_output(char * output, int num_tabs, char only_calculate)
{
	int len=0;
	static char tmpstr[136];
	static char tabs[17];

	if (num_tabs>16) num_tabs=16;

	int i;
	memset(tabs,9,num_tabs);tabs[num_tabs]=0; //generating the tablist string

	strcpy(tmpstr,tabs);
	if (XMLFileVersion==1) strcat(tmpstr,"<expr fnt_h=\""); else strcat(tmpstr,"<ex fh=\"");


	char tmp[8];
	itoa(m_FontSize,tmp,10);
	strcat(tmpstr,tmp);
	//if (m_FontSize!=m_FontSizeHQ)
	//{
	//	strcat(tmpstr,"\" fnthq_h=\"");
	//	itoa(m_FontSizeHQ,tmp,10);
	//	strcat(tmpstr,tmp);
	//}
	int old_version_text_decode=0;
	char prevStartAsText=m_StartAsText;
	if (XMLFileVersion==1)
	{
	if ((m_MaxNumRows==1) && (m_MaxNumColumns==1))
	{
		for (int ii=0;ii<m_NumElements;ii++)
			if (((m_pElementList+ii)->Type==2) && ((m_pElementList+ii)->pElementObject->Data1[0]==(char)0xFF)) 
			{
				old_version_text_decode=1;
				m_StartAsText=1;
				strcat(tmpstr,"\" txt=\"1");
				break;
			}
	}
	}
	
	if (m_StartAsText)
	{
		strcat(tmpstr,"\" stxt=\"");
		itoa(prevStartAsText,tmp,10);
		strcat(tmpstr,tmp);
	}
	if (m_IsHeadline)
	{
		strcat(tmpstr,"\" hed=\"");
		itoa(m_IsHeadline,tmp,10);
		strcat(tmpstr,tmp);
	}
	if (m_IsVertical)
	{
		strcat(tmpstr,"\" vert=\"");
		itoa(m_IsVertical,tmp,10);
		strcat(tmpstr,tmp);
	}
	if (m_Color!=-1)
	{
		if (XMLFileVersion==1) strcat(tmpstr,"\" color=\""); else strcat(tmpstr,"\" clr=\"");
		itoa(m_Color,tmp,10);
		strcat(tmpstr,tmp);
	}
	
	if (m_Alignment!=0)
	{
		strcat(tmpstr,"\" alig=\"");
		itoa(m_Alignment,tmp,10);
		strcat(tmpstr,tmp);
	}
	if ((m_ParenthesesFlags&0x1F)!=0)
	{
		if (XMLFileVersion==1) strcat(tmpstr,"\" brack=\""); else strcat(tmpstr,"\" br=\"");
		itoa(m_ParenthesesFlags&0x1F,tmp,10);
		strcat(tmpstr,tmp);
	}
	strcat(tmpstr,"\"");

	if ((m_DrawParentheses) && (m_ParentheseShape!='('))
	{
		if (XMLFileVersion==1) strcat(tmpstr," b_shape=\""); else strcat(tmpstr," shp=\""); 
		if (m_ParentheseShape=='\\')
			sprintf(tmp,"\\5C");
		else
			sprintf(tmp,"%c",m_ParentheseShape);
		strcat(tmpstr,tmp);
		strcat(tmpstr,"\"");
	}
	strcat(tmpstr,">\r\n");
	len+=(int)strlen(tmpstr);
	if (!only_calculate) {strcpy(output,tmpstr);output+=strlen(tmpstr);}

	//special handling for backward compatibility with file format 1.x (matrices/tables do not have the last row separator)
	if ((XMLFileVersion==1) && ((m_MaxNumRows>1) || (m_MaxNumColumns>1)) && ((m_pElementList+m_NumElements-1)->Type==12))
	{
		char top,right,bottom,left,align;
		top=(m_pElementList+m_NumElements-1)->pElementObject->Data1[0];
		right=(m_pElementList+m_NumElements-1)->pElementObject->Data1[1];
		bottom=(m_pElementList+m_NumElements-1)->pElementObject->Data1[2];
		left=(m_pElementList+m_NumElements-1)->pElementObject->Data1[3];
		align=(m_pElementList+m_NumElements-1)->pElementObject->Data1[10];
		for (int jj=m_NumElements-2;jj>=0;jj--)
		{
			tElementStruct *ts=m_pElementList+jj;
			if (ts->Type==11) 
			{
				ts->pElementObject->Data1[4]=top;
				ts->pElementObject->Data1[5]=right;
				ts->pElementObject->Data1[6]=bottom;
				ts->pElementObject->Data1[1]=left;
				ts->pElementObject->Data1[11]=align;
				break;
			}
			else if (ts->Type==12)
			{
				ts->pElementObject->Data1[2]=top;
				ts->pElementObject->Data1[7]=right;
				ts->pElementObject->Data1[8]=bottom;
				ts->pElementObject->Data1[9]=right;
				ts->pElementObject->Data1[12]=align;
				break;
			}
		}
	}

	for (i=0;i<m_NumElements;i++)
	{
		tElementStruct *ts=m_pElementList+i;
		if (ts->Type==11)
		{
			ts->pElementObject->Data1[20]=0;
			if (strcmp(ts->pElementObject->Data1,"                    "))
				sprintf(tmpstr,"%s<col_sep data=\"%s\" />\r\n",tabs,ts->pElementObject->Data1);
			else
				sprintf(tmpstr,"%s<col_sep />\r\n",tabs);
			len+=(int)strlen(tmpstr);
			if (!only_calculate) {strcpy(output,tmpstr);output+=strlen(tmpstr);}
		}
		else if (ts->Type==12)
		{
			if ((XMLFileVersion>1) || (i<m_NumElements-1)) //for file format version 1.x, we never store the last row separator
			{
				ts->pElementObject->Data1[20]=0;
				if (strcmp(ts->pElementObject->Data1,"                    "))
					sprintf(tmpstr,"%s<row_sep data=\"%s\" />\r\n",tabs,ts->pElementObject->Data1);
				else
					sprintf(tmpstr,"%s<row_sep />\r\n",tabs);
				len+=(int)strlen(tmpstr);
				if (!only_calculate) {strcpy(output,tmpstr);output+=strlen(tmpstr);}
			}
		}
		else if ((old_version_text_decode) && (ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF))
		{
			//for backward compatibility - we are storing simple text boxes this way
			strcpy(tmpstr,tabs);
			if (XMLFileVersion==1) strcat(tmpstr,"<row_sep />\r\n"); else strcat(tmpstr,"<wrap />\r\n");
			len+=(int)strlen(tmpstr);
			if (!only_calculate) {strcpy(output,tmpstr);output+=strlen(tmpstr);}
		}
		else if ((ts->Type==2) && (ts->pElementObject->Data1[0]==(char)0xFF) && (XMLFileVersion>1))
		{
			strcpy(tmpstr,tabs);
			strcat(tmpstr,"<wrap />\r\n");
			len+=(int)strlen(tmpstr);
			if (!only_calculate) {strcpy(output,tmpstr);output+=strlen(tmpstr);}
		}
		else if (ts->pElementObject)
		{
			int tt=ts->pElementObject->XML_output(output,num_tabs+1,only_calculate);
			len+=tt;
			if (!only_calculate) output+=tt;
			
		}
	}

	memset(tabs,9,num_tabs);tabs[num_tabs]=0; //generating the tablist string
	strcpy(tmpstr,tabs);
	if (XMLFileVersion==1) strcat(tmpstr,"</expr>\r\n"); else strcat(tmpstr,"</ex>\r\n");
	len+=(int)strlen(tmpstr);
	if (!only_calculate) {strcpy(output,tmpstr);output+=strlen(tmpstr);}

	m_StartAsText=prevStartAsText;
	return len;
}

#pragma optimize("s",on)
char * CExpression::XML_input(char * file)
{
	CMainFrame *mf=(CMainFrame*)theApp.m_pMainWnd;

	file=mf->XML_search("",file);
	if (file==NULL) return NULL;
	if (strncmp(file,"expr",4)==0) file+=4;
	else if (strncmp(file,"ex",2)==0) file+=2;
	else return 0;

	int realStartAsText=0;
	int old_version_text_decode=0;
	static char attribute[64];
	static char value[256];
	do
	{
		file=mf->XML_read_attribute(attribute,value,file,256);
		if (file==NULL) return NULL;
		if ((strcmp(attribute,"fnt_h")==0) || (strcmp(attribute,"fh")==0)) m_FontSize=atoi(value);
		if (strcmp(attribute,"stxt")==0) {realStartAsText=atoi(value);if (old_version_text_decode==0) m_StartAsText=realStartAsText;}
		if (strcmp(attribute,"txt")==0) {m_StartAsText=1;old_version_text_decode=1;}
		if (strcmp(attribute,"hed")==0) m_IsHeadline=atoi(value);
		if (strcmp(attribute,"vert")==0) m_IsVertical=atoi(value);
		if ((strcmp(attribute,"color")==0) || (strcmp(attribute,"clr")==0)) m_Color=atoi(value);
		if (strcmp(attribute,"alig")==0) m_Alignment=atoi(value);
		if ((strcmp(attribute,"brack")==0) || (strcmp(attribute,"br")==0)) m_ParenthesesFlags=atoi(value);
		if ((strcmp(attribute,"b_shape")==0) || (strcmp(attribute,"shp")==0)) m_ParentheseShape=value[0];
		if (strcmp(attribute,"b_horiz")==0) m_ParenthesesFlags|=(atoi(value)<<2);
		if (strcmp(attribute,"b_noleft")==0) m_ParenthesesFlags|=(atoi(value)<<3);
		if (strcmp(attribute,"b_noright")==0) m_ParenthesesFlags|=(atoi(value)<<4);
		if (strcmp(attribute,"b_data")==0) m_ParenthesesFlags|=(atoi(value)<<2);

	} while (attribute[0]);

	int found_anything=0;
	int is_matrix=0;
	while (1)
	{
		file=mf->XML_search("",file);  //search anything
		if (file==NULL) return NULL;
		if (strncmp(file,"/ex",3)==0) //either /expr or /ex tags will close expression
		{
			if (!found_anything) InsertEmptyElement(0,0,0);
			if ((is_matrix) /*&& ((m_MaxNumRows>1) || (m_MaxNumColumns>1))*/)
			{
				if ((XMLFileVersion==1) && ((m_pElementList+m_NumElements-1)->Type!=12))
				{
					//math-o-mir 1.x file format, we must find matrix cell attributes in former type 11/12 element
					char align,top,bottom,left,right;
					align=top=bottom=left=right=' ';
					int jj;
					for (jj=m_NumElements-1;jj>=0;jj--)
					{
						tElementStruct *ts=m_pElementList+jj;
						if (ts->Type==11) 
						{
							top=(ts->pElementObject->Data1[4]);
							right=(ts->pElementObject->Data1[5]);
							bottom=(ts->pElementObject->Data1[6]);
							left=(ts->pElementObject->Data1[1]);
							align=(ts->pElementObject->Data1[11]);
							break;
						}
						else if (ts->Type==12)
						{
							top=(ts->pElementObject->Data1[2]);
							right=(ts->pElementObject->Data1[7]);
							bottom=(ts->pElementObject->Data1[8]);
							left=(ts->pElementObject->Data1[9]);
							align=(ts->pElementObject->Data1[12]);
							break;
						}
					}
					InsertEmptyElement(m_NumElements,12,0);
					(m_pElementList+m_NumElements-1)->pElementObject->Data1[0]=top;
					(m_pElementList+m_NumElements-1)->pElementObject->Data1[1]=right;
					(m_pElementList+m_NumElements-1)->pElementObject->Data1[2]=bottom;
					(m_pElementList+m_NumElements-1)->pElementObject->Data1[3]=left;
					(m_pElementList+m_NumElements-1)->pElementObject->Data1[10]=align;
				}
				AdjustMatrix();
			}
			if (old_version_text_decode) m_StartAsText=realStartAsText;
			if (file[3]=='p') return file+5; else return file+3; //'/expr' or '/ex'
		}
		if (strncmp(file,"col_sep",7)==0) 
		{
			char buff[24];
			char attrib[48];
			file+=7;
			mf->XML_read_attribute(attrib,buff,file,20);
			InsertEmptyElement(m_NumElements,11,0);
			if (strcmp(attrib,"data")==0)
			{
				memcpy((m_pElementList+m_NumElements-1)->pElementObject->Data1,buff,20);
				(m_pElementList+m_NumElements-1)->pElementObject->Data1[21]=0;
			}
			is_matrix=1;
			found_anything=1;
			old_version_text_decode=0;
		}
		if (strncmp(file,"row_sep",7)==0) 
		{
			char buff[24];
			char attrib[48];
			file+=7;
			mf->XML_read_attribute(attrib,buff,file,20);
			if (old_version_text_decode)
			{
				InsertEmptyElement(m_NumElements,2,(char)0xFF);
			}
			else
			{
				InsertEmptyElement(m_NumElements,12,0);
				
				if (strcmp(attrib,"data")==0)
				{
					memcpy((m_pElementList+m_NumElements-1)->pElementObject->Data1,buff,20);
					(m_pElementList+m_NumElements-1)->pElementObject->Data1[21]=0;

				}
				is_matrix=1;
			}
			
			found_anything=1;
		}
		if (strncmp(file,"wrap",4)==0)
		{
			file+=4;
			InsertEmptyElement(m_NumElements,2,(char)0xFF);
			found_anything=1;
		}
		if ((strncmp(file,"elm",3)==0) ||
			(strncmp(file,"var",3)==0) ||
			(strncmp(file,"opr",3)==0) ||
			(strncmp(file,"pwr",3)==0) ||
			(strncmp(file,"fra",3)==0) ||
			(strncmp(file,"fun",3)==0) ||
			(strncmp(file,"bra",3)==0)) // 'elm' or several special elements (variable, operator, exponent, fraction, function, parentheses)  
		{
			char tt=*file; if (tt=='f') tt=*(file+1);
			file+=3;
			if (tt=='e') //'elm' to represents a general element (type 3...12) - we need to read the element type
			{
				file=mf->XML_read_attribute(attribute,value,file,256);
				if (file==NULL) return NULL;
			}
			if ((tt!='e') || (strcmp(attribute,"tp")==0))
			{
				tElementStruct element;
				element.IsSelected=0;
				element.Above=element.Below=element.Length=0;
				element.X_pos=0;
				element.Y_pos=0;
				element.Decoration=0;
				CElementInitPaternalExpression=(CObject*)this;
				if (tt=='v') CElementInitType=1; //variable
				if (tt=='o') CElementInitType=2; //operator
				if (tt=='p') CElementInitType=3; //exponent (power)
				if (tt=='r') CElementInitType=4; //fraction
				if (tt=='u') CElementInitType=6; //function
				if (tt=='b') CElementInitType=5; //bracket
				if (tt=='e') CElementInitType=atoi(value); //other elements (root, symbol, ...)
				element.pElementObject=new CElement();
				file=element.pElementObject->XML_input(file,&element);

				if (file==NULL) 
				{
					delete element.pElementObject;
					return NULL;
				}
				element.Type=element.pElementObject->m_Type;
				//InsertElement(&element,m_NumElements);
				MoveElementInto(&element,m_NumElements);
				//delete element.pElementObject;
			}
			found_anything=1;

		}
	}


	return NULL;
}


//output_type==1 - presenttion mathml
//output_type==2 - content mathml
/*#pragma optimize("s",on)
int CExpression::MathML_output(char * output, int num_tabs, char only_calculate,char output_type)
{
	int len=0;
	static char tmpstr[136];
	static char tabs[17];
	if (num_tabs>16) num_tabs=16;

	memset(tabs,9,num_tabs);tabs[num_tabs]=0; //generating the tablist string

	if ((m_Color>-1) && (m_Color<=4))
	{
		//color of the expression - if m_Color==-1, then the color is inherited or default
		strcpy(tmpstr,tabs);
		strcat(tmpstr,"<mstyle mathcolor=\"");
		strcat(tmpstr,(m_Color==1)?"red":(m_Color==2)?"green":(m_Color==3)?"blue":(m_Color==4)?"gray":"black");
		strcat(tmpstr,"\">\r\n");
		{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
	}

	if ((m_DrawParentheses) && ((m_ParentheseData&0x01)==0)) //parentheses
	{
		//handling parentheses (horizontal parentheses not currently supported)
		char tmp1[64];
		tmp1[0]=0;

		strcpy(tmpstr,tabs);
		if (m_ParentheseShape=='(')  {strcpy(tmp1,"<mfenced open=\"(\" close=\")\">\r\n");}
		if (m_ParentheseShape=='[')  {strcpy(tmp1,"<mfenced open=\"[\" close=\"]\">\r\n");}
		if (m_ParentheseShape=='{')  {strcpy(tmp1,"<mfenced open=\"{\" close=\"}\">\r\n");}
		if (m_ParentheseShape=='|')  {strcpy(tmp1,"<mfenced open=\"|\" close=\"|\">\r\n");}
		if (m_ParentheseShape=='/')  {strcpy(tmp1,"<mfenced open=\"/\" close=\"/\">\r\n");}
		if (m_ParentheseShape=='\\') {strcpy(tmp1,"<mfenced open=\"\\\" close=\"\\\">\r\n");}
		if (m_ParentheseShape=='<')  {strcpy(tmp1,"<mfenced open=\"<\" close=\">\">\r\n");}
		if (m_ParentheseShape=='r')  {strcpy(tmp1,"<mfenced open=\"[\" close=\")\">\r\n");}
		if (m_ParentheseShape=='l')  {strcpy(tmp1,"<mfenced open=\"(\" close=\"]\">\r\n");}

		if (m_ParentheseData&0x02) tmp1[15]=' '; //parenthese excluded
		if (m_ParentheseData&0x04) tmp1[25]=' '; //parenthese excluded
		if (m_ParentheseShape=='b')  {strcpy(tmp1,"<menclose notation=\"box\">\r\n");}
		if (m_ParentheseShape=='x')  {strcpy(tmp1,"<menclose notation=\"updiagonalstrike downdiagonalstrike\">\r\n");}
		strcat(tmpstr,tmp1);
		{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
	}

	//the <mrow> is always present around an expression
	strcpy(tmpstr,tabs);
	strcat(tmpstr,"<mrow>\r\n");
	{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}


	//the main loop - parsing the expression at the level of matrix
	int pos=0;
	int is_table=0;
	while (1)
	{
		char et,p;
		int l=GetElementLen(pos,m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);

		if ((pos>0) || (l<m_NumElements))
		{
			//handling if there is matrix
			if (pos==0) 
			{
				is_table=1;
				strcpy(tmpstr,tabs);
				if (m_Alignment==1) strcat(tmpstr,"<mtable columnalign=\"left\">\r\n");
				else if (m_Alignment==2) strcat(tmpstr,"<mtable columnalign=\"right\">\r\n");
				else strcat(tmpstr,"<mtable>\r\n");
				strcat(tmpstr,tabs);
				strcat(tmpstr,"<mtr>\r\n");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
			if (et==(char)0xFE)
			{
				strcpy(tmpstr,tabs);
				strcat(tmpstr,"</mtr><mtr>\r\n");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
			
			strcpy(tmpstr,tabs);
			strcat(tmpstr,"<mtd>\r\n");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}

			if (l-p>1)
			{
				strcpy(tmpstr,tabs);
				strcat(tmpstr,"<mrow>\r\n");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
		}

		//going, element-by-element (take care about decoration and clor also)
		int prev_type=2;
		int last_decor=0;
		int last_decor2=0;
		for (int k=pos+p;k<=pos+l-1;k++)
		{
			int curd=(m_pElementList+k)->Decoration;
			if ((m_pElementList+k)->pElementObject) curd+=32*((m_pElementList+k)->pElementObject->m_Color+1);
			if (((m_pElementList+k)->Type==1) && ((m_pElementList+k)->pElementObject->m_Text)) curd+=1024;

			if (curd!=last_decor)
			{
				if (last_decor/1024)
				{
					strcpy(tmpstr,"</mtext>\r\n");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				if ((last_decor&0x3FF)/32)
				{
					strcpy(tmpstr,tabs);
					strcat(tmpstr,"</mstyle>\r\n");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				if ((last_decor%32) && (last_decor2!=(curd&0x1F)))
				{
					strcpy(tmpstr,tabs);
					strcat(tmpstr,"</menclose>\r\n");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}

				if ((curd%32) && (last_decor2!=(curd&0x1F)))
				{
					strcpy(tmpstr,tabs);
					strcat(tmpstr,"<menclose notation=\"");
					int mc=(m_pElementList+k)->Decoration;
					if (mc==1) strcat(tmpstr,"updiagonalstrike");
					if (mc==2) strcat(tmpstr,"circle");
					if (mc==3) strcat(tmpstr,"bottom");
					if (mc==4) strcat(tmpstr,"top");
					strcat(tmpstr,"\">\r\n");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				if ((curd&0x3FF)/32)
				{
					strcpy(tmpstr,tabs);
					int mc=(m_pElementList+k)->pElementObject->m_Color;
					if (mc==0) 	strcat(tmpstr,"<mstyle mathcolor=\"black\">\r\n");
					else if (mc==1) strcat(tmpstr,"<mstyle mathcolor=\"red\">\r\n");
					else if (mc==2) strcat(tmpstr,"<mstyle mathcolor=\"green\">\r\n");
					else if (mc==3) strcat(tmpstr,"<mstyle mathcolor=\"blue\">\r\n");
					else if (mc==4) strcat(tmpstr,"<mstyle mathcolor=\"gray\">\r\n");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}

				if (curd/1024)
				{
					strcpy(tmpstr,tabs);
					strcat(tmpstr,"<mtext>");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				last_decor2=curd&0x1F;
				last_decor=curd;
				
			}
			if ((m_pElementList+k)->pElementObject)
			{
				if (((m_pElementList+k)->Type==1) && ((m_pElementList+k)->pElementObject->m_Text))
				{
					strcpy(tmpstr,(m_pElementList+k)->pElementObject->Data1);
					strcat(tmpstr," ");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				else
				{
					if ((prev_type!=2) && ((m_pElementList+k)->Type!=2))
					{
						strcpy(tmpstr,tabs);
						strcat(tmpstr,"<mo>&it;</mo>\r\n");  //&InvisibleTimes; - added between two elements if there is no other operator
						{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
					}
					
					int tt=((CElement*)((m_pElementList+k)->pElementObject))->MathML_output(output,num_tabs,only_calculate,output_type);
					memset(tabs,9,num_tabs);tabs[num_tabs]=0; //generating the tablist string
					len+=tt;if (!only_calculate) output+=tt;
				}
				prev_type=(m_pElementList+k)->Type;
			}
		}
		if (last_decor/1024)
		{
			strcpy(tmpstr,"</mtext>\r\n");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
		}
		if ((last_decor&0x3FF)/32)
		{
			strcpy(tmpstr,tabs);
			strcat(tmpstr,"</mstyle>\r\n");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
		}
		if (last_decor%32)
		{
			strcpy(tmpstr,tabs);
			strcat(tmpstr,"</menclose>\r\n");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
		}
		if ((pos>0) || (l<m_NumElements))
		{
			if (l-p>1)
			{
				strcpy(tmpstr,tabs);
				strcat(tmpstr,"</mrow>\r\n");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}

			strcpy(tmpstr,tabs);
			strcat(tmpstr,"</mtd>\r\n");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
		}
		pos+=l;
		if (pos>m_NumElements-1) 
		{
			if (is_table)
			{
				strcpy(tmpstr,tabs);
				strcat(tmpstr,"</mtr>\r\n");
				strcat(tmpstr,tabs);
				strcat(tmpstr,"</mtable>\r\n");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
			break;
		}
	}

	


	strcpy(tmpstr,tabs);
	strcat(tmpstr,"</mrow>\r\n");
	{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}

	if ((m_DrawParentheses) && ((m_ParentheseData&0x01)==0))
	{
		strcpy(tmpstr,tabs);
		if ((m_ParentheseShape=='b') || (m_ParentheseShape=='x')) strcat(tmpstr,"</menclose>\r\n");
		else strcat(tmpstr,"</mfenced>\r\n");
		{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
	}

	if ((m_Color>-1) && (m_Color<=4))
	{
		strcpy(tmpstr,tabs);
		strcat(tmpstr,"</mstyle>\r\n");
		{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
	}
	
	return len;
}
*/

#pragma optimize("s",on)
int CExpression::LaTeX_output(char * output, char only_calculate)
{
	int len=0;
	static char tmpstr[136];
	char *tabs="";
	char output_type=3;
	int num_tabs=0;
	//static char tabs[17];
	//if (num_tabs>16) num_tabs=16;

	//memset(tabs,9,num_tabs);tabs[num_tabs]=0; //generating the tablist string

	/*if ((m_Color>-1) && (m_Color<=4))
	{
		//color of the expression - if m_Color==-1, then the color is inherited or default
	}*/

	if ((m_DrawParentheses) && ((m_ParenthesesFlags&0x04)==0)) //parentheses (not horizontal)
	{
		//handling parentheses (horizontal parentheses not currently supported)
		char tmp1[48];
		tmp1[0]=0;

		strcpy(tmpstr,tabs);
		if (m_ParenthesesFlags&0x08) strcpy(tmp1,"\\left. ");
		else
		{
			if (m_ParentheseShape=='(')  {strcpy(tmp1,"\\left( ");}
			if (m_ParentheseShape=='[')  {strcpy(tmp1,"\\left[ ");}
			if (m_ParentheseShape=='{')  {strcpy(tmp1,"\\left\\{ ");}
			if (m_ParentheseShape=='|')  {strcpy(tmp1,"\\left| ");}
			if (m_ParentheseShape=='/')  {strcpy(tmp1,"\\left/ ");}
			if (m_ParentheseShape=='\\') {strcpy(tmp1,"\\left| \\left| ");}
			if (m_ParentheseShape=='<')  {strcpy(tmp1,"\\left< ");}
			if (m_ParentheseShape=='r')  {strcpy(tmp1,"\\left[ ");}
			if (m_ParentheseShape=='l')  {strcpy(tmp1,"\\left( ");}
			if (m_ParentheseShape=='a')  {strcpy(tmp1,"\\left< ");}
			if (m_ParentheseShape=='k')  {strcpy(tmp1,"\\left| ");}
			if (m_ParentheseShape=='b')  {strcpy(tmp1,"\\left[ ");} //boxing???
			if (m_ParentheseShape=='l')  {strcpy(tmp1,"\\left[ ");} //strikeout???
		}
		strcat(tmpstr,tmp1);
		{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
	}


	//the main loop - parsing the expression at the level of matrix
	int pos=0;
	int is_table=0;
	while (1)
	{
		char et,p;
		int l=GetElementLen(pos,m_NumElements-1,GetOperatorLevel((char)0xFF),&et,&p);

		if ((pos>0) || (l<m_NumElements))
		{
			//handling if there is matrix
			if (pos==0) 
			{
				is_table=1;
				strcpy(tmpstr,"\\begin{array}{");

				for (int ii=0;ii<this->m_MaxNumColumns;ii++)
				{
					if (m_Alignment==1) strcat(tmpstr,"l");
					else if (m_Alignment==2) strcat(tmpstr,"r");
					else strcat(tmpstr,"c");
				}

				strcat(tmpstr,"}");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
			else if (et==(char)0xFE)
			{
				strcpy(tmpstr,"\\\\\r\n");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
			else
			{
				strcpy(tmpstr," & ");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
		}

		//going, element-by-element (take care about decoration and clor also)
		int prev_type=2;
		int last_decor=0;
		int last_decor2=0;
		for (int k=pos+p;k<=pos+l-1;k++)
		{
			int curd=(m_pElementList+k)->Decoration;
			//if ((m_pElementList+k)->pElementObject) curd+=32*((m_pElementList+k)->pElementObject->m_Color+1);
			if (((m_pElementList+k)->Type==1) && ((m_pElementList+k)->pElementObject->m_Text)) curd+=1024;

			if (curd!=last_decor)
			{
				if (last_decor/1024)
				{
					strcpy(tmpstr,"}");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				if ((last_decor&0x3FF)/32)
				{
					strcpy(tmpstr,"}");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				if ((last_decor%32) && (last_decor2!=(curd&0x1F)))
				{
					strcpy(tmpstr,"}");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}

				if ((curd%32) && (last_decor2!=(curd&0x1F)))
				{
					int mc=(m_pElementList+k)->Decoration;
					if (mc==1) strcpy(tmpstr,"\\underline{"); //strikeout
					if (mc==2) strcpy(tmpstr,"\\underline{");  //encircled
					if (mc==3) strcpy(tmpstr,"\\underline{"); // underline
					if (mc==4) strcpy(tmpstr,"\\overline{");  //overline
					if (mc==5) strcpy(tmpstr,"\\underbrace{");  //overline

					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				/*if ((curd&0x3FF)/32)
				{
					strcpy(tmpstr,tabs);
					int mc=(m_pElementList+k)->pElementObject->m_Color;
					if (mc==0) 	strcat(tmpstr,"<mstyle mathcolor=\"black\">\r\n");
					else if (mc==1) strcat(tmpstr,"<mstyle mathcolor=\"red\">\r\n");
					else if (mc==2) strcat(tmpstr,"<mstyle mathcolor=\"green\">\r\n");
					else if (mc==3) strcat(tmpstr,"<mstyle mathcolor=\"blue\">\r\n");
					else if (mc==4) strcat(tmpstr,"<mstyle mathcolor=\"gray\">\r\n");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}*/

				if (curd/1024)
				{
					strcpy(tmpstr,"\\text{");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				last_decor2=curd&0x1F;
				last_decor=curd;
				
			}
			if ((m_pElementList+k)->pElementObject)
			{
				if (((m_pElementList+k)->Type==1) && ((m_pElementList+k)->pElementObject->m_Text))
				{
					strcpy(tmpstr,(m_pElementList+k)->pElementObject->Data1);
					strcat(tmpstr," ");
					{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
				}
				else
				{
					int tt=((CElement*)((m_pElementList+k)->pElementObject))->LaTeX_output(output,only_calculate);
					len+=tt;if (!only_calculate) output+=tt;
				}
				prev_type=(m_pElementList+k)->Type;
			}
		}
		if (last_decor/1024)
		{
			strcpy(tmpstr,"}");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
		}
		if ((last_decor&0x3FF)/32)
		{
			strcpy(tmpstr,"}");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
		}
		if (last_decor%32)
		{
			strcpy(tmpstr,"}");
			{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
		}

		pos+=l;
		if (pos>m_NumElements-1) 
		{
			if (is_table)
			{
				strcpy(tmpstr,"\\end{array} ");
				{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
			}
			break;
		}
	}

	
	if ((m_DrawParentheses) && ((m_ParenthesesFlags&0x04)==0)) //parentheses (not horizontal)
	{
		//handling parentheses (horizontal parentheses not currently supported)
		char tmp1[48];
		tmp1[0]=0;

		strcpy(tmpstr,tabs);
		if (m_ParenthesesFlags&0x10) strcpy(tmp1,"\\right. ");
		else
		{
			if (m_ParentheseShape=='(')  {strcpy(tmp1,"\\right) ");}
			if (m_ParentheseShape=='[')  {strcpy(tmp1,"\\right] ");}
			if (m_ParentheseShape=='{')  {strcpy(tmp1,"\\right\\} ");}
			if (m_ParentheseShape=='|')  {strcpy(tmp1,"\\right| ");}
			if (m_ParentheseShape=='/')  {strcpy(tmp1,"\\right/ ");}
			if (m_ParentheseShape=='\\') {strcpy(tmp1,"\\right| \\right| ");}
			if (m_ParentheseShape=='<')  {strcpy(tmp1,"\\right> ");}
			if (m_ParentheseShape=='r')  {strcpy(tmp1,"\\right) ");}
			if (m_ParentheseShape=='l')  {strcpy(tmp1,"\\right] ");}
			if (m_ParentheseShape=='a')  {strcpy(tmp1,"\\right| ");}
			if (m_ParentheseShape=='k')  {strcpy(tmp1,"\\right> ");}
			if (m_ParentheseShape=='b')  {strcpy(tmp1,"\\right] ");} //boxing???
			if (m_ParentheseShape=='l')  {strcpy(tmp1,"\\right] ");} //strikeout???
		}
		strcat(tmpstr,tmp1);
		{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
	}

	/*if ((m_Color>-1) && (m_Color<=4))
	{
		strcpy(tmpstr,tabs);
		strcat(tmpstr,"</mstyle>\r\n");
		{int tt=(int)strlen(tmpstr);len+=tt;if (!only_calculate) {strcpy(output,tmpstr);output+=tt;}}
	}*/
	
	return len;
}

// tests if the given character is high or not (heght above baseline)
//THIS FUNCTION MUST BE VERY FAST;
#pragma optimize("",on)
int IsCharacterHigh(char ch, char font)
{
	if ((ch<'a') && (ch>0))
	{
		if ((ch!='.') && (ch!=',') && (ch!='_') && (ch!='-') && (ch!='+') && (ch!=';') && (ch!=':') &&
			(ch!='*') && (ch!='<') && (ch!='>') && (ch!='=') && (ch!=' '))
			return 1; 
	}
	else if ((ch<='z') && (ch>0))
	{
		if ((font&0xE0)==0x60) //greek font
		{
			if ((ch=='b') || (ch=='d') || (ch=='f') || (ch=='l') ||
				(ch=='q') || (ch=='x') || (ch=='z')) return 1;
		}
		else
		{
			if ((ch=='b') || (ch=='d') || (ch=='f') || (ch=='h') ||
				(ch=='i') || (ch=='j') || (ch=='k') || (ch=='l') ||
				(ch=='t')) return 1;
		}
	}
	else
	{
		if ((font&0xE0)==0x60)
		{
			if ((ch==(char)0xA3) || (ch==(char)0xA5) || (ch==(char)0xAB) || (ch==(char)0xAC) ||
				(ch==(char)0xAE) || (ch==(char)0xB1) || (ch==(char)0xB3) || (ch==(char)0xB4) ||
				(ch==(char)0xB5) || (ch==(char)0xB7) || (ch==(char)0xB8) || (ch==(char)0xB9) ||
				(ch==(char)0xBA) || (ch==(char)0xBB) || (ch==(char)0xBC) || (ch==(char)0xC4) ||
				(ch==(char)0xC5) || (ch==(char)0xCE) || (ch==(char)0xCF) || (ch==(char)0xD7) ||
				(ch==(char)0xDB) || (ch==(char)0xDC) || (ch==(char)0xDE)) return 0;
		}
		return 1;
	}

	return 0;
}

// tests if the given character goes below the font baseline
//THIS FUNCTION MUST BE VERY FAST;
int IsCharacterLow(char ch,char font)
{
	if ((ch<'a') && (ch>0))
	{
		if ((ch==',') || (ch==';') || ((ch=='V') && ((font&0xE0)==0x60))) return 1;
	}
	else if ((ch<='z') && (ch>0))
	{
		if ((font&0xE0)==0x60) //greek font
		{
			if ((ch=='r') || (ch=='z') || (ch=='f') || (ch=='g') ||
				(ch=='h') || (ch=='j') || (ch=='y') || (ch=='x') ||
				(ch=='c') || (ch=='b') || (ch=='m')) return 1;
		}
		else
		{
			if ((ch=='g') || (ch=='j') || (ch=='q') || (ch=='y')) return 1;
		}
	}
	else
		if (((font&0xE0)==0x60) && ((ch==(char)0xA6) || (ch==(char)0xC3))) return 1;

	return 0;
}

int CExpression::CalcChecksum()
{
	if ((m_NumElements==1) && (m_pElementList->Type==5)) //special () =()	
		return ((CExpression*)(m_pElementList->pElementObject->Expression1))->CalcChecksum();
		
	int c=m_NumElements;
	c+=8*(m_ParenthesesFlags&0x1F);
	c+=16*m_ParentheseShape;
	//c+=32*m_ParentheseData;

	if (!CalcStructuralChecksumOnly) 
	{
		c+=64*(m_FontSize/*+m_FontSizeHQ*/);
		//c+=128*m_ParentheseHeightFactor;
		c+=256*(m_Color+4*m_StartAsText+8*m_IsVertical);
		c+=768*m_Alignment;
		if (m_pPaternalExpression) c+=500;
		c+=m_IsKeyboardEntry+m_KeyboardCursorPos;
		c+=m_InternalInsertionPoint;
	}

	//loop partily unwinded for speed
	if (m_NumElements)
	{
		int i;
		tElementStruct *ts=m_pElementList;
		for (i=1;i<=m_NumElements;i++,ts++)
		{
			if (ts->pElementObject) c+=(ts->Decoration+ts->pElementObject->CalcChecksum())^i;
			else c+=(ts->Decoration)^i;
		}				
	}

	return c;
}


