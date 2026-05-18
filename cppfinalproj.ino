#include "EPD.h"
#include "Pic.h"
#include <Arduino.h>

// This comes from the github example.
// Basically the screen has this image buffer thing that the EPD library uses
// before it actually pushes stuff to the physical e-paper screen.
extern uint8_t ImageBW[ALLSCREEN_BYTES];

// Campus Raid Pet Game State

// pet name, mostly just for stats / theme
String petName = "Buddy the ransomwarer";

// player starts at level 1 with 0 xp
// level makes raids easier later
int playerLevel = 1;
int playerXP = 0;

// pet stats
// energy is like the cost to do raids
// mood helps with raid success chance
int petEnergy = 100;
int petMood = 75;

// basic tracking for how many raids happened
int raidsWon = 0;
int raidsLost = 0;

// Easy 3 raid zones
// this is where the raid can randomly happen
String zones[3] = {
  "Library",
  "Food Hall",
  "Engineering"
};

// Easy 3 enemies
// this is just a placeholder enemy pool for my raid loop
String enemies[3] = {
  "MrPowers",
  "Cal Poly P",
  "Graduating"
};

// Function Prototypes
// these just let arduino know the functions exist before they show up later
void showScreen(const char* title, const char* line1, const char* line2, const char* line3, const char* line4);
void showMenu();
void runRaid();
void restPet();
void showStats();
void gainXP(int amount);
int readChoice();

// pointer helper functions
// these are just here so i can show c++ pointers without rewriting the whole project
void spendEnergy(int* energyPtr, int amount);
void addMood(int* moodPtr, int amount);
void subtractMood(int* moodPtr, int amount);


// my setup!

void setup() {
  // start serial monitor so i can type numbers and debug
  Serial.begin(115200);
  delay(1000);

  // This is copied completely from the working Elecrow example.
  // In theory GPIO 7 turns on display power (shoutout google).
  pinMode(7, OUTPUT);
  digitalWrite(7, HIGH);
  delay(500);

  // makes random actually feel random instead of doing the same thing every reset
  randomSeed(analogRead(0));

  // Print something in serial monitor so i dont go insane
  Serial.println();
  Serial.println("        CAMPUS RAID PET");
  Serial.println("    Raid Gameplay Loop Beta");
  Serial.println("E-paper display version started.");

  // What to throw on the screen!
  // this is the first thing the player sees on the e-paper
  showScreen(
    "Campus Raid Pet",
    "1 Start Raid",
    "2 Rest Pet",
    "3 Show Stats",
    "Use Serial"
  );

  // calls function to show the lil menu in serial monitor too
  showMenu();
}



// The main to end all mains
// this runs forever after setup finishes
void loop() {
  // checks if i typed anything into serial monitor
  if (Serial.available() > 0) {
    // grabs the number i typed
    int choice = readChoice();

    // option 1 starts the actual raid loop
    if (choice == 1) {
      runRaid();
    }
    // option 2 gives the pet energy/mood back
    else if (choice == 2) {
      restPet();
    }
    // option 3 just shows current stats
    else if (choice == 3) {
      showStats();
    }
    // anything else is invalid
    else {
      showScreen(
        "Invalid Choice",
        "Enter 1, 2, or 3",
        "1 Raid",
        "2 Rest",
        "3 Stats"
      );

      Serial.println("Invalid choice.");
    }

    // show menu again after every action
    showMenu();
  }
}

// Serial Menu

void showMenu() {
  // this menu is in serial monitor, not the e-paper
  // serial is my input system because buttons were another group's thing
  Serial.println();
  Serial.println("===== CAMPUS RAID PET =====");
  Serial.println("1 - Start Raid");
  Serial.println("2 - Rest Pet");
  Serial.println("3 - Show Stats");
  Serial.println("===========================");
  Serial.println("Enter a number:");
}

// Raid Gameplay Loop


