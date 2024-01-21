#pragma once

//bool SkipNoneCommand(void); //스페이스, 탭, 엔터코드, 주석 처리
//bool GetNextWord(char **chppBuffer, int *ipLength); //다음 단어 얻기
//bool GetStringWord(char **chppBuffer, int *ipLength); //문자열 얻기
//bool Parser_GetValue_Int(char* chpKey, int* ipValue); //찾고자 하는 항목, 데이터를 넣을 INT 항목
//bool Parser_GetValue_Char(char* chpKey, char* chppValue, int iValueSize); //찾고자 하는 항목, 데이터를 넣을 INT 항목
//void Parser_LoadFile(char* chpLoadFileName);

//유니코드 버전으로 교체
bool SkipNoneCommand(void); //스페이스, 탭, 엔터코드, 주석 처리
bool GetNextWord(WCHAR **pBuffer, int *ipLength); //다음 단어 얻기
bool GetStringWord(WCHAR **pBuffer, int *ipLength); //문자열 얻기
bool Parser_GetValue(WCHAR* pKey, int* ipValue); //찾고자 하는 항목, 데이터를 넣을 INT 항목
bool Parser_GetValue(WCHAR* pKey, BYTE* ipValue);
bool Parser_GetValue(WCHAR* pKey, UINT* ipValue);
bool Parser_GetValue(WCHAR* pKey, WCHAR* pValue, const int iValueSize); //찾고자 하는 항목, 데이터를 넣을 INT 항목
bool Parser_GetValue(WCHAR* pKey, char* pValue, const int iValueSize); //찾고자 하는 항목, 데이터를 넣을 INT 항목
void Parser_LoadFile(WCHAR* pLoadFileName);
bool Parser_ProvideArea(WCHAR* pAreaName);