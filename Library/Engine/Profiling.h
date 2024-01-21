#pragma once

#define __PROFILING__
#ifdef __PROFILING__

void Begin(const char* Name);
void End(const char* Name);
void ProfileSave(void);

#else
#define Begin(X)
#define End(X)
#define ProfileSave()
#endif