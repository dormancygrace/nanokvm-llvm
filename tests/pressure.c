typedef unsigned char u8;
static u8 input[1024] __attribute__((aligned(128)));
static u8 output[1024] __attribute__((aligned(128)));
#define TEST(m) extern void test##m(u8 *,u8 *);
TEST(1) TEST(2) TEST(4) TEST(8)
int main(void) {
  void (*const fn[])(u8 *,u8 *)={test1,test2,test4,test8};
  for (unsigned k=0;k<4;k++) {
    unsigned m=1u<<k, size=(36/m+1)*16*m;
    for (unsigned i=0;i<1024;i++) {
      input[i]=(i*13u+(i>>5)*37u)^k;
      output[i]=0xad;
    }
    fn[k](input,output);
    for (unsigned i=0;i<1024;i++)
      if (output[i]!=(i<size?input[i]:0xad)) return k+1;
  }
  return 0;
}
