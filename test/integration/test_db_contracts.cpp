#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "ws/database/Database.h"

using namespace ws::core;
using namespace ws::database;

namespace
{

bool envTruthy(const char* name)
{
	const char* v = std::getenv(name);
	return v && v[0] && !(v[0] == '0' && v[1] == '\0');
}

const char* envOr(const char* name, const char* fallback)
{
	const char* v = std::getenv(name);
	return (v && v[0]) ? v : fallback;
}

MySQLConfig makeConfig()
{
	MySQLConfig cfg;
	cfg.host = envOr("LIBWS_MYSQL_HOST", "127.0.0.1");
	cfg.port = static_cast<uint16_t>(std::atoi(envOr("LIBWS_MYSQL_PORT", "3306")));
	cfg.user = envOr("LIBWS_MYSQL_USER", "root");
	cfg.password = envOr("LIBWS_MYSQL_PASSWORD", "");
	cfg.database = envOr("LIBWS_MYSQL_DATABASE", "testdb");
#if defined(__linux__) || defined(__APPLE__)
	cfg.unixSock = envOr("LIBWS_MYSQL_SOCKET", "");
#endif
	return cfg;
}

std::string loadFixture(const char* filename)
{
	const std::vector<std::string> candidates = {
#ifdef LIBWS_TEST_FIXTURES_DIR
		std::string(LIBWS_TEST_FIXTURES_DIR) + "/" + filename,
#endif
		std::string("fixtures/") + filename,
		std::string("../test/fixtures/") + filename,
		std::string("../../test/fixtures/") + filename,
	};
	for (const auto& path : candidates)
	{
		std::ifstream in(path);
		if (!in)
			continue;
		std::ostringstream ss;
		ss << in.rdbuf();
		return ss.str();
	}
	return {};
}

bool runSqlScript(Database& db, const std::string& script)
{
	std::string stmt;
	for (size_t i = 0; i < script.size(); ++i)
	{
		const char c = script[i];
		if (c == ';')
		{
			// trim
			size_t b = 0;
			while (b < stmt.size() && (stmt[b] == ' ' || stmt[b] == '\n' || stmt[b] == '\r' || stmt[b] == '\t'))
				++b;
			size_t e = stmt.size();
			while (e > b && (stmt[e - 1] == ' ' || stmt[e - 1] == '\n' || stmt[e - 1] == '\r' || stmt[e - 1] == '\t'))
				--e;
			if (e > b)
			{
				if (!db.query(stmt.substr(b, e - b)))
					return false;
			}
			stmt.clear();
			continue;
		}
		stmt.push_back(c);
	}
	return true;
}

Database* connectOrSkip()
{
	if (!envTruthy("LIBWS_RUN_DB_TEST"))
		SKIP("set LIBWS_RUN_DB_TEST=1 (and LIBWS_MYSQL_*) to enable");

	static Database db;
	static bool ready = false;
	static bool failed = false;
	if (failed)
		SKIP("MySQL unavailable");
	if (!ready)
	{
		db.setDBConfig(makeConfig());
		if (!db.logon())
		{
			failed = true;
			SKIP("MySQL connect failed");
		}
		const auto schema = loadFixture("schema_contracts.sql");
		if (schema.empty())
		{
			failed = true;
			SKIP("missing test/fixtures/schema_contracts.sql");
		}
		if (!runSqlScript(db, schema))
		{
			failed = true;
			SKIP("failed to apply schema_contracts.sql");
		}
		ready = true;
	}
	return &db;
}

} // namespace

TEST_CASE("db prepare once execute twice", "[db]")
{
	Database* db = connectOrSkip();

	auto* insertStmt = db->prepare("INSERT INTO libws_contract_item(id, name) VALUES(?, ?) "
		"ON DUPLICATE KEY UPDATE name=VALUES(name)");
	REQUIRE(insertStmt != nullptr);
	{
		const uint32_t id1 = 1;
		const std::string name1 = "alpha";
		*insertStmt << id1 << name1;
		REQUIRE(insertStmt->execute());
	}
	{
		auto* again = db->prepare("INSERT INTO libws_contract_item(id, name) VALUES(?, ?) "
			"ON DUPLICATE KEY UPDATE name=VALUES(name)");
		REQUIRE(again == insertStmt);
		const uint32_t id2 = 2;
		const std::string name2 = "beta";
		*again << id2 << name2;
		REQUIRE(again->execute());
	}

	auto* selectStmt = db->prepare("SELECT id, name FROM libws_contract_item WHERE id=?");
	REQUIRE(selectStmt != nullptr);

	uint32_t id = 0;
	std::string name;

	{
		const uint32_t want = 1;
		*selectStmt << want;
		REQUIRE(selectStmt->execute());
		REQUIRE(selectStmt->nextRow());
		*selectStmt >> id >> name;
		REQUIRE(id == 1);
		REQUIRE(name == "alpha");
	}

	// 复用缓存语句再执行一次（H2：execute/clear 须 free_result）
	{
		auto* cached = db->prepare("SELECT id, name FROM libws_contract_item WHERE id=?");
		REQUIRE(cached == selectStmt);
		const uint32_t want = 2;
		*cached << want;
		REQUIRE(cached->execute());
		REQUIRE(cached->nextRow());
		id = 0;
		name.clear();
		*cached >> id >> name;
		REQUIRE(id == 2);
		REQUIRE(name == "beta");
	}
}

TEST_CASE("db getBlob uses actual length", "[db]")
{
	Database* db = connectOrSkip();

	const std::vector<uint8_t> payload = {0x01, 0x02, 0x03, 0xDE, 0xAD, 0x00, 0xBE, 0xEF};

	auto* upsert = db->prepare("INSERT INTO libws_contract_blob(id, payload) VALUES(?, ?) "
		"ON DUPLICATE KEY UPDATE payload=VALUES(payload)");
	REQUIRE(upsert != nullptr);
	{
		const uint32_t id = 7;
		ByteArray blobBytes(payload.size());
		blobBytes.writeData(payload.data(), payload.size());
		*upsert << id << blobBytes;
		REQUIRE(upsert->execute());
	}

	SECTION("Recordset::getBlob")
	{
		REQUIRE(db->query("SELECT payload FROM libws_contract_blob WHERE id=7"));
		auto record = db->getLastRecord();
		REQUIRE(record);
		REQUIRE(record->nextRow());
		unsigned long datasize = 0;
		void* data = record->getBlob(datasize);
		REQUIRE(datasize == payload.size());
		REQUIRE(data != nullptr);
		REQUIRE(std::memcmp(data, payload.data(), payload.size()) == 0);
		free(data);
	}

	SECTION("DBStatement::getBlob")
	{
		auto* stmt = db->prepare("SELECT payload FROM libws_contract_blob WHERE id=?");
		REQUIRE(stmt != nullptr);
		const uint32_t id = 7;
		*stmt << id;
		REQUIRE(stmt->execute());
		REQUIRE(stmt->nextRow());
		size_t datasize = 0;
		void* data = stmt->getBlob(datasize);
		REQUIRE(datasize == payload.size());
		REQUIRE(data != nullptr);
		REQUIRE(std::memcmp(data, payload.data(), payload.size()) == 0);
		free(data);
	}
}
