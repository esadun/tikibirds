#include "Adafruit_Soundboard.h"

#define MAX_STATES_PER_EVENT 7
#define MAX_EVENTS_PER_TIMELINE 20
//#define REVERSE_RELAY_LOGIC false

#define ON LOW
#define OFF HIGH

//PT00NEXT5WAV\n

//[soundtrack-name, [timestamp, [[relayIndx,state],[]]]]

int currentQueue;
int currentEvent; // Track the current event index
unsigned long startTime;
bool isRunning=false;

struct birdState{
  int relayPin;
  int state;
};

struct birdEvents{
  long time;
  birdState state[MAX_STATES_PER_EVENT];
};

struct timeline{
  char soundtrackName[20];  //uint8_t soundtrackNum;//
  birdEvents events[MAX_EVENTS_PER_TIMELINE];
};

const int BIRD1_MOVE=31; //RELAY BOARD 9
const int BIRD2_MOVE=30; //RELAY BOARD 10
const int BIRD1_LIGHT=33; //RELAY BOARD 11
const int BIRD2_LIGHT=32; //RELAY BOARD 12

const int OUTLET1=37; //RELAY BOARD 15
const int OUTLET2=36; //RELAY BOARD 16

const int REVERSE_SOUND=999;
const int AUDIO_R_POS=22;  //DEFAULT=Bird 1  //RELAY BOARD 2
const int AUDIO_R_NEG=23;                    //RELAY BOARD 3
const int AUDIO_L_POS=24;  //DEFAULT=Bird 2  //RELAY BOARD 4
const int AUDIO_L_NEG=25;                    //RELAY BOARD 5

const int BUTTON1_PIN=2;
const int BUTTON2_PIN=3;


timeline myTimelines[3]={
  {
    "T00     WAV",//trackNum "main.wav",
    {
      {0,
        {{REVERSE_SOUND,OFF},{BIRD1_LIGHT,ON},{BIRD2_LIGHT,ON},{BIRD1_MOVE,OFF},{BIRD2_MOVE,OFF}}
      },
      {250,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF}}
      },
      {500,
        {{BIRD1_LIGHT,ON},{BIRD2_LIGHT,ON}}
      },
      {750,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF}}
      },
      {1000,
        {{BIRD1_LIGHT,ON},{BIRD2_LIGHT,ON}}
      },
      {2100,
        {{BIRD2_MOVE,ON},{BIRD1_LIGHT,OFF}}
      },
      {5100,
        {{BIRD2_MOVE,OFF}}
      },
      {5400,
        {{BIRD1_MOVE,ON},{BIRD2_MOVE,ON},BIRD1_LIGHT,ON}
      },
      {7700,
        {{BIRD1_MOVE,OFF},{BIRD2_MOVE,OFF}}
      },
      {7900,
        {{BIRD1_MOVE,ON},{BIRD2_MOVE,ON}}
      },
      {10500,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{BIRD1_MOVE,OFF},{BIRD2_MOVE,OFF}}
      },
      {10700,
        {{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}
      },
      {12000,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,ON},{BIRD1_MOVE,OFF},{BIRD2_MOVE,ON}}
      },
      {13400,
        {{BIRD1_LIGHT,ON},{BIRD2_LIGHT,ON},{BIRD1_MOVE,ON},{BIRD2_MOVE,ON}}
      },
      {16300,
        {{REVERSE_SOUND,OFF},{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{BIRD1_MOVE,OFF},{BIRD2_MOVE,OFF}}
      }
    }
  },
  {
    "T01     WAV",//"1",//trackNum "intro.wav",
    {
      {0,
        {{REVERSE_SOUND,ON},{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,ON},{BIRD1_MOVE,OFF},{BIRD2_MOVE,OFF}}
      },
      {550,
        {{BIRD2_MOVE,ON}}
      },
      {2000,
        {{BIRD2_MOVE,OFF}}
      },
      {2300,
        {{BIRD2_MOVE,ON}}
      },
      {4400,
        {{BIRD2_MOVE,OFF}}
      },
      {4900,
        {{BIRD2_MOVE,ON}}
      },
      {6550,
        {{BIRD2_MOVE,OFF}}
      },
      {7000,
        {{BIRD2_MOVE,ON}}
      },
      {9500,
        {{BIRD2_MOVE,OFF}}
      },
      {9800,
        {{BIRD2_MOVE,ON}}
      },
      {12900,
        {{BIRD2_MOVE,OFF},{BIRD2_LIGHT,OFF},{BIRD1_MOVE,ON},{BIRD1_LIGHT,ON}}
      },
      {14400,
        {BIRD1_MOVE,OFF}
      },
      {14600,
        {BIRD1_MOVE,ON}
      },
      {17450,
        {{REVERSE_SOUND,OFF},{BIRD2_MOVE,OFF},{BIRD2_LIGHT,OFF},{BIRD1_MOVE,OFF},{BIRD1_LIGHT,OFF}}
      }
    }
  },
  {
    "T02     WAV",//"2",
    {
      {1000,
        {{OUTLET1,ON},{OUTLET2,ON},{BIRD1_MOVE,ON},{BIRD2_MOVE,ON},{BIRD1_LIGHT,ON},{BIRD2_LIGHT,ON}}
      },
      {3000,
        {}//END
      }
    }
  }
}; 


