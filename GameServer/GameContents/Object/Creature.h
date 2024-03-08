#pragma once
#include "Object.h"

class Creature : public Object
{
public:
	Creature(Protocol::ObjectInfo* objectInfo);
	virtual ~Creature();
};

