// Fixed in tree space. Same transform for direct, reflected and depth views.
// The fourth colour byte stores a radius on wood and a phase on leaves.
vec3 shapeTree(vec3 p, vec3 n, float extra, vec4 tint, vec3 root, float tip, int material) {
    bool leaf=material>=32;
    if(!leaf) p+=n*(extra*(abs(tint.w)-1.));
    vec2 shape=fract(root.xz*vec2(.0731,.1279)+root.zx*vec2(.2083,.0497))-.5;
    float t=clamp((p.y-2.65)*.17,0.,1.);
    p.xz*=1.+shape*(.28*t);
    // A slight sweep under the first fork, clear of the measured ring.
    p.xz+=shape*(t*.86+.31*smoothstep(1.3,3.6,p.y));
    // Stagger the first forks, leaving the footprint and top anchored.
    p.y+=shape.y*.86*smoothstep(1.6,3.,p.y)*(1.-smoothstep(3.,7.,p.y));
    float trim=.34*(extra-.5);
    if(tint.w<0.) {
        // Vert-Galant. Trade broad shoulders for taper without changing
        // the toe, measured girth or top. Wood and sprays bend together.
        float shoulder=4.*t*(1.-t);
        p.xz*=1.+shape.x*(.39*shoulder-.44*t);
        p.y+=shape.y*.92*shoulder;
        trim+=.21+.46*shape.y;
    }
    // Only the free ends change length. Keep both the hinge and tree
    // height anchored as adjacent fans open to different extents.
    if(leaf) p-=n*(tip*trim*clamp(10.-p.y,0.,1.));
    return p;
}
