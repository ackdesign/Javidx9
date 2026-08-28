Networking Code

This version is incomplete! Its fine for experimenting, but it will consume whole processor cores, and it has a memory leak. These will be identified and resolved in Part#3 when we look at making it robust.

Parts 1&2 now enable TCP keepalive (15s idle / 5s probes) on every socket, and SimpleClient auto-reconnects instead of quitting when the tunnel drops. Use Reconnect() after a disconnect; asio contexts are restarted so the second connect actually works.

Idle NAT still needs an application ping - SimpleClient now sends ServerPing every 15 seconds.

Build the video/book client and server (needs libasio-dev or standalone ASIO on the include path):

    make
    ./SimpleServer
    ./SimpleClient 127.0.0.1 60000

Keys match the tutorial: 1 = ping, 2 = message all, 3 = quit.
