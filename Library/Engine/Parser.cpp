/*
컴파        ,
마침표      .
따옴표      "
스페이스    0x20
백스페이스  0x08
탭          0x09
라인 피드   0x0a
캐리지 리턴 0x0d
공백        0x20
*/
#include "stdafx.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Windows.h>
#include <wchar.h>

//bool SkipNoneCommand(void); //스페이스, 탭, 엔터코드, 주석 처리
//bool GetNextWord(char **chppBuffer, int *ipLength); //다음 단어 얻기
//bool GetStringWord(char **chppBuffer, int *ipLength); //문자열 얻기
//bool Parser_GetValue_Int(char* chpKey, int* ipValue); //찾고자 하는 항목, 데이터를 넣을 INT 항목
//bool Parser_GetValue_Char(char* chpKey, char* chppValue); //찾고자 하는 항목, 데이터를 넣을 INT 항목
//void Parser_LoadFile(char* chpLoadFileName);

//char* g_chpLoadFileData;
//char* g_chReadLocation;
//int g_iFileDataLen;
//
//bool SkipNoneCommand(void)
//{
//  //chpBuffer = 검사할 문자열의 포인터
//  char* chpT1 = &g_chpLoadFileData[g_iFileDataLen-1];
//  int iCntCheck = 0; //주석 상태 체크
//  while (1)
//  {
//    //현재 검사하는게 읽는 파일의 끝 부분인지 확인을 하기 위해서
//    if (g_chReadLocation == chpT1)
//      return false;
//
//    char chData = *g_chReadLocation;
//
//    //주석 여부 판단
//    if (0 == iCntCheck)
//    {
//      if ('/' == chData)
//      {
//        if ( '/' == *(g_chReadLocation+1) )
//        {
//          iCntCheck = 1;
//          g_chReadLocation += 2;
//          continue;
//        }
//        if ( '*' == *(g_chReadLocation + 1) )
//        {
//          iCntCheck = 2;
//          g_chReadLocation += 2;
//          continue;
//        }
//      }
//    }
//    else
//    {
//      if (1 == iCntCheck)
//      {
//        if (0x0d == chData)
//        {
//          if (0x0a == *(g_chReadLocation + 1))
//          {
//            iCntCheck = 0;
//            g_chReadLocation++;
//          }
//        }
//      }
//      else
//      {
//        if ('*' == chData)
//        {
//          if ( '/' == *(g_chReadLocation + 1) )
//          {
//            iCntCheck = 0;
//            g_chReadLocation++;
//          }
//        }
//      }
//
//      g_chReadLocation++;
//      continue;
//    }
//
//    //스킵 대상들 판단
//    if (',' == chData || '"' == chData || 0x20 == chData ||
//      0x08 == chData || 0x09 == chData || 0x0a == chData ||
//      0x0d == chData)
//    {
//      g_chReadLocation++;
//    }
//    else
//    {
//      return true;
//    }
//  }
//  return false;
//}
//
//bool GetNextWord(char **chppBuffer, int *ipLength)
//{
//  if ( !SkipNoneCommand() ) //스페이스, 탭, 엔터코드, 주석 처리
//    return false; //파일의 끝 부분 동안 단어를 못 찾았으면
//
//  *chppBuffer = g_chReadLocation;
//  int iLength = 0;
//
//  while (1)
//  {
//    char chData = *g_chReadLocation;
//
//    if (',' == chData || '"' == chData || 0x20 == chData ||
//      0x08 == chData || 0x09 == chData || 0x0a == chData ||
//      0x0d == chData)
//    {
//      break;
//    }
//
//    //주석문 판단
//    if ('/' == chData)
//    {
//      if ( '/' == *(g_chReadLocation + 1) )
//      {
//        break;
//      }
//      if ( '*' == *(g_chReadLocation + 1) )
//      {
//        break;
//      }
//    }
//
//    g_chReadLocation++;
//    iLength++;
//  }
//
//  *ipLength = iLength;
//  return true;
//}
//
//bool Parser_GetValue_Int(char* chpKey, int* ipValue)
//{
//  char *chpBuff = NULL;
//  char chWord[256];
//  int iLength;
//  
//  g_chReadLocation = g_chpLoadFileData;
//
//  //찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
//  while ( GetNextWord(&chpBuff, &iLength) )
//  {
//    //Word 버퍼에 찾은 단어를 저장한다.
//    memset(chWord, 0, 256);
//    memcpy(chWord, chpBuff, iLength);
//
//    //인자로 입력 받은 단어와 같은지 검사한다.
//    if ( 0 == strcmp(chpKey, chWord) )
//    {
//      // 맞다면 바로 뒤에 = 을 찾자.
//      if ( GetNextWord(&chpBuff, &iLength) )
//      {
//        memset(chWord, 0, 256);
//        memcpy(chWord, chpBuff, iLength);
//        if ( 0 == strcmp(chWord, "=") )
//        {
//          //= 다음의 데이터 부분을 얻자.
//          if ( GetNextWord(&chpBuff, &iLength) )
//          {
//            memset(chWord, 0, 256);
//            memcpy(chWord, chpBuff, iLength);
//            *ipValue = atoi(chWord);
//            return true;
//          }
//          return false;
//        }
//      }
//      return false;
//    }
//  }
//  return false;
//}
//
//bool Parser_GetValue_Char(char* chpKey, char* chpValue, int iValueSize)
//{
//  char *chpBuff = NULL;
//  char chWord[256];
//  int iLength;
//
//  g_chReadLocation = g_chpLoadFileData;
//
//  //찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
//  while (GetNextWord(&chpBuff, &iLength))
//  {
//    //Word 버퍼에 찾은 단어를 저장한다.
//    memset(chWord, 0, 256);
//    memcpy(chWord, chpBuff, iLength);
//
//    //인자로 입력 받은 단어와 같은지 검사한다.
//    if (0 == strcmp(chpKey, chWord))
//    {
//      // 맞다면 바로 뒤에 = 을 찾자.
//      if (GetNextWord(&chpBuff, &iLength))
//      {
//        memset(chWord, 0, 256);
//        memcpy(chWord, chpBuff, iLength);
//        if (0 == strcmp(chWord, "="))
//        {
//          //= 다음의 데이터 부분을 얻자.
//          if (GetNextWord(&chpBuff, &iLength))
//          {
//            memset(chWord, 0, 256);
//            memcpy(chWord, chpBuff, iLength);
//            strncpy_s(chpValue, iValueSize, chWord, sizeof(chWord));
//            return true;
//          }
//          return false;
//        }
//      }
//      return false;
//    }
//  }
//  return false;
//}
//
//void Parser_LoadFile(char* chpLoadFileName)
//{
//  FILE* fpLoad;
//  if ( 0 != fopen_s(&fpLoad, chpLoadFileName, "rb") )
//  {
//    printf("fpLoad Fail \n");
//    exit(-1);
//  }
//
//  fseek(fpLoad, SEEK_SET, SEEK_END);
//  g_iFileDataLen = ftell(fpLoad);
//  rewind(fpLoad);
//
//  g_chpLoadFileData = (char*)malloc(g_iFileDataLen);
//  fread(g_chpLoadFileData, g_iFileDataLen, 1, fpLoad);
//
//  fclose(fpLoad);
//}

