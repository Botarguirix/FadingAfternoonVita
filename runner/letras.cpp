// Letras elegibles (menu del port): la del juego, las que viajan en el VPK y las .ttf de ux0:data/fading/fuentes/.
// Solo cambia el dibujo de cada letra: avances y medidas siguen siendo los de la original, asi que ningun texto se mueve.
#include "letras.h"
#include "gfx.h"
#include "../comun/plat.h"
#include "../terceros/stb_truetype.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>
namespace letras {
static const char* FIJAS[]={"Audiowide","Bitcount_Double","Handjet","Jersey_10","Jersey_15","Micro_5","Orbitron","Pixelify_Sans","Press_Start_2P","Quantico","Share_Tech_Mono","Silkscreen","Tiny5","VT323","Workbench"};
struct Una{ std::string nombre,ruta; };
static std::vector<Una>& todas(){ static std::vector<Una> v; if(v.empty()){ v.push_back({"Original",""}); for(const char* n:FIJAS) v.push_back({n,plat::recurso((std::string("fuentes/")+n+".ttf").c_str())}); std::string dir=plat::guardado("fuentes"); auto l=plat::lista(dir); std::sort(l.begin(),l.end()); for(auto& f:l) if(f.size()>4&&(f.compare(f.size()-4,4,".ttf")==0||f.compare(f.size()-4,4,".TTF")==0)) v.push_back({f.substr(0,f.size()-4),dir+"/"+f}); } return v; }
int cuantas(){ return (int)todas().size(); }
std::string nombre(int i){ auto& v=todas(); if(i<0||i>=(int)v.size()) i=0; std::string n=v[i].nombre; std::replace(n.begin(),n.end(),'_',' '); return n; }
static int elegida=0;
struct Hoja{ int tex=-1; std::map<int,Gl> g; };
static std::map<int,Hoja> hojas;   // una por cada letra del juego
static std::vector<uint8_t> ttf; static stbtt_fontinfo info; static bool bien=false;
static void suelta(){ for(auto& h:hojas) if(h.second.tex>=0) gfx::borrar(h.second.tex); hojas.clear(); }
void elige(int i){ if(i<0||i>=cuantas()) i=0; if(i==elegida) return; suelta(); elegida=i; bien=false; ttf.clear(); if(!i) return;
    plat::Fich* f=plat::abreF(todas()[i].ruta.c_str(),"rb"); if(f){ plat::vaF(f,0,SEEK_END); long n=plat::dondeF(f); plat::vaF(f,0,SEEK_SET); if(n>0&&n<=2*1024*1024){ ttf.resize((size_t)n); if(plat::leeF(ttf.data(),1,(size_t)n,f)!=(size_t)n) ttf.clear(); } plat::cierraF(f); }
    const int of=ttf.empty()?-1:stbtt_GetFontOffsetForIndex(ttf.data(),0); bien=of>=0&&stbtt_InitFont(&info,ttf.data(),of); if(!bien) plat::registro("[letras] no pude leer %s\n",todas()[i].ruta.c_str()); }
// Hoja de la letra elegida a la medida de una del juego: mayusculas de la misma altura, a 4 veces la resolucion del juego
static Hoja& hoja(int fuente,const std::unordered_map<int,Gl>& orig){ auto it=hojas.find(fuente); if(it!=hojas.end()) return it->second; Hoja& h=hojas[fuente];
    auto H=orig.find('H'); if(H==orig.end()||H->second.h<=0) return h; const double alto=H->second.h,base=H->second.oy+alto;
    int x0,y0,x1,y1; if(!stbtt_GetCodepointBox(&info,'H',&x0,&y0,&x1,&y1)||y1<=0) return h; const float esc=(float)(alto*4/y1);
    const int W=1024,A=1024; std::vector<uint8_t> px(W*A*4,0); int cx=1,cy=1,fila=0; std::vector<std::pair<int,Gl>> puestas;
    std::vector<int> cods; for(auto& z:orig) if(z.first<0x500||(z.first>=0x2010&&z.first<0x2030)) cods.push_back(z.first); std::sort(cods.begin(),cods.end());
    for(int c:cods){ const Gl& o=orig.at(c); if(o.tex<0||o.w<=0||o.h<=0) continue; const int gi=stbtt_FindGlyphIndex(&info,c); if(!gi) continue; int bw,bh,bx,by; uint8_t* m=stbtt_GetGlyphBitmap(&info,esc,esc,gi,&bw,&bh,&bx,&by); if(!m) continue;
        if(cx+bw+1>W){ cx=1; cy+=fila+1; fila=0; } if(cy+bh+1<=A&&bw<W-2){ for(int y=0;y<bh;y++) for(int x=0;x<bw;x++){ uint8_t* p=&px[((size_t)(cy+y)*W+cx+x)*4]; p[0]=p[1]=p[2]=255; p[3]=m[y*bw+x]; }
            const double libre=std::max(1.,o.av-1),dw=std::min(bw/4.,libre); Gl g{(double)cx,(double)cy,(double)bw,(double)bh,o.av,std::max(0.,(o.av-1-dw)/2),base+by/4.,0,dw,bh/4.}; puestas.push_back({c,g}); cx+=bw+1; fila=std::max(fila,bh); }
        stbtt_FreeBitmap(m,nullptr); }
    if(!puestas.empty()){ h.tex=gfx::nueva(W,A,px.data()); for(auto& z:puestas){ z.second.tex=h.tex; h.g[z.first]=z.second; } } return h; }
const Gl* cambia(int fuente,int c,const std::unordered_map<int,Gl>& orig){ if(!bien) return nullptr; Hoja& h=hoja(fuente,orig); auto i=h.g.find(c); return i==h.g.end()?nullptr:&i->second; }
}
