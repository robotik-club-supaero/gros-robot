#include <Arduino.h>
#include "debug.hpp"
#include "odom.hpp"
#include "cmd_odrive.hpp"

int exec_once = 0;
long time_started = 0;

void setup() {
  // Serial to PC -> TODO : à supprimer à terme car inutile
  while (!Serial) ; // wait for Serial Monitor to open
  Serial.println("Serial Monitor ready!");
  odom_setup();
  cmd_odrive_setup();
}

void loop() {
  debug_loop(); 
  // garder au début de la loop car il change la valeur de print_wanted qu'utilisent les autres fonctions pour savoir si elles doivent print à ce tour de boucle ou non.
  odom_loop();

  if (exec_once == 0){
    Serial.print("sending speed 1.0 to motor 0 for 5 seconds...\n");
    cmd_odrive_bf_active(true);
    send_speed(20.0,20.0);
    time_started=millis();
    exec_once++;
  }
  if ((exec_once == 1)&&(millis() - time_started > 1000)){
    send_speed(0.0,0.0);
    cmd_odrive_bf_active(false);
    exec_once++;
  }
}