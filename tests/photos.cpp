#include <JPEGDEC.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
JPEGDEC decoder;
int pixels;
int block(JPEGDRAW *b){
 assert(b->x>=0&&b->y>=0&&b->x+b->iWidth<=800&&b->y+b->iHeight<=336);
 pixels+=b->iWidth*b->iHeight;
 return 1;
}
int main(int argc,char** argv){
 assert(argc==41);
 for(int i=1;i<argc;i++){
  std::ifstream in(argv[i],std::ios::binary);
  std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)),{});
  pixels=0;assert(data.size()<240000);
  assert(decoder.openRAM(data.data(),data.size(),block));
  assert(decoder.getWidth()==800&&decoder.getHeight()==336);
  assert(decoder.decode(0,0,0));decoder.close();assert(pixels==800*336);
 }
 puts("40 photos decoded");
}
