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

#include <iostream>
#include <thread>
#include <chrono>
#include <cstring>
#include <string>
#include <olc_net.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#endif

enum class CustomMsgTypes : uint32_t
{
	ServerAccept,
	ServerDeny,
	ServerPing,
	MessageAll,
	ServerMessage,
};



class CustomClient : public olc::net::client_interface<CustomMsgTypes>
{
public:
	void PingServer()	
	{
		olc::net::message<CustomMsgTypes> msg;
		msg.header.id = CustomMsgTypes::ServerPing;

		// Caution with this...
		std::chrono::system_clock::time_point timeNow = std::chrono::system_clock::now();		

		msg << timeNow;
		Send(msg);
	}

	void MessageAll()
	{
		olc::net::message<CustomMsgTypes> msg;
		msg.header.id = CustomMsgTypes::MessageAll;		
		Send(msg);
	}
};

#ifndef _WIN32
class RawStdin
{
public:
	RawStdin()
	{
		m_nFlags = fcntl(STDIN_FILENO, F_GETFL, 0);
		if (m_nFlags >= 0)
		{
			fcntl(STDIN_FILENO, F_SETFL, m_nFlags | O_NONBLOCK);
			m_bFlagsArmed = true;
		}

		if (tcgetattr(STDIN_FILENO, &m_restore) == 0)
		{
			termios raw = m_restore;
			raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
			tcsetattr(STDIN_FILENO, TCSANOW, &raw);
			m_bTermiosArmed = true;
		}
	}

	~RawStdin()
	{
		if (m_bTermiosArmed)
			tcsetattr(STDIN_FILENO, TCSANOW, &m_restore);
		if (m_bFlagsArmed)
			fcntl(STDIN_FILENO, F_SETFL, m_nFlags);
	}

private:
	termios m_restore{};
	int m_nFlags = 0;
	bool m_bFlagsArmed = false;
	bool m_bTermiosArmed = false;
};

static void PollBookKeys(bool key[3])
{
	char ch = 0;
	while (read(STDIN_FILENO, &ch, 1) == 1)
	{
		if (ch == '1') key[0] = true;
		if (ch == '2') key[1] = true;
		if (ch == '3') key[2] = true;
	}
}
#endif

int main(int argc, char* argv[])
{
	const char* sHost = argc > 1 ? argv[1] : "127.0.0.1";
	const uint16_t nPort = argc > 2 ? static_cast<uint16_t>(std::stoi(argv[2])) : 60000;

	CustomClient c;
	c.Connect(sHost, nPort);

	bool key[3] = { false, false, false };
	bool old_key[3] = { false, false, false };

	auto tpLastPing = std::chrono::steady_clock::now();
	auto tpConnectAttempt = tpLastPing;

#ifndef _WIN32
	RawStdin stdinGuard;
	std::cout << "Keys: 1 = ping, 2 = message all, 3 = quit\n";
#endif

	bool bQuit = false;
	while (!bQuit)
	{
#ifdef _WIN32
		if (GetForegroundWindow() == GetConsoleWindow())
		{
			key[0] = GetAsyncKeyState('1') & 0x8000;
			key[1] = GetAsyncKeyState('2') & 0x8000;
			key[2] = GetAsyncKeyState('3') & 0x8000;
		}
#else
		key[0] = key[1] = key[2] = false;
		PollBookKeys(key);
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
#endif

		if (key[0] && !old_key[0]) c.PingServer();
		if (key[1] && !old_key[1]) c.MessageAll();
		if (key[2] && !old_key[2]) bQuit = true;

		for (int i = 0; i < 3; i++) old_key[i] = key[i];

		if (c.IsConnected())
		{
			// Application-level heartbeat: NAT boxes often ignore TCP keepalive.
			auto tpNow = std::chrono::steady_clock::now();
			if (tpNow - tpLastPing > std::chrono::seconds(15))
			{
				c.PingServer();
				tpLastPing = tpNow;
			}

			if (!c.Incoming().empty())
			{


				auto msg = c.Incoming().pop_front().msg;

				switch (msg.header.id)
				{
				case CustomMsgTypes::ServerAccept:
				{
					// Server has responded to a ping request				
					std::cout << "Server Accepted Connection\n";
				}
				break;


				case CustomMsgTypes::ServerPing:
				{
					// Server has responded to a ping request
					std::chrono::system_clock::time_point timeNow = std::chrono::system_clock::now();
					std::chrono::system_clock::time_point timeThen;
					msg >> timeThen;
					std::cout << "Ping: " << std::chrono::duration<double>(timeNow - timeThen).count() << "\n";
				}
				break;

				case CustomMsgTypes::ServerMessage:
				{
					// Server has responded to a ping request	
					uint32_t clientID;
					msg >> clientID;
					std::cout << "Hello from [" << clientID << "]\n";
				}
				break;
				}
			}
		}
		else
		{
			// Give async_connect a moment before treating the socket as dead
			if (std::chrono::steady_clock::now() - tpConnectAttempt < std::chrono::seconds(1))
				continue;

			std::cout << "Server Down - reconnecting...\n";
			std::this_thread::sleep_for(std::chrono::seconds(2));
			if (c.Reconnect())
			{
				tpLastPing = std::chrono::steady_clock::now();
				tpConnectAttempt = tpLastPing;
				std::cout << "Reconnect issued\n";
			}
		}

	}

	return 0;
}