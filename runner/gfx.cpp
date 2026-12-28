#include "gfx.h"
#include "carga.h"
#include "../comun/gl.h"
#include "../comun/plat.h"
#include "dxt.h"
#include "paleta.h"
#include "pngmini.h"
#include "trozos.h"
#include <unordered_map>
#include <algorithm>
using plat::registro;
#ifndef __vita__
#define X(t,n) t p_##n;
#undef glCreateShader
GLX(X)
#undef X
#define glCreateShader p_glCreateShader
#endif
double gTSup=0; int gNSup=0; bool gSinVbo=false,gSinUni=false,gSinSimple=false,gMideGl=false; double gTGl=0;
namespace gfx {
bool espia=false;
Estado E; int gDib=0,gVert=0; float M[3][16]; static Estado pu; static bool puOk=false;
struct Tex{ GLuint id=0,pal=0; int w=0,h=0; int lin=-1,rep=-1; int64_t uso=0; size_t mem=0; };
struct Sup{ Tex t; }; static std::map<int,Tex> pag,din; static std::map<int,Sup> sup; static GLuint blanca=0; static int64_t cuadroN=0; static size_t memP=0;
#ifdef __vita__
static const size_t TOPE=92u<<20;
#else
static const size_t TOPE=512u<<20;
#endif
static std::vector<V> lote; static int loteT=-2; static int act=-1; struct Guarda{ int s; float v[16],p[16]; }; static std::vector<Guarda> pila; static int etapaT[8]={-1,-1,-1,-1,-1,-1,-1,-1};
struct Prog{ int estado=0; GLuint id=0; GLint mat=-1,luz=-1,nv=-1,np=-1,ncol=-1,at=-1,ref=-1,ini=-1,rcp=-1; std::vector<std::pair<std::string,GLint>> mu; float ult[80]={}; bool hayM=false; }; static std::vector<Prog> prog; static Prog base; static int shAct=-1; static GLuint enUso=0;
struct Uni{ int sh; GLint loc; std::string n; int comp; }; static std::vector<Uni> uni; static std::map<std::pair<int,std::string>,int> uniN;
static const char* VS="attribute vec3 in_Position; attribute vec4 in_Colour; attribute vec2 in_TextureCoord; varying vec2 v_t; varying vec4 v_c; uniform mat4 gm_Matrices[5];\nvoid main(){ gl_Position=gm_Matrices[4]*vec4(in_Position,1.0); v_t=in_TextureCoord; v_c=in_Colour; }\n";
static const char* FS="precision mediump float; varying vec2 v_t; varying vec4 v_c; uniform sampler2D gm_BaseTexture; uniform float niebla; uniform vec4 gm_FogColour; uniform float corte;\nvoid main(){ vec4 c=v_c*texture2D(gm_BaseTexture,v_t); if(c.a<=corte) discard; c.rgb=mix(c.rgb,gm_FogColour.rgb,niebla); gl_FragColor=c; }\n";
// Paginas en 8 bits (paleta.h): busca el indice y despues el color en la paleta de su celda. [0] sencillo, [1] con niebla y corte.
static const char* FSP="precision highp float; varying vec2 v_t; varying vec4 v_c; uniform sampler2D gm_BaseTexture; uniform sampler2D u_pal; uniform vec4 u_tam;\nvec4 punto(){ vec2 p=floor(v_t*u_tam.xy); float i=texture2D(gm_BaseTexture,(p+0.5)/u_tam.xy).r*255.0; vec2 c=floor(mod(p,u_tam.xy)/64.0); float b=floor(c.x/4.0); return texture2D(u_pal,vec2(((c.x-b*4.0)*256.0+floor(i+0.5)+0.5)/1024.0,(b+c.y*u_tam.z+0.5)/u_tam.w)); }\n";
static Prog conPal[2]; static GLint pTam[2],pNie,pCor;
static GLint bNie,bCor; static Prog simple; /* el base sin niebla ni discard: el discard frena mucho a la GPU de la Vita */
static GLuint compila(GLenum t,const std::string& s,std::string& e){ GLuint h=glCreateShader(t); const char* p=s.c_str(); glShaderSource(h,1,&p,nullptr); glCompileShader(h); GLint ok=0; glGetShaderiv(h,GL_COMPILE_STATUS,&ok); if(!ok){ char b[1500]="sin mensaje"; GLsizei n=0; glGetShaderInfoLog(h,sizeof b,&n,b); e+=b; return 0; } return h; }
#ifdef __vita__
static std::string shk; static void shkLog(const char* m,shark_log_level l,int n){ if(l==SHARK_LOG_ERROR&&shk.size()<1500) shk+="linea "+std::to_string(n)+": "+(m?m:"")+"\n"; }
// Traductor de vitaGL: quiere cada instruccion en una linea y sin comentarios; "texture" es reservada en Cg
static std::string adapta(const std::string& s){ std::string a; for(size_t i=0;i<s.size();){ if(s[i]=='/'&&i+1<s.size()&&s[i+1]=='/'){ while(i<s.size()&&s[i]!='\n') i++; } else if(s[i]=='/'&&i+1<s.size()&&s[i+1]=='*'){ i=s.find("*/",i+2); if(i==std::string::npos) break; i+=2; } else { if(s[i]!='\r') a+=s[i]=='\t'?' ':s[i]; i++; } }
    auto let=[](char c){ return isalnum((unsigned char)c)||c=='_'; }; for(const char* re:{"texture","vector","matrix","sample","half","fixed","pass","string","technique","compile","linear","point","in_","out_"}){ size_t n=strlen(re); for(size_t q=0;(q=a.find(re,q))!=std::string::npos;q+=n){ if((q&&let(a[q-1]))||(q+n<a.size()&&let(a[q+n]))) continue; a.insert(q+n,"_rm"); } }
    // Scribble: parametros con nombre de funcion
    for(auto& q:std::vector<std::pair<std::string,std::string>>{{"float scale)","float esc)"},{"vec2 scale)","vec2 esc)"},{"centre + scale*(","centre + esc*("}}) for(size_t i=0;(i=a.find(q.first,i))!=std::string::npos;i+=q.second.size()) a.replace(i,q.first.size(),q.second);
    if(a.find("flagArray[MAX_EFFECTS]")!=std::string::npos){ auto cam=[&](const std::string& x,const std::string& y){ for(size_t i=0;(i=a.find(x,i))!=std::string::npos;i+=y.size()) a.replace(i,x.size(),y); }; cam("float flagArray[MAX_EFFECTS];","float flag_0;\nfloat flag_1;\nfloat flag_2;\nfloat flag_3;\nfloat flag_4;\nfloat flag_5;\nfloat flag_6;\nfloat flag_7;\nfloat flag_8;\nfloat flag_9;\nfloat flag_10;"); for(int i=0;i<11;i++){ std::string n=std::to_string(i); cam("flagArray["+n+"]","flag_"+n); cam("flagArray[ "+n+"]","flag_"+n); } { size_t i=a.find("int ih = int(h);"),j=a.find("vec3 rgbA",i); if(i!=std::string::npos&&j!=std::string::npos) a.replace(i,j-i,"float ha = floor(h);\nfloat hb = floor(mod(h + 1.0, max_h));\nfloat c1 = dot(colour, vec4(1.0-step(0.5,ha), step(0.5,ha)-step(1.5,ha), step(1.5,ha)-step(2.5,ha), step(2.5,ha)));\nfloat c2 = dot(colour, vec4(1.0-step(0.5,hb), step(0.5,hb)-step(1.5,hb), step(1.5,hb)-step(2.5,hb), step(2.5,hb)));\n"); } /* elegir con if/else rompe el compilador de la Vita */ cam("float windowArray[2*WINDOW_COUNT], ",""); cam("fade(u_fTypewriterWindowArray, ","fade("); cam("windowArray[","u_fTypewriterWindowArray["); }
    // variables globales que el shader modifica: en Cg serian constantes si no se marcan static
    { int pr=0; size_t ini=0; for(size_t i=0;i<a.size();i++){ char z=a[i]; if(z=='{'||z=='(') pr++; else if(z=='}'||z==')'){ pr--; if(z=='}'&&!pr) ini=i+1; } else if(z=='\n'&&a.find_first_not_of(" \n",ini)<i&&a[a.find_first_not_of(" \n",ini)]=='#') ini=i+1; else if(z==';'&&!pr){ size_t j=a.find_first_not_of(" \n",ini); for(const char* t:{"float ","vec2 ","vec3 ","vec4 ","int ","mat4 ","bool "}) if(!a.compare(j,strlen(t),t)&&a.substr(j,i-j).find('(')==std::string::npos){ a.insert(j,"static "); i+=7; break; } ini=i+1; } } }
    std::string o,c; int par=0; size_t p=0; while(p<a.size()){ size_t f=a.find('\n',p); if(f==std::string::npos) f=a.size(); std::string l=a.substr(p,f-p); p=f+1; size_t i=l.find_first_not_of(' '); if(i==std::string::npos) continue; l=l.substr(i,l.find_last_not_of(' ')-i+1); if(l[0]=='#'){ if(!c.empty()){ o+=c+"\n"; c.clear(); par=0; } o+=l+"\n"; continue; } c+=(c.empty()?"":" ")+l; for(char z:l) par+=z=='('?1:z==')'?-1:0; if(par==0&&strchr(";{})",c.back())){ o+=c+"\n"; c.clear(); } } return o+c+"\n"; }
#else
static std::string adapta(const std::string& s){ return "#version 100\n"+s; }
#endif
static bool enlaza(Prog& P,std::string vs,std::string fs,std::string& e){ vs=adapta(vs); fs=adapta(fs); GLuint v=0,f=0;
#ifdef __vita__
    vglSetSemanticBindingMode(VGL_MODE_SHADER_PAIR); uint64_t h=1469598103934665603ull; for(auto* t:{&vs,&fs}) for(unsigned char c:*t) h=(h^c)*1099511628211ull; char nb[64]; snprintf(nb,64,"cache/sh_%016llx.gxp",(unsigned long long)h); std::string ruta=plat::guardado(nb); static std::vector<char> b(512*1024);
    if(FILE* a=fopen(ruta.c_str(),"rb")){ uint32_t n[2]={}; bool ok=fread(n,4,2,a)==2&&n[0]&&n[1]&&n[0]+n[1]<=b.size()&&fread(b.data(),1,n[0]+n[1],a)==n[0]+n[1]; fclose(a); if(ok){ v=glCreateShader(GL_VERTEX_SHADER); glShaderBinary(1,&v,0,b.data(),n[0]); f=glCreateShader(GL_FRAGMENT_SHADER); glShaderBinary(1,&f,0,b.data()+n[0],n[1]); } }
    if(!v||!f){ uint32_t fp; __asm__ volatile("vmrs %0, fpscr":"=r"(fp)); { uint32_t x=fp|3u<<24; __asm__ volatile("vmsr fpscr, %0"::"r"(x)); } shark_install_log_cb(shkLog); shk.clear(); v=compila(GL_VERTEX_SHADER,vs,e); f=compila(GL_FRAGMENT_SHADER,fs,e); __asm__ volatile("vmsr fpscr, %0"::"r"(fp)); if(!v||!f){ e+=shk; return false; }
        GLsizei n[2]={}; vglGetShaderBinary(v,(GLsizei)b.size(),&n[0],b.data()); vglGetShaderBinary(f,(GLsizei)b.size()-n[0],&n[1],b.data()+n[0]); if(FILE* a=fopen(ruta.c_str(),"wb")){ fwrite(n,4,2,a); fwrite(b.data(),1,n[0]+n[1],a); fclose(a); } }
#else
    v=compila(GL_VERTEX_SHADER,vs,e); f=compila(GL_FRAGMENT_SHADER,fs,e); if(!v||!f) return false;
#endif
    P.id=glCreateProgram(); glAttachShader(P.id,v); glAttachShader(P.id,f); const char* at[]={"in_Position","in_Colour","in_TextureCoord","in_Normal","in_Colour2"}; for(int i=0;i<5;i++) if(vs.find(at[i])!=std::string::npos) glBindAttribLocation(P.id,i,at[i]); glLinkProgram(P.id); GLint ok=0; glGetProgramiv(P.id,GL_LINK_STATUS,&ok); if(!ok){ char b[1500]=""; GLsizei n=0; glGetProgramInfoLog(P.id,sizeof b,&n,b); e+=b; P.id=0; return false; }
    auto u=[&](const char* n){ return glGetUniformLocation(P.id,n); }; P.mat=u("gm_Matrices"); if(P.mat==-1) P.mat=u("gm_Matrices[0]"); P.luz=u("gm_LightingEnabled"); P.nv=u("gm_VS_FogEnabled"); P.np=u("gm_PS_FogEnabled"); P.ncol=u("gm_FogColour"); P.at=u("gm_AlphaTestEnabled"); P.ref=u("gm_AlphaRefValue"); P.ini=u("gm_FogStart"); P.rcp=u("gm_RcpFogRange");
    glUseProgram(P.id); enUso=P.id; GLint bt=u("gm_BaseTexture"); if(bt!=-1) glUniform1i(bt,0);
    for(size_t q=0;(q=fs.find("sampler2D",q))!=std::string::npos;){ q+=9; while(true){ q=fs.find_first_not_of(" \n\r\t",q); size_t z=q; while(z<fs.size()&&(isalnum((unsigned char)fs[z])||fs[z]=='_')) z++; std::string n=fs.substr(q,z-q); q=fs.find_first_not_of(" ",z); if(n.empty()) break; if(n!="gm_BaseTexture"&&P.mu.size()<7){ GLint l=u(n.c_str()); if(l!=-1){ bool ya=false; for(auto& m:P.mu) ya|=m.first==n; if(!ya){ P.mu.push_back({n,l}); glUniform1i(l,(GLint)P.mu.size()); } } } if(q<fs.size()&&fs[q]==','){ q++; continue; } break; } }
    P.estado=1; return true; }
static Prog& P(int i){ if((int)prog.size()<=i) prog.resize(R.D.sha.size()); Prog& p=prog.at(i); if(!p.estado){ double t=plat::segundos(); uint32_t e=R.D.lista(R.D.C["SHDR"].first)[i]; std::string er; if(!enlaza(p,R.D.txt(R.D.u(e+8)),R.D.txt(R.D.u(e+12)),er)){ p.estado=2; registro("[shader] %s NO compila: %s\n",R.D.sha[i].c_str(),er.substr(0,900).c_str()); } else registro("[shader] %s listo en %.0f ms\n",R.D.sha[i].c_str(),(plat::segundos()-t)*1000); } return p; }
static GLuint hazTex(int w,int h,const uint8_t* p,GLenum fo=GL_RGBA){ GLuint t; glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t); glTexImage2D(GL_TEXTURE_2D,0,fo,w,h,0,fo,GL_UNSIGNED_BYTE,p); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE); return t; }
bool iniciar(){
#ifndef __vita__
    bool ok=true;
#define X(t,n) { p_##n=(t)SDL_GL_GetProcAddress(#n); if(!p_##n){ registro("[gl] falta " #n "\n"); ok=false; } }
#undef glCreateShader
    GLX(X)
#undef X
#define glCreateShader p_glCreateShader
    if(!ok) return false;
#endif
    glDisable(GL_CULL_FACE); glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); uint8_t b[64]; memset(b,255,64); blanca=hazTex(4,4,b); std::string e; if(!enlaza(base,VS,FS,e)){ registro("[gl] shader base: %s\n",e.c_str()); return false; } if(!enlaza(simple,VS,"precision mediump float; varying vec2 v_t; varying vec4 v_c; uniform sampler2D gm_BaseTexture; void main(){ gl_FragColor=v_c*texture2D(gm_BaseTexture,v_t); }\n",e)){ registro("[gl] shader simple: %s\n",e.c_str()); return false; } { const char* fin[2]={"void main(){ gl_FragColor=v_c*punto(); }\n","uniform float niebla; uniform vec4 gm_FogColour; uniform float corte;\nvoid main(){ vec4 c=v_c*punto(); if(c.a<=corte) discard; c.rgb=mix(c.rgb,gm_FogColour.rgb,niebla); gl_FragColor=c; }\n"}; for(int i=0;i<2;i++){ if(!enlaza(conPal[i],VS,std::string(FSP)+fin[i],e)){ registro("[gl] shader de paleta %d: %s\n",i,e.c_str()); return false; } pTam[i]=glGetUniformLocation(conPal[i].id,"u_tam"); } pNie=glGetUniformLocation(conPal[1].id,"niebla"); pCor=glGetUniformLocation(conPal[1].id,"corte"); }
    bNie=glGetUniformLocation(base.id,"niebla"); bCor=glGetUniformLocation(base.id,"corte");
    for(auto& m:M){ memset(m,0,64); m[0]=m[5]=m[10]=m[15]=1; } return true; }
