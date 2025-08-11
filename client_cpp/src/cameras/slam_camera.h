#pragma once
#include <vector>
#include <string>

struct Point3D {
    float x, y, z;
    unsigned char r, g, b;
};

struct Pose {
    float tx, ty, tz;
    float qx, qy, qz, qw;
};

class SLAMCamera {
public:
    virtual ~SLAMCamera() {}

    virtual bool open() = 0;
    virtual bool grab() = 0;
    virtual Pose getPose() = 0;
    virtual std::vector<Point3D> getPointCloudChunk() = 0;
    virtual void close() = 0;
    virtual std::string getCameraType() = 0;
};
