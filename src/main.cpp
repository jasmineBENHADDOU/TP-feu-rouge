#include <Arduino.h>
#include <FSM.h>
#include <BlinkFSM.h>
#include <timer.h>

#include "config.h"

// =====================================================
// TEMPORISATIONS REALISTES
// =====================================================
const unsigned long T_ORANGE          = 2000;   // 2 s orange
const unsigned long T_TOUT_ROUGE      = 1000;   // 1 s sécurité
const unsigned long T_VERT_NORMAL     = 60000;  // 1 min si aucune demande

const unsigned long T_DELAI_VOITURE   = 2000;   // après détection voiture opposée
const unsigned long T_DELAI_PIETON    = 5000;   // après demande piéton

const unsigned long T_PIETON_VERT     = 10000;  // 10 s traversée
const unsigned long T_PIETON_ROUGE    = 2000;   // 2 s sécurité fin piéton
const unsigned long DEBOUNCE_MS       = 50;

// =====================================================
// ETATS
// =====================================================
enum State
{
    INIT,

    S1_FEU1_VERT,
    S2_FEU1_ORANGE,
    S3_TOUT_ROUGE_VERS_FEU2,

    S4_PIETON1_VERT,
    S5_PIETON1_ROUGE,

    S6_FEU2_VERT,
    S7_FEU2_ORANGE,
    S8_TOUT_ROUGE_VERS_FEU1,

    S9_PIETON2_VERT,
    S10_PIETON2_ROUGE,

    STATE_COUNT
};

FSM fsm;

// =====================================================
// DEMANDES MEMORISEES
// =====================================================
bool reqVoie1 = false;
bool reqVoie2 = false;
bool reqPieton1 = false;
bool reqPieton2 = false;

unsigned long tReqVoie1 = 0;
unsigned long tReqVoie2 = 0;
unsigned long tReqPieton1 = 0;
unsigned long tReqPieton2 = 0;

// =====================================================
// ANTI-REBOND
// =====================================================
struct Debounce
{
    int lastReading = HIGH;
    int stableState = HIGH;
    unsigned long lastChange = 0;
};

Debounce dbVoie1;
Debounce dbVoie2;
Debounce dbPieton1;
Debounce dbPieton2;

bool oneShotPressed(int pin, Debounce &db)
{
    int reading = digitalRead(pin);

    if (reading != db.lastReading)
    {
        db.lastChange = millis();
        db.lastReading = reading;
    }

    if ((millis() - db.lastChange) > DEBOUNCE_MS)
    {
        if (reading != db.stableState)
        {
            db.stableState = reading;

            if (db.stableState == LOW) // INPUT_PULLUP
            {
                return true;
            }
        }
    }

    return false;
}

// =====================================================
// SORTIES
// =====================================================
void allOff()
{
    digitalWrite(FEU1_ROUGE, LOW);
    digitalWrite(FEU1_ORANGE, LOW);
    digitalWrite(FEU1_VERT, LOW);

    digitalWrite(FEU2_ROUGE, LOW);
    digitalWrite(FEU2_ORANGE, LOW);
    digitalWrite(FEU2_VERT, LOW);

    digitalWrite(LED_PIETON1, LOW);
    digitalWrite(LED_PIETON2, LOW);
}

void etatS1()
{
    allOff();
    digitalWrite(FEU1_VERT, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
}

void etatS2()
{
    allOff();
    digitalWrite(FEU1_ORANGE, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
}

void etatS3()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
}

void etatS4()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
    digitalWrite(LED_PIETON1, HIGH);
}

void etatS5()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
}

void etatS6()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_VERT, HIGH);
}

void etatS7()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_ORANGE, HIGH);
}

void etatS8()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
}

void etatS9()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
    digitalWrite(LED_PIETON2, HIGH);
}

void etatS10()
{
    allOff();
    digitalWrite(FEU1_ROUGE, HIGH);
    digitalWrite(FEU2_ROUGE, HIGH);
}

// =====================================================
// CONDITIONS
// =====================================================
bool delaiVoiture2Ecoule()
{
    return reqVoie2 && (millis() - tReqVoie2 >= T_DELAI_VOITURE);
}

bool delaiVoiture1Ecoule()
{
    return reqVoie1 && (millis() - tReqVoie1 >= T_DELAI_VOITURE);
}

