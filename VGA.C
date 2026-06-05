#include "GFX320.h"
#include "type.h"


static char *Vbuffer, *VTempo;

void main(void)
{ static int i,j,fic,ficlong;
  static unsigned char col;
  static int x,y;

  SetVGA256();

  Vbuffer=(char *)malloc(320*200);
  VTempo=(char *)malloc(320*200);
  VClrbuf(Vbuffer);  VClrbuf(VTempo);

  fic=open("map4.raw",O_RDONLY|O_BINARY);
  read(fic,Vbuffer,4);      // on saute l'entete (ouarf ouarf)
  read(fic,Vbuffer,320*200);      // on lit tout le fichier dans le buffer
  close(fic);

  for(i=0; i<256; i++) SetColor(i,0,0,0);

  Fadepalette(  0, 0, 0, 0,  82,24,53,44);
//  Fadepalette( 101,24,53,44, 128,63,63,63);


  i=5; j=3; x=0; y=0;
  do
  { x+=i;  if (x<-50 || x>=320+50) i=-i;
    y+=j;  if (y<-50 || y>=200+50) j=-j;
    Bump(Vbuffer,VTempo,x,y);
    WaitVbl();
//    SetColor(0,63,0,0);
//    SetColor(0,0,0,0);
    VSwpscr(VTempo);
  } while (!kbhit());
  SetMode(3);
}
