#include "trozos.h"
#include "vm.h"
#include "../comun/plat.h"
#include <zlib.h>
#include <algorithm>
#include <cstring>
#include <unordered_map>
namespace trozos {
// Archivo: cabecera, indice (posicion, largo y tipo de cada trozo) y los trozos con zlib. Tipo 0 vacio, 1 hasta 256 colores
// (numero de colores - 1, colores, indices), 2 color completo.
struct Cab{ uint32_t marca,w,h,pos,largo,n,fin,nada; }; struct Ent{ uint32_t pos; uint32_t largo:28,tipo:4; }; static const uint32_t MARCA=0x315a5254;
struct Lam{ bool mirada=false,bien=false; plat::Fich* f=nullptr; std::vector<Ent> ix; int nx=0; }; static std::vector<Lam> ls;
static std::string ruta(int t){ char b[40]; snprintf(b,40,"cache/trz_%02d.bin",t); return plat::guardado(b); }
static Lam& abre(int t){ if(ls.size()<R.D.tex.size()) ls.resize(R.D.tex.size()); Lam& l=ls[t]; if(l.mirada) return l; l.mirada=true; const TexD& x=R.D.tex[t]; plat::Fich* f=plat::abreF(ruta(t).c_str(),"rb"); if(!f) return l; Cab c; bool ok=plat::leeF(&c,1,sizeof c,f)==sizeof c&&c.marca==MARCA&&c.w==x.w&&c.h==x.h&&c.pos==x.pos&&c.largo==x.largo&&c.n==((x.w+L-1)/L)*((x.h+L-1)/L);
    if(ok){ l.ix.resize(c.n); ok=plat::leeF(l.ix.data(),sizeof(Ent),c.n,f)==c.n; } if(ok){ plat::vaF(f,0,SEEK_END); ok=(uint32_t)plat::dondeF(f)==c.fin; } if(!ok){ plat::cierraF(f); l.ix.clear(); return l; } l.f=f; l.nx=(x.w+L-1)/L; l.bien=true; return l; }
bool vale(int t){ return abre(t).bien; }
bool vacio(int t,int bx,int by){ Lam& l=abre(t); return !l.bien||!l.ix[by*l.nx+bx].tipo; }
bool lee(int t,int bx,int by,uint8_t* o){ Lam& l=abre(t); if(!l.bien) return false; const Ent e=l.ix[by*l.nx+bx]; static std::vector<uint8_t> z,p(1+1024+L*L); z.resize(e.largo); if(plat::vaF(l.f,(long)e.pos,SEEK_SET)||plat::leeF(z.data(),1,e.largo,l.f)!=e.largo) return false;
    if(e.tipo==2){ uLongf n=L*L*4; return uncompress(o,&n,z.data(),e.largo)==Z_OK&&n==L*L*4; } if(e.tipo!=1) return false; uLongf n=(uLongf)p.size(); if(uncompress(p.data(),&n,z.data(),e.largo)!=Z_OK) return false; const int nc=p[0]+1; if(n!=1+nc*4u+L*L) return false; uint32_t pal[256]; memcpy(pal,&p[1],(size_t)nc*4); const uint8_t* q=&p[1+(size_t)nc*4]; uint32_t* d=(uint32_t*)o; for(int i=0;i<L*L;i++) d[i]=pal[q[i]]; return true; }
bool hace(int t,const std::function<void(float)>& av){ const int W=R.D.tex[t].w,H=R.D.tex[t].h,nx=(W+L-1)/L,ny=(H+L-1)/L; std::string a=ruta(t),b=a+".tmp"; plat::Fich* f=plat::abreF(b.c_str(),"wb"); if(!f) return false; Cab c{0,(uint32_t)W,(uint32_t)H,R.D.tex[t].pos,R.D.tex[t].largo,(uint32_t)(nx*ny),0,0}; std::vector<Ent> ix(c.n,Ent{0,0,0}); bool ok=plat::escribeF(&c,1,sizeof c,f)==sizeof c&&plat::escribeF(ix.data(),sizeof(Ent),c.n,f)==c.n; uint32_t pos=(uint32_t)(sizeof c+c.n*sizeof(Ent));
    std::vector<uint8_t> banda((size_t)W*L*4),z(compressBound(L*L*4)); std::vector<uint32_t> q(L*L); std::vector<uint8_t> p; int w,h; uint32_t tabla[1024]; int16_t quien[1024];
    auto trozo=[&](int bx,int by,int filas){ std::fill(q.begin(),q.end(),0u); const int an=std::min((int)L,W-bx*L); for(int y=0;y<filas;y++) memcpy(&q[(size_t)y*L],&banda[((size_t)y*W+bx*L)*4],(size_t)an*4); bool algo=false; for(auto v:q) if(v>>24){ algo=true; break; } if(!algo) return true;
        uint32_t pal[256]; int nc=0; bool cabe=true; memset(quien,-1,sizeof quien); p.assign(L*L,0); for(int i=0;i<L*L&&cabe;i++){ uint32_t v=q[i],k=(v*2654435769u)>>22; while(quien[k]>=0&&tabla[k]!=v) k=(k+1)&1023; if(quien[k]<0){ if(nc==256){ cabe=false; break; } quien[k]=(int16_t)nc; tabla[k]=v; pal[nc++]=v; } p[i]=(uint8_t)quien[k]; }
        uLongf n=(uLongf)z.size(); int r; if(cabe){ std::vector<uint8_t> s(1+(size_t)nc*4+L*L); s[0]=(uint8_t)(nc-1); memcpy(&s[1],pal,(size_t)nc*4); memcpy(&s[1+(size_t)nc*4],p.data(),L*L); r=compress2(z.data(),&n,s.data(),(uLong)s.size(),4); } else r=compress2(z.data(),&n,(const Bytef*)q.data(),L*L*4,4); if(r!=Z_OK) return false; Ent& e=ix[by*nx+bx]; e.pos=pos; e.largo=(uint32_t)n; e.tipo=cabe?1:2; pos+=(uint32_t)n; return plat::escribeF(z.data(),1,n,f)==n; };
    int hechas=0; ok=ok&&R.D.filas(t,[&](int y,const uint8_t* fila){ memcpy(&banda[(size_t)(y%L)*W*4],fila,(size_t)W*4); hechas=y+1; if(y%L!=L-1&&y!=H-1) return true; for(int x=0;x<nx;x++) if(!trozo(x,y/L,y%L+1)) return false; if(av) av((float)(y+1)/H); return true; },w,h)&&hechas==H;
    c.marca=MARCA; c.fin=pos; ok=ok&&!plat::vaF(f,0,SEEK_SET)&&plat::escribeF(&c,1,sizeof c,f)==sizeof c&&plat::escribeF(ix.data(),sizeof(Ent),c.n,f)==c.n; ok&=plat::cierraF(f)==0; if(ok){ plat::borraF(a.c_str()); ok=plat::cambiaF(b.c_str(),a.c_str())==0; } if(!ok) plat::borraF(b.c_str()); if((int)ls.size()>t) ls[t]=Lam(); return ok; }
}
