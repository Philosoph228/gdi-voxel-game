/*
 *  jrnd.h - A java.util.Random implementation for C
 *
 */

#ifndef JRND_H
#define JRND_H

#include <assert.h>

#define CJRND_MULTIPLIER  0x5DEECE66Dll
#define CJRND_ADDEND      0x0Bll
#define CJRND_MASK        (1ll << 48) - 1 

typedef struct _jrnd {
  long long _seed;
} jrnd_t;


long long _jrnd__initial_scramble(long long seed)
{
  return (seed ^ CJRND_MULTIPLIER) & CJRND_MASK;
}

void jrnd_init(jrnd_t* ctx, long long seed)
{
  ctx->_seed = _jrnd__initial_scramble(seed); 
}

int _jrnd__next(jrnd_t* ctx, int bits)
{
  ctx->_seed = (ctx->_seed * CJRND_MULTIPLIER + CJRND_ADDEND) & CJRND_MASK;
  return (int)(ctx->_seed >> (48 - bits));
}

int jrnd_next_int(jrnd_t* ctx)
{
  return _jrnd__next(ctx, 32);
}

int jrnd_next_int_within(jrnd_t* ctx, int n)
{
  assert(n > 0);

  if ((n & -n) == n)
  {
    return (int)((n * (long long)_jrnd__next(ctx, 31)) >> 31);
  }

  int bits, val;
  do {
    bits = _jrnd__next(ctx, 31);
    val = bits % n;
  } while (bits - val + (n-1) < 0);

  return val;
}

double jrnd_next_double(jrnd_t* ctx)
{
  return (((long long)(_jrnd__next(ctx, 26)) << 27) + _jrnd__next(ctx, 27))
    / (double)(1ll << 53);
}

#undef CJRND_MULTIPLIER
#undef CJRND_ADDEND
#undef CJRND_MASK

#endif  /* JRND_H */