bool SkipNoneCommand(void); //스페이스, 탭, 엔터코드, 주석 처리
bool GetNextWord(WCHAR** pBuffer, int* ipLength); //다음 단어 얻기
bool GetStringWord(WCHAR** pBuffer, int* ipLength); //문자열 얻기
bool Parser_GetValue(WCHAR* pKey, int* ipValue); //찾고자 하는 항목, 데이터를 넣을 INT 항목
bool Parser_GetValue(WCHAR* pKey, BYTE* ipValue);
bool Parser_GetValue(WCHAR* pKey, UINT* ipValue);
bool Parser_GetValue(WCHAR* pKey, WCHAR* pValue, const int iValueSize); //찾고자 하는 항목, 데이터를 넣을 INT 항목
bool Parser_GetValue(WCHAR* pKey, char* pValue, const int iValueSize); //찾고자 하는 항목, 데이터를 넣을 INT 항목
void Parser_LoadFile(WCHAR* pLoadFileName);
bool Parser_ProvideArea(WCHAR* pAreaName);

WCHAR* g_pLoadFileData;
WCHAR* g_pReadLocation;
WCHAR* g_pAreaData;
int g_iFileDataLen;

bool SkipNoneCommand(void)
{
	//chpBuffer = 검사할 문자열의 포인터
	WCHAR* pT1 = &g_pLoadFileData[g_iFileDataLen - 1];
	int iCntCheck = 0; //주석 상태 체크
	while (1)
	{
		//현재 검사하는게 읽는 파일의 끝 부분인지 확인을 하기 위해서
		if (g_pReadLocation == pT1)
			return false;

		WCHAR wcData = *g_pReadLocation;

		//주석 여부 판단
		if (0 == iCntCheck)
		{
			if ('/' == wcData)
			{
				if ('/' == *(g_pReadLocation + 1))
				{
					iCntCheck = 1;
					g_pReadLocation += 2;
					continue;
				}
				if ('*' == *(g_pReadLocation + 1))
				{
					iCntCheck = 2;
					g_pReadLocation += 2;
					continue;
				}
			}
		}
		else
		{
			if (1 == iCntCheck)
			{
				if (0x0d == wcData)
				{
					if (0x0a == *(g_pReadLocation + 1))
					{
						iCntCheck = 0;
						g_pReadLocation++;
					}
				}
			}
			else
			{
				if ('*' == wcData)
				{
					if ('/' == *(g_pReadLocation + 1))
					{
						iCntCheck = 0;
						g_pReadLocation++;
					}
				}
			}

			g_pReadLocation++;
			continue;
		}

		//스킵 대상들 판단
		if (',' == wcData || '"' == wcData || 0x20 == wcData ||
			0x08 == wcData || 0x09 == wcData || 0x0a == wcData ||
			0x0d == wcData || 0x3a == wcData)
		{
			g_pReadLocation++;
		}
		else
		{
			return true;
		}
	}
	return false;
}

