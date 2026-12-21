"""Relay complete Uno frames to local clients. One owner of the COM port."""
import argparse
import socket
import time
from serial import Serial, SerialException
from serial.tools.list_ports import comports


def find_port():
    ports = [p.device for p in comports() if (p.vid, p.pid) == (0x1a86, 0x7523)]
    if len(ports) != 1:
        raise SerialException("Connect one CH340 board or specify --port")
    return ports[0]


def run(args):
    with socket.create_server((args.bind, 18735)) as server:
        server.setblocking(False)
        clients = []
        print("DS18B20 TCP", server.getsockname(), flush=True)
        while True:
            try:
                with Serial(args.port or find_port(), 9600, timeout=4) as usb:
                    print("USB", usb.port, flush=True)
                    while True:
                        frame = usb.read_until(size=96)
                        if not frame:
                            raise SerialException("No frames")
                        if not frame.startswith(b"T1,DS18B20,") or not frame.endswith(b"\n"):
                            continue
                        try:
                            client, _ = server.accept()
                            client.settimeout(0.2)
                            clients.append(client)
                        except BlockingIOError:
                            pass
                        for client in clients.copy():
                            try:
                                client.sendall(frame)
                            except OSError:
                                clients.remove(client)
                                client.close()
                        print(time.strftime("%H:%M:%S"), frame.decode("ascii","replace").strip(), flush=True)
            except (SerialException, OSError) as exc:
                print(exc, flush=True)
                for client in clients:
                    client.close()
                clients.clear()
                time.sleep(2)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--port")
    parser.add_argument("--bind", default="127.0.0.1")
    run(parser.parse_args())
