// Laminas del juego partidas en trozos de 128x128, sin perder color. Se preparan una vez, a partir de los archivos del
// usuario, y se guardan comprimidas en cache/trz_NN.bin (una por lamina: si se corta la luz, solo se repite esa).
#pragma once
#include <cstdint>
#include <functional>
namespace trozos {
enum { L=128 };
bool vale(int lamina);                                          // ya esta preparada y es de este data.win
bool hace(int lamina,const std::function<void(float)>& avance);
bool vacio(int lamina,int bx,int by);                           // todo transparente
bool lee(int lamina,int bx,int by,uint8_t* rgba);               // L*L*4 bytes
}
