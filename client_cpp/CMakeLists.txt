cmake_minimum_required(VERSION 3.10)
project(ZED_Pose_Tracking_Example)

find_package(ZED 4 REQUIRED)
find_package(CUDA REQUIRED)
find_package(Protobuf REQUIRED)
find_package(gRPC REQUIRED)
find_package(Threads REQUIRED)
find_package(realsense2 REQUIRED)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/grpc/pose.pb.cc
    src/grpc/pose.grpc.pb.cc

    src/cameras/zed_camera.cpp
    src/cameras/realsense_camera.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    src/
    src/grpc/
    src/cameras/
    ${ZED_INCLUDE_DIRS}
    ${CUDA_INCLUDE_DIRS}
    ${PROTOBUF_INCLUDE_DIRS}
    ${GRPC_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME}
    ${ZED_LIBRARIES}
    ${CUDA_LIBRARIES}
    ${PROTOBUF_LIBRARIES}
    
    gRPC::grpc++
    Threads::Threads
    realsense2::realsense2
)
