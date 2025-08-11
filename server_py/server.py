import asyncio
import grpc
import threading
import json
from contextlib import asynccontextmanager
from concurrent import futures
from fastapi import FastAPI, WebSocket
from fastapi.responses import FileResponse

# 1. 자동 생성된 gRPC 파일들
import pose_pb2
import pose_pb2_grpc

# 2. 전역 변수와 스레드 동기화를 위한 Lock
latest_pose = {"x": 0, "y": 0, "z": 0}
pose_lock = threading.Lock()

# gRPC 서버 구현 클래스
class PoseStreamerServicer(pose_pb2_grpc.PoseStreamerServicer):
    def SendSLAMData(self, request, context):
        global latest_pose
        with pose_lock:
            latest_pose["pose"] = {
                "tx": request.pose.tx, "ty": request.pose.ty, "tz": request.pose.tz,
                "qx": request.pose.qx, "qy": request.pose.qy, "qz": request.pose.qz, "qw": request.pose.qw
            }
            points = []
            for p in request.chunk.points:
                points.append({"x": p.x, "y": p.y, "z": p.z, "r": p.r, "g": p.g, "b": p.b})
            latest_pose["chunk"] = points
        print(f"SLAM 데이터 수신: Pose(ty={request.pose.ty:.2f}), Points={len(points)}")
        return pose_pb2.Response(status="OK")

# 3. gRPC 서버를 실행하는 함수 (변경 없음)
def serve_grpc():
    server = grpc.server(futures.ThreadPoolExecutor(max_workers=10))
    pose_pb2_grpc.add_PoseStreamerServicer_to_server(PoseStreamerServicer(), server)
    server.add_insecure_port('[::]:50051')
    server.start()
    # 이 메시지가 이제 보여야 합니다.
    print("gRPC 서버가 50051 포트에서 시작되었습니다...")
    server.wait_for_termination()

# 4. [수정] FastAPI의 Lifespan 관리자
@asynccontextmanager
async def lifespan(app: FastAPI):
    # 애플리케이션이 시작될 때 실행될 코드
    print("FastAPI 애플리케이션 시작... gRPC 서버를 백그라운드에서 실행합니다.")
    # gRPC 서버를 데몬 스레드(메인 프로그램 종료 시 함께 종료)로 실행
    grpc_thread = threading.Thread(target=serve_grpc, daemon=True)
    grpc_thread.start()
    yield
    # 애플리케이션이 종료될 때 실행될 코드 (지금은 필요 없음)
    print("FastAPI 애플리케이션 종료...")

# 5. [수정] FastAPI 앱 생성 시 lifespan 관리자를 등록
app = FastAPI(lifespan=lifespan)

# 7. 웹페이지 및 WebSocket 경로 (변경 없음)
@app.get("/")
async def get():
    return FileResponse('static/index.html')

@app.websocket("/ws")
async def websocket_endpoint(websocket: WebSocket):
    global latest_pose
    await websocket.accept()
    print("웹 클라이언트가 연결되었습니다.")
    try:
        while True:
            with pose_lock:
                await websocket.send_json(latest_pose)
                # 지도 조각은 한 번 보낸 후 비워서 중복 전송을 피함
                if latest_pose.get("chunk"):
                    latest_pose["chunk"] = [] 
            await asyncio.sleep(0.1)
    except Exception as e:
        print(f"웹 클라이언트 연결이 끊어졌습니다: {e}")

# if __name__ == "__main__": 블록은 이제 필요 없으므로 제거합니다.