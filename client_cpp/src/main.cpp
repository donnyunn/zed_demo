#include <iostream>
#include <memory>
#include <thread>
#include <chrono>

#include "camera_factory.h"

#include <grpcpp/grpcpp.h>
#include "grpc/pose.grpc.pb.h"

using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using pose::SLAMData;
using pose::Response;
using pose::PoseStreamer;

int main(int argc, char **argv) {
    // gRPC Client Setup
    std::string server_address("192.168.0.111:50051");
    std::shared_ptr<Channel> channel = grpc::CreateChannel(server_address, grpc::InsecureChannelCredentials());
    std::unique_ptr<PoseStreamer::Stub> stub = PoseStreamer::NewStub(channel);

    // 프로그램 시작 시 어떤 카메라를 사용할지 결정
    auto camera = create_camera(CameraType::ZED);
    if (!camera) {
        std::cerr << "지원되지 않는 카메라 타입입니다." << std::endl;
        return 1;
    }
    if (!camera->open()) {
        std::cerr << "카메라를 여는 데 실패했습니다." << std::endl;
        return 1;
    }

    int frame_count = 0;
    while (true) {

        if (camera->grab()) {
            Pose current_pose = camera->getPose();
            std::vector<Point3D> chunk;
            if (frame_count % 10 == 0) {
                chunk = camera->getPointCloudChunk();
            }

            SLAMData request;
            request.mutable_pose()->set_tx(current_pose.tx);
            request.mutable_pose()->set_ty(current_pose.ty);
            request.mutable_pose()->set_tz(current_pose.tz);
            request.mutable_pose()->set_qx(current_pose.qx);
            request.mutable_pose()->set_qy(current_pose.qy);
            request.mutable_pose()->set_qz(current_pose.qz);
            request.mutable_pose()->set_qw(current_pose.qw);

            for(const auto& p_in : chunk) {
                pose::Point* p_out = request.mutable_chunk()->add_points();
                p_out->set_x(p_in.x);
                p_out->set_y(p_in.y);
                p_out->set_z(p_in.z);
                p_out->set_r(p_in.r);
                p_out->set_g(p_in.g);
                p_out->set_b(p_in.b);
            }

            Response reply;
            ClientContext context;
            Status status = stub->SendSLAMData(&context, request, &reply);

            if (!status.ok()) {
                std::cout << "RPC 호출 실패: " << status.error_code() << ": " << status.error_message() << std::endl;
            } else {
                printf("SLAM 데이터 전송 성공 (Points: %zu)\n", chunk.size());
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        frame_count++;
    }

    camera->close();
    return 0;
}