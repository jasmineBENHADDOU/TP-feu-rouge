# 🚦 Feu Rouge Intelligent avec ESP32 (FSM)

##  Description

Ce projet consiste à simuler un **carrefour à deux voies** avec gestion :

* des feux tricolores (rouge, orange, vert)
* de la détection de véhicules (via boutons)
* des demandes piétons
* d’un fonctionnement réaliste basé sur une machine à états finis (FSM)

Le système est implémenté sur ESP32 avec PlatformIO en C++.

---


##  Fonctionnement

Le système gère 2 voies :

* Voie 1
* Voie 2

Chaque voie possède :

* un feu tricolore
* un bouton de détection véhicule
* un bouton piéton

---

##  Comportement des feux

### 🔁 Cycle normal

```text
Voie 1 vert → orange → rouge → Voie 2 vert → orange → rouge → ...
```

---

### 🚗 Détection véhicule

* Si une voiture est détectée sur une voie :

  * la demande est mémorisée
  * le feu bascule après un délai de sécurité

---

### 🚶 Piétons

* Appui sur bouton piéton → demande enregistrée
* Le passage piéton est activé :

  * lorsque les deux feux sont rouges
* Durée du passage piéton limitée

---

### 🔴 Sécurité

* Phase **tout rouge** entre deux changements
* Aucun conflit entre les voies
* Priorité à la sécurité

---

##  Machine à États (FSM)

### États principaux

```text
S1 : Feu 1 vert
S2 : Feu 1 orange
S3 : Tout rouge
S4 : Piéton voie 1
S5 : Piéton voie 2
S6 : Feu 2 vert
S7 : Feu 2 orange
```

---

##  Technologies

* ESP32
* PlatformIO
* C++
* Bibliothèque FSM

---


##  Exemple de scénario

1. Voie 1 est verte
2. Une voiture arrive voie 2
3. Après délai :

   * Feu 1 passe orange → rouge
   * Feu 2 passe vert
4. Un piéton appuie :

   * Attente du moment sécurisé
   * Passage piéton activé

