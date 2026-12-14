void f32(float *d, const float *s, unsigned n) {
  for (unsigned i=0; i<n; ++i) d[i]=s[i]*3.0f;
}
void i64(unsigned long *d, const unsigned long *s, unsigned n) {
  for (unsigned i=0; i<n; ++i) d[i]=s[i]^5;
}
