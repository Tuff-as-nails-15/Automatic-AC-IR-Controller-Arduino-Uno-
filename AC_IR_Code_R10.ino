//This is version 10 of my Automatic AC control for Midia Air Coniditoners
//The next version (should it release) will have modes and a functional RTC (Already installed but not utilized)

//Including the header file for the Arduino
#include <Arduino.h>

//Bug Fixes (Found on github)
#if !defined(ARDUINO_ESP32C3_DEV) // This is due to a bug in RISC-V compiler, which requires unused function sections :-(.
#define DISABLE_CODE_FOR_RECEIVER // Disables static receiver code like receive timer ISR handler and static IRReceiver and irparams data. Saves 450 bytes program memory and 269 bytes RAM if receiving functions are not required.
#endif

//Including libraries for the project
#include "PinDefinitionsAndMore.h" // Define macros for input and output pin etc. Sets FLASHEND and RAMSIZE and evaluates value of SEND_PWM_BY_TIMER.
#include <IRremote.hpp>
#include <LiquidCrystal.h>

//Pinout for LCD outside the main loop
const int rs = 12, en = 11, d4 = 5, d5 = 4, d6 = 9, d7 = 2;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

void setup() {
    //I beleive that this is begining the Baud output
    Serial.begin(115200);
    
    // set up the LCD's number of columns and rows:
    lcd.begin(16, 2);
    pinMode(LED_BUILTIN, OUTPUT);
    
    //Welcome screen
    lcd.setCursor(0, 0);
    lcd.print("Automatic AC");
    lcd.setCursor(0, 1);
    lcd.print("Version : 12");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Baud Rate");
    lcd.setCursor(0, 1);
    lcd.print("115200");
    delay(2000);
    lcd.clear();
}

//This long string of code is the Raw Hex code at 32Khz for 74 Degrees
const uint16_t Temp74[] = { 4391, 4431, 526, 1628, 524, 551, 525, 1626, 526, 553, 523, 551, 525, 552, 524, 553, 523, 1627, 525, 1627, 526, 550, 526, 551, 525, 552, 524, 1627, 525, 549, 527, 551, 525, 551, 525, 578, 498, 1628, 524, 1630, 523, 550, 526, 1628, 525, 1627, 525, 552, 524, 551, 525, 1628, 524, 1628, 525, 1627, 526, 1628, 524, 1629, 523, 1626, 526, 1628, 524, 1629, 523, 1626, 527, 1626, 526, 1625, 528, 1625, 527, 1626, 527, 1627, 525, 1626, 553, 1601, 525, 551, 525, 1627, 526, 1627, 526, 550, 526, 1627, 526, 1626, 526, 551, 525, 551, 578, 5172, 4390, 4432, 525, 550, 526, 1626, 526, 551, 525, 1628, 524, 1626, 526, 1626, 527, 1626, 579, 498, 525, 550, 526, 1628, 524, 1627, 525, 1626, 527, 554, 522, 1626, 578, 1574, 527, 1629, 524, 1626, 526, 554, 522, 551, 525, 1629, 575, 499, 526, 552, 524, 1627, 525, 1629, 523, 551, 525, 551, 525, 578, 498, 551, 525, 551, 525, 551, 525, 550, 526, 550, 526, 550, 526, 551, 525, 551, 525, 550, 526, 551, 525, 551, 525, 551, 525, 551, 525, 1627, 525, 552, 524, 551, 525, 1626, 527, 551, 525, 551, 525, 1627, 525, 1629, 524}; // Using exact NEC timing

//This long string of code is the Raw Hex code at 32Khz for 62 Degrees
const uint16_t Temp68[] = { 4390, 4432, 525, 1626, 527, 550, 526, 1629, 524, 550, 526, 550, 526, 552, 524, 550, 526, 1626, 527, 1626, 527, 552, 524, 548, 528, 551, 525, 1627, 526, 551, 525, 549, 527, 551, 525, 550, 526, 1627, 526, 1655, 498, 551, 525, 549, 527, 1628, 525, 1627, 526, 549, 527, 1627, 526, 1630, 523, 1628, 525, 1628, 525, 1628, 525, 1627, 526, 1629, 523, 1628, 525, 1627, 526, 1625, 528, 1627, 526, 1628, 525, 1628, 525, 1628, 525, 1628, 551, 1599, 527, 551, 525, 1628, 525, 1628, 524, 550, 526, 550, 526, 550, 526, 551, 525, 551, 525, 5224, 4390, 4432, 525, 551, 525, 1626, 526, 550, 526, 1626, 527, 1628, 525, 1628, 525, 1628, 524, 551, 525, 551, 525, 1628, 525, 1626, 527, 1627, 526, 578, 498, 1629, 524, 1627, 526, 1628, 525, 1626, 527, 551, 525, 550, 526, 1627, 526, 1625, 528, 552, 524, 550, 526, 1626, 553, 524, 526, 551, 525, 551, 525, 553, 523, 550, 526, 550, 526, 551, 525, 552, 524, 551, 525, 578, 498, 549, 527, 551, 525, 550, 526, 549, 527, 550, 526, 549, 527, 1626, 553, 523, 527, 550, 526, 1626, 526, 1626, 527, 1628, 525, 1627, 525, 1628, 525};

