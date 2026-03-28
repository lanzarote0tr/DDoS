import socket

def udp_server(host="127.0.0.1", port=8020):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((host, port))
    print(f"[UDP 서버 시작] {host}:{port} 에서 대기 중...")

    while True:
        data, addr = sock.recvfrom(1024)
        print(f"[수신] {addr} → {data.decode(errors='ignore')}")

if __name__ == "__main__":
    udp_server()