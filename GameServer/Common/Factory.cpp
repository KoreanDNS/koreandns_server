#include "pch.h"
#include "Factory.h"

void ObjectFactory::RegisterObject(uint32 key, F& createFunction)
{
	ASSERT_CRASH(!_createMap.count(key))
	_createMap[key] = createFunction;
}

std::shared_ptr<Object> ObjectFactory::Create(Protocol::ObjectInfo* objectInfo)
{
	TypeId id = TypeId(objectInfo->object_id());

	ASSERT_CRASH(_createMap.count(id._typeId))
	if (0 == _createMap.count(id._typeId))
		return nullptr;

	TrackObjectCounter(id);

	return _createMap[id._typeId](objectInfo);
}

void ObjectFactory::TrackObjectCounter(TypeId id)
{
	if (id.IsMonster())
		_counter[OBSERVATION_TYPE_MONSTER].fetch_add(1);
	else if (id.IsNPC())
		_counter[OBSERVATION_TYPE_NPC].fetch_add(1);
	else if (id.IsPlayer())
		_counter[OBSERVATION_TYPE_PLAYER].fetch_add(1);
	else if (id.IsItem())
		_counter[OBSERVATION_TYPE_ITEM].fetch_add(1);
	//ReportLog::Register(ReportLogType::CONSOLE_INFO, "TrackObjectCounter {}", count);
}

void ObjectFactory::UntrackObjectCounter(uint32 objectTypeId)
{
	_counter[OBSERVATION_TYPE_PLAYER].fetch_add(-1);
	_counter[OBSERVATION_TYPE_MONSTER].fetch_add(-1);
	_counter[OBSERVATION_TYPE_NPC].fetch_add(-1);
	_counter[OBSERVATION_TYPE_ITEM].fetch_add(-1);
	//ReportLog::Register(ReportLogType::CONSOLE_INFO, "UntrackObjectCounter {}", count);
}