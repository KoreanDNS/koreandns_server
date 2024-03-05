#pragma once

////////////////////////////////////////////////////
// ObjectFactory
class ObjectFactory
{
	MAKE_SINGLETON(ObjectFactory)

	using F = std::function<std::shared_ptr<class Object>()>;

	enum ObservationType
	{
		OBSERVATION_TYPE_PLAYER,
		OBSERVATION_TYPE_MONSTER,
		OBSERVATION_TYPE_NPC,
		OBSERVATION_TYPE_ITEM,

		OBSERVATION_TYPE_NUM
	};

public:
	void RegisterObject(uint32 key, F& createFunction)
	{
		ASSERT_CRASH(!_createMap.count(key))
		_createMap[key] = createFunction;
	}

	std::shared_ptr<Object> Create(Protocol::ObjectInfo* objectInfo)
	{
		uint32 objectTypeId = static_cast<uint32>(objectInfo->object_id() >> 32);

		ASSERT_CRASH(_createMap.count(objectTypeId))
		if (0 == _createMap.count(objectTypeId))
			return nullptr;

#pragma TODO("카운터 확인은 나중에 수정하는걸로..")
		_counter[objectTypeId].fetch_add(1);

		return _createMap[objectTypeId]();
	}

	void Delete(uint64 objectId)
	{
		uint32 objectTypeId = static_cast<uint32>(objectId >> 32);
		ASSERT_CRASH(_createMap.count(objectTypeId))
		_counter[objectTypeId].fetch_add(-1);
	}

private:
	void Constructor()	{}
	void Destructor()	{}

private:
	std::unordered_map<uint32, F>	_createMap;
	std::atomic<int>				_counter[OBSERVATION_TYPE_NUM];
};

////////////////////////////////////////////////////
// RegisterFactory
class RegisterFactory
{
public:
	RegisterFactory(uint32 type, std::function<std::shared_ptr<Object>()> func) { ObjectFactory::GetSingleton().RegisterObject(type, func); }
};

#define REGISTER(ClassName)																		\
	static std::shared_ptr<Object> Create() { return MakeSharedFromObjectPool<ClassName>(); }	\
	static RegisterFactory rf;

#define REGISTER_IMPLEMENTATION(type, ClassName)												\
	RegisterFactory ClassName::rf(type, &ClassName::Create);

#define OBJECT_FACTORY ObjectFactory::GetSingleton()