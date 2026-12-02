// Radio FM - ATmega328P + RDA5807M - 4 boutons
// Selon Matthias Hertel, http://www.mathertel.de pour les librairies
//
// V4 : anti-rebond non bloquant (millis) à la place des boucles while/delay
//
/// |  ATmega328P        |  RDA5807M          |
/// | -------------------| -------------------|
/// | 3.3V (rouge)       | VCC                |
/// | GND (noir)         | GND                |
/// | A5 or SCL          | SCLK               |
/// | A4 or SDA          | SDIO               |

// VCC pin 7 / AVCC pin 20 - GND pins 8 et 22
// Condensateurs de découplage 100nF sur VCC et AVCC

#include <Wire.h>
#include <radio.h>
#include <RDA5807M.h>

// Crée une instance de la classe RDA5807M
RDA5807M radio;

// Boutons poussoirs : pull-down 10k externes, actifs à l'état HAUT
constexpr byte recherchePlus  {2};  // pin 4 (D2)
constexpr byte rechercheMoins {3};  // pin 5 (D3)
constexpr byte volumePlus     {4};  // pin 6 (D4)
constexpr byte volumeMoins    {5};  // pin 11 (D5)

// Durée pendant laquelle l'état doit rester stable pour être validé
constexpr unsigned long DELAI_ANTIREBOND {30};  // ms

// Paramètres du RDA5807M
constexpr int rtl {10130};   // fréquence de démarrage : 101,30 MHz
constexpr int VOLUME_MAX {15};
int volume {3};

// --- Gestion des boutons -------------------------------------------------

struct Bouton {
  byte pin;
  bool etatStable;               // dernier état validé (après anti-rebond)
  bool dernierLu;                // dernière lecture brute
  unsigned long dernierChangement;
};

Bouton bRechPlus  {recherchePlus,  LOW, LOW, 0};
Bouton bRechMoins {rechercheMoins, LOW, LOW, 0};
Bouton bVolPlus   {volumePlus,     LOW, LOW, 0};
Bouton bVolMoins  {volumeMoins,    LOW, LOW, 0};

// Renvoie true UNE seule fois, au moment où l'appui est validé.
// Le relâchement est lui aussi filtré : un rebond au relâchement
// ne peut donc plus être pris pour un nouvel appui.
bool appuiDetecte(Bouton &b) {
  bool lu = digitalRead(b.pin);
  unsigned long maintenant = millis();

  if (lu != b.dernierLu) {          // l'entrée bouge : on relance le chrono
    b.dernierLu = lu;
    b.dernierChangement = maintenant;
  }

  if ((maintenant - b.dernierChangement) >= DELAI_ANTIREBOND && lu != b.etatStable) {
    b.etatStable = lu;              // état stable depuis assez longtemps : validé
    return lu == HIGH;              // vrai seulement sur l'appui (front montant)
  }
  return false;
}

// --- Programme ---------------------------------------------------------

void setup() {
  // Laisse le temps au RDA5807M de démarrer après la mise sous tension
  delay(500) ;

  // Initialise la radio
  radio.init();

  // Paramètre le RDA5807M
  radio.setBandFrequency(RADIO_BAND_FM, rtl);
  radio.setVolume(volume);
  radio.setMono(true);
  radio.setMute(false);

  // Initialise les boutons (pull-down externes)
  pinMode(recherchePlus,  INPUT);
  pinMode(rechercheMoins, INPUT);
  pinMode(volumePlus,     INPUT);
  pinMode(volumeMoins,    INPUT);
  // pin 1 : RESET avec pull-up 10k externe
}

void loop() {
  if (appuiDetecte(bRechMoins)) {
    radio.seekDown();
  }

  if (appuiDetecte(bRechPlus)) {
    radio.seekUp();
  }

  if (appuiDetecte(bVolPlus)) {
    if (volume < VOLUME_MAX) radio.setVolume(++volume);
  }

  if (appuiDetecte(bVolMoins)) {
    if (volume > 0) radio.setVolume(--volume);
  }
}