void runRaid() {
  // pointer to the actual petEnergy variable
  // & means "address of", so this stores where petEnergy lives in memory
  int* energyPtr = &petEnergy;

  // pointer to the actual petMood variable
  // this lets me change petMood through the pointer instead of using the variable directly
  int* moodPtr = &petMood;

  // first check if pet has enough energy
  // if not, dont let the raid happen
  // *energyPtr means "the value stored at the address energyPtr points to"
  if (*energyPtr < 20) {
    showScreen(
      "Too Tired",
      "Energy too low",
      "Choose Rest",
      "Need 20 energy",
      ""
    );

    Serial.println();
    Serial.println("Pet is too tired to raid.");

    // return stops the function right here
    return;
  }

  // randomly picks a zone index: 0, 1, or 2
  int zoneIndex = random(0, 3);

  // randomly picks an enemy index: 0, 1, or 2
  int enemyIndex = random(0, 3);

  // pointer to the selected zone inside the array
  // this points at one actual spot inside zones[]
  String* zonePtr = &zones[zoneIndex];

  // pointer to the selected enemy inside the array
  // this points at one actual spot inside enemies[]
  String* enemyPtr = &enemies[enemyIndex];

  // uses the random indexes to grab the actual zone/enemy strings
  // these now come from dereferencing the pointers
  String zone = *zonePtr;
  String enemy = *enemyPtr;

  // raids cost 20 energy
  // this uses the pointer helper instead of directly doing petEnergy -= 20
  spendEnergy(energyPtr, 20);

  // this is my simple raid success formula
  // base 50% chance
  // player level adds more chance
  // pet mood also helps a little bit
  int successChance = 50 + (playerLevel * 10) + (*moodPtr / 10);

  // cap it at 90 so its never 100% free
  if (successChance > 90) {
    successChance = 90;
  }

  // roll 1 to 100
  // if roll is under success chance then we win
  int roll = random(1, 101);

  // print all the raid math in serial
  Serial.println();
  Serial.println("----- RAID STARTED -----");
  Serial.print("Zone: ");
  Serial.println(zone);
  Serial.print("Enemy: ");
  Serial.println(enemy);
  Serial.print("Player Level: ");
  Serial.println(playerLevel);
  Serial.print("Pet Mood: ");
  Serial.println(*moodPtr);
  Serial.print("Success Chance: ");
  Serial.println(successChance);
  Serial.print("Roll: ");
  Serial.println(roll);

  // these are little text buffers for the screen
  // e-paper function likes const char* / char arrays better than String directly
  char line1[32];
  char line2[32];
  char line3[32];
  char line4[32];

  // format the screen lines
  snprintf(line1, sizeof(line1), "Zone: %s", zone.c_str());
  snprintf(line2, sizeof(line2), "Enemy: %s", enemy.c_str());

  // if the roll is good, raid is won
  if (roll <= successChance) {
    // add to win counter
    raidsWon++;

    // winning makes the pet a little happier
    addMood(moodPtr, 5);

    // win gives 25 xp
    gainXP(25);

    // set up the last 2 screen lines
    snprintf(line3, sizeof(line3), "XP +25");
    snprintf(line4, sizeof(line4), "Energy: %d", *energyPtr);

    // show the win result on the e-paper
    showScreen(
      "Raid Won!",
      line1,
      line2,
      line3,
      line4
    );

    Serial.println("Result: Victory");
  }
  else {
    // if roll is bad, raid is lost
    raidsLost++;

    // losing makes pet mood go down
    subtractMood(moodPtr, 10);

    // still give a little xp so losing isnt totally pointless
    gainXP(8);

    // set up the last 2 screen lines
    snprintf(line3, sizeof(line3), "XP +8");
    snprintf(line4, sizeof(line4), "Mood: %d", *moodPtr);

    // show the loss result on the e-paper
    showScreen(
      "Raid Lost",
      line1,
      line2,
      line3,
      line4
    );

    Serial.println("Result: Defeat");
  }
}

// Rest Pet

void restPet() {
  // pointer to actual energy
  int* energyPtr = &petEnergy;

  // pointer to actual mood
  int* moodPtr = &petMood;

  // resting restores energy and mood
  *energyPtr += 30;
  addMood(moodPtr, 10);

  // cap energy at 100
  if (*energyPtr > 100) {
    *energyPtr = 100;
  }

  // cap mood at 100
  if (*moodPtr > 100) {
    *moodPtr = 100;
  }

  // text buffers for e-paper
  char line1[32];
  char line2[32];

  // put the updated values into text
  snprintf(line1, sizeof(line1), "Energy: %d", *energyPtr);
  snprintf(line2, sizeof(line2), "Mood: %d", *moodPtr);

  // update screen with rest results
  showScreen(
    "Pet Rested",
    line1,
    line2,
    "Ready for raid",
    ""
  );

  // serial version too
  Serial.println();
  Serial.println("Pet rested.");
  Serial.print("Energy: ");
  Serial.println(*energyPtr);
  Serial.print("Mood: ");
  Serial.println(*moodPtr);
}

// Stats Screen

