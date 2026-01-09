/*
Name: FreeRTOS-Thermostat_Project.ino
Authors: Mohammed Ali Syed
Date: 12/2/25

The goal of this program is to simulate a thermostat. It takes in analog temperature data and 
inputs from two button that increment or decrement the setpoint temp. It set an led high if the
measured temperature is less than the setpoint aka the heater is on otherwise set the led low
so the heater is off. The LCD takes in the setpoint and the measured temperature from its queue
and displays that to the LCD. the Seven segment display take the setpoint and displays that. The
PWM alarm Buzzer checks if the measured temperature is greater than the alarmvalue of 30 if so it 
reads the temp pin then writes that value to the buzzer pin else it writes 0 to the buzzer pin. 


*/

#include <Wire.h>
#include <iostream>
#include "I2C_LCD.h"
#include "LCD_help.h"

static QueueHandle_t xPushbuttonQueue;
static QueueHandle_t xLCDQueue;
static QueueHandle_t xBuzzerQueue;
static QueueHandle_t xSevenSegmentQueue;

//Input--------------

//push buttons
#define UPButton 17
#define DOWNButton 21
// analog pin 
#define tempPin 26


//Output--------------
#define MainLED 13

// 7 segment pins
#define a 25
#define b 12
#define c 27
#define d 33
#define e 15
#define f 32
#define g 14

#define SET0 5
#define SET1 18
//---
// buzzer/alarm pin
#define alarmPin 4
// ESP32 Feather I2C pins
#define I2C_SDA 23
#define I2C_SCL 22

//data-------------- 

// relay/Heater 
bool relay=false;

// LCD data paquet
struct LCDdata{
  int setpoint;
  float temperature;
};

// TASKS--------------------------

// Main Controller
void Task1(void *arg){
  BaseType_t s;
  int setpoint=20;
  int alarmValue=30;
  bool buzz=false;
  LCDdata data;
  pinMode(MainLED,OUTPUT);
  for(;;){
    //read temp sensor
    int adcVal=analogRead(tempPin);

    // range of temperature is 0-99 
    float temperature=(adcVal*99.0)/4095.0;

    //Recieve queue task2s push buttons alters setpoint
    s = xQueueReceive(
      xPushbuttonQueue,
      &setpoint,
      1
    );
    // Send queue tasks 3 4 5 and relay check plus led

    //Heater
    if(temperature<setpoint){
      relay=true;
    }
    else if(temperature>setpoint){
      relay=false;
    }
    digitalWrite(MainLED,relay);//led

    // LCD sends setpoint and measured temp
    data.temperature=temperature;
    data.setpoint=setpoint;
    xQueueSendToBack(xLCDQueue,&data,1);
    // Buzzer sends
    if(temperature>alarmValue){
      buzz=true;
    }
    else if(temperature<alarmValue){
      buzz=false;
    }
    xQueueSendToBack(xBuzzerQueue,&buzz,1);
    // seven segment
    xQueueSendToBack(xSevenSegmentQueue,&setpoint,1);
  }
}


//Pushbuttons Controller (NO debouncing)
 void Task2(void *arg){
  int setpoint = 20;  

  pinMode(UPButton,   INPUT_PULLUP);   
  pinMode(DOWNButton, INPUT_PULLUP);

  int lastUpState   = digitalRead(UPButton);
  int lastDownState = digitalRead(DOWNButton);

  const TickType_t pollTicks = pdMS_TO_TICKS(20); 

  for(;;){
    int upState   = digitalRead(UPButton);
    int downState = digitalRead(DOWNButton);

    // UP button: increment
    if (upState == LOW && lastUpState == HIGH) {
      if (setpoint < 99) setpoint++;              
      xQueueSendToBack(xPushbuttonQueue, &setpoint, 0);
    }

    // DOWN button: decrement
    if (downState == LOW && lastDownState == HIGH) {
      if (setpoint > 0) setpoint--;
      xQueueSendToBack(xPushbuttonQueue, &setpoint, 0);
    }

    lastUpState   = upState;
    lastDownState = downState;

    vTaskDelay(pollTicks);
  }
}

// LCD Controller
void Task3(void *arg){
  Wire.begin(I2C_SDA, I2C_SCL);
  LCD_Init();
  LCD_ShowWelcome();
  delay(2000);  
  LCD_ClearALL();

  BaseType_t s;
  LCDdata data;
  String temp, set;

  for(;;){
    s = xQueueReceive(
      xLCDQueue,
      &data,
      portMAX_DELAY
    );
    if (s == pdTRUE){
      vTaskDelay(100/portTICK_PERIOD_MS);
    LCD_ClearALL();
    temp= "temp: "+String(data.temperature,2)+"C";
    set="set: "+String(data.setpoint)+"C";
    LCD_PrintLine(0,set.c_str());
    LCD_PrintLine(1,temp.c_str());
    vTaskDelay(100/portTICK_PERIOD_MS);
    }
  }
}

