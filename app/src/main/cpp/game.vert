#version 450
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec3 base;
layout(location=3) in float shade;
layout(location=4) in vec3 instancePosition;
layout(location=5) in vec2 uv;
layout(location=6) in vec3 material; // x: atlas tile (-1 flat), y: roughness, z: metalness
layout(push_constant) uniform Camera { vec4 cam; vec4 projection; vec4 options; } u;
layout(location=0) out vec3 litColor;
layout(location=1) out vec3 world;
layout(location=2) out float floorMask;
layout(location=3) out float alpha;
layout(location=4) out vec2 vUv;
layout(location=5) out vec3 vMaterial;
void main() {
 vec3 pos=p, normal=n, albedo=base;
 int mode=int(u.options.x);
 world=pos; floorMask=0.; alpha=1.;
 vUv=uv; vMaterial=material;
 if(mode==0) { // Existing CPU-projected boxes, guides, and rain.
  gl_Position=vec4(pos.x,-pos.y,pos.z*.5+.5,1);
  litColor=base*shade; return;
 }
 if(mode==3) {
  pos=p*vec3(.075,.11,.075)+instancePosition;
  normal=normalize(n/vec3(.075,.11,.075));
  albedo=vec3(.98,.91,.74);
  vUv=vec2(0.); vMaterial=vec3(-1.,.85,0.);
 }
 world=pos;
 vec3 projected=vec3((pos.x-u.cam.x)*u.projection.y,
  (pos.y*u.cam.z-(pos.z-u.cam.y)*u.cam.w+u.projection.x)*u.projection.z,
  (-(pos.z-u.cam.y)*u.cam.z-pos.y*u.cam.w)/20.);
 gl_Position=vec4(projected.x,-projected.y,projected.z*.5+.5,1.);
 float indoor=u.options.y;
 vec3 light=mix(vec3(.30,.35,.43),vec3(.36,.32,.29),indoor);
 vec3 lightDir=normalize(vec3(.35,1.,.65));
 light+=vec3(.73,.64,.48)*max(0.,dot(normal,lightDir));
 for(int i=0;i<3;i++) {
  vec3 d=pos-vec3(float(i-1)*6.,2.8,-4.8);
  float pool=max(0.,1.-dot(d,d)/24.);
  light+=vec3(.19,.095,.025)*pool*pool*indoor;
 }
 float rim=1.-max(0.,dot(normal,normalize(vec3(0.,.6,.8))));
 light+=vec3(.035,.045,.065)*rim*rim;
 // PBR-lite, mirroring the GLES path: dielectric diffuse plus a small
 // Blinn-Phong specular from roughness/metalness, plus cheap contact AO.
 // View direction is derived from the tilt uniforms (0, tiltZ, tiltY).
 vec3 rawViewDir=vec3(0.,u.cam.w,u.cam.z);
 vec3 viewDir=dot(rawViewDir,rawViewDir)>1e-8?normalize(rawViewDir):vec3(0.,0.,1.);
 vec3 halfDir=normalize(lightDir+viewDir);
 float roughness=clamp(vMaterial.y,0.,1.);
 float metalness=clamp(vMaterial.z,0.,1.);
 vec3 diffuse=albedo*light*(1.-metalness);
 vec3 f0=mix(vec3(.04),albedo,metalness);
 float shininess=mix(64.,4.,roughness);
 float spec=pow(max(dot(normal,halfDir),0.),shininess)*(.15+.85*(1.-roughness));
 vec3 specular=f0*spec;
 float ao=1.;
 if(normal.y<.9) ao=mix(.7,1.,clamp(pos.y/.5,0.,1.));
 litColor=(diffuse*ao+specular)*shade;
 floorMask=step(.9,normal.y)*step(-.05,pos.y)*step(pos.y,.06);
 if(mode==2) { litColor=vec3(.045,.035,.03); alpha=shade; floorMask=0.; }
}
