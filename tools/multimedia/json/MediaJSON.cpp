#include "chuck_dl.h"
#include "MediaJSON.h"
#include <cmath>
#include <limits>

namespace {
using namespace mediajson;
t_CKUINT archiveOffset;

Archive *archive(Chuck_Object *self, CK_DL_API API) {
    return reinterpret_cast<Archive *>(OBJ_MEMBER_UINT(self,archiveOffset));
}

CK_DLL_CTOR(json_ctor) {
    OBJ_MEMBER_UINT(SELF,archiveOffset) = 0;
    try { OBJ_MEMBER_UINT(SELF,archiveOffset) = reinterpret_cast<uintptr_t>(new Archive); }
    catch(...) {}
}
CK_DLL_DTOR(json_dtor) {
    delete archive(SELF,API);
    OBJ_MEMBER_UINT(SELF,archiveOffset) = 0;
}

// Read arguments in declaration order. Reject null strings before using the VM API.
string argument(void *&args, CK_DL_API API) {
    auto value = GET_NEXT_STRING(args);
    require(value != nullptr);
    return API->object->str(value);
}

#define JSON_INT(fn, expression) \
    CK_DLL_MFUN(fn) { \
        RETURN->v_int = 0; \
        try { if(auto *p=archive(SELF,API)) { RETURN->v_int = (expression); } } catch(...) {} \
    }
#define JSON_STRING(fn, expression) \
    CK_DLL_MFUN(fn) { \
        string result; \
        try { if(auto *p=archive(SELF,API)) { result = (expression); } } catch(...) {} \
        RETURN->v_string = API->object->create_string(VM,result.c_str(),FALSE); \
    }

JSON_INT(json_compact, p->compact())
JSON_INT(json_save_gzip, p->saveGzip(argument(ARGS,API)))
JSON_INT(json_load_gzip, p->loadGzip(argument(ARGS,API)))
JSON_INT(json_size, p->size())
JSON_INT(json_parse, p->parse(argument(ARGS,API)))
JSON_INT(json_load, p->parse(readFile(argument(ARGS,API),limit)))
JSON_INT(json_save, create(argument(ARGS,API),p->dump()))
JSON_STRING(json_dump, p->dump())
JSON_STRING(json_id, p->id(GET_NEXT_INT(ARGS)))
string fieldAt(Archive &p,void *args,CK_DL_API API) {
    auto id = argument(args,API);
    return p.fieldAt(id,GET_NEXT_INT(args));
}
JSON_STRING(json_field, fieldAt(*p,ARGS,API))
JSON_STRING(json_type, p->get(argument(ARGS,API),"type"))
JSON_STRING(json_mode, p->mode(argument(ARGS,API)))
JSON_STRING(json_path, p->get(argument(ARGS,API),"path"))
JSON_STRING(json_stage, p->stage(argument(ARGS,API)))

string pairValue(Archive &p,void *args,CK_DL_API API,const string &prefix) {
    auto id = argument(args,API);
    auto key = argument(args,API);
    if(prefix.empty()) return p.resolve(id,key);
    return p.get(id,prefix+key);
}
JSON_STRING(json_resolve, pairValue(*p,ARGS,API,""))
JSON_STRING(json_meta, pairValue(*p,ARGS,API,"meta."))
JSON_STRING(json_target, pairValue(*p,ARGS,API,"link."))

bool insert(Archive &p,void *args,CK_DL_API API,const string &field) {
    auto id = argument(args,API);
    auto type = argument(args,API);
    if(field.empty()) return p.add(id,type);
    return p.add(id,type,field,argument(args,API));
}
JSON_INT(json_node, insert(*p,ARGS,API,""))
JSON_INT(json_embed, insert(*p,ARGS,API,"base64"))
bool embedWithProperty(Archive &p,void *args,CK_DL_API API) {
    auto id = argument(args,API);
    auto type = argument(args,API);
    auto path = argument(args,API);
    auto key = argument(args,API);
    require(name(key));
    return p.add(id,type,"base64",path,key,argument(args,API));
}
JSON_INT(json_embed_meta, embedWithProperty(*p,ARGS,API))
JSON_INT(json_reference, insert(*p,ARGS,API,"path"))

bool assign(Archive &p,void *args,CK_DL_API API,const string &prefix) {
    auto id = argument(args,API);
    auto key = argument(args,API);
    return p.set(id,prefix,key,argument(args,API));
}
JSON_INT(json_set, assign(*p,ARGS,API,"meta."))
JSON_INT(json_link, assign(*p,ARGS,API,"link."))

bool extract(Archive &p,void *args,CK_DL_API API) {
    auto id = argument(args,API);
    auto path = argument(args,API);
    return create(path,decode(p.get(id,"base64")));
}
JSON_INT(json_extract, extract(*p,ARGS,API))
// Locale-independent round trip for timeline rates, mix gains and automation.
CK_DLL_MFUN(json_set_real) {
    RETURN->v_int=0;
    try {
        auto *p=archive(SELF,API);
        auto id=argument(ARGS,API);
        auto key=argument(ARGS,API);
        auto value=GET_NEXT_FLOAT(ARGS);
        if(!p || !std::isfinite(value)) return;
        char text[G_ASCII_DTOSTR_BUF_SIZE];
        RETURN->v_int=p->set(id,"meta.",key,g_ascii_dtostr(text,sizeof(text),value));
    } catch(...) {}
}

CK_DLL_MFUN(json_real) {
    RETURN->v_float=std::numeric_limits<double>::quiet_NaN();
    try {
        auto *p=archive(SELF,API);
        if(!p) return;
        auto text=pairValue(*p,ARGS,API,"meta.");
        if(text.empty() || text.size()>64 || text.find_first_not_of("0123456789-+.eE")!=string::npos) return;
        char *end=nullptr;
        double value=g_ascii_strtod(text.c_str(),&end);
        if(end==text.c_str()+text.size() && std::isfinite(value)) RETURN->v_float=value;
    } catch(...) {}
}

// Attach raw asset controls in the same insertion as the payload.
CK_DLL_MFUN(json_embed_controls) {
    RETURN->v_int=0;
    try {
        auto *p=archive(SELF,API);
        auto id=argument(ARGS,API);
        auto type=argument(ARGS,API);
        auto path=argument(ARGS,API);
        auto a=reinterpret_cast<Chuck_DL_Api::ArrayFloat>(GET_NEXT_OBJECT(ARGS));
        if(!p || !a) return;
        auto count=API->object->array_float_size(a);
        if(!((type=="RasterImage" && count==5) || (type=="AudioBuffer" && count==2))) return;
        Fields fields;
        for(t_CKINT i=0;i<count;i++) {
            double v=API->object->array_float_get_idx(a,i);
            if(!std::isfinite(v)) return;
            char text[G_ASCII_DTOSTR_BUF_SIZE];
            fields["tgp.control."+std::to_string(i)]=g_ascii_dtostr(text,sizeof(text),v);
        }
        RETURN->v_int=p->add(id,type,"base64",path,"tgp.controls","1",fields);
    } catch(...) {}
}

CK_DLL_MFUN(json_embed_bytes) {
    RETURN->v_int = 0;
    try {
        auto *p = archive(SELF,API);
        auto id = argument(ARGS,API);
        auto type = argument(ARGS,API);
        auto data = reinterpret_cast<Chuck_DL_Api::ArrayInt>(GET_NEXT_OBJECT(ARGS));
        if(!p || !data) return;
        auto n = API->object->array_int_size(data);
        if(n<0 || static_cast<size_t>(n)>limit*3/4) return;
        string bytes(static_cast<size_t>(n),'\0');
        for(t_CKINT i=0;i<n;++i) {
            auto v = API->object->array_int_get_idx(data,i);
            if(v<0 || v>255) return;
            bytes[i] = static_cast<char>(v);
        }
        RETURN->v_int = p->add(id,type,"bytes",bytes);
    } catch(...) {}
}

CK_DLL_MFUN(json_byte_count) {
    RETURN->v_int = -1;
    try {
        auto *p = archive(SELF,API);
        if(!p) return;
        const auto &s = p->get(argument(ARGS,API),"base64");
        size_t padding = s.empty() ? 0 : (s.back()=='=') + (s[s.size()-2]=='=');
        RETURN->v_int = s.size()/4*3-padding;
    } catch(...) {}
}

CK_DLL_MFUN(json_read_bytes) {
    RETURN->v_int = 0;
    try {
        auto *p = archive(SELF,API);
        auto id = argument(ARGS,API);
        auto data = reinterpret_cast<Chuck_DL_Api::ArrayInt>(GET_NEXT_OBJECT(ARGS));
        if(!p || !data) return;
        auto bytes = decode(p->get(id,"base64"));
        if(API->object->array_int_size(data)!=static_cast<t_CKINT>(bytes.size())) return;
        for(size_t i=0;i<bytes.size();++i)
            API->object->array_int_set_idx(data,i,static_cast<unsigned char>(bytes[i]));
        RETURN->v_int = 1;
    } catch(...) {}
}
#undef JSON_INT
#undef JSON_STRING
}

