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
		SLIST_ENTRY* entry = ::InterlockedPopEntrySList(&header_);
		if (nullptr == entry)
		{
			entry = static_cast<SLIST_ENTRY*>(::_aligned_malloc(sizeof(Type) + sizeof(SLIST_HEADER), 16));
			new(entry) SLIST_ENTRY;

			InterlockedIncrement(&capacity_count_);
		}
		else
		{
			InterlockedDecrement(&reservation_count_);
		}

		Type* data = reinterpret_cast<Type*>(entry + 1);
		new(data)Type(std::forward<Args>(args)...);

		InterlockedIncrement(&usage_count_);

		return data;
	}

	static void Free(Type* obj)
	{
		obj->~Type();
		::InterlockedPushEntrySList(&header_, reinterpret_cast<SLIST_ENTRY*>(obj) - 1);

		InterlockedDecrement(&usage_count_);
		InterlockedIncrement(&reservation_count_);
	}

	static LONG GetCapacityCount()
	{
		return capacity_count_;
	}

	static LONG GetReservationCount()
	{
		return reservation_count_;
	}

	static LONG GetUsageCount()
	{
		return usage_count_;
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
	static SLIST_HEADER	header_;
	static LONG			capacity_count_;
	static LONG			reservation_count_;
	static LONG			usage_count_;
};

template<typename Type>
SLIST_HEADER ObjectPool<Type>::header_;

template<typename Type>
LONG ObjectPool<Type>::capacity_count_;

template<typename Type>
LONG ObjectPool<Type>::reservation_count_;

template<typename Type>
LONG ObjectPool<Type>::usage_count_;

template<typename Type, typename... Args>
std::shared_ptr<Type> MakeSharedFromObjectPool(Args&&... args)
{
	return ObjectPool<Type>::MakeShared(std::forward<Args>(args)...);
}