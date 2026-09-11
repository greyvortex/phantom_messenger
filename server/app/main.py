from __future__ import annotations

from typing import Annotated

from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from pydantic import BaseModel, Field

app = FastAPI(title="Phantom Messenger", version="1.0.0")


class ConnectionManager:
    def __init__(self) -> None:
        self.connections: dict[WebSocket, str] = {}

    async def connect(self, websocket: WebSocket, username: str) -> None:
        await websocket.accept()
        self.connections[websocket] = username
        await self.broadcast(f"* {username} joined the chat")

    async def disconnect(self, websocket: WebSocket) -> None:
        username = self.connections.pop(websocket, None)
        if username:
            await self.broadcast(f"* {username} left the chat")

    async def broadcast(self, message: str) -> None:
        stale: list[WebSocket] = []
        for websocket in self.connections:
            try:
                await websocket.send_text(message)
            except (WebSocketDisconnect, RuntimeError, OSError):
                stale.append(websocket)
        for websocket in stale:
            self.connections.pop(websocket, None)


manager = ConnectionManager()


class HealthResponse(BaseModel):
    status: Annotated[str, Field(description="Service health status")]
    connected_clients: Annotated[int, Field(ge=0)]


@app.get("/health", response_model=HealthResponse)
async def health() -> HealthResponse:
    return HealthResponse(status="ok", connected_clients=len(manager.connections))


@app.websocket("/ws/{username}")
async def chat(websocket: WebSocket, username: str) -> None:
    normalized_name = username.strip()[:32] or "anonymous"
    await manager.connect(websocket, normalized_name)
    try:
        while True:
            message = (await websocket.receive_text()).strip()
            if message:
                await manager.broadcast(f"{normalized_name}: {message[:2000]}")
    except WebSocketDisconnect:
        await manager.disconnect(websocket)
