#pragma once
#include "slam_camera.h"
#include <librealsense2/rs.hpp>
#include <mutex>

class RealSenseCamera : public SLAMCamera {
private:
    rs2::pipeline pipe;
    rs2::config cfg;
    std::mutex data_mutex;
    Pose latest_pose;
    rs2::frameset latest_frameset;

public:
    RealSenseCamera();
    ~RealSenseCamera() override;

    bool open() override;
    bool grab() override;
    Pose getPose() override;
    std::vector<Point3D> getPointCloudChunk() override;
    void close() override;
    std::string getCameraType() override;
};