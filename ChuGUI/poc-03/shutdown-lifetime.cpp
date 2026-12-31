// Linux POC-03: repeated host shutdown and overlapping Windowing users.
#include "chuck.h"
#include <cstdio>
#include <string>

static bool start( ChucK & host )
{
    host.setParam( CHUCK_PARAM_CHUGIN_ENABLE, 0 );
    host.setParam( CHUCK_PARAM_VM_HALT, 0 );
    return host.init() && host.start();
}

static void advance( ChucK & host )
{
    SAMPLE input[128] = {}, output[128] = {};
    host.run( input, output, 64 );
}

static int windows()
{
    ChucK first;
    if( !start( first ) ) return 2;
    {
        ChucK other;
        if( !start( other ) ) return 3;
        // Both VMs are live. Resizing the second window must not affect
        // the array retained by the first shred across a time advance.
        if( !first.compileCode(
            "Windowing.rectangle(32) @=> float saved[]; 80::samp => now; "
            "if(saved.size()==32 && saved[0]==1 && Windowing.hann(128).size()==128)"
            " <<< \"WINDOW_OK\" >>>;" ) ) return 4;
        advance( first );
        if( !other.compileCode(
            "if(Windowing.hamming(32768).size()==32768) <<< \"RESIZE_OK\" >>>;" ) )
            return 5;
        advance( other );
    }
    advance( first );
    return 0;
}

int main( int argc, char ** argv )
{
    if( argc != 2 ) return 1;
    const std::string mode = argv[1];
    if( mode == "windows" ) return windows();
    if( mode != "1" && mode != "10" ) return 1;
    const int count = mode == "1" ? 1 : 10;
    for( int i = 0; i < count; ++i )
    {
        ChucK host;
        if( !start( host ) ) return 2;
        if( !host.compileCode( "1::samp => now; <<< \"BASE_OK\" >>>;" ) ) return 3;
        advance( host );
    }
    std::printf( "SHUTDOWN_OK %d\n", count );
    std::fflush( stdout );
}
