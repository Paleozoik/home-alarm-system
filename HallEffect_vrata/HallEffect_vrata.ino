#include <Arduino.h>


//###########################################################
//###                                                     ###
//###                 VARIABLES                           ###
//###                                                     ###
//###########################################################


// When the touch pin is idle the ESP32 typically reads ~70
// When you touch it, the reading drops to around 10
// The touch threshold is the value the pin must cross to register a touch
const int granica_dodira = 40;
const int ledica = 2;

// Temporary variables (updated continuously)
int vrijednost; // latest magnetic-field reading from the hall sensor
bool dodir = false; // set to true by zabiljezi_dodir() when pin 4 is touched

// Calibration values (measured in setup)
int prosjek_otvorenih, odstupanje_otvorenih;
int prosjek_zatvorenih, odstupanje_zatvorenih;
int dozvoljena_greska;


//###########################################################
//###                                                     ###
//###                 HELPERS                             ###
//###                                                     ###
//###########################################################

void zabiljezi_dodir()
{
  dodir = true;
}

void trepni(int broj_treptaja, int diley)
{
  for (int i = 0; i < broj_treptaja; i++)
  {
     digitalWrite(ledica, HIGH);
     delay(diley);
     digitalWrite(ledica, LOW);
     delay(diley);
  }
}

// Hall readings jump around, so average 10 samples to reduce noise
int ocitaj_hall_senzor()
{
  int suma = 0;
  for (int i = 0; i < 10; i++)
  {
    suma += hallRead();
  }
  return suma / 10;
}


int odredi_prosjek()
{
  int suma = 0;
  for (int i = 0; i < 100; i++)
  {
    vrijednost = hallRead();
    suma += vrijednost;
    delay(1);
  }
  return suma / 100;
}

int odredi_odstupanje(int prosjek)
{
  int max_odstupanje = 0;
  int trenutno_odstupanje;
  for (int i = 0; i < 100; i++)
  {
    vrijednost = ocitaj_hall_senzor();
    trenutno_odstupanje = abs(vrijednost - prosjek);
    if (trenutno_odstupanje > max_odstupanje)
    {
      max_odstupanje = trenutno_odstupanje;
    }
  }
  return max_odstupanje;
}

bool vrata_zatvorena()
{
  vrijednost = ocitaj_hall_senzor();
  return abs(vrijednost - prosjek_zatvorenih) < dozvoljena_greska;
}


//###########################################################
//###                                                     ###
//###                 PROGRAM START                       ###
//###                                                     ###
//###########################################################

void setup() {
  // Initial setup
  pinMode(ledica, OUTPUT); // On-board LED as an output
  touchAttachInterrupt(4, zabiljezi_dodir, granica_dodira); // Pin D4 as a touch button
  Serial.begin(115200); // Set the Serial Monitor baud rate to 115200


  // Wait for a touch, then measure the hall reading with the door closed
  dodir = false; // ignore any accidental touch during boot
  Serial.println("Close the door and touch the button");
  Serial.println("(pin D4 is a capacitive touch input)");
  while(!dodir){delay(1);} // wait for a touch
  trepni(1, 330); // blink to confirm the touch was registered
  dodir = false; // reset the touch flag

  // Measure the closed-door hall reading
  prosjek_zatvorenih = odredi_prosjek();
  odstupanje_zatvorenih = odredi_odstupanje(prosjek_zatvorenih);

  // Print the values to the Serial Monitor
  Serial.print("Average hall reading with the door closed: ");
  Serial.println(prosjek_zatvorenih);
  Serial.print("Deviation with the door closed: ");
  Serial.println(odstupanje_zatvorenih);
  trepni(2, 150); // blink to confirm a successful measurement

  // Short pause so two button presses are not confused
  delay(600);

  // Wait for a touch, then measure the hall reading with the door open
  Serial.println("Open the door and touch the button");
  while(!dodir){delay(1);} // wait for a touch
  trepni(1, 330); // blink to confirm the touch was registered
  dodir = false; // reset the touch flag

  // Measure the open-door hall reading
  prosjek_otvorenih = odredi_prosjek();
  odstupanje_otvorenih = odredi_odstupanje(prosjek_otvorenih);

  // Print the values to the Serial Monitor
  Serial.print("Average hall reading with the door open: ");
  Serial.println(prosjek_otvorenih);
  Serial.print("Deviation with the door open: ");
  Serial.println(odstupanje_otvorenih);
  trepni(2, 150); // blink to confirm a successful measurement
  
  int ukupno_odstupanje = odstupanje_zatvorenih + odstupanje_otvorenih;
  // Check that the open and closed readings are far enough apart
  if (abs(prosjek_otvorenih - prosjek_zatvorenih) < ukupno_odstupanje)
  { // If the gap is too small, signal an error forever
    Serial.println("!!!ERROR!!!");
    Serial.println("ESP32 does not see a large enough difference between open and closed");
    while(true) // forever
    {trepni(1, 500);} // error signal
    // If this happens, power-cycle or reset the ESP32 and retry the setup.
    // If setup was done correctly, use a stronger magnet or move it closer to the ESP32.
  }

  Serial.println("ESP32 can tell open from closed.");
  Serial.println("Entering loop(): the LED lights when the door is treated as closed.");

  dozvoljena_greska = abs(prosjek_otvorenih - prosjek_zatvorenih) - ukupno_odstupanje;
  // Setup is finished; loop() starts next
}


//###########################################################
//###                                                     ###
//###            MAIN LOOP                                ###
//###                                                     ###
//###########################################################

// You can wire a small buzzer to pin 5 and uncomment the lines below
void loop() 
{
  if (vrata_zatvorena())
  {
    Serial.println("Door CLOSED");
    digitalWrite(ledica, HIGH);
    //digitalWrite(5, LOW); // turn the buzzer off
  }
  else
  {
    Serial.println("Door OPEN");
    digitalWrite(ledica, LOW);
    //digitalWrite(5, HIGH); // turn the buzzer on
  }
}
