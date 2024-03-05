#pragma once

//////////////////////////////////////////////////////////////////////
// 인스턴스는 오직 하나임을 보장하며, 어디에서 든지 동일한 방법으로 접근

// 방법 1. CRTP(Curiously Recurring Template Pattern) 방식
// 기반 클래스에서 미래에 만들어질 파생 클래스의 이름을 사용할 수 있게 하는 기술

////////////////////////////////////////////////////
// Singleton
template <typename T>
class Singleton
{
protected:
	Singleton()								= default;
	Singleton(const Singleton&)				= delete;
	Singleton& operator=(const Singleton&)	= delete;

public:
	~Singleton()							= default;

	static T& GetSingleton()
	{
		static T instance;
		return instance;
	}
};

// 방법 2
#define MAKE_SINGLETON(class_name)							\
private:													\
	class_name()											\
	{														\
		Constructor();										\
	}														\
	class_name(const class_name&)				= delete;	\
	class_name& operator=(const class_name&)	= delete;	\
public:														\
	~class_name()											\
	{														\
		Destructor();										\
	}														\
	static class_name& GetSingleton()						\
	{														\
		static class_name instance;							\
		return instance;									\
	}														\
private: