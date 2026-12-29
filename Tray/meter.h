#include <string.h>
static unsigned meterUsb(unsigned flags){unsigned u=(flags>>5)&3;return u==3?0:u;}
static int meterPower(unsigned flags){return flags&16?4:(flags&3);}
// HID API adds the zero report-ID byte.
static int parseMeter(const unsigned char *p, unsigned n){
 if(n!=9||p[0]||memcmp(p+1,"SXBT",4)||(p[5]!=1&&p[5]!=2))return -3;
 return p[6]<=100?p[6]:p[6]==254?-2:-1;
}
