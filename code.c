#include <LiquidCrystal.h>
#include <Servo.h>
#include <stdlib.h>
#include <string.h>

// Define pin numbers for LCD display
const int LCD_RS = 12;   // Register select pin
const int LCD_EN = 11;   // Enable pin
const int LCD_D4 = 5;    // Data pin D4
const int LCD_D5 = 4;    // Data pin D5
const int LCD_D6 = 3;    // Data pin D6
const int LCD_D7 = 2;    // Data pin D7

// Structure to hold slot information, each slot has an IR sensor and LEDs
struct Slot {
  int irSensor;           // IR sensor pin for the slot
  int redLedPin;          // Red LED pin indicating occupied status
  int greenLedPin;        // Green LED pin indicating availability
  bool isOccupied;        // Status flag to track if slot is occupied
};

// Union to manage different sensor data types
union SensorData {
  int digitalValue;       // Digital sensor value (0 or 1)
  float analogValue;      // Analog sensor value (if needed)
};

// Structure to hold barrier information, controlled by a servo
struct Barrier {
  Servo servo;            // Servo object for controlling barrier
  int servoPin;           // Pin to control the servo
};

// Structure to hold IR sensors for entry and exit points
struct IRSensor {
  int entryIR;            // IR sensor pin for detecting car entry
  int exitIR;             // IR sensor pin for detecting car exit
};

// Array to hold pointers to Slot structures, dynamically allocated
Slot* slots[2];  // Array of Slot pointers for two parking slots

