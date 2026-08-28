# javidx9 networking tutorial — Parts 1 & 2
# Same protocol as the video/book client: keys 1=ping, 2=message-all, 3=quit
# Default endpoint 127.0.0.1:60000

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pthread
INCLUDES  = -I.

.PHONY: all clean

all: SimpleServer SimpleClient

SimpleServer: SimpleServer.cpp olc_net.h net_common.h net_tsqueue.h net_message.h net_client.h net_server.h net_connection.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ SimpleServer.cpp

SimpleClient: SimpleClient.cpp olc_net.h net_common.h net_tsqueue.h net_message.h net_client.h net_server.h net_connection.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ SimpleClient.cpp

clean:
	rm -f SimpleServer SimpleClient
