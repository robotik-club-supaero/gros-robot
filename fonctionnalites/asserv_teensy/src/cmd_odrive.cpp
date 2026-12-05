// ////////////////////////////////
// // Exemple de la librairie pour trouver la syntaxe des commandes odrive. 
// https://github.com/odriverobotics/ODrive/blob/master/Arduino/ODriveArduino/examples/ODriveArduinoTest/ODriveArduinoTest.ino
// ////////////////////////////////

#include <Arduino.h>
#include "cmd_odrive.hpp"

// Détails d'implémentation
#include "debug.hpp"
#include "constantes.hpp"
#include "asserv.hpp"
#include "json.hpp"


#include <ODriveUART.h>
#include <HardwareSerial.h> // Pour communiquer en UART avec l'Odrive
#include <elapsedMillis.h> //caché car détail d'implémentation

// Les 2 lignes qui suivent sont issues de l'exemple de la librairie.
// Elles permettent d'écrire les commandes à envoyer à la odrve facilement et en une seule ligne.
// Avec par exemple : Serial << "Axis" << c << ": Requesting state " << requested_state << '\n';
template<class T> inline Print& operator <<(Print &obj,     T arg) { obj.print(arg);    return obj; }
template<>        inline Print& operator <<(Print &obj, float arg) { obj.print(arg, 4); return obj; }
// Donc ne pas y toucher...

// Teensy 3 and 4 (all versions) - Serial1
// pin 0: RX - connect to ODrive TX
// pin 1: TX - connect to ODrive RX
// See https://www.pjrc.com/teensy/td_uart.html for other options on Teensy
HardwareSerial& odrive_serial = Serial1;
// On utilise le HardwareSerial Serial1 de la teensy pour communiquer avec l'odrive.
// Le HardwareSerial Serial0 est utilisé pour communiquer avec le PC.

// ODrive object
ODriveUART odrive(odrive_serial);

// Toutes les variables définies en dehors de ces deux structures ne seront donc pas communiquées au gros robot
// Elles sont internes à l'asservissement dans la teensy.
elapsedMillis odriveSendTimer; // Caché dans le .cpp

void cmd_odrive_setup() {
  // ODrive uses 115200 baud
  odrive_serial.begin(115200);
  
  if(print_wanted && DEBUG_CMD_ODRIVE){Serial.println("Waiting for ODrive...");}
  while (odrive.getState() == AXIS_STATE_UNDEFINED) {
    delay(100);
  }
  if(print_wanted && DEBUG_CMD_ODRIVE){Serial.println("found ODrive");}
}


void cmd_odrive_bf_active(bool en_marche) {
  if (en_marche) {
    if(print_wanted && DEBUG_CMD_ODRIVE){Serial.println("Enabling closed loop control...");}  
    odrive_serial << "w axis0.requested_state " << AXIS_STATE_CLOSED_LOOP_CONTROL << "\n";
    odrive_serial << "w axis1.requested_state " << AXIS_STATE_CLOSED_LOOP_CONTROL << "\n";
    if(print_wanted && DEBUG_CMD_ODRIVE){Serial.println("ODrive in closed loop!");}
  }
  else {
    if(print_wanted && DEBUG_CMD_ODRIVE){Serial.println("Disabling closed loop control...");}  
    odrive_serial << "w axis0.requested_state " << AXIS_STATE_IDLE << "\n";
    odrive_serial << "w axis1.requested_state " << AXIS_STATE_IDLE << "\n";
    if(print_wanted && DEBUG_CMD_ODRIVE){Serial.println("ODrive in idle!");}
  }

}


void send_speed(float cm_s_gauche, float cm_s_droite){
  // Protocole ASCII ODrive v3.6 : "v <axis> <velocity> <torque_ff>\n"
  
  // moteur gauche
  float tour_par_sec_gauche = cm_s_gauche/CM_PAR_TOUR_G;
  if (not (cons.avancer)){
    tour_par_sec_gauche = - tour_par_sec_gauche; // on inverse le sens de rotation des roues si on veut reculer, ou tourner dans le sens anti-trigo. 
  }
  int motor_num_gauche = 1;
  odrive_serial << "v " << motor_num_gauche << " " << -tour_par_sec_gauche << " 0\n";
  
  // moteur droit
  float tour_par_sec_droite = cm_s_droite/CM_PAR_TOUR_D;
  if (not (cons.avancer)){
    tour_par_sec_droite = - tour_par_sec_droite; // on inverse le sens de rotation des roues si on veut reculer, ou tourner dans le sens anti-trigo. 
  }
  int motor_num_droite = 0;
  odrive_serial << "v " << motor_num_droite << " " << tour_par_sec_droite << " 0\n";

  // note : j'ai mis le torque feed-forward à 0, pas besoin de feed-forward car pas de ressenti pilote, demander à Caro B.
}

void cmd_odrive_loop(){
  if (odriveSendTimer >= ODRIVE_SEND_INTERVAL_MS) {
    odriveSendTimer = 0; // reset timer
    send_speed(v_commande_odrive_g,v_commande_odrive_d);
  }
}