#include <iostream>
#include <array>
#include <vector>
#include <spdlog/spdlog.h>
#include "ws/core/Signal.h"
#include "ws/core/Sonyflake.h"
#include "ws/core/Event.h"
#include "ws/core/ByteArray.h"
#include "ws/core/Utils.h"
#include "ws/core/Math.h"
#include "ws/core/AStar.h"
#include "ws/core/TimeTool.h"
#include "ws/core/Timer.h"
#include "ws/core/String.h"
#include "ws/core/RingBuffer.h"

using namespace ws::core;

bool testSignal()
{
	std::cout << "====================Test Signal====================" << std::endl;
	Signal<> sig1;
	std::function<void()> cb1 = []()
		{
			std::cout << "no params callback" << std::endl;
		};

	sig1.add(&cb1);
	sig1.notify();

	Signal<const int&, const float&> sig2;
	std::function<void(const int& a, const float& b)> cb2 = [](int a, float b)
		{
			std::cout << "a=" << a << ", b=" << b << std::endl;
		};

	sig2.add(&cb2);
	sig2.notify(1, 0.5f);
	std::cout << std::endl;
	return true;
}

// 断言已迁至 test/unit/test_event.cpp；保留符号供迁移期兼容
bool testEvent()
{
	return true;
}

#pragma pack(push, 1)
struct TestStruct
{
	TestStruct() { ZERO_INIT(i8, u64); }

	int8_t				i8;
	uint8_t				u8;
	int16_t				i16;
	uint16_t			u16;
	int32_t				i32;
	uint32_t			u32;
	int64_t				i64;
	uint64_t			u64;

	constexpr size_t size()
	{
		constexpr size_t sz = GET_FIELD_SIZE(i8, u64);
		static_assert(sz == sizeof(TestStruct));
		return sz;
	}
};
#pragma pack(pop)

// 断言已迁至 test/unit/test_bytearray.cpp；TestStruct 仍供编译期字段大小检查
bool testByteArray()
{
	(void)sizeof(TestStruct);
	return true;
}

bool testMath()
{
	std::cout << "====================Test Math====================" << std::endl;
	auto num1 = Math::random();
	std::cout << "random of [0, 1) =" << num1 << std::endl;

	auto num2 = Math::random(1, 100);
	std::cout << "random of [1, 100] =" << num2 << std::endl;

	std::cout << "half PI =" << Math::HALF_PI << std::endl;

	Vector2D<double> v1(3, 4);
	std::cout << "length of Vector2D(3, 4) =" << v1.getLength() << std::endl;

	Vector2D<double> v2(-4, 3);
	std::cout << "angle between Vector2D(3, 4) and Vector2D(-4, 3) =" << Vector2D<double>::angleBetween(v1, v2) << std::endl << std::endl;
	return true;
}

bool testTimeTool()
{
	std::cout << "timezone offset: " << TimeTool::getTimeZoneOffset() << std::endl;
	std::cout << "day of week: " << TimeTool::getDayOfWeek() << std::endl;
	std::cout << "day of month: " << TimeTool::getDayOfMonth() << std::endl;
	std::cout << "system timestamp: " << TimeTool::getSystemTime() << std::endl;
	return true;
}

bool testAStar()
{
	constexpr uint32_t WIDTH = 75;
	constexpr uint32_t HEIGHT = 100;

	bool blockData[HEIGHT][WIDTH] = {
#include "testmap"
	};

	class GameMap : public AbstractMap
	{
	public:
		GameMap(bool* blocks, uint32_t w, uint32_t h) : map(blocks), width(w), height(h) {}

		//地图宽
		virtual uint32_t getWidth() const override { return width; }
		//地图高
		virtual uint32_t getHeight() const override { return height; }
		//点x,y是否阻挡
		virtual bool isBlock(uint32_t x, uint32_t y, void* userdata) const override
		{
			if (x >= width || y >= height)
				return true;	//out of range

			return map[y * width + x];
		}

	private:
		bool* map;
		uint32_t width;
		uint32_t height;
	};

	GameMap map((bool*)blockData, WIDTH, HEIGHT);

	char graph[HEIGHT][WIDTH + 5] = { 0 };
	for (uint32_t y = 0; y < HEIGHT; ++y)
	{
		sprintf(graph[y], "%03d ", y);
		for (uint32_t x = 0; x < WIDTH; ++x)
		{
			if (map.isBlock(x, y, nullptr))
			{
				graph[y][x + 4] = '#';
			}
			else
			{
				graph[y][x + 4] = ' ';
			}
		}
		//std::cout << graph[y] << std::endl;
	}

	graph[71][28 + 4] = 'S';
	graph[64][51 + 4] = 'E';

	AStar astar;
	if (astar.findPath(map, 28, 71, 51, 64))
	{
		auto& path = astar.getLastPath();
		for (auto node : path)
		{
			graph[node->y][node->x + 4] = '*';
		}
		for (auto& y : graph)
		{
			std::cout << y << std::endl;
		}
	}
	else
	{
		std::cout << "find path failed!" << std::endl;
		return false;
	}

	if (!astar.findPath(map, 28, 71, 30, 52))	//can not move from start to end
	{
		auto& path = astar.getLastPath();
		std::cout << "path not found, num path nodes: " << path.size() << std::endl;
		return true;
	}
	return false;
}

