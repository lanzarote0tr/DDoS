import socket
import threading

print_lock = threading.Lock()

def handle_client(conn, addr):
    with conn:
        with print_lock:
            print(f"[*] Connected: {addr[0]}:{addr[1]}")
        try:
            while True:
                data = conn.recv(4096)
                if not data:
                    break
                with print_lock:
                    print(f"[{addr[0]}:{addr[1]}] {data.decode('utf-8', 'replace')}", end="")
        finally:
            with print_lock:
                print(f"[*] Disconnected: {addr[0]}:{addr[1]}")

def main(host="0.0.0.0", port=13223):
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((host, port))
        server.listen()
        print(f"[*] Listening on {host}:{port}")
        try:
            while True:
                conn, addr = server.accept()
                threading.Thread(target=handle_client, args=(conn, addr), daemon=True).start()
        except KeyboardInterrupt:
            print("\n[*] Shutting down.")

if __name__ == "__main__":
    main()
