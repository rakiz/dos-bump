#include <fcntl.h>
#include "type.h"


void Fadepalette(int cstart, int r1, int g1, int b1,
                 int cend,   int r2, int g2, int b2)
{ static int i;
  int rval,gval,bval;

  for(i=cstart;  i<=cend; i++)
   { rval=i*(r2-r1+1) / (cend-cstart+1);
     gval=i*(g2-g1+1) / (cend-cstart+1);
     bval=i*(b2-b1+1) / (cend-cstart+1);
     SetColor(i,rval,gval,bval);
   }
}


