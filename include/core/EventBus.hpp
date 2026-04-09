#pragma once

#include <any>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

enum class EventType : uint64_t {
	PumpSetState,
	LampSetState,
};

class EventBusObserver {
public:
	virtual void handleEvent(EventType aEv, std::any &aValue) = 0;
};

/// \brief Шина событий для коммуникации подсистем
class EventBus {
public:
	void sendEvent(EventType aEv, std::any aValue)
	{
		{
			std::lock_guard lock(mutex);
			queue.push(std::make_pair(aEv, aValue));
		}
		cond.notify_one();
	}

	void start()
	{
		thread = std::thread(&EventBus::threadFunction, this);
		thread.detach();
	}

	void stop()
	{
		started = false;
	}

	void registerObserver(EventBusObserver *aObs)
	{
		observers.push_back(aObs);
	}

private:
	std::thread thread;

	std::vector<EventBusObserver *> observers;
	std::queue<std::pair<EventType, std::any>> queue;
	std::condition_variable cond;
	std::mutex mutex;

	bool started;

	void threadFunction()
	{
		while (true) {
			std::pair<EventType, std::any> entry;
			bool updated = true;

			{
				std::unique_lock lock(mutex);
				cond.wait(lock, [this] { return !queue.empty() || !started; });

				if (!started && queue.empty()) {
					break;
				}

				if (!queue.empty()) {
					entry = queue.front();
					queue.pop();
				}
			}

			if (updated) {
				for (auto &pos : observers) {
					pos->handleEvent(entry.first, entry.second);
				}
			}
		}
	}
};
