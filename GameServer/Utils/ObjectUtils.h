#pragma once

class ObjectUtils
{
public:
	static ObjectRef CreateObject();

private:
	static std::atomic<int64> _s_idGenerator;
};

