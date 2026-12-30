// Check startup loading and explicit import independently.
#include "chuck.h"
#include <cstdio>
#include <list>
#include <string>

int main( int argc, char ** argv )
{
    if( argc != 3 ) return 1;
    const std::string folder = argv[1];
    const std::list<std::string> empty;
    const std::string mode = argv[2];
    const bool direct = mode == "startup";
    if( !direct && mode != "import" && mode != "retry" ) return 1;
    for( int i = 0; i < 10; ++i )
    {
        ChucK host;
        host.setParam( CHUCK_PARAM_CHUGIN_ENABLE, 1 );
        host.setParam( CHUCK_PARAM_VM_HALT, 0 );
        host.setParam( CHUCK_PARAM_IMPORT_PATH_PACKAGES, empty );
        host.setParam( CHUCK_PARAM_IMPORT_PATH_USER, empty );
        host.setParam( CHUCK_PARAM_IMPORT_PATH_SYSTEM,
                       direct ? std::list<std::string>{folder} : empty );
        if( !host.init() || !host.start() ) return 2;
        std::string prefix = direct ? "" : "@import \"" + folder + "/RegistrationLifetime.chug\"; ";
        // Reject this source after loading the plugin, then use it in the same VM.
        if( mode != "import" && host.compileCode( prefix + "public class RejectedProbe {} LifetimeProbe item; missingProbeName => int invalid;" ) )
            return 3;
        if( mode != "import" && host.compileCode( "RejectedProbe leaked;" ) ) return 5;
        if( !host.compileCode( prefix + "LifetimeProbe item; "
              "if(item.read()==1 && LifetimeProbe.echoValue(37)==37) <<< \"REUSED_OK\" >>>;" ) )
            return 4;
        SAMPLE input[128] = {}, output[128] = {};
        host.run( input, output, 64 );
    }
    std::puts( "SHUTDOWN_OK 10" );
}