// ---- paginas comprimidas: DXT5 propio, hecho una vez en la consola y guardado en cache/. Si una pagina pierde demasiado se queda exacta.
struct CabP{ uint32_t marca,w,h,fmt; }; static const uint32_t MARCA=0x32504d52;
static bool dxtOn(){
#ifdef __vita__
    return true;
#else
    static const bool b=getenv("RM_DXT")!=nullptr; return b;
#endif
}
static std::string rutaP(int t){ char b[40]; snprintf(b,40,"cache/pag_%02d.bin",t); return plat::guardado(b); }
static size_t pesoP(const CabP& c){ size_t n=(size_t)c.w*c.h; return c.fmt==2?n+(size_t)4096*paleta::altoPal(c.w,c.h):c.fmt?n:n*4; }
static bool leeP(int t,CabP& c,std::vector<uint8_t>* o){ FILE* f=fopen(rutaP(t).c_str(),"rb"); if(!f) return false; setvbuf(f,nullptr,_IONBF,0); bool ok=fread(&c,1,sizeof c,f)==sizeof c&&c.marca==MARCA&&(int)c.w==R.D.tex[t].w&&(int)c.h==R.D.tex[t].h; size_t n=pesoP(c); if(ok){ if(o){ o->resize(n); ok=fread(o->data(),1,n,f)==n; } else { fseek(f,0,SEEK_END); ok=(size_t)ftell(f)==n+sizeof c; } } fclose(f); return ok; }
static bool haceP(int t){ int w=R.D.tex[t].w,h=R.D.tex[t].h; CabP c{MARCA,(uint32_t)w,(uint32_t)h,paleta::vale(w,h)?2u:0u}; std::string a=rutaP(t),b=a+".tmp"; FILE* f=fopen(b.c_str(),"wb"); if(!f) return false; setvbuf(f,nullptr,_IONBF,0); bool ok=fwrite(&c,1,sizeof c,f)==sizeof c; const int L=paleta::L; size_t mal=0; int celdas=0;
    if(ok&&c.fmt==2){ std::vector<uint8_t> z((size_t)w*L*4),x((size_t)w*L),pal((size_t)1024*paleta::altoPal(w,h)*4); int q1,q2; ok=R.D.filas(t,[&](int y,const uint8_t* p){ memcpy(&z[(size_t)(y%L)*w*4],p,(size_t)w*4); if(y%L!=L-1) return true; uint8_t una[1024]; for(int i=0;i<w/L;i++){ int k=paleta::celda(&z[(size_t)i*L*4],w,&x[(size_t)i*L],w,una); mal+=k; celdas+=k>0; memcpy(&pal[((size_t)(i/4+y/L*(w/L/4))*1024+(i%4)*256)*4],una,1024); } return fwrite(x.data(),1,x.size(),f)==x.size(); },q1,q2); ok=ok&&fwrite(pal.data(),1,pal.size(),f)==pal.size(); }
    else if(ok){ std::vector<uint8_t> p; int q1,q2; ok=R.D.textura(t,p,q1,q2)&&fwrite(p.data(),1,p.size(),f)==p.size(); }
    ok&=fclose(f)==0; if(ok){ remove(a.c_str()); ok=rename(b.c_str(),a.c_str())==0; } if(!ok) remove(b.c_str()); registro("[tex] pagina %d guardada %s; %d celdas y %d puntos con colores aproximados\n",t,c.fmt?"en 8 bits":"exacta",celdas,(int)mal); return ok; }
