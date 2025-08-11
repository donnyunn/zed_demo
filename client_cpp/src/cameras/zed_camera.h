#pragma once
#include "slam_camera.h"
#include <sl/Camera.hpp>

class ZEDCamera : public SLAMCamera {
private:
    sl::Camera zed;
    sl::Pose camera_pose;
    sl::Mat point_cloud;

public:
    ZEDCamera();
    ~ZEDCamera();

    bool open() override;
    bool grab() override;
    Pose getPose() override;
    std::vector<Point3D> getPointCloudChunk() override;
    void close() override;
    std::string getCameraType() override;
};