// The two models share a threshold at every sample. No time-varying noise,
// no transparent draw order and no overlap on the same depth sample.
layout(location=5) flat in float lodMix;
int treeCoverage() {
    if (lodMix == 0.) return 15;
    float phase = fract(52.982 * fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715))));
    float t = abs(lodMix);
    int covered = 0;
    for (int i=0; i<4; ++i)
        if (fract(phase + .25*float(i)) < t) covered |= 1<<i;
    return lodMix < 0. ? (15 ^ covered) : covered;
}
