// Catch2 入口由 Catch2::Catch2WithMain 提供。
// 本文件将既有 bool test*() 包装为 TEST_CASE，便于增量迁移（Step 1）。
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <spdlog/spdlog.h>
#if _WIN32
#include <Windows.h>
#endif

extern bool testSignal();
extern bool testEvent();
extern bool testByteArray();
extern bool testMath();
extern bool testTimeTool();
extern bool testAStar();
extern bool testEnum();
extern bool testTypeCheck();
extern bool testDatabase();
extern bool testString();
extern bool testRingBuffer();
extern bool testSonyflake();
#if defined(__linux__) || defined(__linux) || defined(linux) || defined(__gnu_linux__)
extern bool testPidfile();
#endif
extern bool testTimer();
extern bool testServerSocket();
extern bool testClientSocket();

namespace
{

bool envTruthy(const char* name)
{
	const char* v = std::getenv(name);
	return v && v[0] && !(v[0] == '0' && v[1] == '\0');
}

struct TestHarnessInit
{
	TestHarnessInit()
	{
#if _WIN32
		SetConsoleOutputCP(CP_UTF8);
#endif
		spdlog::set_level(spdlog::level::debug);
		spdlog::set_pattern("[%Y/%m/%d %H:%M:%S.%e] %^[%l] %v%$");
	}
};

const TestHarnessInit kTestHarnessInit;

} // namespace

TEST_CASE("legacy signal", "[core][legacy]")
{
	REQUIRE(testSignal());
}

TEST_CASE("legacy event", "[core][legacy]")
{
	REQUIRE(testEvent());
}

TEST_CASE("legacy bytearray", "[core][legacy]")
{
	REQUIRE(testByteArray());
}

TEST_CASE("legacy math", "[core][legacy]")
{
	REQUIRE(testMath());
}

TEST_CASE("legacy timetool", "[core][legacy]")
{
	REQUIRE(testTimeTool());
}

TEST_CASE("legacy string", "[core][legacy]")
{
	REQUIRE(testString());
}

TEST_CASE("legacy ringbuffer", "[core][legacy]")
{
	REQUIRE(testRingBuffer());
}

TEST_CASE("legacy enum", "[core][legacy]")
{
	REQUIRE(testEnum());
}

TEST_CASE("legacy typecheck", "[core][legacy]")
{
	REQUIRE(testTypeCheck());
}

TEST_CASE("legacy astar", "[core][legacy]")
{
	REQUIRE(testAStar());
}

TEST_CASE("legacy sonyflake", "[core][legacy]")
{
	REQUIRE(testSonyflake());
}

#if defined(__linux__) || defined(__linux) || defined(linux) || defined(__gnu_linux__)
TEST_CASE("legacy pidfile", "[core][legacy]")
{
	REQUIRE(testPidfile());
}
#endif

TEST_CASE("legacy server socket stub", "[net][legacy]")
{
	REQUIRE(testServerSocket());
}

TEST_CASE("legacy client socket stub", "[net][legacy]")
{
	REQUIRE(testClientSocket());
}

TEST_CASE("legacy timer", "[timer][legacy][slow]")
{
	if (!envTruthy("LIBWS_RUN_TIMER_TEST"))
		SKIP("set LIBWS_RUN_TIMER_TEST=1 to enable");
	REQUIRE(testTimer());
}

TEST_CASE("legacy database", "[db][legacy]")
{
	if (!envTruthy("LIBWS_RUN_DB_TEST"))
		SKIP("set LIBWS_RUN_DB_TEST=1 to enable (LIBWS_MYSQL_* for connection)");
	REQUIRE(testDatabase());
}
