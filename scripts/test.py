#!/bin/python3

# Usage: ./test.py we4rewrewrw

import socket
import sys

message = sys.argv[1]
message_encode = message.encode("utf-8") + b"\r\n"

with socket.create_connection(("127.0.0.1", 18000)) as s:
    s.sendall(message_encode)
    data = s.recv(1024)
    data_str = data.decode("utf-8", errors="replace")
    print("received: ", data_str)
    