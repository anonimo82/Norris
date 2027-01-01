#include "core/embedded_font_decode.h"
#include "compressed_fonts.h"
#include <fstream>
#include <iostream>
#include <ft2build.h>
#include FT_FREETYPE_H
int main(){
 FT_Library lib{};
 if(FT_Init_FreeType(&lib)) return 1;
 auto check=[&](const char* name,const char* text,size_t size){
 auto data=chugl_font::decode(text,size);
 std::ifstream in(std::string("../baseline/src/vendor/cimgui/imgui/misc/fonts/")+name+".ttf",std::ios::binary);
 std::vector<unsigned char> ref((std::istreambuf_iterator<char>(in)),{});
 FT_Face face{};
 std::cout<<name<<" "<<data.size()<<" bytes, equal="<<(data==ref)<<std::endl;
 if(data.size()!=size || data!=ref || FT_New_Memory_Face(lib,data.data(),size,0,&face)) return false;
 bool ok=FT_Get_Char_Index(face,'A') && !FT_Set_Pixel_Sizes(face,0,32) && !FT_Load_Char(face,'A',FT_LOAD_RENDER) && face->glyph->bitmap.rows;
 FT_Done_Face(face);
 return ok && chugl_font::decode(text,size-1).empty();
 };
 bool ok=check("Cousine-Regular",cousine_regular_compressed_data_base85,43912);
 ok &=check("Karla-Regular",karla_regular_compressed_data_base85,16848);
 ok &=check("ProggyTiny",proggy_tiny_compressed_data_base85,35656);
 ok &=check("ProggyClean",proggy_clean_compressed_data_base85,41208);
 FT_Done_FreeType(lib);
 return ok?0:2;
}