bool registerMediaJSON(Chuck_DL_Query *QUERY) {
    QUERY->begin_class(QUERY,"MediaJSON","Object");
    archiveOffset = QUERY->add_mvar(QUERY,"int","@archive",FALSE);
    if(archiveOffset==CK_INVALID_OFFSET) return false;
    QUERY->add_ctor(QUERY,json_ctor);
    QUERY->add_dtor(QUERY,json_dtor);
    auto method = [&](f_mfun fn,const char *result,const char *name,
                      std::initializer_list<const char *> params) {
        QUERY->add_mfun(QUERY,fn,result,name);
        for(auto param:params) QUERY->add_arg(QUERY,"string",param);
    };
    method(json_compact,"int","compact",{});
    method(json_save_gzip,"int","saveGzip",{"path"});
    method(json_load_gzip,"int","loadGzip",{"path"});
    method(json_size,"int","count",{});
    method(json_id,"string","idAt",{});
    QUERY->add_arg(QUERY,"int","index");
    method(json_field,"string","fieldAt",{"id"});
    QUERY->add_arg(QUERY,"int","index");
    method(json_embed_bytes,"int","embedBytes",{"id","kind"});
    QUERY->add_arg(QUERY,"int[]","bytes");
    method(json_byte_count,"int","byteCount",{"id"});
    method(json_read_bytes,"int","readBytes",{"id"});
    QUERY->add_arg(QUERY,"int[]","bytes");
    method(json_type,"string","kind",{"id"});
    method(json_mode,"string","mode",{"id"});
    method(json_path,"string","path",{"id"});
    method(json_node,"int","node",{"id","kind"});
    method(json_embed,"int","embedFile",{"id","kind","path"});
    method(json_embed_meta,"int","embedFile",{"id","kind","path","key","value"});
    method(json_reference,"int","reference",{"id","kind","relativePath"});
    method(json_embed_controls,"int","embedControlled",{"id","kind","path"});
    QUERY->add_arg(QUERY,"float[]","controls");
    method(json_extract,"int","extract",{"id","destination"});
    method(json_resolve,"string","resolve",{"id","root"});
    method(json_stage,"string","scratchPath",{"extension"});
    method(json_real,"float","realValue",{"id","key"});
    method(json_set_real,"int","setReal",{"id","key"});
    QUERY->add_arg(QUERY,"float","value");
    method(json_set,"int","setProperty",{"id","key","value"});
    method(json_meta,"string","property",{"id","key"});
    method(json_link,"int","link",{"id","role","target"});
    method(json_target,"string","target",{"id","role"});
    method(json_dump,"string","toJSON",{});
    method(json_parse,"int","fromJSON",{"json"});
    method(json_load,"int","load",{"path"});
    method(json_save,"int","save",{"path"});
    return QUERY->end_class(QUERY);
}
