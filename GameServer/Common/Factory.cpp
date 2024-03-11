#include "pch.h"
#include "Factory.h"

void \ObjectFactory::RegisterObject(TypeId type, F& createFunction)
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
	if (type.IsPlayer())
		_counter[OBSERVATION_TYPE_PLAYER].fetch_add(1);
	else if (type.IsMonster())
		_counter[OBSERVATION_TYPE_MONSTER].fetch_add(1);
	else if (type.IsNPC())
		_counter[OBSERVATION_TYPE_NPC].fetch_add(1);
	else if (type.IsItem())
		_counter[OBSERVATION_TYPE_ITEM].fetch_add(1);
	ReportLog::Register(ReportLogType::CONSOLE_INFO, "TrackObjectCounter {}", _counter[OBSERVATION_TYPE_PLAYER].load());
}

void ObjectFactory::UntrackObjectCounter(TypeId type)
{
	if (type.IsPlayer())
		_counter[OBSERVATION_TYPE_PLAYER].fetch_sub(1);
	else if (type.IsMonster())
		_counter[OBSERVATION_TYPE_MONSTER].fetch_sub(1);
	else if (type.IsNPC())
		_counter[OBSERVATION_TYPE_NPC].fetch_sub(1);
	else if (type.IsItem())
		_counter[OBSERVATION_TYPE_ITEM].fetch_sub(1);
	ReportLog::Register(ReportLogType::CONSOLE_INFO, "UntrackObjectCounter {}", _counter[OBSERVATION_TYPE_PLAYER].load());
}