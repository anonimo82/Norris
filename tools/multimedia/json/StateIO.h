#pragma once
#include "../file_compat.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

// Fixed-width, little-endian snapshots. Each codec visits the same fields on
// read and write. Counts are bounded before allocation, never read as raw ABI.
namespace mediaio {
class StateIO {
    FILE *file;
    size_t remaining = 192u*1024*1024;
    void block(void *data,size_t n) {
        check(n<=remaining);
        remaining-=n;
        if(n) check((reading ? std::fread(data,1,n,file) : std::fwrite(data,1,n,file))==n);
    }
    void word(uint64_t &v) {
        unsigned char bytes[8]{};
        if(!reading) for(int i=0;i<8;i++) bytes[i]=static_cast<unsigned char>(v>>(8*i));
        block(bytes,8);
        if(reading) {
            v=0;
            for(int i=0;i<8;i++) v|=uint64_t(bytes[i])<<(8*i);
        }
    }
public:
    const bool reading;
    StateIO(FILE *f,bool input):file(f),reading(input) {
        if(input) {
            check(std::fseek(file,0,SEEK_END)==0);
            long length=std::ftell(file);
            check(length>=0 && static_cast<size_t>(length)<=remaining);
            remaining=static_cast<size_t>(length);
            check(std::fseek(file,0,SEEK_SET)==0);
        }
    }
    static void check(bool ok) {
        if(!ok) throw std::invalid_argument("invalid project state");
    }
    template<class T> void integer(T &x,int64_t low,int64_t high) {
        uint64_t bits=reading?0:static_cast<uint64_t>(x);
        word(bits);
        int64_t n;
        std::memcpy(&n,&bits,8);
        check(n>=low && n<=high);
        if(reading) x=static_cast<T>(n);
    }
    void real(double &x) {
        static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
        uint64_t bits=0;
        if(!reading) std::memcpy(&bits,&x,8);
        word(bits);
        if(reading) std::memcpy(&x,&bits,8);
        check(std::isfinite(x));
    }
    template<class T> void count(T &v,size_t maximum) {
        size_t n=v.size();
        integer(n,0,maximum);
        if(reading) {
            check(n<=remaining);
            v.resize(n);
        }
    }
    void text(std::string &v,size_t maximum) {
        count(v,maximum);
        block(v.data(),v.size());
        check(v.find('\0')==std::string::npos);
    }
    template<class T,class Codec>
    static bool transfer(T *state,const std::string &path,bool input,const char *kind,Codec codec) {
        if(!state || path.empty() || path.find('\0')!=std::string::npos) return false;
        auto close=[](FILE *f) { std::fclose(f); };
        std::unique_ptr<FILE,decltype(close)> f(
            input ? std::fopen(path.c_str(),"rb") : openNew(path.c_str()),close);
        if(!f) return false;
        try {
            StateIO io(f.get(),input);
            std::string tag=kind;
            io.text(tag,64);
            check(tag==kind);
            if(input) {
                T next{};
                codec(io,next);
                check(io.remaining==0 && std::fgetc(f.get())==EOF && !std::ferror(f.get()));
                *state=std::move(next);
            } else {
                codec(io,*state);
                check(std::fclose(f.release())==0);
            }
            return true;
        } catch(...) {
            f.reset();
            if(!input) std::remove(path.c_str());
            return false;
        }
    }
};
}

#define TGP_STATE_METHOD(fn,getter,reading,kind,codec) \
CK_DLL_MFUN(fn) { \
    RETURN->v_int=0; \
    try { RETURN->v_int=mediaio::StateIO::transfer(getter(SELF,API), \
        GET_NEXT_STRING_SAFE(ARGS),reading,kind "/1",codec); } catch(...) {} \
}
#define TGP_STATE_CODEC(name,getter,kind,codec) \
    TGP_STATE_METHOD(name##_save_state,getter,false,kind,codec) \
    TGP_STATE_METHOD(name##_load_state,getter,true,kind,codec)
#define TGP_REGISTER_STATE(name) \
    QUERY->add_mfun(QUERY,name##_save_state,"int","saveNative"); \
    QUERY->add_arg(QUERY,"string","path"); \
    QUERY->add_mfun(QUERY,name##_load_state,"int","loadNative"); \
    QUERY->add_arg(QUERY,"string","path")
