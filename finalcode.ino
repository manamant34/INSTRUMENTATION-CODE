
#include <LiquidCrystal.h>

LiquidCrystal lcd(12, 11, 5, 4, 7, 6);

// Component pins
const int opAmp1 = A1;
const int opAmp2 = A2;
const int motor = 10;
const int tempPin = A3;
const int irSensorPin = 2;

// Temperature ADC  points
const int adc30 = 390;
const int adc35 = 532;
const int adc40 = 675;

// Tachometer variables
volatile unsigned long pulseCount = 0;

const int blades = 3;

unsigned long previousMillis = 0;
float rpm = 0;

// Display timing
unsigned long lastDisplayUpdate = 0;
unsigned long lastScreenChange = 0;

int screenPage = 0;

// Fan information
int fanPWM = 0;
int fanLevel = 0;

const char* zone = "STARTING";

// Interrupt function
void countPulse() {
  pulseCount++;
}

// Converting ADC reading into temperature 
float readTemperature(int adc) {

  float temperature;

  if (adc <= adc35) {

    temperature = 30.0 +
      (adc - adc30) * 5.0 / (adc35 - adc30);

  }
  else {

    temperature = 35.0 +
      (adc - adc35) * 5.0 / (adc40 - adc35);

  }

  return temperature;
}

// Display information
void displayInformation(float temperature) {

  lcd.setCursor(0, 0);
  lcd.print("                ");

  lcd.setCursor(0, 1);
  lcd.print("                ");

  if (screenPage == 0) {

    // Screen 1: Temperature and RPM

    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temperature, 1);
    lcd.print("C RPM:");
    lcd.print(rpm, 0);

    lcd.setCursor(0, 1);
    lcd.print("FAN:");

    if (fanPWM == 0) {
      lcd.print("OFF");
    }
    else {
      lcd.print("ON ");
    }

    lcd.print(" PWM:");
    lcd.print(fanPWM);

  }

  else {

    // Operating information and levels 

    lcd.setCursor(0, 0);
    lcd.print(zone);

    lcd.setCursor(0, 1);
    lcd.print("LEVEL:");
    lcd.print(fanLevel);
    lcd.print(" PWM:");
    lcd.print(fanPWM);

  }
}

void setup() {

  pinMode(opAmp1, INPUT);
  pinMode(opAmp2, INPUT);

  pinMode(motor, OUTPUT);
  pinMode(irSensorPin, INPUT_PULLUP);

  lcd.begin(16, 2);

  lcd.setCursor(0, 0);
  lcd.print("Workshop Fan");

  lcd.setCursor(0, 1);
  lcd.print("System Ready");

  // Activate tachometer interrupt
  attachInterrupt(
    digitalPinToInterrupt(irSensorPin),
    countPulse,
    FALLING
  );

  previousMillis = millis();
  lastDisplayUpdate = millis();
  lastScreenChange = millis();
}

void loop() {

  // Read comparator outputs
  int OUT1 = digitalRead(opAmp1);
  int OUT2 = digitalRead(opAmp2);

  // Read temperature ADC
  int adc = analogRead(tempPin);

  // Convert ADC reading into temperature
  float temperature = readTemperature(adc);

  unsigned long currentMillis = millis();

  // Calculate RPM for each second
  if (currentMillis - previousMillis >= 1000) {

    unsigned long elapsed =
      currentMillis - previousMillis;

    previousMillis = currentMillis;

    // Safely reset pulse counter
    noInterrupts();
    unsigned long pulses = pulseCount;
    pulseCount = 0;
    interrupts();

    // Calculate fan RPM
    rpm = (pulses * 60000.0) /
          (blades * elapsed);
  }

  // Comparator logic and fan control

  // Below temperature window
  if (OUT1 == 1 && OUT2 == 0) {

    zone = "BELOW WINDOW";

    fanLevel = 0;
    fanPWM = 0;

  }

  // Within temperature window
  else if (OUT1 == 1 && OUT2 == 1) {

    zone = "WITHIN WINDOW";

    fanLevel = 0;
    fanPWM = 0;

  }

  // Above temperature window
  else if (OUT1 == 0 && OUT2 == 1) {

    zone = "ABOVE WINDOW";

    if (adc >= adc40) {
      //100% duty cycle
      fanLevel = 3;
      fanPWM = 255;

    }

    else if (adc >= adc35) {
      //75% duty cycle
      fanLevel = 2;
      fanPWM = 192;

    }

    else {
      //60% duty cycle
      fanLevel = 1;
      fanPWM = 153;

    }

  }

  // Unexpected comparator condition
  else {

    zone = "COMPARATOR ERR";

    fanLevel = 0;
    fanPWM = 0;

  }

  // Apply PWM to motor
  analogWrite(motor, fanPWM);

  // Change LCD screen every 2.5 seconds
  if (currentMillis - lastScreenChange >= 2500) {

    lastScreenChange = currentMillis;

    screenPage = 1 - screenPage;
  }

  // Refresh display every 500 milliseconds
  if (currentMillis - lastDisplayUpdate >= 500) {

    lastDisplayUpdate = currentMillis;

    displayInformation(temperature);
  }

}
