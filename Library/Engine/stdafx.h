#pragma once

#define STRINGIZE_DETAIL(x) #x
#define STRINGIZE(x) STRINGIZE_DETAIL(x)
#define TODO_MSG "TODO: "
#define TODO_MESSAGE(msg) __FILE__ "(" STRINGIZE(__LINE__) "): " TODO_MSG msg "\n"
#define TODO(x) message(TODO_MESSAGE(x))

template<typename T>
class Singleton
{
public:
	static T& GetSingleton()
	{
		static T instance;
		return instance;
	}
};