#include "zed_camera.h"
#include <iostream>

ZEDCamera::ZEDCamera() {

}

ZEDCamera::~ZEDCamera() {
    close();
}

bool ZEDCamera::open() {
    sl::InitParameters init_params;
    init_params.camera_resolution = sl::RESOLUTION::HD720;
    init_params.depth_mode = sl::DEPTH_MODE::NEURAL;
    init_params.coordinate_units = sl::UNIT::METER;
    init_params.coordinate_system = sl::COORDINATE_SYSTEM::RIGHT_HANDED_Y_UP;

    sl::ERROR_CODE err = zed.open(init_params);
    if (err != sl::ERROR_CODE::SUCCESS) {
        std::cerr << "[ZED] 카메라 열기 실패: " << sl::toString(err) << std::endl;
        return false;
    }

    sl::PositionalTrackingParameters tracking_params;
    err = zed.enablePositionalTracking(tracking_params);
    if (err != sl::ERROR_CODE::SUCCESS) {
        std::cerr << "[ZED] 위치 추적 활성화 실패: " << sl::toString(err) << std::endl;
        zed.close();
        return false;
    }

    std::cout << "[ZED] 카메라가 성공적으로 열렸습니다." << std::endl;
    return true;
}

bool ZEDCamera::grab() {
    return (zed.grab() == sl::ERROR_CODE::SUCCESS);
}

Pose ZEDCamera::getPose() {
    Pose p = {};
    if (zed.getPosition(camera_pose) == sl::POSITIONAL_TRACKING_STATE::OK) {
        sl::Translation translation = camera_pose.getTranslation();
        sl::Orientation orientation = camera_pose.getOrientation();
        p.tx = translation.x;
        p.ty = translation.y;
        p.tz = translation.z;
        p.qx = orientation.x;
        p.qy = orientation.y;
        p.qz = orientation.z;
        p.qw = orientation.w;
    }
    return p;
}

std::vector<Point3D> ZEDCamera::getPointCloudChunk() {
    std::vector<Point3D> chunk;
    zed.retrieveMeasure(point_cloud, sl::MEASURE::XYZRGBA);

    sl::float4* p_zed = point_cloud.getPtr<sl::float4>();
    int width = point_cloud.getWidth();
    int height = point_cloud.getHeight();
    int step = 10; // 10x10 픽셀마다 한 점씩 샘플링

    for (int y = 0; y < height; y += step) {
        for (int x = 0; x < width; x += step) {
            sl::float4& point = p_zed[y * width + x];
            if (isValidMeasure(point.z)) {
                Point3D p;
                p.x = point.x;
                p.y = point.y;
                p.z = point.z;
                uint32_t rgba = *reinterpret_cast<uint32_t*>(&point.w);
                p.r = (rgba >> 24) & 0xFF;
                p.g = (rgba >> 16) & 0xFF;
                p.b = (rgba >> 8) & 0xFF;
                chunk.push_back(p);
            }
        }
    }
    return chunk;
}

void ZEDCamera::close() {
    if (zed.isOpened()) {
        zed.close();
    }
}

std::string ZEDCamera::getCameraType() {
    return "ZED 2i";
}
