#include "pch.h"
#include "Object.h"

#include "Common/Factory.h"

///////////////////////////////////////////
// ObjectTypeId
uint32 ObjectTypeId::GetTypeId(uint8 typeId1, uint8 typeId2, uint8 typeId3, uint8 typeId4)
{
	_typeId1 = typeId1;
	_typeId2 = typeId2;
	_typeId3 = typeId3;
	_typeId4 = typeId4;

	return typeId;
}

///////////////////////////////////////////
// Object
Object::Object(Protocol::ObjectInfo* objectInfo)
{
	_objectInfo = new Protocol::ObjectInfo();
	_posInfo	= new Protocol::PosInfo();
	_objectInfo->set_allocated_pos_info(_posInfo);

	int64 newId = _s_idGenerator.fetch_add(1);
	_objectInfo->set_object_id(objectInfo->object_id() + newId);
}

Object::~Object()
{
	OBJECT_FACTORY.Delete(_objectInfo->object_id());
	delete _objectInfo;
}

std::atomic<int64> Object::_s_idGenerator = 1;