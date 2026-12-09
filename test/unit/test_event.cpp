#include <catch2/catch_test_macros.hpp>
#include <functional>
#include <vector>
#include "ws/core/Event.h"

using namespace ws::core;

TEST_CASE("EventDispatcher listener add/remove", "[core][event]")
{
	EventDispatcher dispatcher;
	int hits = 0;
	std::function<void(const Event&)> cb = [&hits](const Event& evt)
	{
		REQUIRE(evt.type == 1);
		++hits;
	};

	dispatcher.addEventListener(1, &cb);
	Event evt(1);
	dispatcher.dispatchEvent(evt);
	REQUIRE(hits == 1);

	dispatcher.removeEventListener(1, &cb);
	dispatcher.dispatchEvent(evt);
	REQUIRE(hits == 1);
}

TEST_CASE("EventDispatcher EventListener interface copy", "[core][event]")
{
	EventDispatcher dispatcher;
	struct Listener : public EventListener
	{
		int member = 100;
		int* hits = nullptr;
		virtual void onEvent(const Event& evt) override
		{
			REQUIRE(evt.type == 2);
			REQUIRE(member == 100); // 拷贝进 EventCallback 后不受原对象修改影响
			if (hits)
				++(*hits);
		}
	} listener;

	int hits = 0;
	listener.hits = &hits;
	EventCallback cb(listener);
	listener.member = 300;
	dispatcher.addEventListener(2, &cb);
	Event evt(2);
	dispatcher.dispatchEvent(evt);
	REQUIRE(hits == 1);
	dispatcher.removeEventListener(2, &cb);
	dispatcher.dispatchEvent(evt);
	REQUIRE(hits == 1);
}

TEST_CASE("EventDispatcher same-type priority reorder", "[core][event]")
{
	EventDispatcher dispatcher;
	std::vector<int> order;
	std::function<void(const Event&)> low = [&order](const Event&) { order.push_back(1); };
	std::function<void(const Event&)> high = [&order](const Event&) { order.push_back(2); };

	dispatcher.addEventListener(3, &low, 0);
	dispatcher.addEventListener(3, &high, 10);

	Event evt3(3);
	dispatcher.dispatchEvent(evt3);
	REQUIRE(order.size() == 2);
	REQUIRE(order[0] == 2);
	REQUIRE(order[1] == 1);

	SECTION("raising low priority reorders dispatch")
	{
		order.clear();
		dispatcher.addEventListener(3, &low, 20);
		dispatcher.dispatchEvent(evt3);
		REQUIRE(order.size() == 2);
		REQUIRE(order[0] == 1);
		REQUIRE(order[1] == 2);
	}

	dispatcher.removeEventListener(3, &low);
	dispatcher.removeEventListener(3, &high);
}
