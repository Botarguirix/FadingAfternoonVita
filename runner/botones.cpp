// Botones de la Vita en los avisos. El juego solo trae los del mando de Xbox y las teclas; estos dibujos son propios.
#include "vm.h"
#include "gfx.h"
#include <cstring>
namespace botones {
enum { C=16, N=10 };                                            // casillas de 16x16; mismo orden que las filas 2..11 del juego
static uint8_t px[C*2][C*N][4];
static void p(int c,int x,int y,uint32_t k,int f=0){ if(x<0||y<0||x>=C||y>=C) return; auto* q=px[f*C+y][c*C+x]; q[0]=k>>16; q[1]=k>>8; q[2]=k; q[3]=255; }
static void dibujo(int c,int x,int y,const char* const* d,int n,uint32_t k,int f=0){ for(int j=0;j<n;j++) for(int i=0;d[j][i];i++) if(d[j][i]=='#') p(c,x+i,y+j,k,f); }
static const uint32_t BORDE=0x10131f,FONDO=0x2b3047,LUZ=0x4a5170,CLARO=0xf0f0e4;
static const char* const FIG[4][7]={
    {"#######","#.....#","#.....#","#.....#","#.....#","#.....#","#######"},
    {"#.....#",".#...#.","..#.#..","...#...","..#.#..",".#...#.","#.....#"},
    {"...#...","...#...","..#.#..","..#.#..",".#...#.",".#...#.","#######"},
    {"..###..",".#...#.","#.....#","#.....#","#.....#",".#...#.","..###.."}};
static const uint32_t COL[4]={0xf09cc8,0x8cb4f4,0x68d8b0,0xf47878};
static void letras(int c,int x,int y,const char* t){ static const struct{ char l; const char* d[5]; } A[]={{'S',{"###","#..","###","..#","###"}},{'E',{"###","#..","##.","#..","###"}},{'L',{"#..","#..","#..","#..","###"}},{'T',{"###",".#.",".#.",".#.",".#."}},{'A',{"###","#.#","###","#.#","#.#"}},{'R',{"##.","#.#","##.","#.#","#.#"}},{'2',{"###","..#","###","#..","###"}}}; for(;*t;t++,x+=4) for(auto& a:A) if(a.l==*t) dibujo(c,x,y,a.d,5,CLARO); }
int lamina(){ static int t=-1; if(t>=0) return t; memset(px,0,sizeof px);
    for(int c=0;c<4;c++){ for(int y=0;y<C;y++) for(int x=0;x<C;x++){ int dx=2*x-14,dy=2*y-15,r=dx*dx+dy*dy; if(r<=230) p(c,x,y,r>170?BORDE:y<3?LUZ:FONDO); } dibujo(c,4,4,FIG[c],7,COL[c]); dibujo(c,0,0,FIG[c],7,0xffffff,1); }
    for(int c=4;c<N;c++){ int y0=c<6?4:3,y1=c<6?12:13; for(int y=y0;y<=y1;y++) for(int x=0;x<15;x++){ bool esq=(x==0||x==14)&&(y==y0||y==y1); if(!esq) p(c,x,y,x==0||x==14||y==y0||y==y1?BORDE:y==y0+1?LUZ:FONDO); } }
    letras(4,2,6,"SEL"); letras(5,2,6,"STA"); letras(6,4,6,"L2"); letras(7,4,6,"R2"); letras(8,6,6,"L"); letras(9,6,6,"R");
    t=gfx::nueva(C*N,C*2,&px[0][0][0]); return t; }
// ¿Este trozo de la lamina del juego es un boton? Da su casilla o -1
int cual(const std::string& n,double l,double t){ if(n.compare(0,11,"sp_buttons_")||(l!=5*C&&l!=7*C)) return -1; int f=(int)(t/C); return f>=2&&f<2+N?f-2:-1; }
// Nombre para los textos: las cuatro figuras son letras propias (U+E001..E004) que cada fuente dibuja con la lamina
static bool nombre(const Val&,Val* a,int n,int,Val& r){ if(n<1||!a[0].esNum()) return false; switch((int)a[0].num()){ case 32771: r=Val("\xee\x80\x81"); break; case 32769: r=Val("\xee\x80\x82"); break; case 32772: r=Val("\xee\x80\x83"); break; case 32770: r=Val("\xee\x80\x84"); break; case 32773: r=Val("L"); break; case 32774: r=Val("R"); break; case 32775: r=Val("L2"); break; case 32776: r=Val("R2"); break; default: return false; } return true; }
// La Vita no tiene teclado: el juego empieza sabiendo que se juega con mando
static bool conMando(const Val& yo,Val*,int,int,Val&){ static const int i=R.id("playing_with_gamepad"); if(Obj* o=yo.obj()) o->v[i]=Val(1.0); return false; }
void pon(){ static const struct{ const char* n; Atajo f; } T[]={{"gml_Script_show_gamepad_button",nombre},{"gml_Object_obj_stats_10_Step_0",conMando}}; for(auto& t:T) for(size_t i=0;i<R.D.cod.size();i++) if(R.D.cod[i].n==t.n) R.ataj[i]=t.f; }
}
