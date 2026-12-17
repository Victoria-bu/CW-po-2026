"""Інтеграційні тести WebSocket без зовнішніх Python-бібліотек.
Запускати лише з увімкненим сервером Threadline:
python3 -m unittest discover -s tests -p 'test_websocket.py' -v
"""
import base64
import json
import os
import socket
import struct
import unittest

HOST = os.getenv('THREADLINE_HOST', '127.0.0.1')
PORT = int(os.getenv('THREADLINE_PORT', '8080'))


def receive_exact(sock, count):
    result = b''
    while len(result) < count:
        chunk = sock.recv(count - len(result))
        if not chunk:
            raise EOFError('WebSocket connection closed')
        result += chunk
    return result


def open_ws():
    sock = socket.create_connection((HOST, PORT), timeout=10)
    sock.settimeout(10)
    key = base64.b64encode(os.urandom(16)).decode('ascii')
    request = (
        'GET /ws/search HTTP/1.1\r\n'
        f'Host: {HOST}:{PORT}\r\n'
        'Upgrade: websocket\r\n'
        'Connection: Upgrade\r\n'
        f'Sec-WebSocket-Key: {key}\r\n'
        'Sec-WebSocket-Version: 13\r\n'
        '\r\n'
    )
    sock.sendall(request.encode('ascii'))
    header = b''
    while b'\r\n\r\n' not in header:
        header += sock.recv(4096)
    status = header.split(b'\r\n', 1)[0]
    if b' 101 ' not in status:
        sock.close()
        raise AssertionError(f'Expected WebSocket handshake 101, received {status!r}')
    # Зазвичай handshake не містить залишкових байтів кадрів.
    return sock


def send_json(sock, value):
    payload = json.dumps(value).encode('utf-8')
    mask = os.urandom(4)
    length = len(payload)
    if length < 126:
        header = bytes([0x81, 0x80 | length])
    elif length < 65536:
        header = bytes([0x81, 0x80 | 126]) + struct.pack('!H', length)
    else:
        header = bytes([0x81, 0x80 | 127]) + struct.pack('!Q', length)
    masked = bytes(value ^ mask[i % 4] for i, value in enumerate(payload))
    sock.sendall(header + mask + masked)


def read_json(sock):
    first, second = receive_exact(sock, 2)
    opcode = first & 0x0f
    if opcode != 1:
        raise AssertionError(f'Expected WebSocket text frame, opcode={opcode}')
    length = second & 0x7f
    if length == 126:
        length = struct.unpack('!H', receive_exact(sock, 2))[0]
    elif length == 127:
        length = struct.unpack('!Q', receive_exact(sock, 8))[0]
    mask = receive_exact(sock, 4) if second & 0x80 else None
    payload = receive_exact(sock, length)
    if mask:
        payload = bytes(b ^ mask[i % 4] for i, b in enumerate(payload))
    return json.loads(payload)


class TestWebSocket(unittest.TestCase):
    def test_empty_query_error(self):
        with open_ws() as sock:
            send_json(sock, {'query': '', 'mode': 'keyword'})
            result = read_json(sock)
            self.assertEqual(result['stage'], 'error')
            self.assertIn('message', result['data'])

    def test_keyword_response(self):
        with open_ws() as sock:
            send_json(sock, {'query': 'cat', 'mode': 'keyword'})
            first = read_json(sock)
            if first['stage'] == 'error' and 'being built' in first.get('data', {}).get('message', ''):
                self.skipTest('Index is being built')
            self.assertEqual(first['stage'], 'keyword_search')
            self.assertIn('results', first['data'])
            self.assertEqual(read_json(sock)['stage'], 'done')


if __name__ == '__main__':
    unittest.main()
