#include <Arduino.h>
#include "debug.hpp"
#include "json.hpp"
#include "asserv.hpp"
#include "cmd_odrive.hpp"


int exec_once = 0;
long time_started = 0;

void setup() {
  // Serial to PC -> TODO : à supprimer à terme car inutile
  while (!Serial) ; // wait for Serial Monitor to open
  Serial.println("Serial Monitor ready!");
  // cmd_odrive_setup();
  asserv_setup();
}

/* Le main est le chef d'orchestre, il va être celui qui gère la machine à états de la base roulante, 

L'assert est sous interruption car c'est des calculs qu'il faut faire de manière "instantanée" sans délai. 
Par contre l'envoi des consignes est récurrent à une certaine fréquence mais pas sous interruption car de durée indéterminée
et ça risquerait de ralentir l'interruption de l'asserv s'il bloque. En plus, on veut l'update aussi vite que possible plutôt qu'à
fréquence fixe. 
*/


void loop() {
  debug_loop(); // garder au début de la loop car il change la valeur de print_wanted qu'utilisent les autres fonctions pour savoir si elles doivent print à ce tour de boucle ou non.
  
  if (exec_once == 0){
    Serial.print("sending speed 1.0 to motor 0 for 5 seconds...\n");
    // cmd_odrive_bf_active(true);
    // send_speed(20.0,20.0);
    receive_json_fake(100.0,10.0,10.0);
    time_started=millis();
    exec_once++;
  }
  if ((exec_once == 1)&&(millis() - time_started > 900)){
    // send_speed(0.0,0.0);
    // cmd_odrive_bf_active(false);
    receive_json_fake(5.0,5.0,20.0);
    exec_once++;
  }
  asserv_loop();
}