// Lo que anade el port: menu de opciones (SELECT + START) y contador de FPS.
#pragma once
#include "../comun/plat.h"
namespace extra {
void iniciar(bool prueba);             // tras abrir los datos; en pruebas no se guarda nada
bool paso(plat::Mando& m,double ms);   // true = menu abierto: el juego no avanza
void dibuja();                         // encima de todo: menu y FPS
bool logro(const std::string& id); void gana(const std::string& id); int cuenta(const std::string& id); void ponCuenta(const std::string& id,int v);
// Menu de opciones del juego en la Vita: sobran escala, pantalla completa y teclado; la fila de la escala pasa a ser el volumen
extern bool enOpciones;                // se esta dibujando ese menu
bool filaOpciones(double x,double y,std::string& s);  // false = no se dibuja
int salta(int antes,int ahora);        // fila elegida despues de saltar las escondidas; en la del volumen, izquierda/derecha lo cambian
float volumen();                       // 0..1
bool mitad();                          // opcion: recuperar los refrescos perdidos para que el juego no vaya lento
}
