// Lo que anade el port: un menu de opciones (SELECT + START) y el contador de FPS. Se guarda en opciones_port.ini.
#include "extra.h"
#include "letras.h"
#include "gfx.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
using namespace plat;
void letra(double x,double y,const std::string& s,double esc,uint32_t col,double alfa,int hal); double letraAncho(const std::string& s,double esc);
std::string leeJuego(const std::string& n,bool& ok); bool escribeJuego(const std::string& n,const std::string& t);
namespace extra {
static const char* ARCH="opciones_port.ini"; static const int OPC=5;
static int panel=1,verFps=0,rapido=1;   // panel: gatillos tactiles, 0 no 1 trasero arriba 2 trasero entero 3 delante
static bool noGuarda=false,abierto=false,suelta=false; static int cur=0; static uint32_t ult=0; static double msM=16.7;

static int fnt=0; static int vol=10,dirPend=0,filaSel=0; static uint32_t ultDir=0; bool enOpciones=false; float volumen(){ return vol/10.f; }
static void guarda(){ if(noGuarda) return; char b[80]; snprintf(b,80,"panel=%d\nfps=%d\nrapido=%d\nvolumen=%d\nletra=%d\n",panel,verFps,rapido,vol,fnt); if(!escribeJuego(ARCH,b)) registro("[extra] no pude guardar %s\n",ARCH); }
static void leeLogros();
void iniciar(bool prueba){ noGuarda=prueba; leeLogros(); bool ok; std::string t=leeJuego(ARCH,ok); if(!ok) t=leeJuego("mods.ini",ok); // nombre de las primeras versiones
    if(ok) for(size_t p=0;p<t.size();){ size_t f=t.find('\n',p); if(f==std::string::npos) f=t.size(); std::string x=t.substr(p,f-p); p=f+1; size_t q=x.find('='); if(q==std::string::npos) continue; std::string k=x.substr(0,q); int v=atoi(x.c_str()+q+1); if(k=="panel"&&v>=0&&v<4) panel=v; if(k=="fps") verFps=v==1; if(k=="rapido") rapido=v==1; if(k=="volumen"&&v>=0&&v<=10) vol=v; if(k=="letra"&&v>=0&&v<letras::cuantas()) fnt=v; }
    letras::elige(fnt);
    ponTactil(panel); registro("[extra] fps %d, gatillos tactiles %d, mantener velocidad %d\n",verFps,panel,rapido); }
bool mitad(){ return rapido; }
// Logros y cuentas de Steam (derribos, espadas...): se guardan aqui. El juego los mira de verdad: uno abre el modo Rumble del menu.
static const char* LOGROS="logros.txt"; static const int NLOG=26; static std::set<std::string> ganados; static std::map<std::string,int> cuentas; static double avisoS=-9;
static void guardaLogros(){ if(noGuarda) return; std::string t; for(auto& x:ganados) t+=x+"\n"; for(auto& x:cuentas) t+=x.first+"="+std::to_string(x.second)+"\n"; if(!escribeJuego(LOGROS,t)) registro("[extra] no pude guardar %s\n",LOGROS); }
static void leeLogros(){ bool ok; std::string t=leeJuego(LOGROS,ok); if(!ok) return; for(size_t p=0;p<t.size();){ size_t f=t.find('\n',p); if(f==std::string::npos) f=t.size(); std::string x=t.substr(p,f-p); p=f+1; if(!x.empty()&&x.back()=='\r') x.pop_back(); size_t q=x.find('='); if(q!=std::string::npos) cuentas[x.substr(0,q)]=atoi(x.c_str()+q+1); else if(!x.empty()) ganados.insert(x); } registro("[extra] %d logros, %d cuentas\n",(int)ganados.size(),(int)cuentas.size()); }
bool logro(const std::string& id){ return ganados.count(id)>0; } void gana(const std::string& id){ if(!ganados.insert(id).second) return; avisoS=segundos(); registro("[logro] %s\n",id.c_str()); guardaLogros(); }
int cuenta(const std::string& id){ auto i=cuentas.find(id); return i==cuentas.end()?0:i->second; } void ponCuenta(const std::string& id,int v){ int& c=cuentas[id]; if(c==v) return; c=v; guardaLogros(); }

static void toca(int o,int d){ if(o==0) verFps=!verFps; if(o==1) panel=(panel+(d<0?3:1))%4; if(o==2) rapido=!rapido; if(o==3){ const int n=letras::cuantas(); fnt=(fnt+(d<0?n-1:1))%n; letras::elige(fnt); } if(o==4){ if(d==0) abierto=false; return; } ponTactil(panel); guarda(); }
bool filaOpciones(double x,double y,std::string& s){ static bool es=false; if(y<20){ if(x<100) es=s.compare(0,6,"Idioma")==0; return true; } if(y>40&&y<100) return false; if(y>25&&y<40){ std::string v=std::to_string(vol*10)+"%"; s=x<100?(es?"Volumen":"Volume"):filaSel==2?"< "+v+" >":v; } return true; }
int salta(int antes,int ahora){ if(ahora>=3&&ahora<=5) ahora=antes<3?6:2; if(ahora==2&&dirPend){ int v=std::max(0,std::min(10,vol+dirPend)); if(v!=vol){ vol=v; guarda(); } } dirPend=0; filaSel=ahora; return ahora; }
bool paso(Mando& m,double ms){ { uint32_t p=m.b&~ultDir; ultDir=m.b; if(p&IZQ) dirPend=-1; if(p&DER) dirPend=1; } msM+=(std::min(ms,200.)-msM)*.05;
    if(!abierto){ if(suelta){ if(m.b){ m.b=m.pulsado=0; m.mb=0; return false; } suelta=false; } if((m.b&SELECT)&&(m.b&START)&&(m.pulsado&(SELECT|START))){ abierto=true; cur=0; m.pulsado=0; ult=m.b; return true; } return false; }
    uint32_t p=m.b&~ult; ult=m.b; if(p&ARR) cur=(cur+OPC-1)%OPC; if(p&ABA) cur=(cur+1)%OPC; if(p&IZQ) toca(cur,-1); if(p&DER) toca(cur,1); if(p&CRUZ) toca(cur,0); if((p&CIRC)||((p&(SELECT|START))&&(m.b&SELECT)&&(m.b&START))) abierto=false;
    if(!abierto) suelta=true; m.b=m.pulsado=0; m.mb=0; return true; }

static void caja(float x,float y,float w,float h,uint32_t c,int al){ uint8_t r=c&255,g=c>>8&255,b=c>>16&255,a=(uint8_t)al; gfx::V v[6]={{x,y,0,0,0,r,g,b,a},{x+w,y,0,1,0,r,g,b,a},{x+w,y+h,0,1,1,r,g,b,a},{x,y,0,0,0,r,g,b,a},{x+w,y+h,0,1,1,r,g,b,a},{x,y+h,0,0,1,r,g,b,a}}; gfx::tri(-1,v,6); }
static const uint32_t ORO=0x40a0ff,CLARO=0xe0f0f0,GRIS=0x808a88;   // color en BGR, como GameMaker
void dibuja(){ const bool aviso=segundos()-avisoS<4; if(!abierto&&!verFps&&!aviso) return; using namespace gfx; vaciar(); shader(-1); tocado(); E=Estado(); tocado(); float id[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}; matriz(2,id); orto(0,0,960,544);
    if(verFps){ char b[40]; snprintf(b,40,"%.0f FPS",msM>0?1000/msM:0); caja(4,4,(float)letraAncho(b,2)+16,30,0,170); letra(12,-3,b,2,CLARO,1,0); }
    char lg[60]; snprintf(lg,60,"Logro conseguido (%d de %d)",(int)ganados.size(),NLOG); if(aviso&&!abierto){ float w=(float)letraAncho(lg,2)+24; caja(948-w,500,w,34,0x100d0a,220); letra(960-w,495,lg,2,ORO,1,0); }
    if(abierto){ static const char* P[]={"apagados","panel trasero, arriba","panel trasero entero","pantalla"}; caja(0,0,960,544,0,150); caja(90,86,780,372,0x5f6b52,255); caja(93,89,774,366,0x100d0a,245); letra(480,100,"OPCIONES DEL PORT",3,ORO,1,1);
        std::string T[OPC]={std::string("Mostrar FPS: ")+(verFps?"sí":"no"),std::string("Gatillos táctiles: ")+P[panel],std::string("Mantener la velocidad: ")+(rapido?"sí":"no"),std::string("Letra: ")+letras::nombre(fnt),"Volver al juego"};
        const char* A[OPC]={"Cuadros por segundo, arriba a la izquierda","Hacen de L2 y R2","Si falta potencia, salta imágenes y el juego no va lento","Cambia la letra de los textos; las medidas son las del juego","SELECT + START también cierra este menú"};
        for(int i=0;i<OPC;i++){ float y=160.f+i*40; if(i==cur) caja(112,y+10,736,33,0x2a3a30,255); letra(136,y,T[i],3,i==cur?ORO:CLARO,1,0); } snprintf(lg,60,"Logros: %d de %d",(int)ganados.size(),NLOG); letra(480,374,lg,2,CLARO,1,1); letra(480,398,A[cur],2,GRIS,1,1); letra(480,420,"Izq. / der.: cambiar    Cruz: elegir    Círculo: volver",2,GRIS,1,1); }
    vaciar(); tocado(); }
}
