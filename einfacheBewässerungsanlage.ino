#include <LiquidCrystal.h>

#define BUTTON_UP 6             
#define BUTTON_DOWN 8         
#define BUTTON_SET 7         
#define BUTTON_INTERRUPT 2 
#define SENSOR_PIN A0       
#define PUMP_PIN 13          

LiquidCrystal lcd(12, 11, 5, 4, 3, 9); // Pins für das LCD 

int threshold = 500; // Standard-Grenzwert für Bodenfeuchtigkeit
bool thresholdSet = false;
bool interruptTriggered = false; // damit Interrupt nicht sofort auslöst

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;
bool lastButtonStateUp = HIGH;
bool lastButtonStateDown = HIGH;
bool lastButtonStateSet = HIGH;

void setup() {
    pinMode(BUTTON_UP, INPUT_PULLUP);
    pinMode(BUTTON_DOWN, INPUT_PULLUP);
    pinMode(BUTTON_SET, INPUT_PULLUP);
    pinMode(BUTTON_INTERRUPT, INPUT_PULLUP);
    pinMode(PUMP_PIN, OUTPUT);

    lcd.begin(16, 2);
    updateDisplay();

    attachInterrupt(digitalPinToInterrupt(BUTTON_INTERRUPT), handleInterrupt, FALLING);
}

void loop() {
    if (buttonPressed(BUTTON_UP, &lastButtonStateUp) && !thresholdSet) {  // wert erhöhen
        threshold += 10;
        updateDisplay();
    }
    if (buttonPressed(BUTTON_DOWN, &lastButtonStateDown) && !thresholdSet) { // wert verringern 
    asm volatile (
    "lds r24, %1      \n\t"   // Lade niedriges Byte in r24
    "lds r25, %1+1    \n\t"   // Lade höheres Byte in r25
    "sbiw r24, 10     \n\t"   // Subtrahiere 10 von r25 und r24
    "sts %1, r24      \n\t"   
    "sts %1+1, r25    \n\t"        
    : "=m" (threshold)        // Output-Operand
    : "m" (threshold)         // Input-Operand
    : "r24", "r25"          
    );
        updateDisplay();  
    }
    if (buttonPressed(BUTTON_SET, &lastButtonStateSet)) { //wert festlegen
        thresholdSet = !thresholdSet;
        updateDisplay();
    }
    
    // Falls Interrupt Button getrückt
    if (interruptTriggered) {
        interruptTriggered = false; // Zurücksetzen Variable
        lcd.setCursor(0, 1);
        lcd.print("Pumpe aktiv int!");
        digitalWrite(PUMP_PIN, HIGH);
        delay(5000);
        digitalWrite(PUMP_PIN, LOW);
        updateDisplay();
    }
    
    int soilMoisture = analogRead(SENSOR_PIN);
    if (thresholdSet && soilMoisture < threshold) {
        lcd.setCursor(0, 1);
        lcd.print("Pumpe aktiv!   ");
        digitalWrite(PUMP_PIN, HIGH);
        delay(10000);
        digitalWrite(PUMP_PIN, LOW);
        updateDisplay();
    }
}

void updateDisplay() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Grenze: ");
    lcd.print(threshold);
    lcd.print("    "); // Sicherstellen das Werte überschrieben werden
    lcd.setCursor(0, 1);
    lcd.print(thresholdSet ? "Fixiert   " : "Verstellbar");
}

bool buttonPressed(int pin, bool *lastState) {
    bool currentState = digitalRead(pin);
    if (*lastState == HIGH && currentState == LOW) {
        delay(debounceDelay); // Entprellen
        *lastState = LOW;
        return true;
    }
    *lastState = currentState;
    return false;
}

void handleInterrupt() {
    interruptTriggered = true;
}