enum class Permissions : uint8_t
{
	READ = 0x4,
	WRITE = 0x2,
	EXECUTE = 0x1,

	ENABLE_BITMASK = 1
};
ENABLE_BITMASK_OPERATORS(Permissions);

enum class FileOperation : uint8_t
{
	MIN,
	READ = MIN,
	WRITE,
	MAX
};

bool testEnum()
{
	Permissions p = Permissions::READ;
	p = p | Permissions::WRITE;
	p |= Permissions::EXECUTE;
	std::cout << "enum Permissions bitmask operation result: " << (int)p << std::endl;

	std::cout << "enum FileOperation validate 1 result: " << validateEnum<FileOperation>(1) << std::endl;
	std::cout << "enum FileOperation validate 5 result: " << validateEnum<FileOperation>(5) << std::endl;
	return true;
}

bool testTypeCheck()
{
	std::shared_ptr<int> a;
	std::unique_ptr<std::string> b;

	std::cout << "check is_smart_ptr: " << std::endl;
	std::cout << std::boolalpha << is_smart_ptr<int>::value << std::endl;
	std::cout << std::boolalpha << is_smart_ptr<const int*>::value << std::endl;
	std::cout << std::boolalpha << is_smart_ptr<std::shared_ptr<int>>::value << std::endl;
	std::cout << std::boolalpha << is_smart_ptr<decltype(a)>::value << std::endl;

	std::cout << std::boolalpha << is_smart_ptr<std::string>::value << std::endl;
	std::cout << std::boolalpha << is_smart_ptr<std::unique_ptr<std::string>>::value << std::endl;
	std::cout << std::boolalpha << is_smart_ptr<decltype(b)>::value << std::endl;

	std::cout << std::endl;
	return true;
}

#if defined(__linux__) || defined(__linux) || defined(linux) || defined(__gnu_linux__)
bool testPidfile()
{
	if (createPidfile("test.pid"))
	{
		std::cout << "lock pidfile success!" << std::endl;
		return true;
	}
	return false;
}
#endif

bool testTimer()
{
	Timer timer;
	bool isFinish = false;

	timer.addTimeCall(2000ms, [&isFinish]() {
		spdlog::debug("2000ms callback");
		static int count = 0;
		if (++count == 10)
		{
			isFinish = true;
		}
	});
	timer.delayCall(1ms, []() {
		spdlog::debug("1ms callback");
	});
	timer.delayCall(255ms, []() {
		spdlog::debug("255ms callback");
	});
	timer.delayCall(256ms, []() {
		spdlog::debug("256ms callback");
	});
	timer.delayCall(511ms, []() {
		spdlog::debug("511ms callback");
	});
	timer.delayCall(512ms, []() {
		spdlog::debug("512ms callback");
	});
	timer.delayCall(16383ms, []() {
		spdlog::debug("16383ms callback");
	});
	timer.delayCall(16384ms, []() {
		spdlog::debug("16384ms callback");
	});
	while (!isFinish)
	{
		timer.update();
		std::this_thread::sleep_for(1ms);
	}
	return true;
}

// 断言已迁至 test/unit/test_string.cpp
bool testString()
{
	return true;
}

// 断言已迁至 test/unit/test_ringbuffer.cpp
bool testRingBuffer()
{
	return true;
}

struct cstest
{
	int hello(int val)
	{
		auto stacks = callstack();
		for (auto& str : stacks)
		{
			spdlog::debug(str);
		}
		return val;
	}
};

bool testCallstack()
{
	return [](int val)
		{
			cstest t;
			return t.hello(val);
		}(666) == 666;
}

bool testSonyflake()
{
	auto rawId = getMachineRawId();
	uint16_t machineId = 0;
	if (!rawId.empty())
	{
		auto hash = std::hash<std::string>{}(rawId);
		hash ^= hash >> 32;
		hash ^= hash >> 16;
		machineId = static_cast<uint16_t>(hash);
	}

	Sonyflake generator(machineId);
	spdlog::debug("Sonyflake initialized with Machine ID: {:#X}", machineId);
	std::array<uint64_t, 1000> outputs = { 0 };
	for (int i = 0; i < 1000; ++i)
	{
		outputs[i] = generator.nextId();
	}
	for (auto id : outputs)
	{
		spdlog::debug("Sonyflake generated: {:#X}", id);
	}
#if _DEBUG
	spdlog::debug("Sonyflake sleep count: {}", generator.getSleepCount());
	spdlog::debug("Sonyflake yield count: {}", generator.getYieldCount());
#endif
	return true;
}
