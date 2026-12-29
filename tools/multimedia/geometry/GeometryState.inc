static void geometryState(mediaio::StateIO &io,Geometry &g) {
    io.real(g.sx); io.real(g.sy); io.real(g.ox); io.real(g.oy);
    io.check(g.sx>0 && g.sy>0);
    io.count(g.guides,100000);
    for(auto &guide:g.guides) {
        io.integer(guide.axis,0,1);
        io.real(guide.position);
        io.integer(guide.relative,0,1);
        io.check(!guide.relative || (guide.position>=0 && guide.position<=100));
    }
}
static void matrixState(mediaio::StateIO &io,Transform &t) {
    for(auto &v:t.m) io.real(v);
    io.check(t.m[6]!=0 || t.m[7]!=0 || t.m[8]!=0);
}
static void deformationState(mediaio::StateIO &io,Deformation &d) {
    io.integer(d.width,2,1024); io.integer(d.height,2,1024);
    io.real(d.ox); io.real(d.oy); io.real(d.sx); io.real(d.sy);
    io.check(d.sx>0 && d.sy>0 && geo_finite(d.ox+(d.width-1)*d.sx)
             && geo_finite(d.oy+(d.height-1)*d.sy));
    if(io.reading) d.points.resize(d.width*d.height);
    io.check(d.points.size()==d.width*d.height);
    for(auto &point:d.points) { io.real(point.x); io.real(point.y); }
}
TGP_STATE_CODEC(geo,state,"MediaGeometry",geometryState)
TGP_STATE_CODEC(matrix,transform,"MediaTransform2D",matrixState)
TGP_STATE_CODEC(deform,field,"MediaDeformation2D",deformationState)
