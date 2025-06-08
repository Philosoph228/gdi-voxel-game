#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "jrnd.h"


#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "jrnd.h"

int permutations[512];

double xCoord;
double yCoord;
double zCoord;

void init_perlin_noise();
double generate_noise(double x, double y, double z);
void init_perlin_noise();
double lerp(double t, double a, double b);
double generate_noise(double x, double y, double z);
double fade(double t);
double noise(double x, double y, double z);
void load_permutations(jrnd_t* randctx);
double grad(int hash, double x, double y, double z)
{
    int h = hash & 15;
    double u = h < 8 ? x : y,
        v = h < 4 ? y : h == 12 || h == 14 ? x : z;
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

int permutations[512];

double xCoord;
double yCoord;
double zCoord;

void init_perlin_noise();
double generate_noise(double x, double y, double z);



void init_perlin_noise()
{
  jrnd_t randctx;
  jrnd_init(&randctx, 25565);

  xCoord = jrnd_next_double(&randctx) * 256.0;
  yCoord = jrnd_next_double(&randctx) * 256.0;
  zCoord = jrnd_next_double(&randctx) * 256.0;
  
  for (size_t i = 0; i < 256; i++)
  {
    permutations[i] = i;
  }
  
  for (size_t j = 0; j < 256; j++)
  {
    int k = jrnd_next_int_within(&randctx, 256 - j) + j;
    int l = permutations[j];
    permutations[j] = permutations[k];
    permutations[k] = l;
    permutations[j + 256] = permutations[j];
  }
}


double lerp(double t, double a, double b)
{
    return a + t * (b - a);
}


double generate_noise(double x, double y, double z)
{
  double dx = x + xCoord;
  double dy = y + yCoord;
  double dz = z + zCoord;
  
  int ix = (int)dx;
  int iy = (int)dy;
  int iz = (int)dz;
  
  if (dx < (double)ix)
  {
    ix--;
  }
  
  if (dy < (double)iy)
  {
    iy--;
  }
  
  if (dz < (double)iz)
  {
    iz--;
  }
  
  int bix = ix & 0xFF;
  int biy = iy & 0xFF;
  int biz = iz & 0xFF;
  
  dx -= ix;
  dy -= iy;
  dz -= iz;
  
  double wix = dx * dx * dx * (dx * (dx * 6.0 - 15.0) + 10.0);
  double wiy = dy * dy * dy * (dy * (dy * 6.0 - 15.0) + 10.0);
  double wiz = dz * dz * dz * (dz * (dz * 6.0 - 15.0) + 10.0);
  
  int p1 = permutations[bix] + biy;
  int p2 = permutations[p1] + biz;
  int p3 = permutations[p1 + 1] + biz;
  int p4 = permutations[bix + 1] + biy;
  int p5 = permutations[p4] + biz;
  int p6 = permutations[p4 + 1] + biz;
  
  return lerp(wiz,
    lerp(wiy,
      lerp(wix,
        grad(permutations[p2], dx, dy, dz),
        grad(permutations[p5], dx - 1.0, dy, dz)
      ),
      lerp(wix,
        grad(permutations[p3], dx, dy - 1.0, dz),
        grad(permutations[p6], dx - 1.0, dy - 1.0, dz)
      )
    ),
    lerp(wiy,
      lerp(wix,
        grad(permutations[p2 + 1], dx, dy, dz - 1.0),
        grad(permutations[p5 + 1], dx - 1.0, dy, dz - 1.0)
      ),
      lerp(wix,
        grad(permutations[p3 + 1], dx, dy - 1.0, dz - 1.0),
        grad(permutations[p6 + 1], dx - 1.0, dy - 1.0, dz - 1.0)
      )
    )
  );
  
}

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "jrnd.h"

int p[512];

double fade(double t)
{
    return t * t * t * (t * (t * 6 - 15) + 10);
}

double noise(double x, double y, double z)
{
    int ix = (int)floor(x) & 255,
        iy = (int)floor(y) & 255,
        iz = (int)floor(z) & 255;

    x -= floor(x);
    y -= floor(y);
    z -= floor(z);

    double u = fade(x),
        v = fade(y),
        w = fade(z);

    int  a = p[ix] + iy;
    int aa = p[a] + iz;
    int ab = p[a + 1] + iz;
    int  b = p[ix + 1] + iy;
    int ba = p[b] + iz;
    int bb = p[b + 1] + iz;

    return lerp(w,
        lerp(v,
            lerp(u,
                grad(p[aa], x, y, z),
                grad(p[ba], x - 1, y, z)),
            lerp(u,
                grad(p[ab], x, y - 1, z),
                grad(p[bb], x - 1, y - 1, z))
        ),
        lerp(v,
            lerp(u,
                grad(p[aa + 1], x, y, z - 1),
                grad(p[ba + 1], x - 1, y, z - 1)),
            lerp(u,
                grad(p[ab + 1], x, y - 1, z - 1),
                grad(p[bb + 1], x - 1, y - 1, z - 1))));
}

void load_permutations(jrnd_t* randctx)
{
    for (int i = 0; i < 256; i++)
    {
        p[i] = i;
    }

    for (size_t i = 0; i < 256; i++)
    {
        int k = jrnd_next_int_within(randctx, 256 - i) + i;
        int l = p[i];
        p[i] = p[k];
        p[k] = l;
        p[i + 256] = p[i];
    }
}
