#include <fcntl.h>
#include "type.h"

int readGIF(byte *nomfic,byte *dest,byte *pal)
{

struct {
        byte    sign[3];        // signature GIF
        byte    nuver[3];       // numero de version
        struct {
                word    xscr;   // largeur de l'ecran
                word    yscr;   // hauteur de l'ecran
                byte    resflag;        // indicateur de resolution
                byte    coulfond;       // couleur de fond
                byte    par;            // pixel aspect ratio
               } LSDB;          //
        byte    GCM[768];       // Global color map (la palette kwa !)
        struct {
                byte    ish;    // image separator header ',' (2Ch)
                word    xabs;   // abscisse x du coin sup gauche
                word    yabs;   // abscisse y du coin sup gauche
                word    imlar;  // largeur de l'image
                word    imhau;  // hauteur de l'image
                byte    flag;   // one morreuuu flageuuu
               } IDB;           // image descriptor block
       } GIFHeader; 

        int fic,ficlong;
        char *buf;

        if((fic=open(nomfic,O_RDONLY|O_BINARY))==-1)   //si impossible d'ouvrir le fichier
          return(-1);                                                                                     // retourne -1

        ficlong=filelength(fic);                                                    // recupere la longueur du fichier

        buf=(byte*)malloc(ficlong);

        read(fic,&GIFHeader,791);
        read(fic,buf,ficlong-791);
        adaptpal(GIFHeader.GCM);
        setallpal(GIFHeader.GCM);

        lisgif(buf+1,dest);

        close(fic);
        free(buf);
        return(0);
}

void adaptpal(byte *pal)
{
  register word i=0;

  for(i=0;i<256;i++)
  {
        *pal=*pal>>2;
        *(pal+1)=*(pal+1)>>2;
        *(pal+2)=*(pal+2)>>2;
        pal+=3;
  }
}

void setallpal(byte *pal)
{
  register WORD i=0;

  for(i=0;i<256;i++)
  {
         outp(0x3c8,i);
         outp(0x3c9,*pal);
         outp(0x3c9,*(pal+1));
         outp(0x3c9,*(pal+2));
	 pal+=3;
  }
}

int readPCX(char *nomfic, char *adres,byte *pal)
{
	/*		entree : *nomfic : path du fichier PCX a lire
                                 *adres  : adresse far memoire ou le fichier va etre decomp
                                 *pal    : structure recevant la palette couleur

			sortie :	0 si tout c'est bien passe
                                        -1 si il y a une erreur a l'ouverture de fichier
                                        -2 si il y a une erreur a la decompression de la palette
                                        -3 si il y a erreur a l'allocation memoire pour la decomp
	*/

	struct PCXheader {
                byte sign;                      // signature du format 0ah
                byte version;     // version du fichier PCX
                byte typcomp;     // avec compression RLE (1) ou sans (0 et ca fait chier)
                byte bpp;                       // bits par pixel
                word xcoorh;            // coordonnees x,y du pt haut gauche de l'image
                word ycoorh;
                word xcoorb;            // coordonnees x,y du pt bas droite
                word ycoorb;
                word xres;                      // resolution horizontal en dpi
                word yres;                      // resolution vertical en dpi
                byte pal16[48];         // 16 premiere couleurs de la palette
                byte reserve;     // reserve
                byte nplan;                     // nb de plan (1 seul en 256 coul)
                word xbyte;                     // nombre d'octets par lignes d'images
                word typal;                     // type de palette 1=couleur ou n/b
                byte reserve2[58];// reserve
	} headPCX;

        word i,rep;                 // compteur pour le buffer
        int dim,ficlong;
        char octet;
        word segp;                           // longueur du fichier a lire
        int fic;                             // handle du fichier a ouvrir
        byte pipo;
        char *point;        // alias de adres
        char *buf;

        point=adres;
        if((fic=open(nomfic,O_RDONLY|O_BINARY))==-1)   //si impossible d'ouvrir le fichier
          return(-1);                                                                                     // retourne -1

        ficlong=filelength(fic);                                                    // recupere la longueur du fichier

        buf=(char*)malloc(ficlong);

        read(fic,&headPCX,128);                                                         // lit l'entete
        read(fic,buf,ficlong-128);

        dim=(headPCX.xcoorb+1)*(headPCX.ycoorb+1);          // calcul la dimension de l'image
        
	while(dim)
	{
                octet=*(buf++);

		if(octet>191)
		{
			rep=octet-192;
                        octet=*(buf++);

			for(i=0;i<rep;i++)
			{
			  *(point++)=octet;
			  dim--;
                        }
		}
		else
		{
			*(point++)=octet;
			dim--;
		}
	}
        octet=*(buf++);

        if(octet!=0x0C) return(-2);     //erreur de decompression palette

	for(i=0;i<768;i++)
	{
                pal[i]=*(buf++);
		pal[i]>>=2;
        } 
	close(fic);
        free(buf);
        return(0);
}

