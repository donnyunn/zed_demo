#include "realsense_camera.h"
#include <iostream>

RealSenseCamera::RealSenseCamera() {}
RealSenseCamera::~RealSenseCamera() { close(); }

bool RealSenseCamera::open() {
    try {
        // 1. Configure all necessary streams for SLAM
        cfg.enable_stream(RS2_STREAM_ACCEL, RS2_FORMAT_MOTION_XYZ32F);
        cfg.enable_stream(RS2_STREAM_GYRO, RS2_FORMAT_MOTION_XYZ32F);
        cfg.enable_stream(RS2_STREAM_DEPTH, 640, 480, RS2_FORMAT_Z16, 30);
        cfg.enable_stream(RS2_STREAM_COLOR, 640, 480, RS2_FORMAT_RGB8, 30);

        // [핵심] 모든 데이터를 받는 통합 콜백 함수
        auto callback = [&](const rs2::frame& frame) {
            std::lock_guard<std::mutex> lock(data_mutex);
            
            if (auto pf = frame.as<rs2::pose_frame>()) { // Pose 데이터가 도착하면
                auto pose_data = pf.get_pose_data();
                latest_pose = {pose_data.translation.x, pose_data.translation.y, pose_data.translation.z,
                               pose_data.rotation.x, pose_data.rotation.y, pose_data.rotation.z, pose_data.rotation.w};
            } else if (auto fs = frame.as<rs2::frameset>()) { // 비디오 데이터 꾸러미가 도착하면
                latest_frameset = fs;
            }
        };

        pipe.start(cfg, callback);        
        std::cout << "[RealSense] 카메라가 콜백 모드로 성공적으로 열렸습니다." << std::endl;
        return true;
    } catch (const rs2::error & e) {
        std::cerr << "[RealSense] 카메라 열기 실패: " << e.what() << std::endl;
        return false;
    }
}

bool RealSenseCamera::grab() {
    std::lock_guard<std::mutex> lock(data_mutex);
    return latest_frameset;
}

Pose RealSenseCamera::getPose() {
    std::lock_guard<std::mutex> lock(data_mutex);
    return latest_pose;
}

std::vector<Point3D> RealSenseCamera::getPointCloudChunk() {
    std::vector<Point3D> chunk;
    rs2::frameset frames_to_process;

    { // 뮤텍스 범위를 최소화하기 위해 블록 사용
        std::lock_guard<std::mutex> lock(data_mutex);
        if (!latest_frameset) return chunk;
        frames_to_process = latest_frameset;
    }

    rs2::align align_to_color(RS2_STREAM_COLOR);
    rs2::pointcloud pc;
    
    auto aligned_frames = align_to_color.process(frames_to_process);
    auto depth = aligned_frames.get_depth_frame();
    auto color = aligned_frames.get_color_frame();
    if (!depth || !color) return chunk;

    pc.map_to(color);
    rs2::points points = pc.calculate(depth);
    
    auto vertices = points.get_vertices();
    const auto color_data = reinterpret_cast<const uint8_t*>(color.get_data());
    int step = 10;

    for (size_t i = 0; i < points.size(); i += step) {
        if (vertices[i].z > 0) {
            Point3D p;
            // Your custom coordinate transform
            p.x = vertices[i].x; 
            p.y = -vertices[i].y; 
            p.z = -vertices[i].z;
            
            int color_pixel_index = i * 3;
            // Your custom color mapping
            p.r = color_data[color_pixel_index];
            p.g = color_data[color_pixel_index + 1];
            p.b = color_data[color_pixel_index + 2];
            chunk.push_back(p);
        }
    }
    return chunk;
}

void RealSenseCamera::close() { 
    if (pipe.get_active_profile()) {
        pipe.stop(); 
    }
}
std::string RealSenseCamera::getCameraType() { return "RealSense D455"; }