/* Create LCD object with specified pin configuration */
LiquidCrystal lcd(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

/* Define entry and exit barriers with servo objects */
Barrier entryBarrier = {Servo(), 10};  // Entry barrier controlled by pin 10
Barrier exitBarrier = {Servo(), 9};    // Exit barrier controlled by pin 9

// Define IR sensors for entry and exit detection
IRSensor irSensors = {6, 13};  // Entry sensor on pin 6, exit sensor on pin 13

// Function prototypes for program functions
void updateSlotLEDs(Slot* slot);
void checkSlotStatus(Slot* slot);
void handleEntry(Barrier* barrier, IRSensor* irSensors, Slot** slots, int slotCount);
void handleExit(Barrier* barrier, IRSensor* irSensors);
void setupBarrier(Barrier* barrier);
void initializeSlots();
void displayMessage(const char* message);
void recursiveCountdown(int n);

void setup() {
  // Initialize LCD display with 16x2 character configuration
  lcd.begin(16, 2);

  // Allocate memory for slots using malloc/calloc for dynamic memory management
  slots[0] = (Slot*)malloc(sizeof(Slot));
  slots[1] = (Slot*)calloc(1, sizeof(Slot));
  
  // Initialize slots with initial values
  initializeSlots();

  // Set up barriers by attaching servo objects to designated pins
  setupBarrier(&entryBarrier);
  setupBarrier(&exitBarrier);

  // Set pin modes for entry/exit IR sensors and LEDs
  pinMode(irSensors.entryIR, INPUT);
  pinMode(irSensors.exitIR, INPUT);

  // Initialize pin modes and update LED statuses for each slot
  for (int i = 0; i < 2; i++) {
    pinMode(slots[i]->irSensor, INPUT);
    pinMode(slots[i]->redLedPin, OUTPUT);
    pinMode(slots[i]->greenLedPin, OUTPUT);
    updateSlotLEDs(slots[i]);
  }

  // Display initial message on LCD for system startup
  displayMessage("Smart Parking\nSystem");
  delay(2000);
  lcd.clear();

  // Set initial position of barriers (both closed initially)
  entryBarrier.servo.write(0);  // Close entry barrier
  exitBarrier.servo.write(0);   // Close exit barrier

  // Display initial status for both slots
  lcd.setCursor(0, 0);
  lcd.print("Slot 1: Available");
  lcd.setCursor(0, 1);
  lcd.print("Slot 2: Available");

  // Run a recursive countdown as an initial message
   // Recursive countdown for 3 seconds
}

void loop() {
  // Check the occupancy status of each slot
  for (int i = 0; i <2; i++) {
    checkSlotStatus(slots[i]);
  }

  // Handle vehicle entry logic
  handleEntry(&entryBarrier, &irSensors, slots, 2);

  // Handle vehicle exit logic
  handleExit(&exitBarrier, &irSensors);

  delay(100);  // Small delay to allow sensor readings to stabilize
}

// Update the LEDs of a slot based on its occupancy status
void updateSlotLEDs(Slot* slot) {
  if (slot->isOccupied) {
    digitalWrite(slot->redLedPin, HIGH);   // Turn on red LED (occupied)
    digitalWrite(slot->greenLedPin, LOW);  // Turn off green LED
  } else {
    digitalWrite(slot->redLedPin, LOW);    // Turn off red LED
    digitalWrite(slot->greenLedPin, HIGH); // Turn on green LED (available)
  }
}

// Function to check slot status and update display and LEDs accordingly
void checkSlotStatus(Slot* slot) {
  SensorData sensorData;
  sensorData.digitalValue = digitalRead(slot->irSensor);

  if (sensorData.digitalValue == HIGH) {
    delay(200);  // Debouncing delay to prevent false readings
    slot->isOccupied = !slot->isOccupied;  // Toggle occupancy status

    // Display appropriate message based on occupancy and slot number
    switch (slot->isOccupied) {
      case true:
      if(slot->irSensor==7){
        displayMessage("Slot 1 Occupied");
        break;
      }
      else{
        displayMessage("Slot 2 Occupied");
        break;
      }
      case false:
      if(slot->irSensor==7){
        displayMessage("Slot 1 available");
        break;
      }
      else{
        displayMessage("Slot 2 available");
        break;
      }
    }

    // Update the LEDs to reflect new slot status
    updateSlotLEDs(slot);
    delay(2000);  // Keep the message on the screen briefly
  }
}

// Function to handle vehicle entry, opens barrier if slot is available
void handleEntry(Barrier* barrier, IRSensor* irSensors, Slot** slots, int slotCount) {
  int entryValue = digitalRead(irSensors->entryIR);
  if (entryValue == HIGH) {
    delay(200);  // Debouncing delay to prevent multiple triggers

    // Check for any available slot
    bool slotAvailable = false;
    for (int i = 0; i < slotCount; i++) {
      if (!slots[i]->isOccupied) {
        slotAvailable = true;
        break;
      }
    }

    // Open barrier if a slot is available, else display no availability
    if (slotAvailable) {
      displayMessage("Car Entering...");
      barrier->servo.write(90);  // Open entry barrier
      delay(3000);  // Wait while car enters
      barrier->servo.write(0);   // Close entry barrier
    } else {
      displayMessage("No Parking Slots\nAvailable");
      delay(2000);
    }
  }
}

// Function to handle vehicle exit, opens barrier for exit
void handleExit(Barrier* barrier, IRSensor* irSensors) {
  int exitValue = digitalRead(irSensors->exitIR);
  if (exitValue == HIGH) {
    delay(200);  // Debouncing delay for accurate exit detection
    displayMessage("Car Exiting...");
    barrier->servo.write(90);  // Open exit barrier
    delay(3000);  // Wait while car exits
    barrier->servo.write(0);   // Close exit barrier
  }
}

// Function to attach servo to the barrier pin
void setupBarrier(Barrier* barrier) {
  barrier->servo.attach(barrier->servoPin);  // Attach servo to the control pin
}

// Initialize slots with sensor and LED pin configurations
void initializeSlots() {
  slots[0]->irSensor = 7;
  slots[0]->redLedPin = A0;
  slots[0]->greenLedPin = A1;
  slots[0]->isOccupied = false;

  slots[1]->irSensor = 8;
  slots[1]->redLedPin = A2;
  slots[1]->greenLedPin = A3;
  slots[1]->isOccupied = false;
}

// Recursive countdown function to display a countdown message

// Function to display messages on the LCD
void displayMessage(const char* message) {
  lcd.clear();
  lcd.setCursor(0, 0);  // Set cursor to top-left of the display
  lcd.print(message);    // Print the message
} 
