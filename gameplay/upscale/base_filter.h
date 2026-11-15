#pragma once
// The single definition of the base upscale. The GL present pass (GL_LINEAR,
// GL_CLAMP_TO_EDGE) and the training pipeline must both match this exactly,
// because a residual model learns the difference from this image.
#include "gameplay/upscale/frame_bundle.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
namespace ramen::upscale {
// Bilinear, half-pixel centres, clamp to edge. src is width*height
// single-channel values, row-major; (dx,dy) is a destination pixel index and
// is clamped into the destination. Returns 0 for an empty or undersized source.
inline float bilinearSample(std::span<const float> src,Size srcSize,Size dstSize,int dx,int dy) {
 if(srcSize.width<1 || srcSize.height<1 || dstSize.width<1 || dstSize.height<1) return 0.f;
 if(src.size()<static_cast<std::size_t>(srcSize.width)*static_cast<std::size_t>(srcSize.height)) return 0.f;
 dx=std::clamp(dx,0,dstSize.width-1); dy=std::clamp(dy,0,dstSize.height-1);
 const float u=(static_cast<float>(dx)+.5f)*static_cast<float>(srcSize.width)/static_cast<float>(dstSize.width)-.5f;
 const float v=(static_cast<float>(dy)+.5f)*static_cast<float>(srcSize.height)/static_cast<float>(dstSize.height)-.5f;
 const float fx=std::floor(u),fy=std::floor(v);
 const float wx=u-fx,wy=v-fy;
 const int x0=std::clamp(static_cast<int>(fx),0,srcSize.width-1),x1=std::clamp(static_cast<int>(fx)+1,0,srcSize.width-1);
 const int y0=std::clamp(static_cast<int>(fy),0,srcSize.height-1),y1=std::clamp(static_cast<int>(fy)+1,0,srcSize.height-1);
 const auto at=[&](int x,int y) { return src[static_cast<std::size_t>(y)*static_cast<std::size_t>(srcSize.width)+static_cast<std::size_t>(x)]; };
 const float top=at(x0,y0)*(1.f-wx)+at(x1,y0)*wx,bottom=at(x0,y1)*(1.f-wx)+at(x1,y1)*wx;
 return top*(1.f-wy)+bottom*wy;
}
}
