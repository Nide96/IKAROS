// Fixed in tree space. Same transform for direct, reflected and depth views.
// 'extra' is relative girth on the trunk and zero on the leaf sprays.
vec3 shapeTree(vec3 p, vec3 n, float extra, vec4 tint, vec3 root) {
    p+=n*(extra*(tint.w-1.));
    vec2 shape=fract(root.xz*vec2(.0731,.1279)+root.zx*vec2(.2083,.0497))-.5;
    float t=clamp((p.y-2.65)*.17,0.,1.);
    p.xz*=1.+shape*(.28*t);
    p.xz+=shape*(t*1.17);
    // Stagger the first forks, leaving the footprint and top anchored.
    p.y+=shape.y*.86*smoothstep(1.6,3.,p.y)*(1.-smoothstep(3.,7.,p.y));
    return p;
}