static GLuint hazDxt(int w,int h,std::vector<uint8_t>& d){
#ifdef __vita__
    GLuint t; glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t); glCompressedTexImage2D(GL_TEXTURE_2D,0,GL_COMPRESSED_RGBA_S3TC_DXT5_EXT,w,h,0,(GLsizei)d.size(),d.data()); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE); return t;
#else
    std::vector<uint8_t> p((size_t)w*h*4); uint8_t q[16][4]; for(int y=0;y<h;y+=4) for(int x=0;x<w;x+=4){ dxt::abreBloque(&d[((size_t)y/4*(w/4)+x/4)*16],q); for(int j=0;j<4;j++) memcpy(&p[((size_t)(y+j)*w+x)*4],q[j*4],16); } return hazTex(w,h,p.data());
#endif
}
// Imagen de inicio (sce_sys/pic0.png, opcional): se ve desde que abre la aplicacion hasta que el juego dibuja
static int portada=0;
// Copia lo que hay en la pantalla antes de presentarlo (fondo del menu MODS). OpenGL la guarda de abajo arriba: se dibuja con la v al reves.
int copiaPantalla(){ static int t=0; vaciar(); if(!t){ std::vector<uint8_t> z(960*544*4,0); t=nueva(960,544,z.data()); } glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,din[t].id); glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,960,544); return t; }
// Pantalla de carga (carga.h): imagen, que se hace, porcentaje y version del juego. k<0: sin barra
std::string versionJuego; static bool cargaOn=false;
void cartel(const std::string& titulo,const std::string& aviso,const std::string& paso,float k){ if(!cargaOn) return; static std::vector<uint8_t> px; carga::Estado e; e.titulo=titulo; e.aviso=aviso; e.paso=paso; e.version=versionJuego; e.fraccion=k; carga::pinta(e,px);
#ifndef __vita__
    if(const char* f=getenv("RM_CARGA")) if(FILE* q=fopen(f,"wb")){ fprintf(q,"P6 960 544 255\n"); for(size_t i=0;i<px.size();i+=4) fwrite(&px[i],1,3,q); fclose(q); }
#endif
    if(portada) borrar(portada); portada=nueva(960,544,px.data()); plat::Mando m; plat::cuadro(m); cuadroNuevo(); E=Estado(); shader(-1); limpiar(0,1); orto(0,0,960,544); V v[6]={{0,0,0,0,0,255,255,255,255},{960,0,0,1,0,255,255,255,255},{960,544,0,1,1,255,255,255,255},{0,0,0,0,0,255,255,255,255},{960,544,0,1,1,255,255,255,255},{0,544,0,0,1,255,255,255,255}}; tri(portada,v,6); vaciar(); plat::presentar(); }
static void barra(float k,const std::string& paso){ cartel("Preparando el juego","Solo la primera vez. No cierres la aplicación.",paso,k); }
void cargaFin(){ if(portada) borrar(portada); portada=0; carga::cerrar(); cargaOn=false; }
void inicio(){ carga::abrir(plat::recurso("carga/fondo.png"),plat::recurso("carga/letra.ttf")); cargaOn=true; for(int i=0;i<3;i++) cartel("Cargando...","","",-1); }
static Tex* resuelve(int t);
#ifdef __vita__
// Todos los shaders se compilan en el primer arranque; despues salen de cache/ en milisegundos
static void preparaSh(){ int n=(int)R.D.sha.size(),mal=0; double t=plat::segundos(); if((int)prog.size()<n) prog.resize(n); for(int i=0;i<n;i++){  if(R.D.sha[i]=="__shd_scribble_msdf"){ prog[i].estado=2; continue; } /* letras MSDF: el juego no las usa y el compilador se rompe */ if(P(i).estado!=1) mal++; } registro("[shader] %d preparados en %.1f s, %d mal\n",n,plat::segundos()-t,mal); }
#else
static void preparaSh(){}
#endif
// ---- laminas por trozos de 128x128 (trozos.h): solo esta en memoria lo que se ve
static bool trozosOn(){ static const bool b=getenv("RM_ENTERAS")==nullptr; return b; }   // RM_ENTERAS=1 (PC): laminas enteras, para comparar
#ifdef __vita__
static const size_t TOPE_B=56u<<20;
#else
static const size_t TOPE_B=(size_t)(getenv("RM_TOPE")?atoi(getenv("RM_TOPE")):56)<<20;
#endif
struct Blq{ GLuint id=0; int64_t uso=0; }; static std::unordered_map<uint32_t,Blq> blq; static size_t memB=0,memBPico=0; static GLuint blqId=0,claro=0; Cargas gCar;
void prepara(){ preparaSh(); if(!trozosOn()) return; plat::carpeta(plat::guardado("cache")); int n=(int)R.D.tex.size(),hechas=0; double t=plat::segundos();
    for(int i=0;i<n;i++) if(!trozos::vale(i)){ std::string pq="Imágenes "+std::to_string(i+1)+" de "+std::to_string(n); barra((float)i/n,pq); double a=plat::segundos(),ult=a; if(!trozos::hace(i,[&](float k){ double h=plat::segundos(); if(h-ult>.5){ ult=h; barra((i+k)/n,pq); } })) registro("[tex] no se pudo preparar la lamina %d%s\n",i,R.D.tex[i].fich.empty()?"":" (archivo suelto)"); else { hechas++; registro("[tex] lamina %d preparada en %.1f s\n",i,plat::segundos()-a); } }
    if(hechas) registro("[tex] %d laminas preparadas en %.0f s\n",hechas,plat::segundos()-t); std::vector<uint8_t> z(4*4*4,0); claro=hazTex(4,4,z.data()); }
// Trozo listo para usar; 0 si es transparente entero
static GLuint trozoTex(int t,int bx,int by){ if(trozos::vacio(t,bx,by)) return 0; Blq& b=blq[(uint32_t)t<<10|by<<5|bx]; b.uso=cuadroN; if(b.id) return b.id; static std::vector<uint8_t> p(trozos::L*trozos::L*4); double t0=plat::segundos(); const size_t m=p.size();
    if(memB+m>TOPE_B){ /* suelta de una vez los que llevan mas tiempo sin usarse */ std::vector<std::pair<int64_t,uint32_t>> v; for(auto& q:blq) if(q.second.id&&q.second.uso<cuadroN-1) v.push_back({q.second.uso,q.first}); size_t k=std::min(v.size(),(size_t)32); std::partial_sort(v.begin(),v.begin()+k,v.end()); for(size_t i=0;i<k;i++){ auto q=blq.find(v[i].second); glDeleteTextures(1,&q->second.id); memB-=m; blq.erase(q); gCar.sueltos++; } }
    if(!trozos::lee(t,bx,by,p.data())){ static int av=0; if(av++<20) registro("[tex] trozo %d,%d de la lamina %d no se puede leer\n",bx,by,t); memset(p.data(),0,p.size()); } GLuint id=hazTex(trozos::L,trozos::L,p.data()); blq[(uint32_t)t<<10|by<<5|bx].id=id; memB+=m; memBPico=std::max(memBPico,memB); double d=(plat::segundos()-t0)*1000; gCar.n++; gCar.ms+=d; gCar.peor=std::max(gCar.peor,d); return id; }
