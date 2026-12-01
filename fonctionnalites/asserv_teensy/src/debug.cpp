#include <Arduino.h>
#include "debug.hpp"
#include "constantes.hpp" // pour avoir les debug flag déclarés en constexpr dans les constantes

#include <elapsedMillis.h> //caché car détail d'implémentation

bool print_wanted = false; // on initialise print_wanted seulement ici.

static elapsedMillis printTimer; // Caché dans le .cpp

void debug_loop() {
  print_wanted = false; // on ne veut plus print jusqu'au prochain interval
  if (printTimer >= PRINT_INTERVAL_MS) {
    print_wanted = true; // on imprime à ce passage de boucle.
    printTimer = 0; // Reset du timer
  }
  
}