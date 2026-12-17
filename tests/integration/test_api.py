"""Інтеграційні тести HTTP API. Перед запуском запустити C++ сервер на 8080.
Запуск: python3 -m unittest discover -s tests -p 'test_api.py' -v
"""
import http.client
import json
import os
import unittest

HOST = os.getenv('THREADLINE_HOST', 'localhost')
PORT = int(os.getenv('THREADLINE_PORT', '8080'))


def call(method, path, data=None):
    connection = http.client.HTTPConnection(HOST, PORT, timeout=20)
    try:
        body = json.dumps(data) if data is not None else None
        headers = {'Content-Type': 'application/json'} if data is not None else {}
        connection.request(method, path, body, headers)
        response = connection.getresponse()
        return response.status, json.loads(response.read())
    finally:
        connection.close()


class TestHTTPAPI(unittest.TestCase):
    def test_health(self):
        status, data = call('GET', '/api/health')
        self.assertEqual(status, 200)
        self.assertEqual(data['status'], 'ok')
        self.assertIsInstance(data['ollama'], bool)

    def test_stats(self):
        status, data = call('GET', '/api/stats')
        self.assertEqual(status, 200)
        for field in ('documents', 'index_build_time_ms', 'threads_used'):
            self.assertIn(field, data)

    def test_empty_query(self):
        status, data = call('POST', '/api/search', {'query': '', 'mode': 'keyword'})
        self.assertEqual(status, 400)
        self.assertEqual(data['status'], 'error')

    def test_invalid_mode(self):
        status, data = call('POST', '/api/search', {'query': 'cat', 'mode': 'bad'})
        self.assertEqual(status, 400)
        self.assertEqual(data['status'], 'error')

    def test_invalid_json(self):
        connection = http.client.HTTPConnection(HOST, PORT, timeout=20)
        try:
            connection.request('POST', '/api/search', '{broken', {'Content-Type': 'application/json'})
            self.assertEqual(connection.getresponse().status, 400)
        finally:
            connection.close()

    def test_keyword_schema(self):
        status, data = call('POST', '/api/search', {'query': 'cat', 'mode': 'keyword'})
        # Якщо триває побудова, сервер може правильно повернути 503.
        if status == 503:
            self.skipTest('Index is being built')
        self.assertEqual(status, 200)
        self.assertIn('results', data)
        self.assertIsInstance(data['results'], list)
        self.assertIn('time_ms', data)
        for item in data['results']:
            self.assertIn('doc_id', item)
            self.assertIn('score', item)
            self.assertIn('snippet', item)


if __name__ == '__main__':
    unittest.main()
