// A suite may span several panes. Address it by the centre of the pane,
// otherwise an interior light can turn off partway across a single window.
vec2 windowSuite(vec2 cell) {
    return floor((floor(cell)+.5f)*.42f);
}

// Coordinates and filter width are in units of one pane. Across a frame,
// only the unresolved part tends towards the mean illumination of the row.
// Both sides agree exactly on the boundary, with no neighbour texture taps.
vec3 windowLight(vec2 cell,vec2 footprint,vec2 paneSize,float bay,float suite) {
    vec2 gap=fract(cell)-.5f;
    vec2 reach=clamp(footprint*1.36f,.002f,.29f);
    vec2 core=smoothstep(-reach,reach,paneSize-abs(gap));
    vec2 other=smoothstep(-reach,reach,paneSize+abs(gap)-1.f);
    vec2 cover=core+other;
    vec2 inset=core-other;
    float intensity=smoothstep(.65f,.75f,.66f*bay+.34f*suite);
    float close=1.f-smoothstep(.065f,.19f,max(footprint.x,footprint.y));
    vec3 warm=vec3(1.f,.629f,.302f);
    vec3 lamp=mix(vec3(1.08f,.56f,.21f),vec3(.84f,.72f,.54f),smoothstep(.50f,.96f,suite));
    // Blinds only cast a shadow when it is wide enough to resolve.
    float blind=smoothstep(.35f-.46f*bay-reach.y,.35f-.46f*bay+reach.y,gap.y);
    float shade=1.f+close*(.29f*gap.y+.09f-.21f*blind*step(.54f,suite));
    return warm*.2f*cover.x*cover.y + (lamp*intensity*shade-warm*.2f)*inset.x*inset.y;
}
