# Shelly_TTgo_Parents — Companion Shelly sous ESPHome

Afficheur de consommation / production solaire pour le salon, sur un **LilyGO T-Display S3** (ESP32-S3, écran ST7789 320×170 en bus parallèle 8 bits).

Portage en ESPHome du projet Arduino/TFT_eSPI « Companion-Shelly 2.5 ». Toutes les données viennent de **Home Assistant** (plus d'appel direct au Shelly, plus d'OpenWeather).

> **État : fonctionne sur le matériel d'origine (compilé et flashé), mais plusieurs points restent à valider à l'écran** — voir [Points à vérifier](#points-à-vérifier).

## Ce que l'écran affiche

Page principale, de haut en bas :

| Zone | Contenu |
|---|---|
| Haut | **Production PV** (W), ou **batteries** (puissance + SOC) après un clic sur le bouton 1. Quand PV = 0 : lever / coucher du soleil sur la ligne de titre. Quand PV > 0 : prévision +1 h (et +2 h si le capteur est renseigné). |
| Milieu | **Routage radiateur** (puissance envoyée par le routeur F1atb) + cercle du SOC batterie |
| Bas | **Réseau** : soutirage EDF ou injection |
| Droite | Heure, date, WiFi (4 barres), voyant tricolore, icône météo, température / humidité extérieures |

Chaque zone a un bargraphe de 9 barres (x = 200). Échelles : PV = `puissance`×0,9, batteries = `bat_pmax`, routage = `radiateur`.

**Voyant** (images `Button_Icon_*`) :
- rouge : PV ≤ 0 ou soutirage > 500 W
- jaune : PV > 0 et (soutirage < 200 W ou conso > 500 W)
- vert : PV > 0 et conso > 1000 W, ou injection

> Les couleurs Tempo ont été retirées : l'installation n'a que HP/HC.

**Rétroéclairage** : écran toujours allumé de 6h00 à 23h30 ; en dehors, mise en veille si veille activée et PV ≤ 0 (réveil temporaire de 10 s sur appui).

**Boutons**

| Bouton | Action |
|---|---|
| GPIO14, clic | bascule PV ↔ batteries (réveille l'écran s'il dort) |
| GPIO14, double clic | active / désactive la veille (popup) |
| GPIO0, clic | luminosité 1 → 5 → 1 (popup) |

## Matériel

- LilyGO **T-Display S3** v1.2 (écran parallèle, PSRAM octal 8 Mo, flash 16 Mo)
- Côté HA : mesure EDF + solaire (Shelly EM 2 pinces ou équivalent), onduleurs / ECU, routeur F1atb, batteries (ici 2× Hoymiles MS-A2), intégration Forecast.Solar, intégration météo

## Contenu du dépôt

```
esphome/
├── companion-shelly.yaml      configuration ESPHome
├── companion_helpers.h        couleurs, bargraphes, formatage (C++)
├── secrets.yaml.example       modèle de secrets (à copier en secrets.yaml)
└── icones/                    17 icônes météo + 3 voyants (PNG avec alpha)
```

## Installation (add-on ESPHome de Home Assistant)

1. Dans le dossier de configuration ESPHome (`/config/esphome/`), copier **ensemble** :
   `companion-shelly.yaml`, `companion_helpers.h`, le dossier `icones/`.
2. Créer / compléter `secrets.yaml` à partir de `secrets.yaml.example`.
3. Éditer les `substitutions:` en tête de `companion-shelly.yaml` (voir ci-dessous).
4. Premier flash en USB depuis l'add-on (ou ESPHome Web), puis OTA ensuite.
5. **Ajouter l'appareil dans HA** : Paramètres → Appareils et services → ESPHome. Sans cela, l'écran n'affiche que des zéros (voir [Dépannage](#dépannage)).

### Substitutions à adapter

| Clé | Rôle |
|---|---|
| `e_pv` | puissance PV instantanée (W). Une pince de Shelly EM est plus réactive qu'un ECU |
| `e_reseau` | puissance réseau (W, > 0 soutirage, < 0 injection) |
| `e_routage` | puissance routée vers le radiateur (W) |
| `e_bat_power`, `e_bat_soc1`, `e_bat_soc2` | puissance et SOC des batteries |
| `e_prev_1h` | prévision Forecast.Solar `energy_next_hour` |
| `e_prev_2h` | facultatif ; laisser le placeholder pour n'afficher que +1 h |
| `e_meteo` | entité `weather.*` (température / humidité lues en attributs) |
| `latitude`, `longitude` | lever / coucher du soleil, calculés localement (composant `sun`) |
| `puissance` | puissance PV crête (W), échelle du bargraphe |
| `radiateur` | puissance du radiateur routé (W) |
| `bat_pmax` | puissance max des batteries (W) |
| `prev_facteur` | `1000` si `energy_next_hour` est en kWh, `1` s'il est en Wh |
| `allume_de`, `allume_a` | plage « toujours allumé », en minutes depuis minuit (`360` = 6h00, `1410` = 23h30) |
| `bat_sign` | `1` si la puissance batterie est positive en **charge**, `-1` si elle est positive en décharge |

> Les entités sont pré-remplies avec celles de l'installation d'origine ; celles contenant `A_REMPLACER` sont à renseigner. Les numéros de série des appareils ont été remplacés par des placeholders.

### WiFi à deux réseaux et IP fixe

Pour un réseau de secours, remplacer le bloc `wifi:` :

```yaml
wifi:
  networks:
    - ssid: !secret wifi_ssid
      password: !secret wifi_password
      manual_ip:
        static_ip: 192.168.1.15
        gateway: 192.168.1.1
        subnet: 255.255.255.0
    - ssid: !secret wifi_ssid2
      password: !secret wifi_password2
      manual_ip:
        static_ip: 192.168.1.15
        gateway: 192.168.1.1
        subnet: 255.255.255.0
  ap:
    ssid: "${name}"
    password: !secret ap_password
```

Choisir une IP libre : ne pas réutiliser celle du Shelly ni d'un autre écran.

## Points à vérifier

Le YAML a été validé syntaxiquement et le fichier d'aide C++ testé isolément, mais l'écran n'a pas été vérifié sur tous ces points :

- **Sens de la batterie** (`bat_sign`) : à confirmer à l'écran pendant une charge puis une décharge.
- **Unité de `energy_next_hour`** (kWh ou Wh) : si la prévision paraît 1000× trop grande ou trop petite, changer `prev_facteur`.
- **Orientation** : `rotation: 270` ; passer à `90` si l'écran est à l'envers.
- **Lever / coucher du soleil** : calcul local via `sun:`, à comparer avec une source de référence.
- **Prévision +2 h** : Forecast.Solar n'expose pas de capteur à 2 h ; la valeur n'apparaît que si `e_prev_2h` pointe vers une entité réelle.

## Dépannage

**Tout est à zéro.** Les capteurs `homeassistant` ne reçoivent leurs valeurs que si HA est connecté à l'appareil. Vérifier :
1. l'appareil est présent et connecté dans Paramètres → Appareils et services → ESPHome (sinon : Ajouter, hôte = IP de l'écran, port 6053) ;
2. dans les journaux, des lignes `'s_pv': Got state …` apparaissent après la connexion ;
3. les entités des `substitutions` existent dans HA (Outils de développement → États) et ont une valeur numérique.

**Erreur `'$' was not declared` ou `ninja all size failed`.** Une substitution manque (typiquement `allume_de` / `allume_a`) : recopier le bloc complet depuis ce dépôt.

**Warning `Set flash_chip`.** Sans gravité.

## Sécurité

- Ne jamais écrire mots de passe WiFi, clé API ou mot de passe OTA dans le YAML : tout passe par `!secret`.
- `secrets.yaml` est exclu par `.gitignore`.
- L'ancien code Arduino contenait un mot de passe WiFi et une clé OpenWeather en clair : si ce code a été diffusé, révoquer la clé et changer le mot de passe.

## Origine

Basé sur le projet Arduino « Companion-Shelly 2.5 ». Tempo, appels directs au Shelly et OpenWeather supprimés ; données et lever / coucher du soleil désormais fournis par Home Assistant et ESPHome.
