/*
	MMO Client/Server Framework using ASIO
	"Happy Birthday Mrs Javidx9!" - javidx9

	Videos:
	Part #1: https://youtu.be/2hNdkYInj4g
	Part #2: https://youtu.be/UbjxGvrDrbw

	License (OLC-3)
	~~~~~~~~~~~~~~~

	Copyright 2018 - 2020 OneLoneCoder.com

	Redistribution and use in source and binary forms, with or without
	modification, are permitted provided that the following conditions
	are met:

	1. Redistributions or derivations of source code must retain the above
	copyright notice, this list of conditions and the following disclaimer.

	2. Redistributions or derivative works in binary form must reproduce
	the above copyright notice. This list of conditions and the following
	disclaimer must be reproduced in the documentation and/or other
	materials provided with the distribution.

	3. Neither the name of the copyright holder nor the names of its
	contributors may be used to endorse or promote products derived
	from this software without specific prior written permission.

	THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
	"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
	LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
	A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
	HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
	SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
	LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
	DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
	THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
	(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
	OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

	Links
	~~~~~
	YouTube:	https://www.youtube.com/javidx9
	Discord:	https://discord.gg/WhwHUMV
	Twitter:	https://www.twitter.com/javidx9
	Twitch:		https://www.twitch.tv/javidx9
	GitHub:		https://www.github.com/onelonecoder
	Homepage:	https://www.onelonecoder.com

	Author
	~~~~~~
	David Barr, aka javidx9, ©OneLoneCoder 2019, 2020

*/

#pragma once

#include <memory>
#include <thread>
#include <mutex>
#include <deque>
#include <optional>
#include <vector>
#include <iostream>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <type_traits>

#ifdef _WIN32
#define _WIN32_WINNT 0x0A00
#endif

#define ASIO_STANDALONE
#include <asio.hpp>
#include <asio/ts/buffer.hpp>
#include <asio/ts/internet.hpp>

#ifdef _WIN32
#include <mstcpip.h>
#else
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#endif

namespace olc
{
	namespace net
	{
		// Keep idle TCP sessions alive so NAT/firewalls do not silently drop them.
		// Probes start after 15s of silence, then every 5s, and give up after 4 misses.
		inline void EnableTcpKeepAlive(asio::ip::tcp::socket& socket)
		{
			if (!socket.is_open())
				return;

			asio::error_code ec;
			socket.set_option(asio::socket_base::keep_alive(true), ec);
			socket.set_option(asio::ip::tcp::no_delay(true), ec);

			constexpr int nIdleSec = 15;
			constexpr int nIntervalSec = 5;
			constexpr int nProbeCount = 4;

#if defined(_WIN32)
			tcp_keepalive ka{};
			ka.onoff = 1;
			ka.keepalivetime = nIdleSec * 1000;
			ka.keepaliveinterval = nIntervalSec * 1000;
			DWORD bytesReturned = 0;
			WSAIoctl(socket.native_handle(), SIO_KEEPALIVE_VALS, &ka, sizeof(ka),
				nullptr, 0, &bytesReturned, nullptr, nullptr);
#elif defined(__APPLE__)
			const int fd = socket.native_handle();
			setsockopt(fd, IPPROTO_TCP, TCP_KEEPALIVE, &nIdleSec, sizeof(nIdleSec));
			setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &nIntervalSec, sizeof(nIntervalSec));
			setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &nProbeCount, sizeof(nProbeCount));
#else
			const int fd = socket.native_handle();
			setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &nIdleSec, sizeof(nIdleSec));
			setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &nIntervalSec, sizeof(nIntervalSec));
			setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &nProbeCount, sizeof(nProbeCount));
#endif
		}
	}
}