size_t memTrozos(){ return memBPico; }
static Tex* resuelve(int t){ if(t>=SUP){ auto i=sup.find(t-SUP); return i==sup.end()?nullptr:&i->second.t; } if(t>=DIN){ auto i=din.find(t); return i==din.end()?nullptr:&i->second; } if(t<0||t>=(int)R.D.tex.size()||trozosOn()) return nullptr; Tex& x=pag[t]; x.uso=cuadroN; if(x.id) return &x;
    double t0=plat::segundos(); std::vector<uint8_t> p; int w=R.D.tex[t].w,h=R.D.tex[t].h; CabP cp{}; if(!(dxtOn()&&leeP(t,cp,&p))&&(cp.fmt=0,!R.D.textura(t,p,w,h))){ registro("[tex] pagina %d no se puede leer\n",t); pag.erase(t); return nullptr; } cp.w=w; cp.h=h; size_t m=pesoP(cp); while(memP+m>TOPE){ auto v=pag.end(); for(auto i=pag.begin();i!=pag.end();++i) if(i->second.id&&i->second.uso<cuadroN&&(v==pag.end()||i->second.uso<v->second.uso)) v=i; if(v==pag.end()) break; glDeleteTextures(1,&v->second.id); if(v->second.pal) glDeleteTextures(1,&v->second.pal); memP-=v->second.mem; registro("[tex] suelta pagina %d\n",v->first); pag.erase(v); }
    x.id=cp.fmt==2?hazTex(w,h,p.data(),GL_LUMINANCE):cp.fmt?hazDxt(w,h,p):hazTex(w,h,p.data()); if(cp.fmt==2) x.pal=hazTex(1024,paleta::altoPal(w,h),p.data()+(size_t)w*h); x.w=w; x.h=h; x.mem=m; memP+=m; registro("[tex] pagina %d %dx%d en %.0f ms, %d MiB\n",t,w,h,(plat::segundos()-t0)*1000,(int)(memP>>20)); return &x; }
size_t memTex(){ return memP+memB; }
bool tam(int t,int& w,int& h){ if(t>=0&&t<(int)R.D.tex.size()){ w=R.D.tex[t].w; h=R.D.tex[t].h; return true; } Tex* x=t<0?nullptr:resuelve(t); if(!x){ w=h=4; return false; } w=x->w; h=x->h; return true; }
int nueva(int w,int h,const uint8_t* p){ static int sig=DIN; vaciar(); Tex t; t.id=hazTex(w,h,p); t.w=w; t.h=h; din[sig]=t; return sig++; }
static void usada(int tex); void borrar(int t){ auto i=din.find(t); if(i==din.end()) return; vaciar(); usada(t); glDeleteTextures(1,&i->second.id); din.erase(i); }
// Grupo fijo de framebuffers reales, nunca se borran (la Vita cae al usar ~48 distintos en la sesion; uno por tamano no basta:
// la ciudad pide mas de 100 tamanos). La textura se engancha al usarlo; se reutiliza uno libre o el que lleva mas sin usarse
struct Marco{ GLuint id=0,tex=0; uint32_t uso=0; }; static Marco fbo[8]; static uint32_t usoFbo=0;
static Marco& marco(GLuint tex){ Marco* m=nullptr; for(auto& f:fbo) if(f.id&&f.tex==tex) return f; for(auto& f:fbo) if(f.id&&!f.tex) return f; for(auto& f:fbo) if(!f.id) return f; for(auto& f:fbo) if(!m||f.uso<m->uso) m=&f; return *m; }
// En la Vita la ultima fila de un lienzo impar (135) no se pinta: por dentro se reserva par y pinta1() ajusta las coordenadas
#ifdef __vita__
static const int PAR=1;
#else
static const int PAR=0;
#endif
static void enlazaFbo(Sup* s){ if(!s){ glBindFramebuffer(GL_FRAMEBUFFER,0); glViewport(0,0,960,544); return; } Marco& f=marco(s->t.id); f.uso=++usoFbo; if(!f.id) glGenFramebuffers(1,&f.id); glBindFramebuffer(GL_FRAMEBUFFER,f.id); if(f.tex!=s->t.id){ glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,s->t.id,0); f.tex=s->t.id; } 
#ifdef __vita__
    glViewport(0,0,s->t.w+(s->t.w&1),s->t.h+(s->t.h&1)); }   // vitaGL parte la vista con >>1: con 135 dibujaba 134 filas. Vista par y se compensa en prepara()
#else
    glViewport(0,0,s->t.w,s->t.h); }
#endif
static void destinoReal(){ auto i=sup.find(act); enlazaFbo(act<0||i==sup.end()?nullptr:&i->second); }
// ---- 60 imagenes por segundo con la logica a 30 (docs/SESENTA.md). El dibujo de cada paso se graba; entre un paso y el
// siguiente se vuelve a pintar con cada pieza y la camara a medio camino. Solo se desplaza: ni se deforma ni se inventan dibujos.
bool graba=false; int64_t quien=0; Origen orig; static bool corteP=true;
struct Pieza{ int64_t q; int spr,ini,n; float x,y,w,h,dx,dy; bool org; };
struct Orden{ int tipo; int act,tex,sh,ini,n,p0,p1,prim; uint32_t col; float alfa; Estado e; float m[3][16]; Formato f; };   // tipo 0 limpiar, 1 triangulos, 2 vertices del juego
struct Grab{ std::vector<Orden> o; std::vector<V> v; std::vector<Pieza> p; std::vector<uint8_t> d; float cam[2]={0,0}; bool hayCam=false; void nada(){ o.clear(); v.clear(); p.clear(); d.clear(); hayCam=false; } };
static Grab gA,gB; static Grab *ya=&gA,*an=&gB; static bool vale=false,mueve=false; static float cdx=0,cdy=0; static std::vector<Pieza> loteP; static const char* motivo=""; Sesenta gSes;
static void rompe(const char* m){ if(graba&&!*motivo) motivo=m; }
static void usada(int tex){ for(auto& o:ya->o) if(o.tex==tex){ if(!*motivo) motivo="textura borrada tras usarla"; vale=false; return; } }
static Orden& apunta(int tipo){ ya->o.emplace_back(); Orden& o=ya->o.back(); o.tipo=tipo; o.act=act; o.tex=-1; o.sh=shAct; o.ini=o.n=o.p0=o.p1=o.prim=0; o.col=0; o.alfa=0; o.e=E; memcpy(o.m,M,sizeof o.m); return o; }
void corte(){ corteP=true; }
void camaraYa(){ if(!graba) return; vaciar(); ya->cam[0]=M[0][12]; ya->cam[1]=M[0][13]; ya->hayCam=true; }
static void aCero(){ glDisable(GL_SCISSOR_TEST); glColorMask(1,1,1,1); glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT); puOk=false; }
int supCrear(int w,int h,int id){ static int sig=1; if(w<1||h<1||w>4096||h>4096) lanzar("tamano de superficie no valido: "+std::to_string(w)+"x"+std::to_string(h)); vaciar(); double t0=gMideGl?plat::segundos():0; if(id<0) id=sig++; Sup s; s.t.w=w; s.t.h=h; s.t.id=hazTex(w+(w&PAR),h+(h&PAR),nullptr); sup[id]=s; if(getenv("RM_SUPT")) plat::registro("[sup] crea %d %dx%d vivas %d\n",id,w,h,(int)sup.size()); enlazaFbo(&sup[id]); aCero(); destinoReal(); if(gMideGl){ gTSup+=plat::segundos()-t0; gNSup++; } return id; }
bool supHay(int s){ return sup.count(s)!=0; }
void supLibre(int s){ auto i=sup.find(s); if(i==sup.end()) return; vaciar(); for(auto& f:fbo) if(f.tex==i->second.t.id) f.tex=0; glDeleteTextures(1,&i->second.t.id); sup.erase(i); usada(SUP+s); if(act==s){ act=-1; destinoReal(); } }
void supMedir(int s,int w,int h){ auto i=sup.find(s); if(i!=sup.end()&&i->second.t.w==w&&i->second.t.h==h) return; int a=act; supLibre(s); supCrear(w,h,s); act=a; destinoReal(); }
bool supDestino(int s){ auto i=sup.find(s); if(i==sup.end()) return false; vaciar(); Guarda g; g.s=act; memcpy(g.v,M[0],64); memcpy(g.p,M[1],64); pila.push_back(g); act=s; enlazaFbo(&i->second); orto(0,0,i->second.t.w,i->second.t.h); return true; }
void supVuelve(){ if(pila.empty()) return; vaciar(); Guarda g=pila.back(); pila.pop_back(); act=g.s; memcpy(M[0],g.v,64); memcpy(M[1],g.p,64); destinoReal(); }
int supActual(){ return act; }
bool supLeer(int s,std::vector<uint8_t>& p){ auto i=sup.find(s); if(i==sup.end()) return false; vaciar();
    enlazaFbo(&i->second); const int w=i->second.t.w,h=i->second.t.h,W=w+(w&PAR),H=h+(h&PAR); p.resize((size_t)W*H*4); glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,p.data()); destinoReal();
    if(W!=w) for(int y=1;y<h;y++) memmove(&p[(size_t)y*w*4],&p[(size_t)y*W*4],(size_t)w*4); p.resize((size_t)w*h*4); return true; } // lienzo par por dentro: se lee entero y se recorta
