#include <catch2/catch_test_macros.hpp>
#include <ctime>
#include <list>
#include <string>
#include <vector>
#include "ws/core/String.h"

using namespace ws::core;

TEST_CASE("String::URLDecode truncated and invalid percent sequences", "[core][string]")
{
	SECTION("truncated % is kept literally")
	{
		const char truncated[] = "a%";
		REQUIRE(String::URLDecode(truncated, sizeof(truncated) - 1) == "a%");
	}

	SECTION("illegal hex is kept literally")
	{
		const char bad[] = "a%GGx";
		REQUIRE(String::URLDecode(bad, sizeof(bad) - 1) == "a%GGx");
	}

	SECTION("valid %41%42 decodes to AB")
	{
		const char ok[] = "%41%42";
		REQUIRE(String::URLDecode(ok, sizeof(ok) - 1) == "AB");
	}

	SECTION("mixed content")
	{
		const char mixed[] = "x%41y%";
		REQUIRE(String::URLDecode(mixed, sizeof(mixed) - 1) == "xAy%");
	}
}

TEST_CASE("String split and join", "[core][string]")
{
	std::string teststr("The quick brown fox jump sover the lazy dog.");
	char input[1024] = { 0 };
	teststr.copy(input, teststr.size());

	SECTION("split to std::string vector")
	{
		std::vector<std::string> result;
		String::split(input, " ", result);
		REQUIRE(result.size() == 9);
		REQUIRE(String::join(result, " ") == teststr);
	}

	SECTION("split to char* vector")
	{
		char buf[1024] = { 0 };
		teststr.copy(buf, teststr.size());
		std::vector<char*> result;
		String::split(buf, " ", result);
		REQUIRE(result.size() == 9);
	}

	SECTION("join list and numeric vector")
	{
		std::list<std::string> strlist{ "5", "4", "3", "2", "1" };
		REQUIRE(String::join(strlist, ",") == "5,4,3,2,1");
		std::vector<int> nums = { 1, 2, 3, 4, 5, 6 };
		REQUIRE(String::join(nums, ",") == "1,2,3,4,5,6");
	}
}

TEST_CASE("String formatTime round-trip", "[core][string]")
{
	auto now = time(nullptr);
	auto timeStr = String::formatTime(now, "%F %T");
	REQUIRE(now == String::formatTime(timeStr));
	REQUIRE(1546444800 == String::formatTime(String::formatTime(1546444800, "%Y-%m-%d %T")));
	REQUIRE(12005313033 == String::formatTime(String::formatTime(12005313033, "%Y/%m/%d %T")));
}

TEST_CASE("String md5 produces hex digest", "[core][string]")
{
	std::string digest = String::md5("123456", 6);
	REQUIRE(digest.size() == 32);
	// bin2Hex 使用大写十六进制
	REQUIRE(digest.find_first_not_of("0123456789ABCDEF") == std::string::npos);
	REQUIRE(digest == "E10ADC3949BA59ABBE56E057F20F883E");
}
