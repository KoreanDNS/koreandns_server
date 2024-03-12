#pragma once

// 멀티 쓰레드에서 안전하게 Object를 Push, Pop하는 방식은 MS가 제공하는 LockFree 기반을 이용
template<typename Type>
class ObjectPool
{
	template<typename Type, typename... Args>
	friend std::shared_ptr<Type> MakeSharedFromObjectPool(Args&&... args);

public:
	template<typename... Args>
	static Type* Allocate(Args&&... args)
	{
		//::InitializeSListHead(); 함수를 사용하지 않은 이유는 _header 전역 변수이기 때문에 애초에 초기화가 되어 있습니다.
		SLIST_ENTRY*	entry	= ::InterlockedPopEntrySList(&_header);
		if (nullptr == entry)
		{
			entry = static_cast<SLIST_ENTRY*>(::_aligned_malloc(sizeof(Type) + sizeof(SLIST_HEADER), 16));
			new(entry) SLIST_ENTRY;

			InterlockedIncrement(&_capacityCount);
		}
		else
		{
			InterlockedDecrement(&_reservationCount);
		}

		Type* data = reinterpret_cast<Type*>(entry + 1);
		new(data)Type(std::forward<Args>(args)...);

		InterlockedIncrement(&_usageCount);

		return data;
	}

	static void Free(Type* obj)
	{
		obj->~Type();
		::InterlockedPushEntrySList(&_header, reinterpret_cast<SLIST_ENTRY*>(obj) - 1);

		InterlockedDecrement(&_usageCount);
		InterlockedIncrement(&_reservationCount);
	}

	static LONG GetCapacityCount()
	{
		return _capacityCount;
	}

	static LONG GetReservationCount()
	{
		return _reservationCount;
	}

	static LONG GetUsageCount()
	{
		return _usageCount;
	}

private:
	// ObjectPool 자체적으로 MakeShared를 사용 못하게 막은 이유는 return 타입이 std::function 타입이 필요할 수도 있어서
	// MakeSharedFromObjectPool 함수를 통하여 사용하도록 만들었습니다.
	template<typename... Args>
	static std::shared_ptr<Type> MakeShared(Args&&... args)
	{
		std::shared_ptr<Type> ptr ( Allocate(std::forward<Args>(args)...), Free);
		return ptr;
	}

private:
	static SLIST_HEADER	_header;
	static LONG			_capacityCount;
	static LONG			_reservationCount;
	static LONG			_usageCount;
};

template<typename Type>
SLIST_HEADER ObjectPool<Type>::_header;

template<typename Type>
LONG ObjectPool<Type>::_capacityCount;

template<typename Type>
LONG ObjectPool<Type>::_reservationCount;

template<typename Type>
LONG ObjectPool<Type>::_usageCount;

template<typename Type, typename... Args>
std::shared_ptr<Type> MakeSharedFromObjectPool(Args&&... args)
{
	return ObjectPool<Type>::MakeShared(std::forward<Args>(args)...);
}