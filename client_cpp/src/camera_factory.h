#include <memory>
#include <string>
#include "cameras/slam_camera.h"
#include "cameras/zed_camera.h"
#include "cameras/realsense_camera.h"

enum class CameraType { ZED, REALSENSE };

inline std::unique_ptr<SLAMCamera> create_camera(CameraType type) {
    if (type == CameraType::ZED) {
        return std::make_unique<ZEDCamera>();
    } else if (type == CameraType::REALSENSE) {
        return std::make_unique<RealSenseCamera>();
    }
    return nullptr;
}