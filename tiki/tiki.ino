#include "Adafruit_Soundboard.h"

#define MAX_STATES_PER_EVENT 5
#define MAX_EVENTS_PER_TIMELINE 20
#define REVERSE_RELAY_LOGIC false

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
  uint8_t soundtrackNum;//char soundtrackName[20];
  birdEvents events[MAX_EVENTS_PER_TIMELINE];
};

const int REVERSE_SOUND=999;
const int AUDIO_LEFT_PIN=999;
const int AUDIO_RIGHT_PIN=999;

const int BIRD1_LIGHT=8;
const int BIRD2_LIGHT=9;
const int BIRD1_MOVE=10;
const int BIRD2_MOVE=11;

const int BUTTON1_PIN=7;
const int BUTTON2_PIN=6;

timeline myTimelines[2]={{
  0,//trackNum "main.wav",
  {
    {0,
      {{REVERSE_SOUND,LOW},{BIRD1_LIGHT,HIGH},{BIRD2_LIGHT,HIGH},{BIRD1_MOVE,LOW},{BIRD2_MOVE,LOW}}
    },
    {250,
      {{BIRD1_LIGHT,LOW},{BIRD2_LIGHT,LOW}}
    },
    {500,
      {{BIRD1_LIGHT,HIGH},{BIRD2_LIGHT,HIGH}}
    },
    {750,
      {{BIRD1_LIGHT,LOW},{BIRD2_LIGHT,LOW}}
    },
    {1000,
      {{BIRD1_LIGHT,HIGH},{BIRD2_LIGHT,HIGH}}
    },
    {2100,
      {{BIRD2_MOVE,HIGH},{BIRD1_LIGHT,LOW}}
    },
    {5100,
      {{BIRD2_MOVE,LOW}}
    },
    {5400,
      {{BIRD1_MOVE,HIGH},{BIRD2_MOVE,HIGH},BIRD1_LIGHT,HIGH}
    },
    {7700,
      {{BIRD1_MOVE,LOW},{BIRD2_MOVE,LOW}}
    },
    {7900,
      {{BIRD1_MOVE,HIGH},{BIRD2_MOVE,HIGH}}
    },
    {10500,
      {{BIRD1_LIGHT,LOW},{BIRD2_LIGHT,LOW},{BIRD1_MOVE,LOW},{BIRD2_MOVE,LOW}}
    },
    {10700,
      {{BIRD1_LIGHT,HIGH},{BIRD1_MOVE,HIGH}}
    },
    {12000,
      {{BIRD1_LIGHT,LOW},{BIRD2_LIGHT,HIGH},{BIRD1_MOVE,LOW},{BIRD2_MOVE,HIGH}}
    },
    {13400,
      {{BIRD1_LIGHT,HIGH},{BIRD2_LIGHT,HIGH},{BIRD1_MOVE,HIGH},{BIRD2_MOVE,HIGH}}
    },
    {16300,
      {{REVERSE_SOUND,LOW},{BIRD1_LIGHT,LOW},{BIRD2_LIGHT,LOW},{BIRD1_MOVE,LOW},{BIRD2_MOVE,LOW}}
    }
  }
},
{
  1,//trackNum "intro.wav",
  {
    {0,
      {{REVERSE_SOUND,HIGH},{BIRD1_LIGHT,LOW},{BIRD2_LIGHT,HIGH},{BIRD1_MOVE,LOW},{BIRD2_MOVE,LOW}}
    },
    {550,
      {{BIRD2_MOVE,HIGH}}
    },
    {2000,
      {{BIRD2_MOVE,LOW}}
    },
    {2300,
      {{BIRD2_MOVE,HIGH}}
    },
    {4400,
      {{BIRD2_MOVE,LOW}}
    },
    {4900,
      {{BIRD2_MOVE,HIGH}}
    },
    {6550,
      {{BIRD2_MOVE,LOW}}
    },
    {7000,
      {{BIRD2_MOVE,HIGH}}
    },
    {9500,
      {{BIRD2_MOVE,LOW}}
    },
    {9800,
      {{BIRD2_MOVE,HIGH}}
    },
    {12900,
      {{BIRD2_MOVE,LOW},{BIRD2_LIGHT,LOW},{BIRD1_MOVE,HIGH},{BIRD1_LIGHT,HIGH}}
    },
    {14400,
      {BIRD1_MOVE,LOW}
    },
    {14600,
      {BIRD1_MOVE,HIGH}
    },
    {17450,
      {{REVERSE_SOUND,LOW},{BIRD2_MOVE,LOW},{BIRD2_LIGHT,LOW},{BIRD1_MOVE,LOW},{BIRD1_LIGHT,LOW}}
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
Adafruit_Soundboard sfx = Adafruit_Soundboard(&Serial, NULL, SFX_RST);
// can also try hardware serial with
// Adafruit_Soundboard sfx = Adafruit_Soundboard(&Serial1, NULL, SFX_RST);

void setup() {
  Serial.begin(9600);

  pinMode(BUTTON1_PIN, INPUT_PULLUP);
  pinMode(BUTTON2_PIN, INPUT_PULLUP);

  pinMode(AUDIO_LEFT_PIN, OUTPUT);
  pinMode(AUDIO_RIGHT_PIN, OUTPUT);
  pinMode(BIRD1_LIGHT, OUTPUT);
  pinMode(BIRD2_LIGHT, OUTPUT);
  pinMode(BIRD1_MOVE, OUTPUT);
  pinMode(BIRD2_MOVE, OUTPUT);
  randomSeed(analogRead(0));
  delay(1000);
  //Serial.println("Starting!");
  //executeRandomTrack();
}

void loop() {

  /*
  if(isRunning){
    checkEventQueue();
  }else{ //check button press
    if(digitalRead(BUTTON1_PIN)==LOW){
      executeRandomTrack(0);
    }else if(digitalRead(BUTTON2_PIN)==LOW)
    {
      executeRandomTrack(1);
    }
  }*/
  executeRandomTrack(0);
  delay(5000);
  executeRandomTrack(1);
  delay(5000);
}
/*
void turnOnRelay(int relayIndx){
  digitalWrite(relayIndx, HIGH);
}

void turnOffRelay(int relayIndx){
  digitalWrite(relayIndx, LOW);
}*/

void executeRandomTrack(uint8_t TEMPNUM){
  //sfx.playTrack((uint8_t)0);
  /*
  //uint8_t files = sfx.listFiles();
  //long randomIndex = random(0,files);
  currentQueue = random(0,(sizeof(myTimelines)/sizeof(myTimelines[0])));
  ??playTrack(sfx.fileName(myTimelines[currentQueue].soundtrackName));//randomIndex]));*/
  //currentQueue = 0;
  
  //TEMP UNDO:
  //currentQueue = random(0,(sizeof(myTimelines)/sizeof(myTimelines[0])));
  currentQueue = TEMPNUM;
  if(playTrack(myTimelines[currentQueue].soundtrackNum)){
    startTime=millis();
    isRunning=true;
    currentEvent=0;
  }
}

bool playTrack(uint8_t num){
  if (! sfx.playTrack(num) ) {
        Serial.println("Failed to play track?");
        return false;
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
        if(REVERSE_RELAY_LOGIC){
          relayState = !relayState;
        }
        //Serial.print(relayPin);
        //Serial.print(", ");
        //Serial.print(relayState);
        //Serial.print("--was late by (ms):");
        //Serial.println(currentTime-taskTime);
        if(relayPin!=REVERSE_SOUND){
          digitalWrite(relayPin, relayState);
        }else{
          digitalWrite(AUDIO_LEFT_PIN,relayState);
          digitalWrite(AUDIO_RIGHT_PIN,relayState);
        }        
      }
      currentEvent++; // Move to the next event
    }
  }else{
    isRunning=false;
  }
}