void add32(unsigned *,const unsigned *,const unsigned *,unsigned long);
void xor8(unsigned char *,const unsigned char *,unsigned long,unsigned char);
void mix16(unsigned short *,const unsigned short *,const unsigned short *,unsigned long);
int main(void){
 unsigned x[65],y[65],z[65];
 unsigned short a[65],b[65],c[65];
 unsigned char j[65],k[65];
 for(int i=0;i<65;i++){x[i]=0x12345678u*i; y[i]=0xaca56789*i; a[i]=x[i]; b[i]=y[i]; j[i]=x[i];}
 add32(z,x,y,65); mix16(c,a,b,65); xor8(k,j,65,198);
 for(int i=0;i<65;i++)if(z[i]!=x[i]+y[i]||c[i]!=(unsigned short)((a[i]^b[i])+17)||k[i]!=(j[i]^198))return 1;
 return 0;
}
