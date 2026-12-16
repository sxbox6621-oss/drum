#pragma once
#include <fstream>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <filesystem>
inline void write16(std::ostream& s,uint16_t v){char b[2]={char(v),char(v>>8)};s.write(b,2);}
inline void write32(std::ostream&s,uint32_t v){char b[4]={char(v),char(v>>8),char(v>>16),char(v>>24)};s.write(b,4);}
inline void writeWave(const std::filesystem::path& path,const std::vector<float>& data,uint32_t rate,uint16_t ch){
 std::ofstream s(path,std::ios::binary);uint32_t bytes=uint32_t(data.size()*2);s.write("RIFF",4);write32(s,36+bytes);s.write("WAVEfmt ",8);write32(s,16);write16(s,1);write16(s,ch);write32(s,rate);write32(s,rate*ch*2);write16(s,ch*2);write16(s,16);s.write("data",4);write32(s,bytes);
 for(float f:data)write16(s,uint16_t(int16_t(std::lround(std::clamp(f,-1.f,1.f)*32767))));
}
inline void fixture(const std::filesystem::path& path){std::vector<float> data(9600);for(size_t i=0;i<data.size();i++){float t=float(i)/48000;data[i]=.7f*std::sin(2*3.14159265f*135*t)*std::exp(-t*30);}writeWave(path,data,48000,1);}
