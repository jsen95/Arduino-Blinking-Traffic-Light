#define RED_LED_PIN 12
#define YELLOW_LED_PIN 11
#define GREEN_LED_PIN 10

#define BUTTON_PIN 2
#define POTENTIOMETER_PIN A0

class Led 
{
private:
  byte pin;
  byte state;
public:
  Led() {} // do not use

  Led(byte p)
  {
    pin = p;
    state = LOW;
  }
  
  // Initialize LED pin
  void init()
  {
    pinMode(pin, OUTPUT);
  }
  
  // Initialize LED pin by default state
  void init(byte defaultState)
  {
    init();
    if (defaultState == HIGH) {
      on();
    }
    else {
      off();
    }
  }
  
  // power on LED
  void on()
  {
    state = HIGH;
    digitalWrite(pin, state);
  }
  
  // power on LED with adjusted brightness
  void on(byte brightness)
  {
    state = HIGH;
    analogWrite(pin, brightness);
  }
  
  // power off LED
  void off()
  {
    state = LOW;
    digitalWrite(pin, state);
  }
  
  bool isPoweredOn()
  {
    return (state == HIGH);
  }
  
  // power on/off the LED depending on previous state
  void toggle()
  {
    if (isPoweredOn()){
      off();
    } else {
      on();
    }
  }
};

class LedBlinker 
{
private:
  Led led;
  unsigned long lastTimeBlinked;
  unsigned long blinkDelay;
  
  void toggleLed()
  {
    led.toggle();
  }
public:
  LedBlinker() {} // do not use

  LedBlinker(Led &l)
  {
    led = l;
    lastTimeBlinked = millis();
    blinkDelay = 500;
  }
  
  LedBlinker(Led &l, unsigned long bDelay)
  {
    led = l;
    lastTimeBlinked = millis();
    blinkDelay = bDelay;
  }
  
  void initLed()
  {
    led.init();
  }
  
  void update()
  {
    unsigned long timeNow = millis();
    if (timeNow - lastTimeBlinked > blinkDelay) {
      lastTimeBlinked += blinkDelay;
      toggleLed();
    }
  }
  
  unsigned long getBlinkDelay()
  {
    return blinkDelay;
  }
  
  void setBlinkDelay(unsigned long delay)
  {
    blinkDelay = delay;
  }
};

class PushButton 
{
private:
  byte pin;
  byte state;
  bool isPullUp;
  bool internalPullUpActivated;
  unsigned long lastTimeStateChanged;
  unsigned long debounceDelay;
  
  void readState()
  {
    unsigned long timeNow = millis();
    if (timeNow - lastTimeStateChanged > debounceDelay) {
      byte newState = digitalRead(pin);
      if (newState != state) {
        state = newState;
        lastTimeStateChanged = timeNow;
      }
    }
  }
  
public:
  PushButton() {} // do not use

  PushButton(byte p, bool isPulledUp, bool activated)
  {
    pin = p;
    isPullUp = isPulledUp;
    internalPullUpActivated = activated;
    
    unsigned long lastTimeStateChanged = millis();
    unsigned long debounceDelay = 50;
  }

  void init()
  {
    if (isPullUp && internalPullUpActivated){
      pinMode(pin, INPUT_PULLUP);
    } else{
      pinMode(pin, INPUT);
    }
    state = digitalRead(pin);
  }
  
  bool isPressed()
  {
    readState();
    if (isPullUp){
      return (state == LOW);
    } else {
      return (state == HIGH);
    }
  }
};

class Potentiometer 
{
private:
  byte pin;

public:
  Potentiometer() {} // do not use

  Potentiometer(byte p)
  {
    pin = p;
  }

  int getValue()
  {
    return analogRead(pin);
  }
};

class TrafficLight 
{
private:
  Led redLed;
  Led yellowLed;
  Led greenLed;
  LedBlinker redLedBlinker;
  LedBlinker yellowLedBlinker;
  LedBlinker greenLedBlinker;
  PushButton button;
  Potentiometer potentiometer;
  
  byte ledsBrightness;
  
  enum trafficLightState{
    STATE_RED,
    STATE_BLINK_RED,
    STATE_YELLOW,
    STATE_BLINK_YELLOW,
    STATE_GREEN,
    STATE_BLINK_GREEN
  };
  