bool GetNextWord(WCHAR** pBuffer, int* ipLength)
{
	if (!SkipNoneCommand()) //스페이스, 탭, 엔터코드, 주석 처리
		return false; //파일의 끝 부분 동안 단어를 못 찾았으면

	*pBuffer = g_pReadLocation;
	int iLength = 0;

	while (1)
	{
		WCHAR wcData = *g_pReadLocation;

		if (',' == wcData || '"' == wcData || 0x20 == wcData ||
			0x08 == wcData || 0x09 == wcData || 0x0a == wcData ||
			0x0d == wcData || 0x3a == wcData)
		{
			break;
		}

		//주석문 판단
		if ('/' == wcData)
		{
			if ('/' == *(g_pReadLocation + 1))
			{
				break;
			}
			if ('*' == *(g_pReadLocation + 1))
			{
				break;
			}
		}

		g_pReadLocation++;
		iLength++;
	}

	*ipLength = iLength;
	return true;
}

bool Parser_GetValue(WCHAR* pKey, int* ipValue)
{
	WCHAR* pBuff = NULL;
	WCHAR szWord[256];
	int iLength;

	g_pReadLocation = g_pAreaData;

	//찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
	while (GetNextWord(&pBuff, &iLength))
	{
		//Word 버퍼에 찾은 단어를 저장한다.
		wmemset(szWord, 0, 256);
		wmemcpy(szWord, pBuff, iLength);

		//인자로 입력 받은 단어와 같은지 검사한다.
		if (0 == wcscmp(pKey, szWord))
		{
			// 맞다면 바로 뒤에 = 을 찾자.
			if (GetNextWord(&pBuff, &iLength))
			{
				wmemset(szWord, 0, 256);
				wmemcpy(szWord, pBuff, iLength);
				if (0 == wcscmp(szWord, L"="))
				{
					//= 다음의 데이터 부분을 얻자.
					if (GetNextWord(&pBuff, &iLength))
					{
						wmemset(szWord, 0, 256);
						wmemcpy(szWord, pBuff, iLength);

						*ipValue = (int)_wtof(szWord);
						return true;
					}
					return false;
				}
			}
			return false;
		}
	}
	return false;
}