bool leerTex(int t,std::vector<uint8_t>& p,int& w,int& h){ if(t>=SUP){ tam(t,w,h); return supLeer(t-SUP,p); } if(t<0||t>=(int)R.D.tex.size()) return false; return R.D.textura(t,p,w,h); }
void supEscribir(int s,const uint8_t* p){ auto i=sup.find(s); if(i==sup.end()) return; vaciar(); glBindTexture(GL_TEXTURE_2D,i->second.t.id); glTexSubImage2D(GL_TEXTURE_2D,0,0,0,i->second.t.w,i->second.t.h,GL_RGBA,GL_UNSIGNED_BYTE,p); }
void supCopia(int d,int x,int y,int s,int sx,int sy,int w,int h){ int W,H; if(!supHay(d)||!tam(SUP+s,W,H)) return; if(w<0){ sx=sy=0; w=W; h=H; } Estado g=E; int sh=shAct; float mu[16]; memcpy(mu,M[2],64); vaciar(); if(!supDestino(d)) return; shAct=-1; E=Estado(); E.s=E.sa=2; E.d=E.da=1; memset(M[2],0,64); M[2][0]=M[2][5]=M[2][10]=M[2][15]=1; float a=(float)sx/W,b=(float)sy/H,c=(float)(sx+w)/W,e=(float)(sy+h)/H,X=(float)x,Y=(float)y,Z=X+w,T=Y+h; V v[6]={{X,Y,0,a,b,255,255,255,255},{Z,Y,0,c,b,255,255,255,255},{Z,T,0,c,e,255,255,255,255},{X,Y,0,a,b,255,255,255,255},{Z,T,0,c,e,255,255,255,255},{X,T,0,a,e,255,255,255,255}}; tri(SUP+s,v,6); supVuelve(); E=g; shAct=sh; memcpy(M[2],mu,64); }
extern bool mudo; static void limpiaYa(uint32_t c,float a);
void limpiar(uint32_t c,float a){ if(mudo&&act<=0) return; vaciar(); if(espia) registro("[dib] sup %d limpia %06x %.2f\n",act,c,a); if(graba&&act<=0){ Orden& o=apunta(0); o.col=c; o.alfa=a; if(act<0) return; } limpiaYa(c,a); }
static void limpiaYa(uint32_t c,float a){ glDisable(GL_SCISSOR_TEST); glColorMask(E.masc[0],E.masc[1],E.masc[2],E.masc[3]); puOk=false; glClearColor((c&255)/255.f,(c>>8&255)/255.f,(c>>16&255)/255.f,a); glClear(GL_COLOR_BUFFER_BIT); }
void mul(const float* a,const float* b,float* r){ float t[16]; for(int i=0;i<4;i++) for(int j=0;j<4;j++){ float s=0; for(int k=0;k<4;k++) s+=a[i*4+k]*b[k*4+j]; t[i*4+j]=s; } memcpy(r,t,64); }
void matriz(int i,const float* m){ if(!memcmp(M[i],m,64)) return; vaciar(); memcpy(M[i],m,64); }
void orto(double x,double y,double w,double h,double ang){ vaciar(); double a=ang*M_PI/180,c=cos(a),s=sin(a),cx=x+w/2,cy=y+h/2; float v[16]={(float)c,(float)-s,0,0,(float)s,(float)c,0,0,0,0,1,0,(float)(-cx*c-cy*s),(float)(cx*s-cy*c),16000,1}; memcpy(M[0],v,64); float p[16]={(float)(2/w),0,0,0,0,(float)(2/h),0,0,0,0,1/32000.f,0,0,0,0,1}; memcpy(M[1],p,64); }
void tocado(){ vaciar(); }
static GLenum fac(int m){ switch(m){ case 1: return GL_ZERO; case 2: return GL_ONE; case 3: return GL_SRC_COLOR; case 4: return GL_ONE_MINUS_SRC_COLOR; case 5: return GL_SRC_ALPHA; case 6: return GL_ONE_MINUS_SRC_ALPHA; case 7: return GL_DST_ALPHA; case 8: return GL_ONE_MINUS_DST_ALPHA; case 9: return GL_DST_COLOR; case 10: return GL_ONE_MINUS_DST_COLOR; case 11: return GL_SRC_ALPHA_SATURATE; } return GL_ONE; }
int gLienzo=0; /* --lienzo 1: sin pasar por alto el lienzo; 2: igual, con el orden antiguo de mezcla */
static void estados(){ if(puOk&&!memcmp(&pu,&E,sizeof E)) return; pu=E; puOk=true; if(E.mezcla||gLienzo==2){ if(E.mezcla) glEnable(GL_BLEND); else glDisable(GL_BLEND); glBlendFuncSeparate(fac(E.s),fac(E.d),fac(E.sa),fac(E.da)); } else { glBlendFunc(GL_ONE,GL_ZERO); glDisable(GL_BLEND); } glColorMask(E.masc[0],E.masc[1],E.masc[2],E.masc[3]); if(E.cull){ glEnable(GL_CULL_FACE); glCullFace(GL_BACK); glFrontFace(E.cull==1?GL_CCW:GL_CW); } else glDisable(GL_CULL_FACE); }
static int copiaPropia=0; // una superficie no puede leerse a si misma mientras se dibuja en ella
static void pega(int u,int t){ Tex* x=nullptr; if(t>=SUP&&t-SUP==act){ int w,h; tam(t,w,h); static int id=-1; copiaPropia++; if(id<0) id=900000; int sh=shAct; supMedir(id,w,h); supCopia(id,0,0,act,0,0,-1,0); shAct=sh; x=resuelve(SUP+id); } else if(t>=0) x=resuelve(t); if(u==0&&blqId){ glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,blqId); return; } glActiveTexture(GL_TEXTURE0+u); glBindTexture(GL_TEXTURE_2D,x?x->id:blanca); if(!x) return; int l=x->pal?0:E.lin[u],r=E.rep[u]; if(x->lin!=l){ x->lin=l; glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,l?GL_LINEAR:GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,l?GL_LINEAR:GL_NEAREST); } if(x->rep!=r){ x->rep=r; glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,r?GL_REPEAT:GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,r?GL_REPEAT:GL_CLAMP_TO_EDGE); } }
static void prepara(int tex){ int n=0; if(shAct>=0&&P(shAct).estado==1) n=(int)P(shAct).mu.size(); for(int i=n;i>0;i--) pega(i,etapaT[i]); pega(0,tex); bool suyo=shAct>=0&&P(shAct).estado==1; const Tex* pg=nullptr; if(tex>=0&&tex<(int)R.D.tex.size()){ auto i=pag.find(tex); if(i!=pag.end()&&i->second.pal) pg=&i->second; }
    if(pg&&suyo){ static bool ya=false; if(!ya) registro("[tex] shader del juego %d sobre la pagina %d en 8 bits: saldria mal\n",shAct,tex); ya=true; } if(pg&&!suyo){ glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D,pg->pal); n=1; }
    if(n) glActiveTexture(GL_TEXTURE0); estados(); bool llano=!gSinSimple&&!E.niebla&&!E.test; Prog& p=suyo?P(shAct):pg?conPal[llano?0:1]:llano?simple:base; if(enUso!=p.id){ glUseProgram(p.id); enUso=p.id; }
    float m[80]; memcpy(m,M[0],64); memcpy(m+16,M[1],64); if(act<0) for(int i=0;i<4;i++) m[16+i*4+1]*=-1; memcpy(m+32,M[2],64); mul(M[2],M[0],m+48); mul(m+48,m+16,m+64); { /* 1/32 de punto a la izquierda y arriba: con posiciones en .5 el centro cae justo en el borde del texel y la GPU de la Vita se come columnas */ int vw=960,vh=544; if(act>=0) tam(SUP+act,vw,vh); m[76]-=.0625f/vw; m[77]+=(act<0?.0625f:-.0625f)/vh;
#ifdef __vita__
        if(vw&1){ float k=(float)vw/(vw+1); for(int i=0;i<4;i++) m[64+i*4]=m[64+i*4]*k+(k-1)*m[67+i*4]; } if(vh&1){ float k=(float)vh/(vh+1); for(int i=0;i<4;i++) m[65+i*4]=m[65+i*4]*k+(k-1)*m[67+i*4]; }
#endif
    } if(p.mat!=-1&&(gSinUni||!p.hayM||memcmp(p.ult,m,sizeof m))){ glUniformMatrix4fv(p.mat,5,GL_FALSE,m); memcpy(p.ult,m,sizeof m); p.hayM=true; } float col[4]={(E.colN&255)/255.f,(E.colN>>8&255)/255.f,(E.colN>>16&255)/255.f,1};
    if(pg&&!suyo){ float t[4]={(float)pg->w,(float)pg->h,(float)(pg->w/256),(float)paleta::altoPal(pg->w,pg->h)}; int i=llano?0:1; glUniform4fv(pTam[i],1,t); if(i){ float f=E.niebla?1.f:0.f,c=E.test?E.ref:-1.f; glUniform1fv(pNie,1,&f); glUniform1fv(pCor,1,&c); if(p.ncol!=-1) glUniform4fv(p.ncol,1,col); } } else if(&p==&simple){} else if(&p==&base){ float f=E.niebla?1.f:0.f,c=E.test?E.ref:-1.f; glUniform1fv(bNie,1,&f); glUniform1fv(bCor,1,&c); if(p.ncol!=-1) glUniform4fv(p.ncol,1,col); } else { if(p.luz!=-1) glUniform1i(p.luz,0); if(p.nv!=-1) glUniform1i(p.nv,E.niebla); if(p.np!=-1) glUniform1i(p.np,E.niebla); if(p.ncol!=-1) glUniform4fv(p.ncol,1,col); if(p.at!=-1) glUniform1i(p.at,E.test); if(p.ref!=-1) glUniform1fv(p.ref,1,&E.ref); float z=0; if(p.ini!=-1) glUniform1fv(p.ini,1,&z); if(p.rcp!=-1) glUniform1fv(p.rcp,1,&z); } gDib++; }
