static void multiState(mediaio::StateIO &io,MultiCurve &m) {
    io.count(m.channels,64);
    io.check(!m.channels.empty());
    for(auto &channel:m.channels) {
        io.count(channel.keys,100000);
        double previous=-1;
        for(auto &key:channel.keys) {
            io.real(key.time); io.real(key.value);
            io.check(key.time>=0 && key.time<=1e12 && key.time>previous);
            previous=key.time;
            io.integer(key.outgoing,0,4);
            for(auto *handle:{&key.enter,&key.exit}) {
                io.integer(handle->active,0,1);
                io.real(handle->x); io.real(handle->y);
                io.check(keyframes::validHandle(handle->x,handle->y));
            }
        }
    }
}
static void motionState(mediaio::StateIO &io,MotionPath &p) {
    io.integer(p.dim,2,3);
    io.count(p.points,100000*p.dim);
    io.check(p.points.size()>=2*p.dim && p.points.size()%p.dim==0);
    for(auto &point:p.points) io.real(point);
    if(io.reading) io.check(updateDistances(p));
}
static void sequenceState(mediaio::StateIO &io,AnimationSequence &s) {
    io.count(s.clips,100000);
    for(auto &clip:s.clips) {
        io.real(clip.start); io.real(clip.duration); io.real(clip.offset); io.real(clip.rate);
        io.check(valid_clip(clip));
    }
}
TGP_STATE_CODEC(multichannel,multi,"KeyframeMultiCurve",multiState)
TGP_STATE_CODEC(motion,motion_path,"KeyframeMotionPath",motionState)
TGP_STATE_CODEC(seq,sequence,"KeyframeSequence",sequenceState)
