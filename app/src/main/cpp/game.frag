#version 450
layout(location=0) in vec3 litColor;
layout(location=1) in vec3 world;
layout(location=2) in float floorMask;
layout(location=3) in float alpha;
layout(location=0) out vec4 color;
void main() {
 vec2 tile=world.xz*.5;
 vec2 edge=abs(fract(tile+.5)-.5);
 vec2 aa=max(fwidth(tile),vec2(.001));
 vec2 seams=smoothstep(vec2(.485)-aa,vec2(.495),edge);
 float grout=max(seams.x,seams.y)*floorMask;
 color=vec4(clamp(litColor*(1.-.16*grout),0.,1.),alpha);
}
