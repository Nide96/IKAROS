// Quantise area to four nested MSAA samples. The fractional threshold
// avoids a whole set of identical rails or leaves jumping by 25% together.
// Rotating the order across branches lets overlapping leaves fill gaps.
int areaMask4(float area,float threshold,int rotation) {
    int n=int(4.*area+threshold);
    int mask=n>=4 ? 15 : n==3 ? 13 : n==2 ? 9 : n==1 ? 1 : 0;
    return ((mask<<rotation)|(mask>>(4-rotation)))&15;
}

int transitionMask4(float weight,float phase) {
    float t=abs(weight);
    int covered=0;
    for (int i=0; i<4; ++i)
        if (fract(phase+.25f*float(i)) < t) covered |= 1<<i;
    return weight<0. ? (15 ^ covered) : covered;
}

#ifndef IK_MASK_ONLY
// The two models share a threshold at every sample. No time-varying noise,
// no transparent draw order and no overlap on the same depth sample.
layout(location=5) flat in float lodMix;
layout(location=6) flat in float leafPhase;
int leafCoverage(float area) {
    return areaMask4(area,fract(4.*leafPhase),int(4.*leafPhase));
}
int treeCoverage() {
    if (lodMix == 0.) return 15;
    float phase = fract(52.982 * fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715))));
    return transitionMask4(lodMix,phase);
}
#endif
