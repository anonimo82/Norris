#pragma once
#include "../file_compat.h"
#include <glib.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string_view>
#include <zlib.h>
#include <memory>
#include <stdexcept>
#include <string>

namespace mediajson {
namespace fs = std::filesystem;
using std::string;
using Fields = std::map<string,string>;
using Resources = std::map<string,Fields>;
constexpr size_t limit = 256 * 1024 * 1024;
constexpr size_t maxItems = 4096;
constexpr size_t maxFields = 65536;
constexpr auto schema = "tgp.media/1";
constexpr auto sharedSchema = "tgp.media/1+shared";

inline void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid media archive");
}
inline bool valid(const string &s) {
    return s.find('\0') == string::npos && g_utf8_validate(s.data(),s.size(),nullptr);
}
inline bool name(const string &s) {
    return !s.empty() && s.size() <= 256 && valid(s);
}
inline bool relative(const string &s) {
    if(s.empty() || !valid(s) || s.find_first_of("\\:") != string::npos) return false;
    auto p = fs::u8path(s);
    if(p.has_root_path() || !p.has_filename()) return false;
    for(const auto &part : p) if(part == ".." || part == ".") return false;
    return true;
}
inline string readFile(const string &path, size_t cap) {
    require(valid(path) && fs::is_regular_file(fs::path(path)));
    std::ifstream file(path,std::ios::binary | std::ios::ate);
    auto n = file.tellg();
    require(n >= 0 && static_cast<size_t>(n) <= cap);
    string data(static_cast<size_t>(n),'\0');
    file.seekg(0);
    require(bool(file.read(data.data(),n)));
    return data;
}
inline bool create(const string &path, const string &data) {
    if(!valid(path)) return false;
    auto file = mediaio::openNew(path.c_str());
    if(!file) return false;
    bool ok = std::fwrite(data.data(),1,data.size(),file) == data.size();
    if(std::fclose(file) != 0 || !ok) {
        std::remove(path.c_str());
        return false;
    }
    return true;
}
inline string encode(const string &data) {
    std::unique_ptr<gchar,decltype(&g_free)> p(
        g_base64_encode(reinterpret_cast<const guchar *>(data.data()),data.size()),g_free);
    require(p != nullptr);
    return p.get();
}
inline string decode(const string &s) {
    if(s.empty()) return {};
    require(s.size()%4 == 0);
    gsize n = 0;
    std::unique_ptr<guchar,decltype(&g_free)> p(g_base64_decode(s.c_str(),&n),g_free);
    require(p != nullptr);
    string data(reinterpret_cast<const char *>(p.get()),n);
    // GLib skips non-alphabet characters. Require canonical padding and bits.
    require(encode(data) == s);
    return data;
}

// Version 1 uses only objects and UTF-8 strings. The grammar has fixed depth.
class Reader {
    const string &s;
    size_t i = 0, fields = 0;
    void spaces() {
        while(i<s.size() && (s[i]==' ' || s[i]=='\t' || s[i]=='\n' || s[i]=='\r')) ++i;
    }
    bool take(char c) {
        spaces();
        if(i==s.size() || s[i]!=c) return false;
        ++i;
        return true;
    }
    unsigned hex4() {
        unsigned n = 0;
        for(int j=0;j<4;++j) {
            int v = g_ascii_xdigit_value(s.at(i++));
            require(v>=0);
            n = n*16 + v;
        }
        return n;
    }
    string text() {
        require(take('"'));
        string out;
        for(;;) {
            unsigned char c = s.at(i++);
            require(c >= 32);
            if(c=='"') return out;
            if(c!='\\') { out += c; continue; }
            char esc = s.at(i++);
            switch(esc) {
            case '"': case '/': case '\\': out += esc; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {
                unsigned cp = hex4();
                if(cp>=0xd800 && cp<=0xdbff) {
                    require(s.at(i++)=='\\' && s.at(i++)=='u');
                    unsigned lo = hex4();
                    require(lo>=0xdc00 && lo<=0xdfff);
                    cp = 0x10000 + (cp-0xd800)*1024 + lo-0xdc00;
                }
                require(cp && g_unichar_validate(cp));
                char buf[6];
                out.append(buf,g_unichar_to_utf8(cp,buf));
                break;
            }
            default: require(false);
            }
        }
    }
    template<class F> void object(F member) {
        require(take('{'));
        if(take('}')) return;
        do {
            auto key = text();
            require(take(':'));
            member(key);
        } while(take(','));
        require(take('}'));
    }
public:
    explicit Reader(const string &input): s(input) {}
    Resources parse() {
        require(s.size()<=limit && valid(s));
        Resources result;
        bool version = false, items = false, shared = false;
        object([&](const string &key) {
            if(key=="schema") {
                auto label = text();
                shared = label==sharedSchema;
                require(!version && (label==schema || shared));
                version = true;
                return;
            }
            require(key=="resources" && !items);
            items = true;
            object([&](const string &id) {
                require(name(id) && result.size()<maxItems && !result.count(id));
                auto &record = result[id];
                object([&](const string &field) {
                    require(++fields<=maxFields && !record.count(field));
                    auto value = text();
                    if(field=="type") require(name(value));
                    else if(field=="path") require(relative(value));
                    else if(field=="base64") decode(value);
                    else if(field=="shared") require(name(value));
                    else {
                        require((field.compare(0,5,"meta.")==0 || field.compare(0,5,"link.")==0)
                                && name(field.substr(5)));
                    }
                    record.emplace(field,std::move(value));
                });
                require(record.count("type") && record.count("base64")+record.count("path")+record.count("shared")<=1);
            });
        });
        spaces(); require(version && items && i==s.size());
        for(const auto &item:result) for(const auto &f:item.second)
            if(f.first.compare(0,5,"link.")==0) require(result.count(f.second));
            else if(f.first=="shared") require(shared && result.at(f.second).count("base64"));
        return result;
    }
};

