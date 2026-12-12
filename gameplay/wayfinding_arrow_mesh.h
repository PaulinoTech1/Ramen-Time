#pragma once

#include "material_kit.h"

namespace ramen {

inline constexpr std::array<std::array<float,3>,3> kWayfindingArrowColors{{
 {0.98f,0.84f,0.28f}, // Main objective
 {0.32f,0.88f,0.96f}, // Side quest
 {0.98f,0.48f,0.36f}, // Nearest shop
}};

inline Model buildWayfindingArrowMesh(const std::array<float,3>& fill) {
 Model mesh;
 kitDetail::Adder add{mesh};
 const std::array<float,3> edge{0.08f,0.07f,0.06f};
 add.box(0,0.03f,0.18f,0.16f,0.025f,0.28f,edge);
 add.box(0,0.045f,0.18f,0.12f,0.02f,0.24f,fill);
 add.box(0,0.03f,0.48f,0.28f,0.025f,0.14f,edge);
 add.box(0,0.045f,0.48f,0.22f,0.02f,0.10f,fill);
 add.box(-0.16f,0.03f,0.36f,0.10f,0.025f,0.12f,edge);
 add.box(0.16f,0.03f,0.36f,0.10f,0.025f,0.12f,edge);
 add.box(-0.16f,0.045f,0.36f,0.07f,0.02f,0.09f,fill);
 add.box(0.16f,0.045f,0.36f,0.07f,0.02f,0.09f,fill);
 for(auto& part:mesh.parts) part.poseTag=1; // Rotate with facing in both resident vertex shaders.
 return mesh;
}

} // namespace ramen
