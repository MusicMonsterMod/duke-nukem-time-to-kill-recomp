// D19AQ: the average of a line's pixels over [x0,x1) x [y0,y1) (line pixels,
// fractions counted by their share): small letters at a scale that is not whole
// keep even strokes. Colors are weighted by their alpha.
uint32_t overlay_average(const std::vector<uint32_t>& px,int w,int h,float x0,float x1,float y0,float y1) {
    float a=0,r=0,g=0,b=0,area=0;
    for(int y=std::max(0,int(y0));y<h && y<y1;++y) for(int x=std::max(0,int(x0));x<w && x<x1;++x) {
        const float k=(std::min(x1,x+1.f)-std::max(x0,float(x)))*(std::min(y1,y+1.f)-std::max(y0,float(y)));
        const uint32_t c=px[size_t(y)*w+x];
        const float ka=k*float(c>>24);
        area+=k;a+=ka;r+=ka*float((c>>16)&255);g+=ka*float((c>>8)&255);b+=ka*float(c&255);
    }
    if(a<=0 || area<=0) return 0;
    auto byte=[](float v) {return uint32_t(std::clamp(v+0.5f,0.f,255.f));};
    return byte(a/area)<<24|byte(r/a)<<16|byte(g/a)<<8|byte(b/a);
}
