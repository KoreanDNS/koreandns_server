#pragma once
#include "GameContents/Object/Object.h"

////////////////////////////////////////////////////
// ObjectFactory
class ObjectFactory
{
	MAKE_SINGLETON(ObjectFactory)

	enum ObservationType
	{
		OBSERVATION_TYPE_PLAYER,
		OBSERVATION_TYPE_MONSTER,
		OBSERVATION_TYPE_NPC,
		OBSERVATION_TYPE_ITEM,

		OBSERVATION_TYPE_NUM
	};

	using F = std::function<std::shared_ptr<class Object>(Protocol::ObjectInfo*)>;

public:
	void RegisterObject(TypeId type, F& createFunction);
	std::shared_ptr<Object> Create(Protocol::ObjectInfo* objectInfo);
	void UntrackObjectCounter(TypeId type);

private:
	void TrackObjectCounter(TypeId type);

	void Constructor()	{}
	void Destructor()	{}

private:
	std::unordered_map<uint32, F>	_createMap;
	std::atomic<int32>				_counter[OBSERVATION_TYPE_NUM];
};

////////////////////////////////////////////////////
// RegisterFactory
class RegisterFactory
{
public:
	RegisterFactory(TypeId type, std::function<std::shared_ptr<Object>(Protocol::ObjectInfo*)> func) { ObjectFactory::GetSingleton().RegisterObject(type, func); }
};

#define REGISTER(ClassName)																												\
	static std::shared_ptr<Object> Create(Protocol::ObjectInfo* objectInfo) { return MakeSharedFromObjectPool<ClassName>(objectInfo); }	\
	static RegisterFactory rf;

#define REGISTER_IMPLEMENTATION(type, ClassName)																						\
	RegisterFactory ClassName::rf(type, &ClassName::Create);

#define OBJECT_FACTORY ObjectFactory::GetSingleton()