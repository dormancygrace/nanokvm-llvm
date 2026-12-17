// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
enum : unsigned {
  SetVL = 1,
  ReadVL = 2,
  Sat = 4,
  Round = 8,
  Mask = 16,
  ZeroMask = 32,
  Self = 64,
  Zero = 128,
  MinusOne = 256,
  Invert = 512,
  Accumulator = 1024,
  ScalarMove = 2048
};
struct Recipe {
  unsigned Pseudo, Real, Mode;
  int AVL, Old;
  unsigned Flags, Arity, Count, Order[9];
};
static constexpr Recipe Recipes[] = {
#include "XTVRecipes.inc"
};
