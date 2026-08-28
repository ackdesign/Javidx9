Networking Code

This version is incomplete! Its fine for experimenting, but it will consume whole processor cores, and it has a memory leak. These will be identified and resolved in Part#3 when we look at making it robust.

Parts 1&2 now enable TCP keepalive (15s idle / 5s probes) on every socket, and SimpleClient auto-reconnects instead of quitting when the tunnel drops. Use Reconnect() after a disconnect; asio contexts are restarted so the second connect actually works.

Idle NAT still needs an application ping - SimpleClient now sends ServerPing every 15 seconds.
