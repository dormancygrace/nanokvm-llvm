#include <riscv_vector.h>
vint16m1_t bad(vint32m2_t w, unsigned rm) {
  return __riscv_vnclip_wx_i16m1(w, 1, rm, 4);
}
