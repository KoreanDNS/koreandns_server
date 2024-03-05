#pragma once

class ObjectUtils
{
private:
	static ObjectRef CreateObject();

public:
	static ObjectRef CreatePlayer(GameSessionRef session);
};

