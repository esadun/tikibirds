#include "Adafruit_Soundboard.h"

#define MAX_STATES_PER_EVENT 6
#define MAX_EVENTS_PER_TIMELINE 44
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
  char soundtrackName[15];  //uint8_t soundtrackNum;//
  long dialingCode;
  birdEvents events[MAX_EVENTS_PER_TIMELINE];
};

//Phone stuff
const int RANDOM_SONG_CODE = 911;
const int PHONE_PIN = 42;
const unsigned long PHONE_AFTER_PICKUP_TIME = 300; //ms after picking up receiver to stop ignoring
const unsigned long PHONE_DEBOUNCE_TIME = 40;   // ms
const unsigned long PHONE_ON_HOOK_TIME = 200;  // ms
const unsigned long PHONE_BETWEEN_DIGITS_TIME = 300;  // ms
unsigned long offHookTime;
long dialedNumber=0;
int pulseCount;    // how many pulses in the current digit
// State machine states
typedef enum { ON_HOOK, OFF_HOOK, DIALING, GOT_PULSE, COMPLETED  } phoneStateType;
phoneStateType phoneState = ON_HOOK;

const int SFX_RST_PIN=50; //RELAY BOARD 6

const int BIRD1_MOVE=31; //RELAY BOARD 9
const int BIRD2_MOVE=30; //RELAY BOARD 10
const int BIRD1_LIGHT=33; //RELAY BOARD 11
const int BIRD2_LIGHT=32; //RELAY BOARD 12

const int OUTLET_NO=37; //RELAY BOARD 15, normally open
const int OUTLET_NC=36; //RELAY BOARD 16, normally closed

const int REVERSE_SOUND=999;
const int AUDIO_R_POS=22;  //DEFAULT=Bird 1  //RELAY BOARD 2
const int AUDIO_R_NEG=23;                    //RELAY BOARD 3
const int AUDIO_L_POS=24;  //DEFAULT=Bird 2  //RELAY BOARD 4
const int AUDIO_L_NEG=25;                    //RELAY BOARD 5

//const int BUTTON1_PIN=2;
//const int BUTTON2_PIN=3;