// Choose any two pins that can be used with SoftwareSerial to RX & TX
//#define SFX_TX 5
//#define SFX_RX 6

// Connect to the RST pin on the Sound Board
#define SFX_RST 4

// You can also monitor the ACT pin for when audio is playing!


// argument is the debug port (not used really) and the third 
// arg is the reset pin
Adafruit_Soundboard sfx = Adafruit_Soundboard(&Serial1, NULL, SFX_RST);
// can also try hardware serial with
// Adafruit_Soundboard sfx = Adafruit_Soundboard(&Serial1, NULL, SFX_RST);

void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);

  setAllOff();

  pinMode(BUTTON1_PIN, INPUT_PULLUP);
  pinMode(BUTTON2_PIN, INPUT_PULLUP);

  pinMode(AUDIO_R_POS, OUTPUT);
  pinMode(AUDIO_R_NEG, OUTPUT);
  pinMode(AUDIO_L_POS, OUTPUT);
  pinMode(AUDIO_L_NEG, OUTPUT);

  pinMode(OUTLET1, OUTPUT);
  pinMode(OUTLET2, OUTPUT);
  
  pinMode(BIRD1_LIGHT, OUTPUT);
  pinMode(BIRD2_LIGHT, OUTPUT);
  pinMode(BIRD1_MOVE, OUTPUT);
  pinMode(BIRD2_MOVE, OUTPUT);
  randomSeed(analogRead(0));
  delay(1000);
  Serial.println("Done setting up. Starting!");
  //executeRandomTrack();
}

void loop() {
  if(isRunning){
    checkEventQueue();
  }else{ //check button press
    if(digitalRead(BUTTON1_PIN)==LOW){
      executeQueue(0);
    }else if(digitalRead(BUTTON2_PIN)==LOW)
    {
      executeQueue(1);
    }
  }
}
/*
void turnOnRelay(int relayIndx){
  digitalWrite(relayIndx, ON);
}

void turnOffRelay(int relayIndx){
  digitalWrite(relayIndx, OFF);
}*/

void executeQueue(uint8_t queueNum){
  //sfx.playTrack((uint8_t)0);
  /*
  //uint8_t files = sfx.listFiles();
  //long randomIndex = random(0,files);
  currentQueue = random(0,(sizeof(myTimelines)/sizeof(myTimelines[0])));
  ??playTrack(sfx.fileName(myTimelines[currentQueue].soundtrackName));//randomIndex]));*/
  //currentQueue = 0;
  
  //TEMP UNDO:
  //currentQueue = random(0,(sizeof(myTimelines)/sizeof(myTimelines[0])));
  currentQueue = queueNum;
  Serial.print("Going to play stored queue #");
  Serial.println(queueNum);
  if(playTrack(myTimelines[currentQueue].soundtrackName)){//soundtrackNum)){
    Serial.print("Starting events from queue #");
    Serial.println(currentQueue);
    startTime=millis();
    isRunning=true;
    currentEvent=0;
  }
}

bool playTrack(char name[]){//uint8_t num){
  if (! sfx.playTrack(name) ) {
        Serial.print("Failed to play track ");
        Serial.println(name);
        //return false;
        return true;
      }
      return true;
}

void checkEventQueue() {
  unsigned long currentTime = millis() - startTime;

  // Process the current event if its time has arrived
  if (currentEvent < (sizeof(myTimelines[currentQueue].events)/sizeof(myTimelines[currentQueue].events[0]))){
    long taskTime = myTimelines[currentQueue].events[currentEvent].time;
    if (taskTime <= currentTime) {
      birdEvents events = myTimelines[currentQueue].events[currentEvent];

      // Execute each state within the event
      for (int i = 0; i < (sizeof(events.state) / sizeof(events.state[0])); i++) {
        int relayPin = events.state[i].relayPin;
        int relayState = events.state[i].state;
        /*if(REVERSE_RELAY_LOGIC){
          relayState = !relayState;
        }*/
        //Serial.print(relayPin);
        //Serial.print(", ");
        //Serial.print(relayState);
        //Serial.print("--was late by (ms):");
        //Serial.println(currentTime-taskTime);
        if(relayPin!=REVERSE_SOUND){
          digitalWrite(relayPin, relayState);
        }else{
          digitalWrite(AUDIO_R_POS,relayState);
          digitalWrite(AUDIO_R_NEG,relayState);
          digitalWrite(AUDIO_L_POS,relayState);
          digitalWrite(AUDIO_L_NEG,relayState);
        }        
      }
      currentEvent++; // Move to the next event
    }
  }else{
    setAllOff();
    isRunning=false;
  }
}

void intro(){
  
}

void setAllOff(){
  digitalWrite(BIRD1_MOVE,OFF);
  digitalWrite(BIRD2_MOVE,OFF);
  digitalWrite(BIRD1_LIGHT,OFF);
  digitalWrite(BIRD2_LIGHT,OFF);
  digitalWrite(OUTLET1,OFF);
  digitalWrite(OUTLET2,OFF);
  digitalWrite(AUDIO_R_POS,OFF);
  digitalWrite(AUDIO_R_NEG,OFF);
  digitalWrite(AUDIO_L_POS,OFF);
  digitalWrite(AUDIO_L_NEG,OFF);
}