#include <JPEGDEC.h>
#include <fstream>
#include <vector>
#include <cassert>
#include <cstdio>
JPEGDEC dec;
int total;
int draw(JPEGDRAW *b) {
  assert(b->x >= 0 && b->y >= 0 && b->x + b->iWidth <= 400 && b->y + b->iHeight <= 168);
  total += b->iWidth * b->iHeight;
  return 1;
}
int main(int argc, char **argv) {
  int frames = 0;
  for (int i = 1; i < argc; i++) {
    std::ifstream file(argv[i], std::ios::binary);
    file.seekg(4);
    unsigned n;
    while (file.read((char *)&n, 4)) {
      std::vector<unsigned char> b(n);
      file.read((char *)b.data(), n);
      total = 0;
      assert(dec.openFLASH(b.data(), n, draw));
      assert(dec.decode(0, 0, 0));
      dec.close();
      assert(total == 400 * 168);
      frames++;
    }
  }
  printf("%d JPEGDEC frames passed\n", frames);
}
