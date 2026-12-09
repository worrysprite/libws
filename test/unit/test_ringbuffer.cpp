#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include "ws/core/RingBuffer.h"

using namespace ws::core;

TEST_CASE("RingBuffer copy assign preserves payload", "[core][ringbuffer]")
{
	RingBuffer a;
	a << (uint32_t)42 << std::string("xyz");
	RingBuffer b = a;
	REQUIRE(b.readUInt32() == 42);
	std::string s;
	b >> s;
	REQUIRE(s == "xyz");

	SECTION("self-assign is safe")
	{
		a = a;
		REQUIRE(a.used() == sizeof(uint32_t) + sizeof(uint16_t) + 3);
	}
}

TEST_CASE("RingBuffer short reads do not consume", "[core][ringbuffer]")
{
	SECTION("uint32 short read")
	{
		RingBuffer shortBuf;
		uint8_t one = 1;
		shortBuf.writeData(&one, 1);
		size_t usedBefore = shortBuf.used();
		REQUIRE(shortBuf.readUInt32() == 0);
		REQUIRE(shortBuf.used() == usedBefore);
	}

	SECTION("length-prefixed string with incomplete body")
	{
		RingBuffer partial;
		uint16_t len = 5;
		partial.writeData(&len, sizeof(len));
		partial.writeData("ab", 2);
		size_t usedBefore = partial.used();
		std::string s = "keep";
		partial >> s;
		REQUIRE(partial.used() == usedBefore);
		REQUIRE(s == "keep");
	}
}

TEST_CASE("RingBuffer empty string prefix does not swallow following field", "[core][ringbuffer]")
{
	RingBuffer emptyStr;
	emptyStr << std::string() << (uint32_t)0xAABBCCDD;
	std::string s = "x";
	emptyStr >> s;
	REQUIRE(s.empty());
	REQUIRE(emptyStr.readUInt32() == 0xAABBCCDD);
}

TEST_CASE("RingBuffer wrap-around used/available stay consistent", "[core][ringbuffer]")
{
	RingBuffer ring;
	const size_t budget = ring.used() + ring.available(); // == capacity - 1

	std::vector<uint32_t> written;
	uint32_t seq = 1;
	while (ring.available() >= sizeof(uint32_t))
	{
		ring << seq;
		written.push_back(seq);
		++seq;
	}
	REQUIRE(ring.used() + ring.available() == budget);
	REQUIRE_FALSE(written.empty());

	size_t readCount = 0;
	const size_t half = written.size() / 2;
	while (readCount < half)
	{
		REQUIRE(ring.readUInt32() == written[readCount]);
		++readCount;
	}
	REQUIRE(ring.used() + ring.available() == budget);
	REQUIRE(ring.available() >= sizeof(uint32_t));

	std::vector<uint32_t> more;
	while (ring.available() >= sizeof(uint32_t))
	{
		ring << seq;
		more.push_back(seq);
		++seq;
	}
	REQUIRE(ring.used() + ring.available() == budget);

	size_t expectedRemaining = written.size() - readCount;
	for (size_t i = 0; i < expectedRemaining; ++i)
		REQUIRE(ring.readUInt32() == written[readCount + i]);
	for (uint32_t v : more)
		REQUIRE(ring.readUInt32() == v);
	REQUIRE(ring.used() == 0);
	REQUIRE(ring.available() == budget);
}

TEST_CASE("RingBuffer expand on fill then drain", "[core][ringbuffer]")
{
	RingBuffer ring;
	const size_t startAvail = ring.available();
	size_t n = 0;
	while (ring.used() <= startAvail)
	{
		ring << std::string(64, 'x');
		++n;
	}
	REQUIRE(n > 0);
	REQUIRE(ring.used() + ring.available() > startAvail);

	size_t drained = 0;
	while (ring.used() > 0)
	{
		std::string s;
		ring >> s;
		REQUIRE(s.size() == 64);
		++drained;
	}
	REQUIRE(drained == n);
	REQUIRE(ring.used() == 0);
}
