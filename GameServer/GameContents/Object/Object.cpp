#include "pch.h"
#include "Object.h"
#include "Common/Factory.h"

///////////////////////////////////////////
// Object
Object::Object(Protocol::ObjectInfo* objectInfo)
	: _typeId(objectInfo->object_id())
{
	_objectInfo = new Protocol::ObjectInfo();
	_posInfo	= new Protocol::PosInfo();
	_objectInfo->set_allocated_pos_info(_posInfo);

	int64 newId = _s_idGenerator.fetch_add(1);
	_objectInfo->set_object_id(objectInfo->object_id() + newId);
}

Object::~Object()
{
	OBJECT_FACTORY.UntrackObjectCounter(_objectInfo->object_id());
	delete _objectInfo;
}

std::atomic<int64> Object::_s_idGenerator = 1;