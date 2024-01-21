#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#define STRINGIZE_DETAIL(x) #x
#define STRINGIZE(x) STRINGIZE_DETAIL(x)
#define TODO_MSG "TODO: "
#define TODO_MESSAGE(msg) __FILE__ "(" STRINGIZE(__LINE__) "): " TODO_MSG msg "\n"
#define TODO(x) message(TODO_MESSAGE(x))

//#include "private.h"