static void atrib(const Formato& f,const uint8_t* b){ bool h[5]={}; for(auto& c:f.c) if(c.uso<5&&!h[c.uso]){ h[c.uso]=true; glEnableVertexAttribArray(c.uso); glVertexAttribPointer(c.uso,c.n,c.byte?GL_UNSIGNED_BYTE:GL_FLOAT,c.byte?GL_TRUE:GL_FALSE,f.paso,b+c.desp); } for(int i=0;i<5;i++) if(!h[i]){ if(i) glDisableVertexAttribArray(i); if(i==1||i==4) glVertexAttrib4f(i,1,1,1,1); } }
// Vertices siempre con puntero del cliente. Un bufer mapeado en rueda se probo en la Vita: rompia el dibujo y no ganaba velocidad (22-12-2026).
static const uint8_t* aRueda(const uint8_t* d,size_t){ glBindBuffer(GL_ARRAY_BUFFER,0); return d; }
static Formato fmtV(){ Formato f; f.c={{0,3,0,false},{2,2,12,false},{1,4,20,true}}; f.paso=sizeof(V); return f; }
// Piezas sin escalar ni girar sobre una superficie 1:1: al pixel que les toca (centro cubierto => k=ceil(x-.5), lo mismo que haria una GPU exacta).
// En la Vita la interpolacion de un atlas de 4096 no distingue el borde del texel y se perdian columnas de letras y personajes en posiciones .5
static void cuadra(std::vector<V>& l){ int w=960,h=544,W,H; if(act>=0) tam(SUP+act,w,h); const float* m=M[0]; const float* p=M[1]; for(int i=0;i<16;i++) if(M[2][i]!=(i%5==0?1.f:0.f)) return;
    if(m[0]!=1||m[5]!=1||m[1]!=0||m[4]!=0||p[1]!=0||p[4]!=0||p[12]!=0||p[13]!=0||fabsf(p[0]*w/2-1)>1e-5f||fabsf(p[5]*h/2-1)>1e-5f||!tam(loteT,W,H)) return; const double ox=m[12]+w/2.,oy=m[13]+h/2.;
    for(size_t i=0;i+6<=l.size();){ V* v=&l[i]; const V &a=v[0],&b=v[1],&c=v[2],&d=v[5]; bool q=!memcmp(&v[3],&a,20)&&!memcmp(&v[4],&c,20)&&a.y==b.y&&b.x==c.x&&c.y==d.y&&d.x==a.x&&a.u==d.u&&b.u==c.u&&a.v==b.v&&c.v==d.v; if(!q){ i+=3; continue; } i+=6;
        if(fabsf(fabsf(b.x-a.x)-fabsf(b.u-a.u)*W)>.01f||fabsf(fabsf(c.y-b.y)-fabsf(c.v-b.v)*H)>.01f) continue; /* un solo ajuste para toda la pieza: esquina a esquina, un caso limite le quitaba una fila */ const float dx=(float)(ceil(a.x+ox-.5-1e-3)-ox-a.x),dy=(float)(ceil(a.y+oy-.5-1e-3)-oy-a.y); for(int k=0;k<6;k++){ v[k].x+=dx; v[k].y+=dy; } } }
static void pinta1(int tex,const std::vector<V>& l);
// Reparte los triangulos de una lamina entre sus trozos, en el mismo orden, y se salta lo que cae fuera de la pantalla
static void pinta(int tex,const std::vector<V>& l){ if(tex<0||tex>=(int)R.D.tex.size()||!trozosOn()){ pinta1(tex,l); return; }
    const float W=(float)R.D.tex[tex].w,H=(float)R.D.tex[tex].h,B=trozos::L; float m[16]; mul(M[2],M[0],m); mul(m,M[1],m); static std::vector<V> s; s.clear(); GLuint cual=0; auto suelta=[&]{ if(s.empty()) return; blqId=cual; pinta1(tex,s); blqId=0; s.clear(); };
    auto fuera=[&](const V* v,int n){ float a=9,b=9,c=-9,d=-9; for(int i=0;i<n;i++){ float x=v[i].x*m[0]+v[i].y*m[4]+m[12],y=v[i].x*m[1]+v[i].y*m[5]+m[13]; a=std::min(a,x); c=std::max(c,x); b=std::min(b,y); d=std::max(d,y); } return a>1||c<-1||b>1||d<-1; };
    const bool salta=E.mezcla&&(E.s==5||E.s==2)&&(E.d==6||E.d==2); auto echa=[&](int bx,int by,const V* v,int n){ if(fuera(v,n)) return; GLuint id=trozoTex(tex,bx,by); if(!id){ if(salta&&E.s==5) return; id=claro; } if(id!=cual){ suelta(); cual=id; } for(int i=0;i<n;i++){ V q=v[i]; q.u=(q.u*W-bx*B)/B; q.v=(q.v*H-by*B)/B; s.push_back(q); } };
    auto mez=[](const V& a,const V& b,float t){ V r=a; r.x+=(b.x-a.x)*t; r.y+=(b.y-a.y)*t; r.u+=(b.u-a.u)*t; r.v+=(b.v-a.v)*t; auto c=[&](uint8_t p,uint8_t q){ return (uint8_t)(p+(q-p)*t+.5f); }; r.r=c(a.r,b.r); r.g=c(a.g,b.g); r.b=c(a.b,b.b); r.a=c(a.a,b.a); return r; };
    for(size_t i=0;i+3<=l.size();){ const V* v=&l[i]; const float e=.02f; bool q=i+6<=l.size()&&!memcmp(&v[3],&v[0],sizeof(V))&&!memcmp(&v[4],&v[2],sizeof(V)); if(q){ /* rectangulo de la lamina, derecho o girado: se corta en columnas y filas */ const V &a=v[0],&b=v[1],&c=v[2],&d=v[5]; q=a.v==b.v&&c.v==d.v&&a.u==d.u&&b.u==c.u&&fabsf(a.x+c.x-b.x-d.x)<e&&fabsf(a.y+c.y-b.y-d.y)<e&&a.u!=b.u&&a.v!=d.v; }
        const int n=q?6:3; float u0=9e9,u1=-9e9,v0=9e9,v1=-9e9; for(int k=0;k<n;k++){ float x=v[k].u*W,y=v[k].v*H; u0=std::min(u0,x); u1=std::max(u1,x); v0=std::min(v0,y); v1=std::max(v1,y); } const int mx=(int)(W/B)-1,my=(int)(H/B)-1; int a0=std::max(0,std::min(mx,(int)floorf((u0+e)/B))),a1=std::max(a0,std::min(mx,(int)floorf((u1-e)/B))),b0=std::max(0,std::min(my,(int)floorf((v0+e)/B))),b1=std::max(b0,std::min(my,(int)floorf((v1-e)/B)));
        if(a0==a1&&b0==b1){ echa(a0,b0,v,n); i+=n; continue; }
        if(q){ const V &a=v[0],&b=v[1],&c=v[2],&d=v[5]; const float ua=a.u*W,ub=b.u*W,va=a.v*H,vd=d.v*H; for(int y=b0;y<=b1;y++) for(int x=a0;x<=a1;x++){ float x0=std::max(u0,x*B),x1=std::min(u1,(x+1)*B),y0=std::max(v0,y*B),y1=std::min(v1,(y+1)*B); if(x1<=x0||y1<=y0) continue; auto pt=[&](float u,float w){ float s=(u-ua)/(ub-ua),t=(w-va)/(vd-va); V r=mez(mez(a,b,s),mez(d,c,s),t); r.u=u/W; r.v=w/H; return r; }; V p=pt(x0,y0),q2=pt(x1,y0),r=pt(x1,y1),z=pt(x0,y1),o[6]={p,q2,r,p,r,z}; echa(x,y,o,6); } i+=6; continue; }
        // triangulo suelto: recorte por los cuatro lados de cada trozo
        for(int y=b0;y<=b1;y++) for(int x=a0;x<=a1;x++){ std::vector<V> p(v,v+3),z; for(int l4=0;l4<4&&!p.empty();l4++){ const float lim=(l4<2?x+(l4&1):y+(l4&1))*B; auto dd=[&](const V& a){ float w=l4<2?a.u*W:a.v*H; return l4&1?lim-w:w-lim; }; z.clear(); for(size_t k=0;k<p.size();k++){ const V &a=p[k],&b=p[(k+1)%p.size()]; float da=dd(a),db=dd(b); if(da>=0) z.push_back(a); if((da<0)!=(db<0)) z.push_back(mez(a,b,da/(da-db))); } p.swap(z); } for(size_t k=1;k+1<p.size();k++){ V o[3]={p[0],p[k],p[k+1]}; echa(x,y,o,3); } } i+=3; }
    suelta(); }
