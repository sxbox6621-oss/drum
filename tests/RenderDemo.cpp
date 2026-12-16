#include "../src/DrumEngine.h"
#include "WaveIO.h"
#include <cstdio>
using namespace ajav;
int main(int argc,char**argv){std::filesystem::path dir=argc>1?argv[1]:"demo";std::filesystem::create_directories(dir);
 for(int k=0;k<3;k++){Engine e;e.prepare(44100);e.params.set(Kit,k/2.f);e.params.set(Groove,k==0?0:k==1?float(3)/8:float(6)/8);e.params.set(Tempo,k==2?.28f:.38f);e.params.set(Play,1);std::vector<float> L(512),R(512),data;double sum=0;float peak=0;int frames=44100*9;
  for(int n=0;n<frames;n+=512){if(n>=44100*7)e.params.set(Play,0);int m=std::min(512,frames-n);e.render(L.data(),R.data(),m);for(int i=0;i<m;i++){data.push_back(L[i]);data.push_back(R[i]);sum+=L[i]*L[i]+R[i]*R[i];peak=std::max(peak,std::max(std::abs(L[i]),std::abs(R[i])));}}
  std::string name=k==0?"maple-studio":k==1?"birch-punch":"vintage-club";writeWave(dir/(name+".wav"),data,44100,2);std::printf("%s RMS %.4f peak %.4f\n",name.c_str(),std::sqrt(sum/data.size()),peak);
 }
}
