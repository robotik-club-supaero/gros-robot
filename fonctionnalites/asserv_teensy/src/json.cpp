#include <Arduino.h>
#include "json.hpp"
#include "asserv.hpp"

volatile float d_cons = 0.0;
volatile float v_cons = 0.0;
volatile float a_cons = 0.0;

void receive_json_fake(float dist, float vit, float accel){
  // on modifie des variables qui vont être utilisées dans l'isr donc on les place en section critique pour les modifier toutes en même temps.
  noInterrupts();
  d_cons = dist;
  v_cons = vit;
  a_cons = accel;
  d_restante_th = d_cons;
  interrupts();
}