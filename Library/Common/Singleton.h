#pragma once

template <typename T>
class Singleton
{
public:
	Singleton()		= default;
	~Singleton()	= default;

	static T& GetSingleton()
	{
		static T instance;
		return instance;
	}
};