bool Parser_GetValue(WCHAR* pKey, BYTE* ipValue)
{
	WCHAR* pBuff = NULL;
	WCHAR szWord[256];
	int iLength;

	g_pReadLocation = g_pAreaData;

	//찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
	while (GetNextWord(&pBuff, &iLength))
	{
		//Word 버퍼에 찾은 단어를 저장한다.
		wmemset(szWord, 0, 256);
		wmemcpy(szWord, pBuff, iLength);

		//인자로 입력 받은 단어와 같은지 검사한다.
		if (0 == wcscmp(pKey, szWord))
		{
			// 맞다면 바로 뒤에 = 을 찾자.
			if (GetNextWord(&pBuff, &iLength))
			{
				wmemset(szWord, 0, 256);
				wmemcpy(szWord, pBuff, iLength);
				if (0 == wcscmp(szWord, L"="))
				{
					//= 다음의 데이터 부분을 얻자.
					if (GetNextWord(&pBuff, &iLength))
					{
						wmemset(szWord, 0, 256);
						wmemcpy(szWord, pBuff, iLength);

						*ipValue = (BYTE)_wtof(szWord);
						return true;
					}
					return false;
				}
			}
			return false;
		}
	}
	return false;
}

bool Parser_GetValue(WCHAR* pKey, UINT* ipValue)
{
	WCHAR* pBuff = NULL;
	WCHAR szWord[256];
	int iLength;

	g_pReadLocation = g_pAreaData;

	//찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
	while (GetNextWord(&pBuff, &iLength))
	{
		//Word 버퍼에 찾은 단어를 저장한다.
		wmemset(szWord, 0, 256);
		wmemcpy(szWord, pBuff, iLength);

		//인자로 입력 받은 단어와 같은지 검사한다.
		if (0 == wcscmp(pKey, szWord))
		{
			// 맞다면 바로 뒤에 = 을 찾자.
			if (GetNextWord(&pBuff, &iLength))
			{
				wmemset(szWord, 0, 256);
				wmemcpy(szWord, pBuff, iLength);
				if (0 == wcscmp(szWord, L"="))
				{
					//= 다음의 데이터 부분을 얻자.
					if (GetNextWord(&pBuff, &iLength))
					{
						wmemset(szWord, 0, 256);
						wmemcpy(szWord, pBuff, iLength);

						*ipValue = (UINT)_wtof(szWord);
						return true;
					}
					return false;
				}
			}
			return false;
		}
	}
	return false;
}

bool Parser_GetValue(WCHAR* pKey, WCHAR* pValue, const int iValueSize)
{
	WCHAR* pBuff = NULL;
	WCHAR szWord[256];
	int iLength;

	const int iTempValueSize = iValueSize / sizeof(WCHAR);

	g_pReadLocation = g_pAreaData;

	//찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
	while (GetNextWord(&pBuff, &iLength))
	{
		//Word 버퍼에 찾은 단어를 저장한다.
		wmemset(szWord, 0, 256);
		wmemcpy(szWord, pBuff, iLength);

		//인자로 입력 받은 단어와 같은지 검사한다.
		if (0 == wcscmp(pKey, szWord))
		{
			// 맞다면 바로 뒤에 = 을 찾자.
			if (GetNextWord(&pBuff, &iLength))
			{
				wmemset(szWord, 0, 256);
				wmemcpy(szWord, pBuff, iLength);
				if (0 == wcscmp(szWord, L"="))
				{
					//= 다음의 데이터 부분을 얻자.
					if (GetNextWord(&pBuff, &iLength))
					{
						wmemset(szWord, 0, 256);
						wmemcpy(szWord, pBuff, iLength);
						wmemcpy_s(pValue, iTempValueSize, szWord, iLength);
						return true;
					}
					return false;
				}
			}
			return false;
		}
	}
	return false;
}

bool Parser_GetValue(WCHAR* pKey, char* pValue, const int iValueSize)
{
	WCHAR* pBuff = NULL;
	WCHAR szWord[256];
	WCHAR szTempValue[256];
	int iLength;

	g_pReadLocation = g_pAreaData;

	//찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
	while (GetNextWord(&pBuff, &iLength))
	{
		//Word 버퍼에 찾은 단어를 저장한다.
		wmemset(szWord, 0, 256);
		wmemcpy(szWord, pBuff, iLength);

		//인자로 입력 받은 단어와 같은지 검사한다.
		if (0 == wcscmp(pKey, szWord))
		{
			// 맞다면 바로 뒤에 = 을 찾자.
			if (GetNextWord(&pBuff, &iLength))
			{
				wmemset(szWord, 0, 256);
				wmemcpy(szWord, pBuff, iLength);
				if (0 == wcscmp(szWord, L"="))
				{
					//= 다음의 데이터 부분을 얻자.
					if (GetNextWord(&pBuff, &iLength))
					{
						wmemset(szWord, 0, 256);
						wmemcpy(szWord, pBuff, iLength);
						wmemcpy_s(szTempValue, iValueSize, szWord, iLength);

						for (int i = 0; i < iValueSize; i++)
							pValue[i] = (char)szTempValue[i];

						return true;
					}
					return false;
				}
			}
			return false;
		}
	}
	return false;
}

void Parser_LoadFile(WCHAR* pLoadFileName)
{
	FILE* fpLoad;
	if (_wfopen_s(&fpLoad, pLoadFileName, L"rb"))
	{
		printf("fpLoad Fail \n");
		exit(-1);
	}

	fseek(fpLoad, SEEK_SET, SEEK_END);
	g_iFileDataLen = ftell(fpLoad);
	rewind(fpLoad);

	g_pLoadFileData = (WCHAR*)malloc((g_iFileDataLen * 2) + 1);
	fread(g_pLoadFileData, g_iFileDataLen, 1, fpLoad);

	g_pLoadFileData = (WCHAR*)((char*)g_pLoadFileData + 2);
	g_iFileDataLen = (g_iFileDataLen - 2) / 2;
	g_pLoadFileData[g_iFileDataLen] = '\0';

	fclose(fpLoad);
}

bool Parser_ProvideArea(WCHAR* pAreaName)
{
	WCHAR* pBuff = NULL;
	WCHAR szWord[256];
	int iLength;

	g_pReadLocation = g_pLoadFileData;

	//찾고자 하는 단어가 나올때까지 계속 찾을 것이므로 while문 검사
	while (GetNextWord(&pBuff, &iLength))
	{
		//Word 버퍼에 찾은 단어를 저장한다.
		wmemset(szWord, 0, 256);
		wmemcpy(szWord, pBuff, iLength);

		//인자로 입력 받은 단어와 같은지 검사한다.
		if (0 == wcscmp(pAreaName, szWord))
		{
			g_pAreaData = g_pReadLocation;
			return true;
		}
	}
	return false;
}

#if 0
int main(void)
{
	int iValue1;
	int iValue2;
	char chValue3[256];
	Parser_LoadFile("Config.ini");
	Parser_GetValue_Int("Version", &iValue1);
	Parser_GetValue_Int("ServerID", &iValue2);
	printf("%d \n", iValue1);
	printf("%d \n", iValue2);
	Parser_GetValue_Char("ServerBindIP", chValue3);
	printf("%s \n", chValue3);

	free(g_chpLoadFileData);

	return 0;
}
#endif