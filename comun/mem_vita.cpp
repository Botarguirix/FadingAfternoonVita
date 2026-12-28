// Cuenta propia de la memoria de graficos (solo VPK de pruebas). Vita3K contesta lo mismo para todos los depositos cuando se le
// pregunta con sceClibMspaceMallocStats, asi que vglMemFree no sirve alli. Aqui se apunta cada reserva y cada liberacion de vitaGL.
#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>
#include <cstdint>
#include <cstdio>
#include <atomic>
#include <string>
namespace { struct Deposito{ void* m; unsigned total; int64_t uso,pico; }; Deposito dep[8]; int nDep=0; const unsigned N=1u<<16; void* cl[N]; uint32_t tam[N]; uint8_t de[N]; unsigned perdidas=0,fallos=0; std::atomic_flag cerr=ATOMIC_FLAG_INIT;
struct Pon{ Pon(){ while(cerr.test_and_set(std::memory_order_acquire)) sceKernelDelayThread(20); } ~Pon(){ cerr.clear(std::memory_order_release); } };
unsigned pos(void* p){ return ((uint32_t)(uintptr_t)p>>3)*2654435761u>>16; }
int cual(void* m){ for(int i=0;i<nDep;i++) if(dep[i].m==m) return i; return -1; }
void* mete(void* m,void* p,unsigned t){ Pon c; if(!p){ fallos++; return p; } int d=cual(m); if(d<0) return p; unsigned i=pos(p),k=0; while(cl[i]&&cl[i]!=p&&k++<N) i=(i+1)&(N-1); if(k>=N){ perdidas++; return p; } if(cl[i]==p) dep[de[i]].uso-=tam[i]; cl[i]=p; tam[i]=t; de[i]=d; dep[d].uso+=t; if(dep[d].uso>dep[d].pico) dep[d].pico=dep[d].uso; return p; }
void saca(void* p){ Pon c; if(!p) return; unsigned i=pos(p); while(cl[i]&&cl[i]!=p) i=(i+1)&(N-1); if(!cl[i]) return; dep[de[i]].uso-=tam[i]; cl[i]=nullptr; // recoloca lo que venia detras
    for(unsigned j=(i+1)&(N-1);cl[j];j=(j+1)&(N-1)){ unsigned h=pos(cl[j]); if(((j-h)&(N-1))>=((j-i)&(N-1))){ cl[i]=cl[j]; tam[i]=tam[j]; de[i]=de[j]; cl[j]=nullptr; i=j; } } } }
extern "C" {
void* __real_sceClibMspaceCreate(void*,SceSize); void* __real_sceClibMspaceMalloc(void*,SceSize); void* __real_sceClibMspaceCalloc(void*,SceSize,SceSize); void* __real_sceClibMspaceRealloc(void*,void*,SceSize); void* __real_sceClibMspaceMemalign(void*,SceSize,SceSize); void __real_sceClibMspaceFree(void*,void*);
void* __wrap_sceClibMspaceCreate(void* b,SceSize t){ void* m=__real_sceClibMspaceCreate(b,t); if(m&&nDep<8) dep[nDep++]={m,(unsigned)t,0,0}; return m; }
void* __wrap_sceClibMspaceMalloc(void* m,SceSize t){ return mete(m,__real_sceClibMspaceMalloc(m,t),t); }
void* __wrap_sceClibMspaceCalloc(void* m,SceSize n,SceSize t){ return mete(m,__real_sceClibMspaceCalloc(m,n,t),n*t); }
void* __wrap_sceClibMspaceMemalign(void* m,SceSize a,SceSize t){ return mete(m,__real_sceClibMspaceMemalign(m,a,t),t); }
void* __wrap_sceClibMspaceRealloc(void* m,void* p,SceSize t){ void* q=__real_sceClibMspaceRealloc(m,p,t); if(q){ if(q!=p) saca(p); mete(m,q,t); } return q; }
void __wrap_sceClibMspaceFree(void* m,void* p){ saca(p); __real_sceClibMspaceFree(m,p); } // antes de soltarla: otro hilo puede recibir la misma direccion
}
std::string cuentaMem(){ Pon c; std::string s; char b[80]; for(int i=0;i<nDep;i++){ snprintf(b,sizeof b,"%s%.1f (pico %.1f) de %u",i?"; ":"",dep[i].uso/1048576.,dep[i].pico/1048576.,dep[i].total>>20); s+=b; } snprintf(b,sizeof b,"; reservas negadas %u, sin apuntar %u",fallos,perdidas); return s+b; }
