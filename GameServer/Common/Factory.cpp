#include "pch.h"
#include "Factory.h"

void ObjectFactory::RegisterObject(TypeId type, F& createFunction)
{
	ASSERT_CRASH(!_createMap.count(type._typeId))
	_createMap[type._typeId] = createFunction;
}

std::shared_ptr<Object> ObjectFactory::Create(Protocol::ObjectInfo* objectInfo)
{
	TypeId type = TypeId(objectInfo->object_id());

	ASSERT_CRASH(_createMap.count(type._typeId))
	if (0 == _createMap.count(type._typeId))
		return nullptr;

	TrackObjectCounter(type);

	return _createMap[type._typeId](objectInfo);
}

void ObjectFactory::TrackObjectCounter(TypeId type)
{
	int32 counter = 0;
	if (type.IsPlayer())
		counter = _counter[OBSERVATION_TYPE_PLAYER].fetch_add(1);
	else if (type.IsMonster())
		counter = _counter[OBSERVATION_TYPE_MONSTER].fetch_add(1);
	else if (type.IsNPC())
		counter = _counter[OBSERVATION_TYPE_NPC].fetch_add(1);
	else if (type.IsItem())
		counter = _counter[OBSERVATION_TYPE_ITEM].fetch_add(1);

#ifdef ADD_LOGGING_SYSTEM_V1
	#pragma TODO("임시 테스트 용도")
	ReportLog::Register(ReportLogType::CONSOLE_INFO, "TrackObjectCounter {}", counter + 1);
#endif // ADD_LOGGING_SYSTEM_V1
}

void ObjectFactory::UntrackObjectCounter(TypeId type)
{
	int32 counter = 0;
	if (type.IsPlayer())
		counter = _counter[OBSERVATION_TYPE_PLAYER].fetch_sub(1);
	else if (type.IsMonster())
		counter = _counter[OBSERVATION_TYPE_MONSTER].fetch_sub(1);
	else if (type.IsNPC())
		counter = _counter[OBSERVATION_TYPE_NPC].fetch_sub(1);
	else if (type.IsItem())
		counter = _counter[OBSERVATION_TYPE_ITEM].fetch_sub(1);

#ifdef ADD_LOGGING_SYSTEM_V1
	#pragma TODO("임시 테스트 용도")
	ReportLog::Register(ReportLogType::CONSOLE_INFO, "UntrackObjectCounter {}", counter - 1);
#endif // ADD_LOGGING_SYSTEM_V1
}