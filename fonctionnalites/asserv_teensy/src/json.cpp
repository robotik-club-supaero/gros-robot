#include <Arduino.h>
#include "json.hpp"
#include "asserv.hpp"
#include "constantes.hpp"

volatile Command cons = {true, true, 0.0, 0.0, 0.0, 0.0};

void receive_json_fake(bool avancer, bool line,float angle_deg,float dist_cm,float vit_cm_s_ou_deg_s,float accel_cm_s2_ou_deg_s2){
  // on modifie des variables qui vont être utilisées dans l'isr donc on les place en section critique pour les modifier toutes en même temps.
  noInterrupts();
  cons.avancer = avancer;
  cons.line = line;
  if(line){
    cons.dist = abs(dist_cm); // au cas où quelqu'un mettrait une distance négative en oubliant de set le flag avancer... ça casse les calculs sinon.
    cons.angle = 0.0;
    cons.vit = vit_cm_s_ou_deg_s;
    cons.accel = accel_cm_s2_ou_deg_s2;
    d_restante_th = cons.dist;
    d_parcouru_reel_ligne = 0.0;
  }
  else {
    cons.dist = 0.0;
    cons.angle = abs(angle_deg);
    cons.vit = vit_cm_s_ou_deg_s * DEG_VERS_RAD * ENTRAXE_ROUES_MOTRICE_CM/2.0; // on convertis les deg/s en cm/s
    cons.accel = accel_cm_s2_ou_deg_s2 * DEG_VERS_RAD * ENTRAXE_ROUES_MOTRICE_CM/2.0; // on convertis les deg/s en cm/s
    angle_restant_th = cons.angle;
  }
  interrupts();
}