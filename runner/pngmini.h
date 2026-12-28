// Lector de PNG propio, fila a fila: 8 bits sin entrelazar (gris, color, paleta, con o sin transparencia). Solo necesita zlib.
#pragma once
#include <zlib.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <vector>
namespace png {
typedef std::function<size_t(uint8_t*,size_t)> Fuente;   // lee n bytes seguidos y dice cuantos
inline uint32_t be(const uint8_t* p){ return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
inline bool firma(const uint8_t* p){ return !memcmp(p,"\x89PNG\r\n\x1a\n",8); }
// cb recibe cada fila en RGBA; si devuelve false se deja de leer y el resultado es false
inline bool filas(const Fuente& lee,int& w,int& h,const std::function<bool(int,const uint8_t*)>& cb){
    uint8_t c[33]; if(lee(c,33)!=33||!firma(c)||memcmp(c+12,"IHDR",4)) return false; uint32_t W=be(c+16),H=be(c+20); int tipo=c[25]; if(!W||!H||W>16384||H>16384||c[24]!=8||c[28]) return false; w=(int)W; h=(int)H;
    int nc=tipo==0||tipo==3?1:tipo==2?3:tipo==4?2:tipo==6?4:0; if(!nc) return false; const size_t bf=(size_t)W*nc; std::vector<uint8_t> a(bf+1),b(bf+1),o((size_t)W*4),ent(65536); uint8_t pal[256][4]; for(auto& q:pal){ q[0]=q[1]=q[2]=0; q[3]=255; }
    z_stream z; memset(&z,0,sizeof z); if(inflateInit(&z)!=Z_OK) return false; struct Fin{ z_stream* z; ~Fin(){ inflateEnd(z); } } fin{&z}; uint32_t y=0; z.next_out=a.data(); z.avail_out=(uInt)(bf+1);
    while(y<H){ uint8_t t[8]; if(lee(t,8)!=8) return false; uint32_t n=be(t); if(!memcmp(t+4,"IEND",4)) return false; bool dat=!memcmp(t+4,"IDAT",4),pl=!memcmp(t+4,"PLTE",4),tr=!memcmp(t+4,"tRNS",4)&&tipo==3; uint32_t pos=0;
        while(n){ size_t k=n<ent.size()?n:ent.size(); if(lee(ent.data(),k)!=k) return false; n-=(uint32_t)k; if(pl||tr) for(size_t i=0;i<k;i++,pos++){ if(pl&&pos<768) pal[pos/3][pos%3]=ent[i]; if(tr&&pos<256) pal[pos][3]=ent[i]; } if(!dat) continue;
            z.next_in=ent.data(); z.avail_in=(uInt)k;
            while(y<H){ int r=inflate(&z,Z_NO_FLUSH); if(r!=Z_OK&&r!=Z_STREAM_END&&r!=Z_BUF_ERROR) return false; if(z.avail_out){ if(r==Z_STREAM_END) return false; break; }
                uint8_t* p=a.data()+1; const uint8_t* u=b.data()+1; const size_t m=nc; switch(a[0]){ case 0: break; case 1: for(size_t i=m;i<bf;i++) p[i]+=p[i-m]; break; case 2: for(size_t i=0;i<bf;i++) p[i]+=u[i]; break; case 3: for(size_t i=0;i<bf;i++) p[i]+=(uint8_t)(((i>=m?p[i-m]:0)+u[i])>>1); break;
                    case 4: for(size_t i=0;i<bf;i++){ int A=i>=m?p[i-m]:0,B=u[i],C=i>=m?u[i-m]:0,q=A+B-C,da=abs(q-A),db=abs(q-B),dc=abs(q-C); p[i]+=(uint8_t)(da<=db&&da<=dc?A:db<=dc?B:C); } break; default: return false; }
                const uint8_t* s=p; uint8_t* d=o.data(); if(tipo==6) d=p; else for(uint32_t x=0;x<W;x++,s+=nc){ uint8_t* e=d+(size_t)x*4; if(tipo==3) memcpy(e,pal[*s],4); else if(tipo==2){ e[0]=s[0]; e[1]=s[1]; e[2]=s[2]; e[3]=255; } else { e[0]=e[1]=e[2]=s[0]; e[3]=tipo==4?s[1]:255; } }
                if(!cb((int)y,d)) return false; y++; a.swap(b); z.next_out=a.data(); z.avail_out=(uInt)(bf+1); } }
        uint8_t crc[4]; if(y<H&&lee(crc,4)!=4) return false; }
    return true; }
inline bool abre(const void* d,size_t n,std::vector<uint8_t>& o,int& w,int& h){ size_t p=0; const uint8_t* b=(const uint8_t*)d; o.clear(); return filas([&](uint8_t* q,size_t k){ if(k>n-p) k=n-p; memcpy(q,b+p,k); p+=k; return k; },w,h,[&](int y,const uint8_t* f){ if(!y) o.resize((size_t)w*h*4); memcpy(&o[(size_t)y*w*4],f,(size_t)w*4); return true; }); }
}