static void pinta1(int tex,const std::vector<V>& l0){ const std::vector<V>* pl=&l0;
#ifdef __vita__
    if(tex>=SUP){ auto i=sup.find(tex-SUP); if(i!=sup.end()){ const int w=i->second.t.w,h=i->second.t.h; if((w|h)&1){ static std::vector<V> z; z=l0; const float a=(float)w/(w+(w&1)),b=(float)h/(h+(h&1)); for(auto& v:z){ v.u*=a; v.v*=b; } pl=&z; } } }
#endif
    const std::vector<V>& l=*pl; static const Formato f=fmtV(); double t0=gMideGl?plat::segundos():0; prepara(tex); atrib(f,aRueda((const uint8_t*)l.data(),l.size()*sizeof(V))); glDrawArrays(GL_TRIANGLES,0,(GLsizei)l.size()); glBindBuffer(GL_ARRAY_BUFFER,0); if(gMideGl) gTGl+=plat::segundos()-t0; gVert+=(int)l.size(); }
void vaciar(){ if(lote.empty()) return; std::vector<V> l; l.swap(lote); std::vector<Pieza> lp; lp.swap(loteP); for(auto& p:lp){ p.dx=l[p.ini].x; p.dy=l[p.ini].y; } cuadra(l); if(espia) registro("[dib] sup %d sh %d tex %d n %d (%.0f,%.0f)-(%.0f,%.0f) col %02x%02x%02x%02x mez %d %d,%d niebla %d\n",act,shAct,loteT,(int)l.size(),l[0].x,l[0].y,l[2].x,l[2].y,l[0].r,l[0].g,l[0].b,l[0].a,E.mezcla,E.s,E.d,E.niebla);
    if(graba&&act<=0){ if(act==0&&(shAct>=0||loteT==SUP)) rompe("efecto especial en el lienzo"); Orden& o=apunta(1); o.tex=loteT; o.ini=(int)ya->v.size(); o.n=(int)l.size(); o.p0=(int)ya->p.size(); for(auto& p:lp){ p.x+=l[p.ini].x-p.dx; p.y+=l[p.ini].y-p.dy; p.dx=p.dy=0; p.ini+=o.ini; ya->p.push_back(p); } o.p1=(int)ya->p.size(); ya->v.insert(ya->v.end(),l.begin(),l.end()); }
    if(!(graba&&act<0)) pinta(loteT,l); l.clear(); lp.clear(); if(lote.empty()){ lote.swap(l); loteP.swap(lp); } }
bool mudo=false;
void tri(int t,const V* v,int n){ if(mudo&&act<=0) return; /* las superficies del juego si se pintan: de ellas salen suelos y fotos */ if(t!=loteT||lote.size()+n>24000){ vaciar(); loteT=t; } if(graba&&act<=0){ Pieza p; p.q=quien; p.spr=orig.hay?orig.spr:-1; p.ini=(int)lote.size(); p.n=n; p.org=orig.hay; p.x=orig.hay?(float)orig.x:v[0].x; p.y=orig.hay?(float)orig.y:v[0].y; p.w=v[2].x-v[0].x; p.h=v[2].y-v[0].y; p.dx=p.dy=0; loteP.push_back(p); } lote.insert(lote.end(),v,v+n); }
// Empieza el dibujo de un paso: lo grabado antes pasa a ser "el paso anterior"
void grabaIni(){ std::swap(ya,an); ya->nada(); vale=false; mueve=false; motivo=""; graba=true; }
// Busca cada pieza en el paso anterior (mismo personaje o capa, mismo orden) y anota cuanto se ha movido
void grabaFin(){ vaciar(); graba=false; cdx=cdy=0; gSes.pasos++; const float LIM=48; int tapas=0; for(auto& o:ya->o) if(o.act<0&&o.tex==SUP){ tapas++; const V* v=&ya->v[o.ini]; if(o.n!=6||o.sh>=0||v[0].r!=255||v[0].g!=255||v[0].b!=255||v[0].a!=255||v[0].u!=0||v[0].v!=0||v[2].u!=1||v[2].v!=1) motivo="lienzo retocado"; } if(tapas!=1&&!*motivo) motivo="sin lienzo";
    if(corteP||!an->hayCam||!ya->hayCam){ corteP=false; gSes.cortes++; return; } if(*motivo){ gSes.fallos++; if(!gSes.por[motivo]++) registro("[60] sin imagen intermedia: %s (sala %d, paso %d)\n",motivo,R.sala,(int)R.pasos); return; }
    cdx=ya->cam[0]-an->cam[0]; cdy=ya->cam[1]-an->cam[1]; if(fabsf(cdx)>LIM||fabsf(cdy)>LIM){ cdx=cdy=0; gSes.cortes++; return; }
    // Parejas: mismo dueno y mismo dibujo (o mismo texto y letra). Si hay las mismas veces, por orden; si no, la mas cercana a
    // donde deberia estar. Lo que cambia de dibujo se empareja con lo que falta; lo que no tiene pareja sigue a su dueno.
    struct Ref{ int64_t q; int spr,i; }; static std::vector<Ref> A,B; static std::vector<char> uA,uB; auto llena=[](std::vector<Ref>& r,const std::vector<Pieza>& p){ r.clear(); for(size_t i=0;i<p.size();i++) r.push_back({p[i].q,p[i].spr,(int)i}); std::sort(r.begin(),r.end(),[](const Ref& x,const Ref& y){ return x.q!=y.q?x.q<y.q:x.spr!=y.spr?x.spr<y.spr:x.i<y.i; }); }; llena(A,an->p); llena(B,ya->p); uA.assign(an->p.size(),0); uB.assign(ya->p.size(),0);
    auto cuadran=[&](const Pieza& a,const Pieza& p){ return a.org==p.org&&(p.org||(a.n==p.n&&fabsf(a.w-p.w)<.01f&&fabsf(a.h-p.h)<.01f)); };
    for(size_t a=0,b=0;b<B.size();){ const int64_t q=B[b].q; size_t b1=b; while(b1<B.size()&&B[b1].q==q) b1++; while(a<A.size()&&A[a].q<q) a++; size_t a1=a; while(a1<A.size()&&A[a1].q==q) a1++;
        float gx=0,gy=0; bool hay=false; auto une=[&](int ia,int ib){ Pieza& p=ya->p[ib]; const Pieza& c=an->p[ia]; uA[ia]=uB[ib]=1; p.dx=p.x-c.x; p.dy=p.y-c.y; if(fabsf(p.dx)>LIM||fabsf(p.dy)>LIM) p.dx=p.dy=0; else if(!hay){ gx=p.dx; gy=p.dy; hay=true; } };
        for(int vez=0;vez<2;vez++) for(size_t i=a,j=b;j<b1;){ const int k=B[j].spr; size_t j1=j; while(j1<b1&&B[j1].spr==k) j1++; while(i<a1&&A[i].spr<k) i++; size_t i1=i; while(i1<a1&&A[i1].spr==k) i1++; const size_t na=i1-i,nb=j1-j;
            if(na==nb){ if(!vez) for(size_t z=0;z<nb;z++) if(cuadran(an->p[A[i+z].i],ya->p[B[j+z].i])) une(A[i+z].i,B[j+z].i); }
            else if(na&&vez) for(size_t z=0;z<nb;z++){ const Pieza& p=ya->p[B[j+z].i]; int m=-1; float md=1e9f; for(size_t w=z>64?z-64:0;w<na&&w<=z+64;w++){ const Pieza& c=an->p[A[i+w].i]; if(uA[A[i+w].i]||!cuadran(c,p)) continue; float d=fabsf(p.x-c.x-gx)+fabsf(p.y-c.y-gy); if(d<md){ md=d; m=A[i+w].i; } } if(m>=0&&md<=LIM) une(m,B[j+z].i); }
            i=i1; j=j1; }
        // cambios de dibujo (andar, golpear...): los sueltos de antes con los de ahora, solo si son los mismos
        int na=0,nb=0; for(size_t z=a;z<a1;z++) if(!uA[A[z].i]&&A[z].spr>=-1) na++; for(size_t z=b;z<b1;z++) if(!uB[B[z].i]&&B[z].spr>=-1) nb++;
        if(na==nb&&nb) for(size_t i=a,j=b;j<b1;j++){ if(uB[B[j].i]||B[j].spr<-1) continue; while(i<a1&&(uA[A[i].i]||A[i].spr<-1)) i++; if(i>=a1) break; if(cuadran(an->p[A[i].i],ya->p[B[j].i])) une(A[i].i,B[j].i); i++; }
        if(hay) for(size_t z=b;z<b1;z++) if(!uB[B[z].i]){ ya->p[B[z].i].dx=gx; ya->p[B[z].i].dy=gy; }
        a=a1; b=b1; }
    for(auto& p:ya->p) if(p.dx||p.dy){ mueve=true; break; }
    if(cdx||cdy) mueve=true; vale=true; }
