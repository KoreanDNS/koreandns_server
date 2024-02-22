#pragma once

#include <queue>

template<typename T>
class LockQueue
{
public:
	void Push(T item)
	{
		std::lock_guard scoped(_lock);
		_items.push(item);
	}

	T Pop()
	{
		std::lock_guard scoped(_lock);
		return PopNoLock();
	}

	T PopNoLock()
	{
		if (_items.empty())
			return T();

		T item = _items.front();
		_items.pop();

		return item;
	}

	void PopAll(OUT std::vector<T>& items)
	{
		std::lock_guard scoped(_lock);

		if (items.capacity() < _items.size())
			items.reserve(_items.size());

		while (T item = PopNoLock())
			items.emplace_back(item);
	}

	void Clear()
	{
		std::lock_guard scoped(_lock);
		_items = std::queue<T>();
	}

private:
	std::mutex		_lock;
	std::queue<T>	_items;
};