#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include <chrono>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "ws/network/ClientSocket.h"
#include "ws/network/NetDef.h"
#include "ws/network/ServerSocket.h"

using namespace ws::network;
using namespace std::chrono;

namespace
{

class EchoClient : public Client
{
public:
	std::vector<uint8_t> received;

	void onRecv() override
	{
		std::lock_guard<std::mutex> lock(readerMtx);
		const size_t n = readerBuffer.readAvailable();
		if (!n)
			return;
		const size_t offset = received.size();
		received.resize(offset + n);
		readerBuffer.readData(received.data() + offset, n);
		readerBuffer.cutHead(readerBuffer.readPosition());
		send(received.data() + offset, n);
	}
};

uint16_t pickFreePort()
{
	const Socket fd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (fd < 0)
		return 0;

	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(0);

	if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0)
	{
		::close(fd);
		return 0;
	}

	socklen_t len = sizeof(addr);
	if (::getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &len) != 0)
	{
		::close(fd);
		return 0;
	}

	const uint16_t port = ntohs(addr.sin_port);
	::close(fd);
	return port;
}

bool pumpUntil(const steady_clock::time_point& deadline,
	ServerSocket& server,
	ClientSocket& client,
	const std::function<bool()>& done)
{
	while (steady_clock::now() < deadline)
	{
		server.update();
		client.update();
		if (done())
			return true;
		std::this_thread::sleep_for(1ms);
	}
	return false;
}

std::vector<uint8_t> makePayload(size_t n, uint8_t seed = 0x5A)
{
	std::vector<uint8_t> out(n);
	for (size_t i = 0; i < n; ++i)
		out[i] = static_cast<uint8_t>(seed + static_cast<uint8_t>(i));
	return out;
}

} // namespace

TEST_CASE("socket loopback echo", "[net]")
{
	uint16_t port = 0;
	for (int attempt = 0; attempt < 8 && port == 0; ++attempt)
		port = pickFreePort();
	if (port == 0)
		SKIP("unable to reserve a free loopback port");

	EchoClient* echoRaw = nullptr;
	ServerSocket server;
	ServerConfig cfg;
	cfg.listenAddr = "127.0.0.1";
	cfg.listenPort = port;
	cfg.maxConnection = 8;
	cfg.createClient = [&echoRaw]() {
		auto client = std::make_shared<EchoClient>();
		echoRaw = client.get();
		return client;
	};

	if (!server.init(cfg) || !server.startListen())
		SKIP("bind/listen on 127.0.0.1 failed (permission or port race)");

	std::vector<uint8_t> gotFromServer;
	std::atomic<bool> connected{false};
	ClientSocket client;
	client.onConnected = [&]() { connected = true; };
	client.onReceived = [&](ByteArray& buf) {
		const size_t n = buf.readAvailable();
		const size_t offset = gotFromServer.size();
		gotFromServer.resize(offset + n);
		buf.readData(gotFromServer.data() + offset, n);
	};
	client.connect("127.0.0.1", port);

	const auto deadlineConnect = steady_clock::now() + 3s;
	const bool didConnect = pumpUntil(deadlineConnect, server, client, [&]() {
		return connected.load() && server.numOnlines() > 0 && echoRaw != nullptr;
	});
	if (!didConnect)
	{
		server.cleanup();
		client.close();
		FAIL("client did not connect to loopback server within timeout");
	}

	SECTION("small fixed payload")
	{
		const auto payload = makePayload(64);
		client.send(payload.data(), payload.size());

		const auto deadline = steady_clock::now() + 3s;
		const bool ok = pumpUntil(deadline, server, client, [&]() {
			return gotFromServer.size() >= payload.size();
		});
		REQUIRE(ok);
		REQUIRE(echoRaw->received.size() >= payload.size());
		REQUIRE(std::memcmp(echoRaw->received.data(), payload.data(), payload.size()) == 0);
		REQUIRE(std::memcmp(gotFromServer.data(), payload.data(), payload.size()) == 0);
	}

	SECTION("multi-update larger payload")
	{
		const auto payload = makePayload(16 * 1024, 0x11);
		client.send(payload.data(), payload.size());

		const auto deadline = steady_clock::now() + 5s;
		const bool ok = pumpUntil(deadline, server, client, [&]() {
			return gotFromServer.size() >= payload.size();
		});
		REQUIRE(ok);
		REQUIRE(echoRaw->received.size() >= payload.size());
		REQUIRE(std::memcmp(echoRaw->received.data(), payload.data(), payload.size()) == 0);
		REQUIRE(std::memcmp(gotFromServer.data(), payload.data(), payload.size()) == 0);
	}

	client.close();
	server.cleanup();
}