timeline myTimelines[5]={
  {
    "MAIN    WAV",// main theme
    22,
    {
      {0,
        {{OUTLET_NC, ON},{REVERSE_SOUND,OFF},{BIRD1_LIGHT,ON},{BIRD2_LIGHT,ON},{BIRD1_MOVE,OFF},{BIRD2_MOVE,OFF}}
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
        {{REVERSE_SOUND,ON},{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}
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
    "INTRO   WAV",  //intro
    33,
    {
      {0,
        {{OUTLET_NC,ON},{REVERSE_SOUND,OFF},{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,ON},{BIRD1_MOVE,OFF},{BIRD2_MOVE,OFF}}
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
    "SHOTS   WAV",  //shots
    44,
    {      
      {0,
        {{OUTLET_NC,ON},{REVERSE_SOUND,OFF},{BIRD1_MOVE,ON},{BIRD1_LIGHT,ON},{BIRD2_MOVE,OFF},{BIRD2_LIGHT,OFF}}  //when i walk in the club
      },
      {1000,
        {{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}  //(yeah)
      },
      {
        1400,
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}}    //
      },
      {1600,
        {{BIRD1_MOVE,ON}} //all eyes on me
      },
      {3000,
        {{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}} //(yeah)
      },
      {3300,
        {{BIRD1_MOVE,ON},{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}} //i'm with the party rock crew
      },
      {4800,
        {{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}  //yeah
      },
      {5100,
        {{BIRD1_MOVE,ON},{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}} //all drinks are free
      },
      {6800,
        {{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}} //(all drinks are free)
      },
      {7800,
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}} //we like ciroc
      },
      {8500,
        {{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}} //(ah!)
      },
      {9000,
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}} //
      },
      {9350,
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}} //we love patron
      },
      {10500,
        {{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}  //(uh-huh)
      },
      {11500,
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}}  //we created party rock
      },
      {14000,
        {{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}  //(let's go!)
      },
      {15000,         //SHOTS x1
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF},{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {15500,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {16000,
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {16500,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {17000,
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {17500,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {18000,
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {18500,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {19000,
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {19500,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {20000,
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {20500,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {20900,
        {{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}} //everybody!
      },
      {22000,
        {{BIRD2_MOVE,OFF},{BIRD2_LIGHT,OFF},{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}} //
      },
      {22600,   //SHOTS x2
        {{BIRD1_LIGHT,ON} ,{OUTLET_NC,OFF}} //lights on
      },
      {23100,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {23600,   
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {24100,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {24600,   
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {25100,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {25600,   
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {26100,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {26600,   
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {27100,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {27600,   
        {{BIRD1_LIGHT,ON},{OUTLET_NC,OFF}} //lights on
      },
      {28100,
        {{BIRD1_LIGHT,OFF},{BIRD2_LIGHT,OFF},{OUTLET_NC,ON}} //lights off
      },
      {28500,
        {{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}} //everybody!
      },
      {29600,
        {{BIRD2_MOVE,OFF},{BIRD2_LIGHT,OFF}}  //
      }
    }
  },
  {
    "FLY     OGG",// fly for a white guy
    55,
    {
      {0,
        {{OUTLET_NC, ON},{REVERSE_SOUND,ON},{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON},{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}} //german
      },
      {
        3000, //drums
        {{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF}}
      },
      {
        4700, //give it to me baby x1
        {{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}
      },
      {
        6700, //uh huh uh huh x1
        {{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}
      },
      {
        8000, //give it to me baby x2
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF},{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}
      },
      {
        10000, //uh huh uh huh x2
        {{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}
      },
      {
        11300, //give it to me baby x3
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF},{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}
      },
      {
        13400, //uh huh uh huh x3
        {{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}
      },
      {
        14700,  //and all the girlies say
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF},{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}
      },{
        18000, //guitar riff
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF},{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF},
          {OUTLET_NC, OFF}
        }
      },{
        19000,
        {OUTLET_NC, ON}
      },{
        20000,
        {OUTLET_NC, OFF}
      },{
        21000,
        {OUTLET_NC, ON}
      },{
        22000,
        {OUTLET_NC, OFF}
      },{
        23000,
        {OUTLET_NC, ON}
      },{
        24000,
        {OUTLET_NC, OFF}
      },{
        25000,
        {OUTLET_NC, ON}
      },{
        26000,
        {OUTLET_NC, OFF}
      },{
        27000,
        {OUTLET_NC, ON}
      },
      {
        28200, //uno
        {{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}
      },{
        32000,
        {{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF}}
      }
    }
  },
  {
    "ALLSING OGG",// lets all sing like the birdies sing
    66,
    {
      {0,
        {{OUTLET_NC, ON},{REVERSE_SOUND,ON},{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF},{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}} //intro
      },
      {2700,//B1: lets all sing
        {{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON}}},
      {10700,//B1 end
        {{BIRD1_LIGHT,OFF},{BIRD1_MOVE,OFF}}},
      {13200,//B2: let's all sing like...tweet tweet tweet
        {{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}},
      {21200,//B2 end
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}}},
      {23000,//together: let's all warble
        {{BIRD1_LIGHT,ON},{BIRD1_MOVE,ON},{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}},
      {27200,//B1
        {{BIRD2_LIGHT,OFF},{BIRD2_MOVE,OFF}}},
      {37700,//together
        {{BIRD2_LIGHT,ON},{BIRD2_MOVE,ON}}},
      {41000,//end
        {}
      }
    }
  }
}; 


// Choose any two pins that can be used with SoftwareSerial to RX & TX
//#define SFX_TX 5
//#define SFX_RX 6

// Connect to the RST pin on the Sound Board
#define SFX_RST 43

// You can also monitor the ACT pin for when audio is playing!


// argument is the debug port (not used really) and the third 
// arg is the reset pin
Adafruit_Soundboard sfx = Adafruit_Soundboard(&Serial1, NULL, SFX_RST);
// can also try hardware serial with
// Adafruit_Soundboard sfx = Adafruit_Soundboard(&Serial1, NULL, SFX_RST);

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600);
  /*if (!sfx.reset()) {
    Serial.println("SFX Not found");
    while (1);
  }
  Serial.println("SFX board found");*/

  setAllOff();

//  pinMode(BUTTON1_PIN, INPUT_PULLUP);
//  pinMode(BUTTON2_PIN, INPUT_PULLUP);

  //~~~pinMode(PHONE_PIN, INPUT_PULLUP);

  pinMode(AUDIO_R_POS, OUTPUT);
  pinMode(AUDIO_R_NEG, OUTPUT);
  pinMode(AUDIO_L_POS, OUTPUT);
  pinMode(AUDIO_L_NEG, OUTPUT);

  pinMode(OUTLET_NO, OUTPUT);
  pinMode(OUTLET_NC, OUTPUT);
  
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
  processPhone();
  //executeQueue(0);
  if(isRunning){
    checkEventQueue();
  }else{ //check button press
    


    /*if(digitalRead(BUTTON1_PIN)==LOW){
      executeQueue(0);
    }else if(digitalRead(BUTTON2_PIN)==LOW)
    {
      executeQueue(1);
    }*/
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
    //Serial1.end();
  }
}

bool playTrack(char name[]){//uint8_t num){
  Serial.println("Going to play:");
  Serial.println(name);
  if (! sfx.playTrack(name) ) {
        Serial.print("Failed to play track ");
        Serial.println(name);
        //return false;
        return true;
      }
      return true;
}

bool stopTrack(){
  Serial.println("Stopping track...");
  if (! sfx.stop() ){
    Serial.println("Failed to stop track");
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
  digitalWrite(OUTLET_NO,OFF);
  digitalWrite(OUTLET_NC,OFF);
  digitalWrite(AUDIO_R_POS,OFF);
  digitalWrite(AUDIO_R_NEG,OFF);
  digitalWrite(AUDIO_L_POS,OFF);
  digitalWrite(AUDIO_L_NEG,OFF);
}

void showTimeDifference ()
  {
  static unsigned long lastDisplay;
  unsigned long now = millis ();
  Serial.print (F(" after "));
  Serial.print (now - lastDisplay);
  Serial.println (F(" ms."));
  lastDisplay = now;
  } // end of showTimeDifference
  
// display a state
void showState (const phoneStateType which)
  {
  switch (which)
    {
    case ON_HOOK:   Serial.print (F("ON_HOOK"));   break;
    case OFF_HOOK:  Serial.print (F("OFF_HOOK"));  break;
    case DIALING:   Serial.print (F("DIALING"));   break;
    case GOT_PULSE: Serial.print (F("GOT_PULSE")); break;
    case COMPLETED: Serial.print (F("COMPLETED")); break;
    default:        Serial.print (F("UNKNOWN"));   break;
    } // end of switch 
  } // end of showState

// switch states
void newState (const phoneStateType which)
  {
  if (phoneState == which)
    return;

  // debugging
  Serial.print (F("Changing state from "));
  showState (phoneState);
  Serial.print (F(" to "));
  showState (which);
  showTimeDifference ();
  // end debugging
  
  phoneState = which;
  } // end of newState

  // here if the pin is currently high
void handlePinHigh (const unsigned long timeSincePinChange)
  {
  switch (phoneState)
    {
    case ON_HOOK:
      break;  // still on hook

    case OFF_HOOK:
      if((millis()-offHookTime)<=PHONE_AFTER_PICKUP_TIME){
        Serial.println("I SEE A DIGIT TOO SOON AFTER PICKING UP. IGNORING.");
        break;
      }
      newState (DIALING);  // assume for now we are dialing
      //currentDigit = 0;
      pulseCount = 0;
      break;      

    case DIALING:
      if (timeSincePinChange >= PHONE_ON_HOOK_TIME){
        setAllOff();
        if(isRunning){
          stopTrack();
        }
        isRunning=false;
        newState (ON_HOOK);
      }
      else 
        newState (GOT_PULSE);
      break;

    case GOT_PULSE:
    case COMPLETED:
      if (timeSincePinChange >= PHONE_ON_HOOK_TIME)
      {
        setAllOff();
        if(isRunning){
          stopTrack();
        }
        isRunning=false;
        newState(ON_HOOK);
      }
      break;
      
    } // end of switch on state
 
  } // end of handlePinHigh

void checkAgainstCodes(long numSoFar){
  Serial.print("Checking for:");
  Serial.println(numSoFar);
  if(numSoFar==RANDOM_SONG_CODE){
    Serial.println("I see special code for a random song!");
    long randomQueue=random(0,sizeof myTimelines/sizeof myTimelines[0]);
    executeQueue(randomQueue);
  }else{
    for(int i=0;i<sizeof myTimelines/sizeof myTimelines[0]; i++){
      if(numSoFar==myTimelines[i].dialingCode){
        Serial.println("FOUND ONE!");
        Serial.println(i);
        executeQueue(i);
      }
    }
  }
  //newState (COMPLETED);

}

// here if the pin is currently low
void handlePinLow (const unsigned long timeSincePinChange)
  {
  switch (phoneState)
    {
    case ON_HOOK:
      dialedNumber=0;
      offHookTime = millis();
      newState (OFF_HOOK);
      //currentDigit = 0;
      break;  

    case OFF_HOOK:
      break;    // still off-hook

    case GOT_PULSE:
      pulseCount++;
      newState (DIALING);
      break;

   case DIALING:
      if ((timeSincePinChange >= PHONE_BETWEEN_DIGITS_TIME) && pulseCount)
        {
        // we finished a digit
        Serial.println (F("Finished a digit"));
        Serial.print (F("Count = "));
        Serial.println (pulseCount);
        //if (currentDigit < NUMBER_OF_DIGITS)
         // {
          if (pulseCount >= 1 && pulseCount <= 10)  // if in range
            {
            if (pulseCount == 10)
              pulseCount = 0;
            
            
            /*number [currentDigit] = pulseCount | '0';
            currentDigit++;
            number [currentDigit] = 0;*/
            dialedNumber=(dialedNumber*10)+pulseCount;
            //currentDigit++;
            } // end of if in range
//          } // end of another digit in our array
        //int i;
        //sscanf(number, "%d", &i);
        checkAgainstCodes(dialedNumber);
        // if all received ...
     /*   if (currentDigit == NUMBER_OF_DIGITS)
          {
          Serial.print (F("Number acquired! Got: "));
          Serial.println (number);
          newState (COMPLETED);
          } // if we have all digits*/
          
        pulseCount = 0;
        }  // must be a new digit
        break;
        
      case COMPLETED:
        break;  // ignore until they hang up
    } // end of switch on state
 
  } // end of handlePinLow

  void processPhone(){
    static int previousPinValue = HIGH;
    static unsigned long timePinChanged;
    unsigned long now = millis ();
    
    int currentPinValue = digitalRead (PHONE_PIN);
    //Serial.println(currentPinValue);
    if (currentPinValue != previousPinValue)
      {
      // debounce by ignoring changes over small intervals
      if (now - timePinChanged < PHONE_DEBOUNCE_TIME)
        return;
        
      timePinChanged = now;
      previousPinValue = currentPinValue;
      
      } // end of change in pin value

    unsigned long timeSincePinChange = now - timePinChanged;

    // handle the current pin status
    if (currentPinValue == HIGH){
      handlePinHigh (timeSincePinChange);
    }
    else{
      handlePinLow (timeSincePinChange);
    }
  }