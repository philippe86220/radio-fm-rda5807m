
![IDE Arduino 1.8.19](https://img.shields.io/badge/IDE%20Arduino-1.8.19-00878F)
![MiniCore](https://img.shields.io/badge/MiniCore-6F42C1)
![ATmega328P](https://img.shields.io/badge/ATmega328P-E67E22)
![RDA5807M](https://img.shields.io/badge/RDA5807M-2563EB)

[English version](README.md)

# Radio FM — ATmega328P + RDA5807M

Petite radio FM autonome, construite autour d'un **ATmega328P** (programmé seul, sans carte Arduino) et d'un module tuner **RDA5807M**, alimentée par un accu **LiFePO4 18500**.
Quatre boutons permettent de rechercher les stations et de régler le volume ; le son sort sur un jack 3,5 mm vers une enceinte amplifiée (JBL dans mon cas).
Ce montage fait partie de mes premiers projets. Réalisé en 
mars 2024 et remis en service en novembre 2026, je le conserve ici 
pour garder une trace du code et du câblage.

![Radio FM dans son boîtier](images/radio-boitier.jpg)

---

## Sommaire

1. [Fonctionnalités](#fonctionnalités)
2. [Matériel](#matériel)
3. [Schéma et brochage](#schéma-et-brochage)
4. [Électronique : rôle des composants](#électronique--rôle-des-composants)
5. [Alimentation et accu LiFePO4](#alimentation-et-accu-lifepo4)
6. [Le programme](#le-programme)
7. [L'anti-rebond des boutons expliqué](#lanti-rebond-des-boutons-expliqué)
8. [Programmer l'ATmega328P](#programmer-latmega328p)
9. [Organisation du dépôt](#organisation-du-dépôt)
10. [Documentation](#documentation)
11. [Améliorations possibles](#améliorations-possibles)

---

## Fonctionnalités

- Réception FM (bande 87,5 – 108 MHz), démarrage sur une station prédéfinie (101,30 MHz par défaut).
- **F+ / F−** : recherche automatique de la station suivante / précédente.
- **V+ / V−** : volume de 0 à 15.
- Bouton **RESET** pour redémarrer le microcontrôleur.
- Interrupteur marche/arrêt qui coupe complètement l'alimentation (aucune consommation à l'arrêt).
- Anti-rebond logiciel non bloquant (voir [l'explication détaillée](#lanti-rebond-des-boutons-expliqué)).

---

## Matériel

| Repère                | Composant                     | Valeur / Référence                       | Rôle                                                  |
| --------------------- | ----------------------------- | ---------------------------------------- | ----------------------------------------------------- |
| U2                    | Microcontrôleur               | ATmega328P-PU (DIP-28)                   | Gestion des boutons et pilotage du tuner              |
| U1                    | Module tuner FM               | RDA5807M (module 10 broches)             | Réception FM, sortie audio stéréo                     |
| U4                    | Antenne                       | Fil souple ≈ 75 cm                       | Quart d'onde à ~100 MHz                               |
| B1                    | Support d'accu + accu         | 18500 LiFePO4 3,2 V 1200 mAh (IFR 18500) | Alimentation                                          |
| INT2                  | Interrupteur à glissière      | 3 broches                                | Marche / arrêt                                        |
| RESET, F+, F−, V+, V− | Boutons poussoirs             | Omron B3F-4055                           | Commandes                                             |
| R1                    | Résistance                    | 10 kΩ                                    | Pull-up de RESET                                      |
| R4 à R7               | Résistances                   | 10 kΩ                                    | Pull-down des 4 boutons                               |
| R2, R3                | Résistances                   | 100 Ω                                    | Série sur les sorties audio                           |
| C1, C2                | Condensateurs céramique       | 100 nF                                   | Découplage VCC / AVCC de l'ATmega                     |
| C3                    | Condensateur céramique        | 100 nF                                   | Découplage du RDA5807M                                |
| C4                    | Condensateur électrolytique   | 100 µF                                   | Réservoir d'alimentation du RDA5807M                  |
| C5, C6                | Condensateurs électrolytiques | 4,7 µF                                   | Liaison audio (suppression de la composante continue) |
| J9                    | Jack 3,5 mm stéréo            | PJ-307C                                  | Sortie audio                                          |

> **C5 / C6 :** 4,7 µF convient pour une entrée d'enceinte amplifiée (haute impédance). Pour brancher directement un casque 32 Ω, il faudrait 100 à 220 µF, sinon les graves sont coupés.

![Carte assemblée](images/radio-carte.jpg)

---

## Schéma et brochage

![Schéma de la radio](hardware/radio/schema-radio.png)

### ATmega328P

| Broche physique | Nom          | Arduino | Connexion                                  |
| --------------- | ------------ | ------- | ------------------------------------------ |
| 1               | PC6 / RESET  | —       | Pull-up 10 kΩ + bouton RESET vers GND      |
| 4               | PD2          | D2      | Bouton **F+** (pull-down 10 kΩ)            |
| 5               | PD3          | D3      | Bouton **F−** (pull-down 10 kΩ)            |
| 6               | PD4          | D4      | Bouton **V+** (pull-down 10 kΩ)            |
| 11              | PD5          | D5      | Bouton **V−** (pull-down 10 kΩ)            |
| 27              | PC4 / SDA    | A4      | SDA du RDA5807M                            |
| 28              | PC5 / SCL    | A5      | SCL du RDA5807M                            |
| 7, 20           | VCC, AVCC    | —       | VCC (+ 100 nF chacune)                     |
| 8, 22           | GND          | —       | GND                                        |
| 9, 10           | XTAL1, XTAL2 | —       | Non connectées (oscillateur interne 8 MHz) |

Les boutons sont câblés **en pull-down, actifs à l'état haut** : au repos, la résistance de 10 kΩ maintient l'entrée à `LOW` ; un appui relie l'entrée à VCC (`HIGH`).

### Module RDA5807M

| Broche | Signal       | Connexion                                     |
| ------ | ------------ | --------------------------------------------- |
| 1      | SDA          | PC4 (pin 27)                                  |
| 2      | SCL          | PC5 (pin 28)                                  |
| 3, 4   | GPIO1, GPIO2 | Non connectées                                |
| 5      | VCC          | VCC (+ 100 µF et 100 nF)                      |
| 6      | GND          | GND                                           |
| 7      | Left Out     | R2 → C6 → jack                             |
| 8      | Right Out    | R3 → C5 → jack                             |
| 9      | RCK          | Non connectée (le module a son propre quartz) |
| 10     | Antenna      | Fil d'antenne                                 |

Le module utilisé intègre déjà les **résistances de pull-up I²C** : il n'est pas nécessaire d'en ajouter. Si votre module n'en a pas (vérifiable à l'ohmmètre entre SDA et VCC, hors tension), ajoutez 2 × 4,7 kΩ vers VCC.

---

## Électronique : rôle des composants

### Découplage de l'alimentation

Un circuit numérique ne consomme pas un courant régulier : à chaque front d'horloge ou commutation interne, il absorbe de brefs pics de courant. À cause de la résistance et de l'inductance des pistes et de l'accu, ces pics font chuter localement la tension et créent du bruit qui se propage aux autres composants. Les **condensateurs de découplage** servent de **petits réservoirs placés au plus près des broches d'alimentation** : ils fournissent instantanément ces pics de courant et absorbent le bruit.

**ATmega328P : C1 et C2 (100 nF céramique)**

- C1 entre **VCC (pin 7) et GND (pin 8)**, C2 entre **AVCC (pin 20) et GND (pin 22)**.
- Ils absorbent les pics de courant du microcontrôleur et évitent les **resets intempestifs** et les comportements erratiques.
- AVCC alimente la partie analogique (ADC). Ce projet n'utilisant pas l'ADC, C2 est moins critique, mais AVCC doit **toujours** être relié à VCC.
- Pour être efficaces, ils doivent être placés **physiquement au plus près** de leur paire de broches : une piste longue ajoute de l'inductance et réduit leur effet.

**RDA5807M : C4 (100 µF électrolytique) et C3 (100 nF céramique) en parallèle**

Chaque type de condensateur est efficace dans une plage de fréquences différente :

| Condensateur | Type           | Agit sur          | Rôle                                                                                                  |
| ------------ | -------------- | ----------------- | ----------------------------------------------------------------------------------------------------- |
| C4 – 100 µF  | Électrolytique | Basses fréquences | Grande réserve d'énergie : lisse les variations lentes de tension et les appels de courant importants |
| C3 – 100 nF  | Céramique      | Hautes fréquences | Absorbe le bruit rapide, là où l'électrolytique devient inefficace                                    |

Un électrolytique a une forte capacité, mais son inductance et sa résistance internes l'empêchent de réagir aux variations très rapides. Un petit céramique réagit très vite mais stocke peu d'énergie. Les deux associés couvrent toute la plage. C'est particulièrement important pour un récepteur radio, sensible au bruit sur son alimentation.

### Différences entre le schéma et la carte réalisée

> Sur mon exemplaire, la **radio fonctionne sans C2**. Si vous reproduisez la carte, **je recommande de monter ce condensateur de découplage de 100 nF entre AVCC et GND, au plus près de la broche AVCC**.

---

### Sortie audio

**C5 et C6 (4,7 µF électrolytiques) — condensateurs de liaison**

Le RDA5807M délivre un signal audio superposé à une tension continue. Les condensateurs C5 et C6 bloquent cette composante continue et transmettent les variations du signal à l’entrée de l’enceinte. Leur borne **+** est orientée vers le RDA5807M, du côté de la tension de repos positive.

**Effet sur les graves**

Imaginez une note que l’on fait descendre de l’aigu vers le grave en gardant le même niveau à la source. À la sortie, la note devient progressivement plus faible à mesure qu’elle descend dans les graves. C’est l’effet du **filtre passe-haut** formé par le condensateur de liaison et les résistances du circuit.

La **fréquence de coupure** est un repère dans cette baisse progressive. À cette fréquence, le niveau est inférieur de **3 dB** à celui obtenu dans les aigus. Cela correspond à environ **71 % de la tension audio obtenue dans les aigus**. Le signal passe encore et s’affaiblit davantage à mesure que la fréquence baisse.

Prenons une note grave à **50 Hz**. Avec les condensateurs de **4,7 µF** et une entrée d’enceinte amplifiée de **10 kΩ**, la coupure est à **3,4 Hz**. La note est largement au-dessus de la coupure et passe presque intacte.

Si l’on branche un **casque de 32 Ω** à la place de l’enceinte, avec les mêmes condensateurs de **4,7 µF**, la coupure monte à **257 Hz**. La note à 50 Hz est alors bien en dessous de la coupure et se trouve fortement atténuée. Si l’on garde le casque branché et qu’on passe à des condensateurs de **100 µF**, la coupure redescend à **12 Hz**. Cette même note passe alors beaucoup mieux.

La fréquence de coupure se calcule avec la formule suivante :

f<sub>c</sub> = 1 / (2π × R × C)

`C` est la capacité de liaison en farads. `R` est la somme, en ohms, de la résistance série (R2 ou R3) et de la résistance d’entrée de l’appareil branché. Dans ce calcul, on néglige l’impédance de sortie du RDA5807M.

Bien en dessous de la coupure, l’atténuation augmente d’environ 6 dB chaque fois que la fréquence est divisée par deux.

| Appareil branché                    | R totale      | C      | f<sub>c</sub> | Résultat                                                           |
| ----------------------------------- | ------------- | ------ | ------------- | ------------------------------------------------------------------ |
| Entrée d’enceinte amplifiée (10 kΩ) | 100 Ω + 10 kΩ | 4,7 µF | ≈ 3,4 Hz      | La liaison atténue très peu les graves                             |
| Casque 32 Ω                         | 100 Ω + 32 Ω  | 4,7 µF | ≈ 257 Hz      | Graves fortement atténués                                          |
| Casque 32 Ω                         | 100 Ω + 32 Ω  | 100 µF | ≈ 12 Hz       | Coupure plus basse, niveau toujours réduit par la résistance série |
| Casque 32 Ω                         | 100 Ω + 32 Ω  | 220 µF | ≈ 5,5 Hz      | Coupure plus basse, niveau toujours réduit par la résistance série |

Le schéma d’application de la fiche technique utilise des condensateurs de **125 µF** pour un casque de 32 Ω. Son circuit de sortie diffère de celui de ce montage.

**R2 et R3 (100 Ω) — résistances série**

- Elles limitent le courant demandé aux sorties du RDA5807M, notamment si les contacts du jack se touchent brièvement lors du branchement.
- Avec une entrée d’enceinte de 10 kΩ, elles réduisent très peu le niveau. Avec un casque de 32 Ω, la résistance de 100 Ω et le casque se partagent la tension. Aux fréquences où le condensateur laisse bien passer le signal, le casque reçoit environ un quart de la tension audio (`32 / (100 + 32) ≈ 24 %`).

### Résistances de rappel

- **R1 (10 kΩ) – pull-up de RESET** : maintient la broche RESET à l'état haut. Sans elle, la broche flotterait et le microcontrôleur pourrait redémarrer de façon aléatoire. Le bouton RESET la relie à GND pour provoquer le redémarrage.

- **R4 à R7 (10 kΩ) – pull-down des boutons.** Les quatre boutons sont câblés de la même façon ; exemple avec F+ :
  
  ```
          VCC
           │
        [bouton F+]   ← broches 4 et 1 du B3F-4055
           │
  PD2 ─────●──────── nœud (point rouge sur le schéma)
  (pin 4)  │
          [R4 10 kΩ]
           │
          GND
  ```
  
  - **Au repos** (bouton ouvert) : le nœud n'est relié qu'à GND, à travers R4. L'entrée de l'ATmega ne consommant pratiquement aucun courant, aucun courant ne traverse R4 et il n'y a pas de tension à ses bornes : le nœud est à 0 V, l'entrée lit **`LOW`**.
  - **Bouton appuyé** : le bouton relie le nœud directement à VCC, l'entrée lit **`HIGH`**. Un petit courant circule de VCC vers GND à travers le bouton et R4 : I = U / R ≈ 3,3 V / 10 kΩ ≈ **0,33 mA**.
  - **Pourquoi une résistance et pas un simple fil vers GND ?** Avec un fil, l'appui relierait VCC directement à GND : ce serait un court-circuit de l'accu. La résistance « tire » l'entrée vers la masse juste assez pour fixer l'état au repos, et la liaison directe à VCC l'emporte lors d'un appui.
  - **Sans R4  relié à GND ?** Au repos, l'entrée ne serait reliée à rien : elle « flotterait » et capterait les parasites comme une petite antenne. Le programme lirait des appuis fantômes.

### Antenne

Un simple fil d'environ **75 cm**, soit un quart de la longueur d'onde à 100 MHz (λ = 300 / 100 = 3 m). Il fonctionne mieux tendu ou pendant qu'enroulé près du circuit.

---

## Alimentation et accu LiFePO4

La radio est alimentée **directement par l'accu, sans régulateur** :

|                          | LiFePO4 (utilisé ici) | Li-ion classique |
| ------------------------ | --------------------- | ---------------- |
| Tension nominale         | 3,2 V                 | 3,7 V            |
| Tension en fin de charge | 3,6 V                 | 4,2 V            |

Le choix du LiFePO4 est volontaire : sa tension est proche de celle qu'accepte le RDA5807M, alors qu'un accu Li-ion à 4,2 V le détruirait.

> **Limite à connaître.** La datasheet du RDA5807M donne une tension d'alimentation recommandée de **1,8 à 3,3 V** (3,0 V typique) et une valeur **maximale absolue de 3,3 V** pour la tension d'interface (VIO, reliée à VDD sur le module). Juste après la charge, un accu LiFePO4 peut atteindre **3,6 V** : la radio fonctionne alors légèrement **au-dessus des spécifications**.
> 
> **En pratique, ma radio fonctionne ainsi depuis presque trois ans**.
> 
> D'après sa datasheet, l'ATmega328P fonctionne jusqu'à 4 MHz de 1,8 à 5,5 V, 10 MHz de 2,7 à 5,5 V et 20 MHz de 4,5 à 5,5 V. Vers 3,2 V, l'oscillateur interne à **8 MHz** est donc dans les limites, avec de la marge, d'où l'absence de quartz.
> 
> ⚠️ **N'utilisez jamais d'accu Li-ion 3,7 V dans cette radio.**

L'autodécharge du LiFePO4 est très faible : après un an sans utilisation, mon accu (**sur un autre montage**) n'avait perdu qu'environ 2 % de sa charge.

### Recharge (chargeur MiBoxer C4)

Le chargeur **ne distingue pas automatiquement** un LiFePO4 d'un Li-ion : sans réglage, il chargerait jusqu'à 4,2 V. Il faut donc choisir le type pour chaque emplacement :

1. Appuyer **1 fois sur SLOT** pour sélectionner l'emplacement.
2. Faire **2 appuis courts sur MODE** puis sélectionnez le type **LiFePO4**.
3. Appuyer **de nouveau sur SLOT** pour valider.
4. Recommencer pour chaque emplacement occupé.

![Chargeur en mode LiFePO4](images/chargeur-lifepo4.jpg)

---

## Le programme

Fichier : [`firmware/RDA5807M_4_boutons_V4/RDA5807M_4_boutons_V4.ino`](firmware/RDA5807M_4_boutons_V4/RDA5807M_4_boutons_V4.ino)

### Bibliothèques

| Bibliothèque                                                   | Rôle                                           | Version testée |
| -------------------------------------------------------------- | ---------------------------------------------- | -------------- |
| `Wire`                                                         | Bus I²C (fournie avec l'IDE Arduino)           | —              |
| [Radio](https://github.com/mathertel/Radio) de Matthias Hertel | Pilotage du RDA5807M (`radio.h`, `RDA5807M.h`) | **2.0.0**      |

> ⚠️ **Installez la version 2.0.0** (Gestionnaire de bibliothèques → *Radio* → *Sélectionner une version*) et ne la mettez pas à jour. La version 3 introduit des changements incompatibles : l'initialisation se fait notamment par `radio.initWire(Wire)` au lieu de `radio.init()`, et le programme ne compilerait plus sans modifications.

### Les constantes

```cpp
constexpr byte recherchePlus  {2};  // pin 4 (D2)
constexpr byte rechercheMoins {3};  // pin 5 (D3)
constexpr byte volumePlus     {4};  // pin 6 (D4)
constexpr byte volumeMoins    {5};  // pin 11 (D5)

constexpr unsigned long DELAI_ANTIREBOND {30};  // ms
constexpr int rtl {10130};    // fréquence de démarrage : 101,30 MHz
constexpr int VOLUME_MAX {15};
int volume {3};
```

- Les numéros de broches, le délai d'anti-rebond, la fréquence de démarrage et le volume maximal sont connus avant la compilation : ce sont des `constexpr`. Le compilateur garantit que leur valeur est fixée à la compilation et les remplace directement dans le code (aucune RAM utilisée).
- L'initialisation avec accolades `{ }` interdit les conversions avec perte (par exemple `byte x {300};` provoque une erreur au lieu de tronquer la valeur).
- `volume` est une variable ordinaire, puisqu'elle change pendant l'exécution.
- La fréquence s'exprime en **dizaines de kHz** : `10130` = 101,30 MHz. Adaptez-la à une station de votre région.

### `setup()` : initialisation

```cpp
delay(500);

radio.init();
radio.setBandFrequency(RADIO_BAND_FM, rtl);
radio.setVolume(volume);
radio.setMono(true);
radio.setMute(false);

pinMode(recherchePlus,  INPUT);
pinMode(rechercheMoins, INPUT);
pinMode(volumePlus,     INPUT);
pinMode(volumeMoins,    INPUT);
```

0. **Attente de 500 ms** pour laisser le RDA5807M démarrer (voir l'encadré ci-dessous).
1. Initialisation du RDA5807M par le bus I²C.
2. Sélection de la bande FM et de la fréquence de démarrage.
3. Volume initial (3 sur 15).
4. Réception forcée en **mono** : plus stable quand le signal est faible. Avec une bonne réception et une enceinte stéréo, `setMono(false)` active la stéréo.
5. Désactivation de la sourdine.
6. Les 4 broches des boutons en **entrée simple** (`INPUT`) : les pull-down sont des résistances externes sur la carte, il ne faut donc pas utiliser `INPUT_PULLUP`.

> **Pourquoi `delay(500)` ?** Sans bootloader, l'ATmega328P démarre presque instantanément et appelle `radio.init()` quelques dizaines de millisecondes après la mise sous tension. Le RDA5807M n'est pas encore prêt : l'initialisation échoue et la radio ne se règle pas sur la station de démarrage. Un appui sur RESET « réparait » le problème, car le module était alors alimenté depuis longtemps.
> 
> Si 500 ms ne suffisent pas avec votre module, passez à 1000 ms.

### `loop()` : traitement des boutons

```cpp
void loop() {
  if (appuiDetecte(bRechMoins)) radio.seekDown();
  if (appuiDetecte(bRechPlus))  radio.seekUp();

  if (appuiDetecte(bVolPlus)) {
    if (volume < VOLUME_MAX) radio.setVolume(++volume);
  }
  if (appuiDetecte(bVolMoins)) {
    if (volume > 0) radio.setVolume(--volume);
  }
}
```

- `seekUp()` / `seekDown()` lancent la recherche automatique de la station suivante / précédente.

- Le volume est borné entre 0 et `VOLUME_MAX`.

- **Attention à la pré-incrémentation** : dans `radio.setVolume(++volume)`, `volume` est d'abord incrémenté, **puis** la nouvelle valeur est envoyée au module. Avec `volume++`, c'est l'ancienne valeur qui serait envoyée : le module aurait toujours un cran de retard. Pour utiliser la post-incrémentation, il faut séparer les deux opérations :
  
  ```cpp
  volume++;
  radio.setVolume(volume);
  ```

---

## L'anti-rebond des boutons expliqué

### Le problème

Un bouton mécanique ne passe pas proprement de `LOW` à `HIGH` : pendant quelques millisecondes, le contact « rebondit » et l'entrée oscille rapidement. Sans traitement, un seul appui peut être lu comme plusieurs, et le volume monte de 2 ou 3 crans d'un coup. Le phénomène existe aussi au **relâchement**.

### Le principe

On ne considère un changement d'état comme réel que si l'entrée est restée **stable pendant 30 ms**. Chaque oscillation remet le chronomètre à zéro. Le programme n'attend jamais (aucun `delay()`) : il vérifie simplement, à chaque passage dans `loop()`, si le délai est écoulé.

### La structure `Bouton`

```cpp
struct Bouton {
  byte pin;                        // broche du bouton
  bool etatStable;                 // dernier état validé (après anti-rebond)
  bool dernierLu;                  // dernière lecture brute
  unsigned long dernierChangement; // instant (millis) du dernier changement brut
};
```

Chaque bouton possède sa propre instance, qui mémorise son état d'un appel à l'autre :

```cpp
Bouton bRechPlus  {recherchePlus,  LOW, LOW, 0};
Bouton bRechMoins {rechercheMoins, LOW, LOW, 0};
Bouton bVolPlus   {volumePlus,     LOW, LOW, 0};
Bouton bVolMoins  {volumeMoins,    LOW, LOW, 0};
```

Au démarrage, tous les boutons sont considérés comme relâchés (`LOW`).

### La fonction `appuiDetecte()`

```cpp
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
```

**Étape par étape :**

1. **Lecture** : l'état de la broche (`HIGH` ou `LOW`) est placé dans `lu`, et l'instant présent dans `maintenant`.

2. **Détection d'un mouvement** : si `lu` est différent de la lecture précédente (`b.dernierLu`), l'entrée vient de changer. On mémorise la nouvelle valeur et l'instant du changement (`b.dernierChangement`). C'est ce qui **relance le chronomètre** à chaque rebond.

3. **Validation d'un nouvel état** : deux conditions doivent être réunies **en même temps** :
   
   - l'entrée n'a pas changé depuis au moins `DELAI_ANTIREBOND` (30 ms) ;
   - **et** cette valeur stable est **différente du dernier état validé** (`lu != b.etatStable`).
   
   Si c'est le cas, le nouvel état est validé (`b.etatStable = lu`). La fonction renvoie `true` **uniquement si ce nouvel état est `HIGH`**, c'est-à-dire au moment de l'appui.

4. **Dans tous les autres cas**, la fonction renvoie `false`.

### Pourquoi ça marche

- **Les rebonds sont ignorés** : tant que l'entrée oscille, l'étape 2 relance sans cesse le chronomètre, et la condition des 30 ms n'est jamais remplie.
- **Une seule action par appui** : une fois l'appui validé, `etatStable` vaut `HIGH`. Tant que le doigt reste sur le bouton, `lu` vaut aussi `HIGH`, donc `lu != b.etatStable` est faux : la fonction renvoie `false`, même si le bouton est maintenu plusieurs secondes.
- **Le relâchement réarme le bouton** : après 30 ms stables à `LOW`, `etatStable` repasse à `LOW` et la fonction renvoie `false`. Le bouton est prêt pour l'appui suivant, et un rebond au relâchement ne peut plus déclencher d'action.
- **Rien ne bloque** : `loop()` appelle la fonction de nombreuses fois par seconde ; les 4 boutons sont surveillés en parallèle et le programme reste réactif.

### Deux détails importants

- **`Bouton &b` (passage par référence)** : la fonction reçoit le bouton lui-même et non une copie. Les modifications de `dernierLu`, `etatStable` et `dernierChangement` sont donc conservées d'un appel à l'autre. Sans le `&`, la fonction travaillerait sur une copie jetée à chaque appel, et l'anti-rebond ne fonctionnerait pas.
- **Débordement de `millis()`** : le compteur repasse à zéro après environ 49 jours. Grâce aux `unsigned long`, la soustraction `maintenant - b.dernierChangement` donne quand même le bon écart.

### Réutiliser l'algorithme

Pour ajouter un bouton, il suffit de :

1. déclarer sa broche (`constexpr byte ...`) ;
2. créer son instance `Bouton` ;
3. la passer en `INPUT` dans `setup()` ;
4. tester `appuiDetecte()` dans `loop()`.

Si vos boutons rebondissent plus longtemps, augmentez `DELAI_ANTIREBOND` (50 ms par exemple).

---

## Programmer l'ATmega328P

L'ATmega328P est programmé **hors de la radio**, puis inséré sur la carte. Il fonctionne sur son **oscillateur interne à 8 MHz**, sans bootloader.

### Configuration de l'IDE Arduino (MiniCore)

1. Installer le paquet de cartes [MiniCore](https://github.com/MCUdude/MiniCore) (URL à ajouter dans *Préférences → URL de gestionnaire de cartes supplémentaires*, voir la page du projet).
2. Dans le menu *Outils* :
   - **Carte** : ATmega328
   - **Variant** : 328P / 328PA
   - **Clock** : Internal 8 MHz
   - **BOD** : 2.7 V
   - **Bootloader** : No bootloader
   - **Programmateur** : AVRISP mkII, USBasp ou Arduino as ISP (selon la méthode)
3. **Graver la séquence d'initialisation** : cette étape règle les fusibles (horloge 8 MHz interne).
4. **Croquis → Téléverser avec un programmateur** (Ctrl + Maj + U).

> **Puce neuve :** un ATmega328P sort d'usine réglé à **1 MHz** (8 MHz interne divisé par 8). Une fois les fusibles réglés à 8 MHz, la vitesse normale fonctionne.

### Méthode A : AVRISP mkII (ou USBasp) + carte de programmation

C'est la méthode que j'utilise, **avec un clone de l'AVRISP mkII** et une petite carte de ma fabrication : support pour l'ATmega328P, quartz 16 MHz (utile pour programmer une puce dont les fusibles auraient été réglés sur « quartz externe »), découplage, pull-up de RESET, et connecteurs donnant accès à tous les ports.

![Carte de programmation](images/carte-programmation.jpg)

Le schéma et les fichiers Gerber (prêts à commander chez un fabricant de PCB) sont dans [`hardware/programmateur/`](hardware/programmateur/).

| Signal | AVRISP mkII (ISP 6 broches) | USBasp (10 broches) | Carte de programmation | ATmega328P |
| ------ | --------------------------- | ------------------- | ---------------------- | ---------- |
| MISO   | 1                           | 9                   | P3 « MISO » (D12)      | pin 18     |
| VCC    | 2                           | 2                   | H2 pin 1               | pins 7, 20 |
| SCK    | 3                           | 7                   | P3 « SCK » (D13)       | pin 19     |
| MOSI   | 4                           | 1                   | P3 « MOSI » (D11)      | pin 17     |
| RESET  | 5                           | 5                   | H2 pin 3               | pin 1      |
| GND    | 6                           | 4, 6, 8 ou 10       | H2 pin 2               | pins 8, 22 |

Sans la carte, le même câblage fonctionne avec l'ATmega328P sur une breadboard (ajouter 10 kΩ entre RESET et VCC, et 100 nF entre VCC et GND).

Dans l'IDE, choisir **Outils → Programmateur → AVRISP mkII** (ou **USBasp**). Une erreur `cannot find USB device` signifie souvent que le programmateur sélectionné ne correspond pas à celui qui est branché.

#### Alimentation de la cible

- **AVRISP mkII d’origine (Atmel/Microchip).** La broche VCC du connecteur ISP sert à mesurer la tension de la cible. Alimentez la carte de programmation séparément et reliez sa masse à celle du programmateur.
- **Clone utilisé pour ce projet.** Mon exemplaire, reconnaissable à sa LED bleue, alimente directement la carte de programmation par le connecteur ISP.
- **Pour vérifier votre modèle.** Consultez sa documentation. Vous pouvez aussi mesurer la tension entre VCC et GND sur le connecteur ISP, avec le programmateur branché au PC et la carte débranchée. Si votre programmateur est prévu pour alimenter la cible, utilisez cette seule source pour la carte.

### Méthode B : Arduino UNO en « Arduino as ISP »

1. Dans l'IDE, ouvrir **Fichier → Exemples → 11.ArduinoISP → ArduinoISP** et le téléverser dans la UNO (normalement, sans programmateur).
2. Placer l'ATmega328P sur une breadboard et le câbler :

| Arduino UNO | Signal | ATmega328P |
| ----------- | ------ | ---------- |
| D10         | RESET  | pin 1      |
| D11         | MOSI   | pin 17     |
| D12         | MISO   | pin 18     |
| D13         | SCK    | pin 19     |
| 5V          | VCC    | pins 7, 20 |
| GND         | GND    | pins 8, 22 |

3. ajouter 10 kΩ entre RESET et VCC, et 100 nF entre VCC et GND

4. Choisir **Programmateur → Arduino as ISP (MiniCore)**.

5. **Graver la séquence d'initialisation** : cette étape règle les fusibles (horloge 8 MHz interne). 

6. **Croquis → Téléverser avec un programmateur** (Ctrl + Maj + U).

---

## Organisation du dépôt

```
radio-fm-rda5807m/
├── README.md
├── firmware/
│   └── RDA5807M_4_boutons_V4/
│       └── RDA5807M_4_boutons_V4.ino
├── hardware/
│   ├── radio/
│   │   ├── schema-radio.png
│   └── programmateur/
│       ├── schema-programmateur.png
│       └── gerber-programmateur.zip
└── images/
    ├── radio-boitier.jpg
    ├── radio-carte.jpg
    ├── carte-programmation.jpg
    └── chargeur-lifepo4.jpg
```

---

## Documentation

- Bibliothèque Radio (Matthias Hertel) : <https://github.com/mathertel/Radio>
- MiniCore (MCUdude) : <https://github.com/MCUdude/MiniCore>
- Manuel du chargeur MiBoxer C4 : <https://www.manualslib.com/manual/1345390/Miboxer-C4.html>
- Datasheet RDA5807M : *RDA5807M – Single-Chip Broadcast FM Radio Tuner*, RDA Microelectronics, Rev. 1.0, mai 2011. Ce document porte la mention « Confidential » du fabricant : il n'est volontairement pas inclus dans ce dépôt, mais il est facile à trouver en ligne sous ce titre.
- Datasheet ATmega328P : *ATmega48A/PA/88A/PA/168A/PA/328/P* (Microchip, DS40002061A), disponible dans l'onglet « Documents » de la page produit : <https://www.microchip.com/en-us/product/atmega328p>. 
- Note d'application Microchip **AN2519** *AVR® Microcontroller Hardware Design Considerations* (DS00002519B) : alimentation et découplage, connexion de la broche RESET, raccordement des programmateurs, quartz. Disponible sur le site de Microchip (rechercher « AN2519 »).

---

## Améliorations possibles

- Prévoir une alimentation qui maintient le tuner et ses lignes I²C dans leurs limites sur toute la plage de tension de l’accu.
- Mesurer la tension de l'accu (via la référence interne 1,1 V de l'ATmega) pour signaler une batterie faible et éviter la décharge profonde.
- Mémoriser la dernière station et le dernier volume en EEPROM.
- Faire défiler le volume en maintenant le bouton appuyé.
- Ajouter un connecteur ISP standard 2×3 sur la carte de programmation pour brancher le USBasp sans fils Dupont.

---

 *Projet réalisé par philippe COSTES*

> Merci à ChatGPT pour la relecture du README et son aide à clarifier l’explication du filtre passe-haut.
