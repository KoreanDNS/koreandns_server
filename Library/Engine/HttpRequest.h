#pragma once

#include <Windows.h>
void HTTPSetRetryCount(const int iRetryCount);
int HttpRequest(const WCHAR* pszHost, const int iPort, const WCHAR* pszPath, const char* pszPostData, char* pszRecvData);