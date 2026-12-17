// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
enum : unsigned { SetVL = 1, ReadVL = 2 };
struct Recipe {
  unsigned Pseudo, Real, Mode;
  int AVL, Old;
  unsigned Flags, Arity, Count, Order[9];
};
static constexpr Recipe Recipes[] = {
#include "XTVRecipes.inc"
};