inline void quote(string &out,const string &s) {
    constexpr char digits[] = "0123456789abcdef";
    out += '"';
    for(unsigned char c:s) {
        if(c<32) {
            out += "\\u00";
            out += digits[c>>4];
            out += digits[c&15];
        } else {
            if(c=='"' || c=='\\') out += '\\';
            out += c;
        }
    }
    out += '"';
}

class Archive {
    Resources records;
    size_t fields = 0, bytes = 0;
    fs::path directory, scratch;
    static size_t cost(const string &s) {
        size_t n = 0;
        for(unsigned char c:s) n += c<32 ? 6 : (c=='"' || c=='\\' ? 2 : 1);
        return n;
    }
    static size_t fieldCost(const string &k,const string &v) {
        return cost(k)+cost(v)+6;
    }
    void cleanup() {
        std::error_code ec;
        if(!scratch.empty()) fs::remove(scratch,ec);
        if(!directory.empty()) {
            fs::remove(directory/"model",ec);
            fs::remove(directory,ec);
        }
        scratch.clear();
        directory.clear();
    }
public:
    ~Archive() { try { cleanup(); } catch(...) {} }
    string stage(const string &suffix) {
        require(!suffix.empty() && suffix.size()<=16);
        for(char c:suffix) require(g_ascii_isalnum(c));
        cleanup();
        std::unique_ptr<gchar,decltype(&g_free)> dir(g_dir_make_tmp("tgp-json-XXXXXX",nullptr),g_free);
        require(dir!=nullptr);
        directory = fs::u8path(dir.get());
        // Model3D creates its own output directory for exports.
        scratch = suffix=="modelExport" ? directory/"model"/"asset.glb" : directory/("asset."+suffix);
        return scratch.string();
    }
    size_t size() const { return records.size(); }
    string id(size_t n) const {
        require(n<records.size());
        return std::next(records.begin(),n)->first;
    }
    const string &get(const string &id,const string &key) const {
        const auto &item = records.at(id);
        if(key=="base64" && item.count("shared")) return records.at(item.at("shared")).at(key);
        return item.at(key);
    }
    string fieldAt(const string &id,size_t n) const {
        const auto &item = records.at(id);
        require(n<item.size());
        return std::next(item.begin(),n)->first;
    }
    bool add(const string &id,const string &type,const string &field={},const string &source={},
             const string &key={},const string &value={},const Fields &controls={}) {
        require(name(id) && name(type) && records.size()<maxItems && !records.count(id));
        Fields item{{"type",type}};
        if(field=="base64") item[field] = encode(readFile(source,limit*3/4));
        if(field=="bytes") item["base64"] = encode(source);
        if(field=="path") {
            require(relative(source));
            item[field] = source;
        }
        if(!key.empty()) {
            require(name(key) && value.size()<=limit && valid(value));
            item["meta."+key] = value;
        }
        for(const auto &control:controls) item["meta."+control.first]=control.second;
        size_t n = cost(id)+6;
        for(const auto &f:item) n += fieldCost(f.first,f.second);
        require(bytes+n+64<=limit && fields+item.size()<=maxFields);
        auto count = item.size();
        records.emplace(id,std::move(item));
        fields += count;
        bytes += n;
        return true;
    }
    bool set(const string &id,const string &prefix,const string &key,const string &value) {
        require(name(key) && value.size()<=limit && valid(value));
        if(prefix=="link.") require(records.count(value));
        auto &item = records.at(id);
        auto k = prefix+key;
        auto found = item.find(k);
        bool fresh = found==item.end();
        size_t n = bytes + fieldCost(k,value) - (fresh ? 0 : fieldCost(k,found->second));
        require(n+64<=limit && fields+fresh<=maxFields);
        item.insert_or_assign(k,value);
        fields += fresh;
        bytes = n;
        return true;
    }
    // Keep distinct resource IDs and metadata. Only the binary value is shared.
    bool compact() {
        std::map<std::string_view,string> owners;
        // A later insertion can sort before an existing owner. Keep referenced
        // payloads in place so repeated compaction never creates alias chains.
        std::set<string> pinned;
        for(const auto &item:records) {
            auto alias = item.second.find("shared");
            if(alias==item.second.end()) continue;
            const auto &owner = alias->second;
            pinned.insert(owner);
            owners.emplace(records.at(owner).at("base64"),owner);
        }
        for(auto &item:records) {
            auto &fields = item.second;
            auto payload = fields.find("base64");
            if(payload==fields.end() || pinned.count(item.first)) continue;
            auto entry = owners.emplace(payload->second,item.first);
            if(entry.second) continue;
            auto &owner = entry.first->second;
            auto oldSize = fieldCost("base64",payload->second);
            auto newSize = fieldCost("shared",owner);
            if(oldSize<=newSize) continue;
            fields.emplace("shared",owner);
            fields.erase(payload);
            bytes -= oldSize-newSize;
        }
        return true;
    }
    string dump() const {
        string out = "{\"schema\":\"";
        bool shared = false;
        for(const auto &item:records) if(item.second.count("shared")) { shared=true; break; }
        out.reserve(bytes+64);
        out += shared ? sharedSchema : schema;
        out += "\",\"resources\":{";
        for(const auto &item:records) {
            if(out.back()!='{') out += ',';
            quote(out,item.first);
            out += ":{";
            for(const auto &f:item.second) {
                if(out.back()!='{') out += ',';
                quote(out,f.first);
                out += ':';
                quote(out,f.second);
            }
            out += '}';
        }
        return out+"}}";
    }
    bool parse(const string &input) {
        auto next = Reader(input).parse();
        size_t count = 0, total = 0;
        for(const auto &item:next) {
            total += cost(item.first)+6;
            count += item.second.size();
            for(const auto &f:item.second) total += fieldCost(f.first,f.second);
        }
        require(total+64<=limit);
        records.swap(next);
        bytes = total;
        fields = count;
        return true;
    }
    string mode(const string &id) const {
        const auto &item = records.at(id);
        return item.count("path") ? "REFERENCE" : (item.count("base64") || item.count("shared")) ? "EMBEDDED" : "NODE";
    }
    bool saveGzip(const string &path) const {
        auto document = dump();
        z_stream stream{};
        require(deflateInit2(&stream,Z_DEFAULT_COMPRESSION,Z_DEFLATED,MAX_WBITS+16,8,Z_DEFAULT_STRATEGY)==Z_OK);
        auto guard = std::unique_ptr<z_stream,decltype(&deflateEnd)>(&stream,deflateEnd);
        string compressed(deflateBound(&stream,document.size()),'\0');
        stream.next_in = reinterpret_cast<Bytef *>(document.data());
        stream.avail_in = document.size();
        stream.next_out = reinterpret_cast<Bytef *>(compressed.data());
        stream.avail_out = compressed.size();
        require(deflate(&stream,Z_FINISH)==Z_STREAM_END);
        compressed.resize(stream.total_out);
        return create(path,compressed);
    }
    bool loadGzip(const string &path) {
        auto compressed = readFile(path,limit+limit/100+1024);
        z_stream stream{};
        require(inflateInit2(&stream,MAX_WBITS+16)==Z_OK);
        auto guard = std::unique_ptr<z_stream,decltype(&inflateEnd)>(&stream,inflateEnd);
        stream.next_in = reinterpret_cast<Bytef *>(compressed.data());
        stream.avail_in = compressed.size();
        string document;
        unsigned char buffer[32768];
        int status;
        do {
            stream.next_out = buffer;
            stream.avail_out = sizeof(buffer);
            status = inflate(&stream,Z_NO_FLUSH);
            require((status==Z_OK || status==Z_STREAM_END) && stream.total_out<=limit);
            document.append(reinterpret_cast<const char *>(buffer),sizeof(buffer)-stream.avail_out);
        } while(status!=Z_STREAM_END);
        require(!stream.avail_in);
        return parse(document);
    }
    string resolve(const string &id,const string &root) const {
        require(!root.empty() && valid(root) && fs::is_directory(root));
        auto base = fs::canonical(root);
        auto path = fs::canonical(base/fs::u8path(get(id,"path")));
        auto rel = path.lexically_relative(base);
        require(!rel.empty() && *rel.begin()!=".." && fs::is_regular_file(path));
        return path.string();
    }
};
}
