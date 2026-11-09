#pragma once
#include "gameplay/visuals.h"
#include "gameplay/camera.h"
#include <android/native_window.h>
#include <memory>
#include <string>
namespace ramen {
// Experimental renderer: owns graphics only. No simulation or persistence access.
class VkGame {
 struct Impl;
 std::unique_ptr<Impl> p;
public:
 VkGame(); ~VkGame();
 void initialize(ANativeWindow* window);
 void begin(int width,int height);
 void camera(const CameraFrame& camera,float aspect,float halfHeight,bool indoor);
 void clip(const float* vertices,size_t count,float r,float g,float b,bool lines=false);
 void model(const Model& model);
 void shadow(float x,float z,float rx,float rz,float opacity);
 void scatter(float progress);
 void end();
 std::string deviceName() const;
};
}
