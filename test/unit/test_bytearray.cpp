#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include "ws/core/ByteArray.h"
#include "ws/core/Utils.h"

using namespace ws::core;

#pragma pack(push, 1)
struct ByteArrayPackSample
{
	ByteArrayPackSample() { ZERO_INIT(i8, u64); }

	int8_t		i8;
	uint8_t		u8;
	int16_t		i16;
	uint16_t	u16;
	int32_t		i32;
	uint32_t	u32;
	int64_t		i64;
	uint64_t	u64;
};
#pragma pack(pop)

TEST_CASE("ByteArray pack/unpack and swap", "[core][bytearray]")
{
	ByteArrayPackSample ts1, ts2;
	ts1.i8 = -110;
	ts1.u8 = 155;
	ts1.i16 = -31234;
	ts1.u16 = 41234;
	ts1.i32 = -2123456789;
	ts1.u32 = 3123456789u;
	ts1.i64 = -0x7ffffffffffffff0ll;
	ts1.u64 = 0xfffffffffffffff0ull;

	ByteArray bytes;
	bytes << ts1.i8 << ts1.u8 << ts1.i16 << ts1.u16 << ts1.i32 << ts1.u32 << ts1.i64 << ts1.u64;
	REQUIRE(bytes.size() == sizeof(ByteArrayPackSample));

	bytes >> ts2;
	REQUIRE(ts2.i8 == ts1.i8);
	REQUIRE(ts2.u8 == ts1.u8);
	REQUIRE(ts2.i16 == ts1.i16);
	REQUIRE(ts2.u16 == ts1.u16);
	REQUIRE(ts2.i32 == ts1.i32);
	REQUIRE(ts2.u32 == ts1.u32);
	REQUIRE(ts2.i64 == ts1.i64);
	REQUIRE(ts2.u64 == ts1.u64);

	SECTION("swap moves content")
	{
		ByteArray empty;
		empty.swap(bytes);
		REQUIRE(bytes.size() == 0);
		REQUIRE(empty.size() == sizeof(ByteArrayPackSample));
		empty.readPosition(0);
		empty >> ts2;
		REQUIRE(ts2.u64 == ts1.u64);
		empty.seek(-8);
		REQUIRE(empty.readUInt64() == ts1.u64);
	}
}

TEST_CASE("ByteArray move and copy assignment", "[core][bytearray]")
{
	SECTION("move assign clears source")
	{
		ByteArray src;
		src << (uint32_t)0xdeadbeef;
		ByteArray dst = std::move(src);
		REQUIRE(src.data() == nullptr);
		REQUIRE(dst.size() == sizeof(uint32_t));
		REQUIRE(dst.readUInt32() == 0xdeadbeef);
	}

	SECTION("copy assign releases old buffer and is self-assign safe")
	{
		ByteArray a;
		a << (uint32_t)0x11223344;
		ByteArray b;
		b << (uint32_t)0x55667788;
		b = a;
		REQUIRE(b.size() == a.size());
		REQUIRE(b.readUInt32() == 0x11223344);
		b = b;
		b.readPosition(0);
		REQUIRE(b.readUInt32() == 0x11223344);
	}
}

TEST_CASE("ByteArray attach forbids expand", "[core][bytearray]")
{
	char raw[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
	ByteArray view;
	view.attach(raw, sizeof(raw));
	REQUIRE_THROWS_AS(view.expand(sizeof(raw) + 1), std::runtime_error);
}

TEST_CASE("ByteArray length-prefixed string short read", "[core][bytearray]")
{
	ByteArray packet;
	packet << std::string("hello");

	SECTION("partial prefix does not advance cursor or mutate out")
	{
		ByteArray partial(packet.data(), 3, true);
		std::string out = "keep";
		size_t posBefore = partial.readPosition();
		partial >> out;
		REQUIRE(partial.readPosition() == posBefore);
		REQUIRE(out == "keep");
	}

	SECTION("full packet decodes")
	{
		std::string out;
		packet.readPosition(0);
		packet >> out;
		REQUIRE(out == "hello");
	}
}

TEST_CASE("ByteArray truncate and seek bounds", "[core][bytearray]")
{
	SECTION("truncate(0) clears content but keeps capacity")
	{
		ByteArray bytes;
		bytes << (uint32_t)1;
		const size_t cap = bytes.capacity();
		bytes.truncate(0);
		REQUIRE(bytes.size() == 0);
		REQUIRE(bytes.capacity() == cap);
		REQUIRE(bytes.readAvailable() == 0);
		REQUIRE(bytes.readUInt32() == 0);
	}

	SECTION("truncate(resetSize) resizes capacity")
	{
		ByteArray bytes;
		bytes << (uint32_t)1 << (uint32_t)2;
		bytes.truncate(8);
		REQUIRE(bytes.size() == 0);
		REQUIRE(bytes.capacity() == 8);
		REQUIRE(bytes.readAvailable() == 0);
	}

	SECTION("seek forward clamps to write position; relative seek within range")
	{
		ByteArray bytes;
		bytes << (uint32_t)0x01020304;
		bytes.readPosition(0);
		bytes.seek(100);
		REQUIRE(bytes.readPosition() == bytes.size());
		bytes.readPosition(bytes.size());
		bytes.seek(-2);
		REQUIRE(bytes.readPosition() == 2);
		bytes.seek(-2);
		REQUIRE(bytes.readPosition() == 0);
	}
}

TEST_CASE("ByteArray fromHexString round-trip sample", "[core][bytearray]")
{
	ByteArray bytes;
	REQUIRE(bytes.fromHexString("86bd5c3f"));
	REQUIRE(bytes.size() == 4);
	REQUIRE(bytes.readUInt8() == 0x86);
	REQUIRE(bytes.readUInt8() == 0xbd);
	REQUIRE(bytes.readUInt8() == 0x5c);
	REQUIRE(bytes.readUInt8() == 0x3f);
}
