#include "pch.h"
#include "Factory.h"

void ObjectFactory::RegisterObject(uint32 key, F& createFunction)
{
	ASSERT_CRASH(!_createMap.count(key))
	_createMap[key] = createFunction;
}

std::shared_ptr<Object> ObjectFactory::Create(Protocol::ObjectInfo* objectInfo)
{
	uint32 objectTypeId = static_cast<uint32>(objectInfo->object_id() >> 32);

	ASSERT_CRASH(_createMap.count(objectTypeId))
	if (0 == _createMap.count(objectTypeId))
		return nullptr;

	TrackObjectCounter(objectTypeId);

	return _createMap[objectTypeId](objectInfo);
}

void ObjectFactory::Delete(uint64 objectId)
{
	uint32 objectTypeId = static_cast<uint32>(objectId >> 32);
	ASSERT_CRASH(_createMap.count(objectTypeId))
	_counter[objectTypeId].fetch_add(-1);
}

void ObjectFactory::TrackObjectCounter(uint32 objectTypeId)
{
	#pragma TODO("카운터 확인은 나중에 수정하는걸로..")
	_counter[objectTypeId].fetch_add(1);
}

void ObjectFactory::UntrackObjectCounter(uint32 objectTypeId)
{
	#pragma TODO("카운터 확인은 나중에 수정하는걸로..")
	_counter[objectTypeId].fetch_add(-1);
}
