#include "pch.h"
#include "Object.h"
#include "Common/Factory.h"

///////////////////////////////////////////
// Object
#pragma TODO("오브젝트 풀에서 가져올때마다 매번 생성자, 소멸자 내부에서 new / delete 사용이 되겠지.. 일단 이렇게 가고, 추후 개선해보자")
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
	delete _objectInfo;
	OBJECT_FACTORY.UntrackObjectCounter(_objectInfo->object_id());
}

std::atomic<int64> Object::_s_idGenerator = 1;