void loop() {;
    //For reading the serial output at baud 115200
    Serial.println(F("Sending Raw Hex for Temp68"));
    Serial.flush();
    
    //Declaring the timer in minutes, this is how you set the time cannot exceed 8 hours
    int Timer2 = 28800;
    
    //Sending the raw IR signal at 32Khz 
    IrSender.sendRaw(Temp68, sizeof(Temp68) / sizeof(Temp68[0]), NEC_KHZ); // Note the approach used to automatically calculate the size of the array.

    //Countdown to Night Mode
    while(Timer2 > 0) {
      Timer2 = Timer2-1;
      
      //Prints the temperature
      lcd.setCursor(0, 0);
      lcd.print("Temp Set : 68"); // Print a message to the LCD
      
      //Prints the Delay
      lcd.setCursor(0, 1);
      //Timer
      lcd.print("Timer:"); // Print a message to the LCD
      //Prints Hours
      lcd.print((Timer2+1)/60/60); // Print a message to the LCD
      lcd.print("h "); // Print a message to the LCD
      //Prints Minutes
      lcd.print(((Timer2+1)/60)%60); // Print a message to the LCD
      lcd.print("m "); // Print a message to the LCD
      //Prints Seconds
      lcd.print((Timer2+1)%60); // Print a message to the LCD
      lcd.print("s"); // Print a message to the LCD
      delay(1000); // delay must be greater than 8 ms (RECORD_GAP_MICROS), otherwise the receiver sees it as one long signal
      lcd.clear(); //Clears the LCD
    }
    //Declaring the timer in seconds, this is how you set the time | 28800 = 8 hours
    int Timer = 28800;
    
    //For reading the serial output
    Serial.println(F("Sending Raw Hex for Temp74"));
    Serial.flush();
    
    //Sending the raw IR signal at 32Khz 
    IrSender.sendRaw(Temp74, sizeof(Temp74) / sizeof(Temp74[0]), NEC_KHZ); // Note the approach used to automatically calculate the size of the array.
    

    //Countdown to Day Mode
    while(Timer > 0) {
      Timer = Timer-1;
      
      //Prints the temperature
      lcd.setCursor(0, 0);
      lcd.print("Temp Set : 74"); // Print a message to the LCD
      
      //Prints the Delay
      lcd.setCursor(0, 1);
      //Timer
      lcd.print("Timer:"); // Print a message to the LCD
      //Prints Hours
      lcd.print((Timer+1)/60/60); // Print a message to the LCD
      lcd.print("h "); // Print a message to the LCD
      //Prints Minutes
      lcd.print(((Timer+1)/60)%60); // Print a message to the LCD
      lcd.print("m "); // Print a message to the LCD
      //Prints Seconds
      lcd.print((Timer+1)%60); // Print a message to the LCD
      lcd.print("s"); // Print a message to the LCD
      delay(1000); // delay must be greater than 8 ms (RECORD_GAP_MICROS), otherwise the receiver sees it as one long signal
      lcd.clear(); //Clears the LCD
    }
    //Declaring the timer in seconds, this is how you set the time | 28800 = 8 hours
    int Timer3 = 28800;
    
    //Countdown to Evening Mode
    while(Timer3 > 0) {
      Timer3 = Timer3-1;
      
      //Prints the temperature
      lcd.setCursor(0, 0);
      lcd.print("Temp Set : 74"); // Print a message to the LCD
      
      //Prints the Delay
      lcd.setCursor(0, 1);
      //Timer
      lcd.print("Timer:"); // Print a message to the LCD
      //Prints Hours
      lcd.print((Timer3+1)/60/60); // Print a message to the LCD
      lcd.print("h "); // Print a message to the LCD
      //Prints Minutes
      lcd.print(((Timer3+1)/60)%60); // Print a message to the LCD
      lcd.print("m "); // Print a message to the LCD
      //Prints Seconds
      lcd.print((Timer3+1)%60); // Print a message to the LCD
      lcd.print("s"); // Print a message to the LCD
      delay(1000); // delay must be greater than 8 ms (RECORD_GAP_MICROS), otherwise the receiver sees it as one long signal
      lcd.clear(); //Clears the LCD
    }
}
