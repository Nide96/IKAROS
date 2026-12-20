#version 450
layout(location=0) in vec4 point;
layout(set=0,binding=0) uniform sampler2D roofs;
layout(std140,set=1,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};
layout(location=0) out vec2 uv;
layout(location=1) out float opacity;

void main() {
    vec3 delta=point.xyz-eyeTime.xyz;
    float range=length(delta);
    uv=vec2(gl_VertexIndex&1,gl_VertexIndex>>1)*2.-1.;
    float spread=1.-smoothstep(10.,15.97,range);
    opacity=spread*smoothstep(.32,1.3,range)*(.55+.45*point.w);
    // The local orthographic depth pass looks down from 512 m above water.
    vec2 sampleAt=(point.xz-tiles.yz)/80.+.5;
    float roof=512.-textureLod(roofs,sampleAt,0.).x*544.;
    opacity*=smoothstep(0.,.21,point.y-roof);
    vec3 p=point.xyz;
    float pixel=range/max(tiles.w,1.);
    if(options.w>0.) {
        // Extract right and up from the projection, including the drone's roll.
        vec3 rightAxis=normalize(vec3(vp[0].x,vp[1].x,vp[2].x));
        vec3 upAxis=normalize(vec3(vp[0].y,vp[1].y,vp[2].y));
        float radius=max(.009+.021*point.w,1.47*pixel);
        p+=radius*(uv.x*rightAxis+uv.y*upAxis);
        opacity*=options.w*.94;
    } else {
        vec3 drop=vec3(.15,-1.,.04);
        vec3 width=cross(delta,drop);
        p+=uv.y*(.077+.116*point.w)*drop;
        p+=uv.x*max(.0032,1.14*pixel)*width/max(.001,length(width));
        opacity*=options.z*.42;
    }
    gl_Position=vp*vec4(p,1.);
}