// Pinta en la pantalla el paso grabado. t=1: tal cual; t<1: a esa parte del camino desde el paso anterior
bool repinta(float t){ vaciar(); struct Todo{ Estado e; float m[3][16]; int a,s; } g; g.e=E; memcpy(g.m,M,sizeof M); g.a=act; g.s=shAct; const bool medio=t<.999f&&vale&&mueve&&!gLienzo; const float k=1-t; auto cu=[](float x){ return roundf(x*4)/4; }; static std::vector<V> l; act=-1; destinoReal(); if(medio) gSes.medias++;
    auto uno=[&](const Orden& o,bool lienzo){ E=o.e; memcpy(M,o.m,sizeof M); shAct=o.sh; if(o.tipo==0){ limpiaYa(o.col,o.alfa); return; } if(o.tipo==2){ prepara(o.tex); atrib(o.f,aRueda(&ya->d[o.ini],(size_t)o.f.paso*o.n)); static const GLenum pr[]={0,GL_POINTS,GL_LINES,GL_LINE_STRIP,GL_TRIANGLES,GL_TRIANGLE_STRIP,GL_TRIANGLE_FAN}; glDrawArrays(pr[o.prim],0,o.n); return; }
        l.assign(ya->v.begin()+o.ini,ya->v.begin()+o.ini+o.n); if(lienzo){ for(int i=o.p0;i<o.p1;i++){ const Pieza& p=ya->p[i]; if(!p.dx&&!p.dy) continue; const float x=cu(p.dx*k),y=cu(p.dy*k); for(int j=0;j<p.n;j++){ V& v=l[p.ini-o.ini+j]; v.x-=x; v.y-=y; } } if(M[0][12]==ya->cam[0]&&M[0][13]==ya->cam[1]){ M[0][12]-=cu(cdx*k); M[0][13]-=cu(cdy*k); } } pinta(o.tex,l); };
    for(auto& o:ya->o){ if(o.act>=0) continue; if(!medio||o.tex!=SUP){ uno(o,false); continue; }
        // en vez de estirar el lienzo de 240x135, sus piezas se pintan directamente en la pantalla
        const V &a=ya->v[o.ini],&b=ya->v[o.ini+2]; auto px=[&](float x){ return (int)lroundf(((x+o.m[0][12])*o.m[1][0]+1)*480); }; auto py=[&](float y){ return (int)lroundf(((y+o.m[0][13])*o.m[1][5]+1)*272); }; int x0=px(a.x),x1=px(b.x),y0=py(a.y),y1=py(b.y); 
        glViewport(x0,544-y1,x1-x0,y1-y0); for(auto& q:ya->o) if(q.act==0){ uno(q,true); if(q.tipo==0){ glEnable(GL_SCISSOR_TEST); glScissor(x0,544-y1,x1-x0,y1-y0); } } glDisable(GL_SCISSOR_TEST); glViewport(0,0,960,544);
        // El juego estira su lienzo con la mezcla puesta: donde quedo transparente (fundidos) se oscurece contra el negro. Aqui igual, o parpadearia
        if(o.e.mezcla&&o.e.s==5&&o.e.d==6){ E=Estado(); E.s=1; E.d=7; E.sa=1; E.da=2; memcpy(M,o.m,sizeof M); shAct=-1; l.assign(ya->v.begin()+o.ini,ya->v.begin()+o.ini+o.n); pinta(-1,l); } }
    E=g.e; memcpy(M,g.m,sizeof M); act=g.a; shAct=g.s; puOk=false; destinoReal(); return medio; }
void shader(int i){ if(i==shAct) return; vaciar(); shAct=i; } int shaderActual(){ return shAct; } bool shaderBien(int i){ return i>=0&&i<(int)R.D.sha.size()&&P(i).estado==1; }
static int comps(int s,const std::string& n){ uint32_t e=R.D.lista(R.D.C["SHDR"].first)[s]; for(int k:{8,12}){ std::string t=R.D.txt(R.D.u(e+k)); size_t q=0; while((q=t.find("uniform",q))!=std::string::npos){ size_t f=t.find(';',q); std::string l=t.substr(q+7,f-q-7); q=f; size_t z=l.find(n); if(z==std::string::npos||(z&&(isalnum((unsigned char)l[z-1])||l[z-1]=='_'))||(z+n.size()<l.size()&&(isalnum((unsigned char)l[z+n.size()])||l[z+n.size()]=='_'))) continue; for(int c=2;c<5;c++) if(l.find("vec"+std::to_string(c))!=std::string::npos) return c; if(l.find("mat4")!=std::string::npos) return 16; if(l.find("mat3")!=std::string::npos) return 9; return 1; } } return 1; }
int uniforme(int s,const std::string& n){ auto k=std::make_pair(s,n); auto i=uniN.find(k); if(i!=uniN.end()) return i->second; GLint l=-1; if(shaderBien(s)){ l=glGetUniformLocation(P(s).id,n=="texture"?"textura_":n.c_str()); } int r=-1; if(l!=-1){ uni.push_back({s,l,n,comps(s,n)}); r=(int)uni.size()-1; } return uniN[k]=r; }
int muestreador(int s,const std::string& n){ if(!shaderBien(s)) return -1; auto& m=P(s).mu; for(size_t i=0;i<m.size();i++) if(m[i].first==n||(n=="texture"&&m[i].first=="textura_")) return (int)i+1; return n=="gm_BaseTexture"?0:-1; }
static bool usa(int u){ if(u<0||u>=(int)uni.size()||uni[u].sh!=shAct||shAct<0||P(shAct).estado!=1) return false; vaciar(); GLuint p=P(shAct).id; if(enUso!=p){ glUseProgram(p); enUso=p; } return true; }
void ponLista(int u,const std::vector<float>& v){ if(u<0||u>=(int)uni.size()) return; int c=uni[u].comp; if(c==16){ if(v.size()>=16) ponM(u,v.data()); return; } pon(u,v.data(),c,(int)v.size()/c); }
void pon(int u,const float* v,int c,int n){ if(!usa(u)||n<1) return; if(n==1&&uni[u].comp<5) c=uni[u].comp; GLint l=uni[u].loc; if(c==1) glUniform1fv(l,n,v); else if(c==2) glUniform2fv(l,n,v); else if(c==3) glUniform3fv(l,n,v); else glUniform4fv(l,n,v); }
void ponI(int u,int v){ if(usa(u)) glUniform1i(uni[u].loc,v); } void ponM(int u,const float* m){ if(usa(u)) glUniformMatrix4fv(uni[u].loc,1,GL_FALSE,m); }
void etapa(int e,int t){ if(e<1||e>7||etapaT[e]==t) return; vaciar(); etapaT[e]=t; }
void enviar(int prim,const Formato& f,const uint8_t* d,int n,int tex,unsigned& vbo,bool fijo){ if(n<1||(mudo&&act<=0)) return; vaciar(); if(espia) registro("[dib] sup %d sh %d tex %d enviar prim %d n %d paso %d\n",act,shAct,tex,prim,n,f.paso); if(espia&&getenv("RM_VERT")) for(int i=0;i<n;i+=6){ char z[400]; int m=0; const float* q=(const float*)(d+(size_t)i*f.paso); for(int j=0;j<f.paso/4&&m<360;j++) m+=snprintf(z+m,400-m," %.5g",q[j]); registro("  %s\n",z); } if(graba&&act<=0){ if(act==0) rompe("vertices propios en el lienzo"); else { Orden& o=apunta(2); o.tex=tex; o.f=f; o.n=n; o.prim=prim>0&&prim<7?prim:4; o.ini=(int)ya->d.size(); ya->d.insert(ya->d.end(),d,d+(size_t)f.paso*n); return; } } double t0=gMideGl?plat::segundos():0; prepara(tex); if(fijo&&!vbo){ GLuint b; glGenBuffers(1,&b); glBindBuffer(GL_ARRAY_BUFFER,b); glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)f.paso*n,d,GL_STATIC_DRAW); vbo=b; } if(fijo){ glBindBuffer(GL_ARRAY_BUFFER,vbo); atrib(f,nullptr); } else atrib(f,aRueda(d,(size_t)f.paso*n)); static const GLenum p[]={0,GL_POINTS,GL_LINES,GL_LINE_STRIP,GL_TRIANGLES,GL_TRIANGLE_STRIP,GL_TRIANGLE_FAN}; glDrawArrays(p[prim>0&&prim<7?prim:4],0,n); glBindBuffer(GL_ARRAY_BUFFER,0); gVert+=n; if(gMideGl) gTGl+=plat::segundos()-t0; }
void borrarVbo(unsigned v){ if(v){ GLuint b=v; glDeleteBuffers(1,&b); } }
void cuadroNuevo(){ static const bool ver=getenv("RM_PAG")!=nullptr; if(ver){ static int sl=-1; static std::map<int,int> u; if(sl!=R.sala){ if(sl>=0){ std::string z; for(auto& q:u) z+=" "+std::to_string(q.first); registro("[pag] sala %d:%s\n",sl,z.c_str()); } u.clear(); sl=R.sala; } for(auto& q:pag) if(q.second.uso==cuadroN) u[q.first]++; } cuadroN++; act=-1; pila.clear(); destinoReal(); }
}