void showStats() {
  // pointers to the actual values
  // these are mostly for showing c++ pointer usage while still keeping the code simple
  int* levelPtr = &playerLevel;
  int* xpPtr = &playerXP;
  int* energyPtr = &petEnergy;
  int* moodPtr = &petMood;

  // four lines for the e-paper screen
  char line1[32];
  char line2[32];
  char line3[32];
  char line4[32];

  // put current values into the screen lines
  snprintf(line1, sizeof(line1), "Level: %d", *levelPtr);
  snprintf(line2, sizeof(line2), "XP: %d/100", *xpPtr);
  snprintf(line3, sizeof(line3), "Energy: %d", *energyPtr);
  snprintf(line4, sizeof(line4), "Mood: %d", *moodPtr);

  // show stats on the physical screen
  showScreen(
    "Pet Stats",
    line1,
    line2,
    line3,
    line4
  );

  // extra detailed stats in serial monitor
  // i put more here because serial has unlimited space basically
  Serial.println();
  Serial.println("----- STATS -----");
  Serial.print("Pet Name: ");
  Serial.println(petName);
  Serial.print("Level: ");
  Serial.println(*levelPtr);
  Serial.print("XP: ");
  Serial.print(*xpPtr);
  Serial.println("/100");
  Serial.print("Energy: ");
  Serial.println(*energyPtr);
  Serial.print("Mood: ");
  Serial.println(*moodPtr);
  Serial.print("Raids Won: ");
  Serial.println(raidsWon);
  Serial.print("Raids Lost: ");
  Serial.println(raidsLost);
}

// XP / Level System

void gainXP(int amount) {
  // pointer to actual playerXP
  int* xpPtr = &playerXP;

  // pointer to actual playerLevel
  int* levelPtr = &playerLevel;

  // add whatever xp amount got passed in
  *xpPtr += amount;

  Serial.print("XP Gained: ");
  Serial.println(amount);

  // if xp hits 100, level up
  // while loop means it can handle more than one level up if needed
  while (*xpPtr >= 100) {
    *xpPtr -= 100;
    (*levelPtr)++;

    Serial.println();
    Serial.println("******** LEVEL UP ********");
    Serial.print("New Level: ");
    Serial.println(*levelPtr);
    Serial.println("**************************");
  }
}

// pointer helper function
// this changes the original energy value through a pointer
void spendEnergy(int* energyPtr, int amount) {
  *energyPtr -= amount;

  // dont let energy go negative
  if (*energyPtr < 0) {
    *energyPtr = 0;
  }
}

// pointer helper function
// this changes the original mood value through a pointer
void addMood(int* moodPtr, int amount) {
  *moodPtr += amount;

  // dont let mood go over 100
  if (*moodPtr > 100) {
    *moodPtr = 100;
  }
}

// pointer helper function
// this changes the original mood value through a pointer
void subtractMood(int* moodPtr, int amount) {
  *moodPtr -= amount;

  // dont let mood go negative
  if (*moodPtr < 0) {
    *moodPtr = 0;
  }
}

// Serial Input Helper

int readChoice() {
  // parseInt reads a number from serial
  int choice = Serial.parseInt();

  // clears leftover enter/newline characters
  // without this sometimes serial can act goofy
  while (Serial.available() > 0) {
    Serial.read();
  }

  return choice;
}

// E-Paper Display Helper

void showScreen(const char* title, const char* line1, const char* line2, const char* line3, const char* line4) {
  // little debug message so i know when the screen is updating
  Serial.println("Refreshing e-paper...");

  // initialize the e-paper screen
  EPD_Init();

  // fill the screen white, basically clearing the old display
  EPD_ALL_Fill(WHITE);

  // push that white fill to the screen
  EPD_Update();

  // clears the display memory/buffer from the library side
  EPD_Clear_R26H();

  // Optional top bar from the working Elecrow example.
  // If this causes any issue, comment out this line.
  EPD_ShowPicture(0, 0, 248, 24, gImage_top, BLACK);

  // Text starts below the top bar.
  // x is the first number, y is the second number.
  // BLACK is the color and 16 is font size.
  EPD_ShowString(0, 30, title, BLACK, 16);
  EPD_ShowString(0, 50, line1, BLACK, 16);
  EPD_ShowString(0, 70, line2, BLACK, 16);
  EPD_ShowString(0, 90, line3, BLACK, 16);
  EPD_ShowString(0, 110, line4, BLACK, 16);

  // send the ImageBW buffer to the actual physical display
  EPD_DisplayImage(ImageBW);

  // partial update refreshes the e-paper
  // e-paper flashing is normal, it just be like that
  EPD_PartUpdate();

  // put the screen to sleep after updating
  // saves power and is how the example code did it
  EPD_Sleep();

  Serial.println("E-paper refresh done.");
}