// Alarm Controller
void Task4(void *arg){
  BaseType_t s;
  bool buzz;
  analogWriteResolution(tempPin,12);
  for(;;){
    s = xQueueReceive(
      xBuzzerQueue,
      &buzz,
      portMAX_DELAY
    );
    if(s=pdTRUE){
    if(buzz){
    uint16_t dutyCycle= analogRead(tempPin);
    analogWrite(alarmPin,dutyCycle);
    }
    else{
      analogWrite(alarmPin,0);
      }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
  }
}


// 7-Segment Controller
void Task5(void *arg){
  int currentSetpoint = 20;
  int newSetpoint;

  pinMode(a, OUTPUT);
  pinMode(b, OUTPUT);
  pinMode(c, OUTPUT);
  pinMode(d, OUTPUT);
  pinMode(e, OUTPUT);
  pinMode(f, OUTPUT);
  pinMode(g, OUTPUT);

  pinMode(SET0, OUTPUT);   // ones
  pinMode(SET1, OUTPUT);   // tens

  digitalWrite(SET0, LOW);
  digitalWrite(SET1, LOW);

  const uint8_t digitTable[10][7] = {
    {1,1,1,1,1,1,0},  // 0
    {0,1,1,0,0,0,0},  // 1
    {1,1,0,1,1,0,1},  // 2
    {1,1,1,1,0,0,1},  // 3
    {0,1,1,0,0,1,1},  // 4
    {1,0,1,1,0,1,1},  // 5
    {1,0,1,1,1,1,1},  // 6
    {1,1,1,0,0,0,0},  // 7
    {1,1,1,1,1,1,1},  // 8
    {1,1,1,1,0,1,1}   // 9
  };

  for(;;){
    // Task1 - Recent setpoint from queue
    if (xQueueReceive(xSevenSegmentQueue, &newSetpoint, 0) == pdPASS) {
      currentSetpoint = newSetpoint;
      if (currentSetpoint < 0)  currentSetpoint = 0;
      if (currentSetpoint > 99) currentSetpoint = 99;
    }

    int tens = (currentSetpoint / 10) % 10;
    int ones = currentSetpoint % 10;

    // ONES digit on SET0
    digitalWrite(SET1, LOW);   // disable tens

    digitalWrite(a, digitTable[ones][0]);
    digitalWrite(b, digitTable[ones][1]);
    digitalWrite(c, digitTable[ones][2]);
    digitalWrite(d, digitTable[ones][3]);
    digitalWrite(e, digitTable[ones][4]);
    digitalWrite(f, digitTable[ones][5]);
    digitalWrite(g, digitTable[ones][6]);

    digitalWrite(SET0, HIGH);  // enable ones
    vTaskDelay(3);             
    digitalWrite(SET0, LOW);   // disable ones

    // TENS digit on SET1
    digitalWrite(SET0, LOW);   // disable ones

    digitalWrite(a, digitTable[tens][0]);
    digitalWrite(b, digitTable[tens][1]);
    digitalWrite(c, digitTable[tens][2]);
    digitalWrite(d, digitTable[tens][3]);
    digitalWrite(e, digitTable[tens][4]);
    digitalWrite(f, digitTable[tens][5]);
    digitalWrite(g, digitTable[tens][6]);

    digitalWrite(SET1, HIGH);  // enable tens
    vTaskDelay(3);
    digitalWrite(SET1, LOW);   // disable tens
  }
}



void setup() {
  int app_cpu = xPortGetCoreID();
  TaskHandle_t h;
  BaseType_t rc;


  delay(2000);    // Allow USB to connect
  
  xPushbuttonQueue = xQueueCreate(2,sizeof(int));
  assert(xPushbuttonQueue);

  xLCDQueue = xQueueCreate(2,sizeof(LCDdata));
  assert(xLCDQueue);

   xBuzzerQueue = xQueueCreate(2,sizeof(bool));
  assert(xBuzzerQueue);

   xSevenSegmentQueue = xQueueCreate(2,sizeof(int));
  assert(xSevenSegmentQueue);


rc = xTaskCreatePinnedToCore(
    Task1,
    "MainController",
    2048,     // Stack size
    nullptr,  // Not used
    1,        // Priority
    &h,       // Task handle
    app_cpu   // CPU
  );
  assert(rc == pdPASS);
  assert(h);

  rc = xTaskCreatePinnedToCore(
    Task2,
    "PushbuttonsController",
    2048,     // Stack size
    nullptr,  // Not used
    1,        // Priority
    &h,       // Task handle
    app_cpu   // CPU
  );
  assert(rc == pdPASS);
  assert(h);

  rc = xTaskCreatePinnedToCore(
    Task3,
    "LCDController",
    2048,     // Stack size
    nullptr,  // Not used
    1,        // Priority
    &h,       // Task handle
    app_cpu   // CPU
  );
  assert(rc == pdPASS);
  assert(h);
  rc = xTaskCreatePinnedToCore(
    Task4,
    "AlarmController",
    2048,     // Stack size
    nullptr,  // Not used
    1,        // Priority
    &h,       // Task handle
    app_cpu   // CPU
  );
  assert(rc == pdPASS);
  assert(h);
  rc = xTaskCreatePinnedToCore(
    Task5,
    "SevenSegementController",
    2048,     // Stack size
    nullptr,  // Not used
    1,        // Priority
    &h,       // Task handle
    app_cpu   // CPU
  );
  assert(rc == pdPASS);
  assert(h);



}


void loop() {
  vTaskDelete(nullptr);
}
