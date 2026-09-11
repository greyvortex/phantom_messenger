# Phantom Messenger

A small terminal chat application with a FastAPI WebSocket relay and a portable
C++17 CLI client.

## Repository layout

```text
client/
  Dockerfile
  src/main.cpp       # dependency-free WebSocket CLI client
server/
  Dockerfile
  requirements.txt
  app/main.py        # FastAPI health and chat endpoints
CMakeLists.txt       # native client build
docker-compose.yml   # server, and optional client profile
```

## Run the server

```bash
cd server
python -m venv .venv
# Windows: .venv\Scripts\activate
source .venv/bin/activate
pip install -r requirements.txt
uvicorn app.main:app --reload
```

The HTTP health endpoint is available at `http://127.0.0.1:8000/health`.

## Build and run the CLI

From the repository root:

```bash
cmake -S . -B build
cmake --build build --config Release
./build/phantom-cli --name alice
```

On Windows, run `build\Release\phantom-cli.exe` instead. Open a second terminal
with a different name to chat. Use `/quit` to leave.

## Docker

Start the FastAPI service:

```bash
docker compose up --build server
```

To run the interactive client in Docker:

```bash
docker compose --profile client run --rm client
```

The WebSocket endpoint is `ws://HOST:8000/ws/NAME`.

