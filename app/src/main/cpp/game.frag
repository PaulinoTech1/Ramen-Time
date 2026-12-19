#version 450
layout(location=0) in vec3 litColor;
layout(location=1) in vec3 world;
layout(location=2) in float floorMask;
layout(location=3) in float alpha;
layout(location=4) in vec2 vUv;
layout(location=5) in vec3 vMaterial;
layout(push_constant) uniform Camera { vec4 cam; vec4 projection; vec4 options; } u;
// Atlas sampler. vk_game.cpp has no descriptor set for it yet, so sampling
// stays off until that plumbing lands: options.z is never set above 0
// there, and the flat path below is the current behaviour.
layout(set=0, binding=0) uniform sampler2D albedoAtlas;
layout(location=0) out vec4 color;
void main() {
 vec3 texAlbedo=vec3(1.);
 if(vMaterial.x>=0. && u.options.z>.5) {
  vec2 tileXY=vec2(mod(vMaterial.x,4.),floor(vMaterial.x/4.));
  vec2 tileUv=mix(vec2(.5/64.),vec2(63.5/64.),clamp(vUv,0.,1.));
  texAlbedo=texture(albedoAtlas,(tileXY+tileUv)*.25).rgb;
 }
 vec2 tile=world.xz*.5;
 vec2 edge=abs(fract(tile+.5)-.5);
 vec2 aa=max(fwidth(tile),vec2(.001));
 vec2 seams=smoothstep(vec2(.485)-aa,vec2(.495),edge);
 float grout=max(seams.x,seams.y)*floorMask;
 color=vec4(clamp(litColor*texAlbedo*(1.-.16*grout),0.,1.),alpha);
}
