#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"

# Build and start the backend and Ollama containers if necessary.
docker compose up -d --build

# Wait until the HTTP server is accepting requests.
python3 - <<'PYTHON'
import http.client
import os
import time
host = os.environ.get("TEST_HOST", "127.0.0.1")
port = int(os.environ.get("TEST_PORT", "8080"))
for _ in range(40):
    try:
        connection = http.client.HTTPConnection(host, port, timeout=2)
        connection.request("GET", "/api/health")
        response = connection.getresponse()
        response.read()
        connection.close()
        if response.status == 200:
            print("Server ready")
            break
    except (OSError, TimeoutError):
        pass
    time.sleep(1)
else:
    raise SystemExit(f"Server at http://{host}:{port} is not ready")
PYTHON

python3 -m unittest discover -s tests/integration -p 'test_*.py' -v
echo "All integration tests passed."
