#include <riscv_vector.h>
vint16m1_t bad(vint32m2_t w, unsigned rm) {
  return __riscv_vnclip_wx_i16m1(w, 1, rm, 4);
}
vuint16m2_t bad_field(vuint16m2x3_t x) {
  return __riscv_vget_v_u16m2x3_u16m2(x, 3);
}
vint32m1_t bad_frm(vfloat32m1_t x) {
  return __riscv_vfcvt_x_f_v_i32m1_rm(x, 5, 4);
}
