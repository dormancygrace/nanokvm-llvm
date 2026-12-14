void vcopy32(unsigned *d, const unsigned *a) {
  __asm__ volatile(
      "th.vsetvli zero,zero,e32,m1\n\t"
      "th.vle.v v8,(%1)\n\t"
      "th.vadd.vi v8,v8,7\n\t"
      "th.vse.v v8,(%0)"
      : : "r"(d), "r"(a) : "memory", "v8");
}
int main(void) {
 unsigned a[5]={1,2,3,4,5},b[5]={0,0,0,0,17};
 vcopy32(b,a);
 return b[0]!=8 || b[1]!=9 || b[2]!=10 || b[3]!=11 || b[4]!=17;
}