bool delaiPieton1Ecoule()
{
    return reqPieton1 && (millis() - tReqPieton1 >= T_DELAI_PIETON);
}

bool delaiPieton2Ecoule()
{
    return reqPieton2 && (millis() - tReqPieton2 >= T_DELAI_PIETON);
}

// =====================================================
// LECTURE DES DEMANDES
// =====================================================
void lireDemandes()
{
    if (oneShotPressed(BTN_VOIE1, dbVoie1))
    {
        reqVoie1 = true;
        tReqVoie1 = millis();
        Serial.println("Demande voiture voie 1");
    }

    if (oneShotPressed(BTN_VOIE2, dbVoie2))
    {
        reqVoie2 = true;
        tReqVoie2 = millis();
        Serial.println("Demande voiture voie 2");
    }

    if (oneShotPressed(BTN_PIETON1, dbPieton1))
    {
        reqPieton1 = true;
        tReqPieton1 = millis();
        Serial.println("Demande pieton 1");
    }

    if (oneShotPressed(BTN_PIETON2, dbPieton2))
    {
        reqPieton2 = true;
        tReqPieton2 = millis();
        Serial.println("Demande pieton 2");
    }
}

// =====================================================
// SETUP
// =====================================================
void setup()
{
    Serial.begin(115200);
    Serial.println("--- Traffic lights FSM realistic logic ---");

    pinMode(FEU1_ROUGE, OUTPUT);
    pinMode(FEU1_ORANGE, OUTPUT);
    pinMode(FEU1_VERT, OUTPUT);

    pinMode(FEU2_ROUGE, OUTPUT);
    pinMode(FEU2_ORANGE, OUTPUT);
    pinMode(FEU2_VERT, OUTPUT);

    pinMode(LED_PIETON1, OUTPUT);
    pinMode(LED_PIETON2, OUTPUT);

    pinMode(BTN_VOIE1, INPUT_PULLUP);
    pinMode(BTN_VOIE2, INPUT_PULLUP);
    pinMode(BTN_PIETON1, INPUT_PULLUP);
    pinMode(BTN_PIETON2, INPUT_PULLUP);

    allOff();

    fsm.setDebugTransition(true);

    fsm.ADD_STATE(INIT)
       .ADD_STATE(S1_FEU1_VERT)
       .ADD_STATE(S2_FEU1_ORANGE)
       .ADD_STATE(S3_TOUT_ROUGE_VERS_FEU2)
       .ADD_STATE(S4_PIETON1_VERT)
       .ADD_STATE(S5_PIETON1_ROUGE)
       .ADD_STATE(S6_FEU2_VERT)
       .ADD_STATE(S7_FEU2_ORANGE)
       .ADD_STATE(S8_TOUT_ROUGE_VERS_FEU1)
       .ADD_STATE(S9_PIETON2_VERT)
       .ADD_STATE(S10_PIETON2_ROUGE);

    // =================================================
    // TRANSITIONS
    // =================================================

    fsm.addTransition(INIT, S1_FEU1_VERT, []()
    {
        return true;
    });

    // Feu 1 vert :
    // - cycle normal après 60s
    // - voiture voie 2 : changement après 2s
    // - piéton 1 : changement après 5s, donc pas forcément 60s
    fsm.addTransition(S1_FEU1_VERT, S2_FEU1_ORANGE, []()
    {
        return fsm.timeInState() >= T_VERT_NORMAL ||
               delaiVoiture2Ecoule() ||
               delaiPieton1Ecoule();
    });

    fsm.addTransition(S2_FEU1_ORANGE, S3_TOUT_ROUGE_VERS_FEU2, []()
    {
        return fsm.timeInState() >= T_ORANGE;
    });

    // Après orange feu1, tout rouge.
    // Si piéton 1 demandé : phase piéton 1.
    // Sinon : passage vers feu2.
    fsm.addTransition(S3_TOUT_ROUGE_VERS_FEU2, S4_PIETON1_VERT, []()
    {
        return fsm.timeInState() >= T_TOUT_ROUGE && reqPieton1;
    });

    fsm.addTransition(S3_TOUT_ROUGE_VERS_FEU2, S6_FEU2_VERT, []()
    {
        return fsm.timeInState() >= T_TOUT_ROUGE && !reqPieton1;
    });

    fsm.addTransition(S4_PIETON1_VERT, S5_PIETON1_ROUGE, []()
    {
        return fsm.timeInState() >= T_PIETON_VERT;
    });

    fsm.addTransition(S5_PIETON1_ROUGE, S6_FEU2_VERT, []()
    {
        return fsm.timeInState() >= T_PIETON_ROUGE;
    });

    // Feu 2 vert :
    // - cycle normal après 60s
    // - voiture voie 1 : changement après 2s
    // - piéton 2 : changement après 5s
    fsm.addTransition(S6_FEU2_VERT, S7_FEU2_ORANGE, []()
    {
        return fsm.timeInState() >= T_VERT_NORMAL ||
               delaiVoiture1Ecoule() ||
               delaiPieton2Ecoule();
    });

    fsm.addTransition(S7_FEU2_ORANGE, S8_TOUT_ROUGE_VERS_FEU1, []()
    {
        return fsm.timeInState() >= T_ORANGE;
    });

    // Après orange feu2, tout rouge.
    // Si piéton 2 demandé : phase piéton 2.
    // Sinon : retour feu1.
    fsm.addTransition(S8_TOUT_ROUGE_VERS_FEU1, S9_PIETON2_VERT, []()
    {
        return fsm.timeInState() >= T_TOUT_ROUGE && reqPieton2;
    });

    fsm.addTransition(S8_TOUT_ROUGE_VERS_FEU1, S1_FEU1_VERT, []()
    {
        return fsm.timeInState() >= T_TOUT_ROUGE && !reqPieton2;
    });

    fsm.addTransition(S9_PIETON2_VERT, S10_PIETON2_ROUGE, []()
    {
        return fsm.timeInState() >= T_PIETON_VERT;
    });

    fsm.addTransition(S10_PIETON2_ROUGE, S1_FEU1_VERT, []()
    {
        return fsm.timeInState() >= T_PIETON_ROUGE;
    });

    // =================================================
    // CALLBACKS
    // =================================================

    fsm.onEnter(INIT, []()
    {
        Serial.println("INIT");
        allOff();
    });

    fsm.onEnter(S1_FEU1_VERT, []()
    {
        Serial.println("S1 : FEU1 VERT / FEU2 ROUGE");
        etatS1();

        // La voie 1 vient d'être servie
        reqVoie1 = false;
    });

    fsm.onEnter(S2_FEU1_ORANGE, []()
    {
        Serial.println("S2 : FEU1 ORANGE / FEU2 ROUGE");
        etatS2();
    });

    fsm.onEnter(S3_TOUT_ROUGE_VERS_FEU2, []()
    {
        Serial.println("S3 : TOUT ROUGE vers FEU2");
        etatS3();
    });

    fsm.onEnter(S4_PIETON1_VERT, []()
    {
        Serial.println("S4 : PIETON 1 VERT");
        etatS4();

        // La demande piéton 1 est servie
        reqPieton1 = false;
    });

    fsm.onEnter(S5_PIETON1_ROUGE, []()
    {
        Serial.println("S5 : PIETON 1 ROUGE");
        etatS5();
    });

    fsm.onEnter(S6_FEU2_VERT, []()
    {
        Serial.println("S6 : FEU2 VERT / FEU1 ROUGE");
        etatS6();

        // La voie 2 vient d'être servie
        reqVoie2 = false;
    });

    fsm.onEnter(S7_FEU2_ORANGE, []()
    {
        Serial.println("S7 : FEU2 ORANGE / FEU1 ROUGE");
        etatS7();
    });

    fsm.onEnter(S8_TOUT_ROUGE_VERS_FEU1, []()
    {
        Serial.println("S8 : TOUT ROUGE vers FEU1");
        etatS8();
    });

    fsm.onEnter(S9_PIETON2_VERT, []()
    {
        Serial.println("S9 : PIETON 2 VERT");
        etatS9();

        // La demande piéton 2 est servie
        reqPieton2 = false;
    });

    fsm.onEnter(S10_PIETON2_ROUGE, []()
    {
        Serial.println("S10 : PIETON 2 ROUGE");
        etatS10();
    });

    fsm.start(INIT);
}

// =====================================================
// LOOP
// =====================================================
void loop()
{
    lireDemandes();
    fsm.update();
}