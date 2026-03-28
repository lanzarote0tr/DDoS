import socket
import threading
import sys

# host = "172.16.3.132"
host = "172.16.4.222"
port = 13223

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
    sock.connect((host, port))
    print(f"[*] Connected to {host}:{port}")


    while True:
        try:
            for line in sys.stdin:
                sock.sendall(line.encode())
        except KeyboardInterrupt:
            print("\n[*] Closing client.")
        except BrokenPipeError:
            print("\n[*] Server closed connection.")