  int state;
  
  unsigned long blinkRedStateStartTime;
  unsigned long blinkYellowStateStartTime;
  unsigned long yellowStateStartTime;
  unsigned long greenStateStartTime;
  unsigned long blinkGreenStateStartTime;
  
  const int blinkRedStateDuration = 3000;
  const int blinkYellowStateDuration = 3000;
  const int yellowStateDuration = 3000;
  const int greenStateDuration = 2000;
  const int blinkGreenStateDuration = 3000;
  
  void updateLedsBrightness()
  {
    // 0..1023 -> 0..255
    ledsBrightness = potentiometer.getValue() / 4;
  }
  
public:
  TrafficLight() {} // do not use

  TrafficLight(Led &r, Led &y, Led &g, 
               LedBlinker &br, LedBlinker &by, LedBlinker &bg, 
               PushButton &btn, Potentiometer &p)
  {
    redLed = r;
    yellowLed = y;
    greenLed = g;
    redLedBlinker = br;
    yellowLedBlinker = by;
    greenLedBlinker = bg;
    button = btn;
    potentiometer = p;
  }
  
  void init()
  {
    redLed.init();
    yellowLed.init();
    greenLed.init();
    button.init();
    delay(100);
    
    state = STATE_RED;
    red();
  }
  
  void red()
  {
    redLed.on(ledsBrightness);
    yellowLed.off();
    greenLed.off();
  }
  
  void yellow()
  {
    redLed.off();
    yellowLed.on(ledsBrightness);
    greenLed.off();
  }
  
  void green()
  {
    redLed.off();
    yellowLed.off();
    greenLed.on(ledsBrightness);
  }
  
  void allLedsOff()
  {
    redLed.off();
    yellowLed.off();
    greenLed.off();
  }
  
  void update()
  {
    updateLedsBrightness();
    unsigned long timeNow = millis();
    
    switch (state){
      case STATE_RED: {
        red();
        if (button.isPressed()) 
        {
          state = STATE_BLINK_RED;
          blinkRedStateStartTime = timeNow;
        }
        break;
      }
      case STATE_BLINK_RED: {
        redLedBlinker.update();
        if (timeNow - blinkRedStateStartTime > 
            blinkRedStateDuration) {
          state = STATE_YELLOW;
        }
        break;
      }
      case STATE_YELLOW: {
        yellow();
        if (timeNow - yellowStateStartTime 
            > yellowStateDuration) 
        {
          state = STATE_BLINK_YELLOW;
          blinkYellowStateStartTime = timeNow;
        }
        break;
      }
      case STATE_BLINK_YELLOW: {
        yellowLedBlinker.update();
        if (timeNow - blinkYellowStateStartTime > 
            blinkYellowStateDuration) {
          state = STATE_GREEN;
        }
        break;
      }
      case STATE_GREEN: {
        green();
        if (timeNow - greenStateStartTime > greenStateDuration) 
        {
          state = STATE_BLINK_GREEN;
          allLedsOff();
          blinkGreenStateStartTime = timeNow;
        }
        break;
      }
      case STATE_BLINK_GREEN: {
        greenLedBlinker.update();
        if (timeNow - blinkGreenStateStartTime > 
            blinkGreenStateDuration) {
          state = STATE_RED;
        }
        break;
      }
      default: {
        state = STATE_RED;
        break;
      }
    }
  }
};

Potentiometer potentiometer(POTENTIOMETER_PIN);
Led redLed(RED_LED_PIN);
Led yellowLed(YELLOW_LED_PIN);
Led greenLed(GREEN_LED_PIN);

LedBlinker redLedBlinker(redLed, 100);
LedBlinker yellowLedBlinker(yellowLed, 100);
LedBlinker greenLedBlinker(greenLed, 100);
PushButton button(BUTTON_PIN, true, true);
TrafficLight trafficLight(redLed, yellowLed, greenLed, 
                          redLedBlinker, yellowLedBlinker,
                          greenLedBlinker, button, 
                          potentiometer);

void setup() {
  trafficLight.init();
}

void loop() {
  trafficLight.update();
}