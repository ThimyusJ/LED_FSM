//Finite state machine for Arduino
//States: Off -> Low -> Medium -> High
//Built in LED

#include <Arduino.h>

//Forward declarations
//The LightState methods need to make use of the Light class so it is predeclared here
class Light;
class LightState;

//LightState interface (abstract base class)
//This defines what each state must implement
//LightState here is only used to define a blueprint for the actual states (eg. LowIntensity, MediumIntensity)
class LightState {
  public:
    virtual void enter(Light* light) = 0; //Defines what to do when entering a state
    virtual void toggle(Light* light) = 0; //Defines what to do when a button is pressed
    virtual void exit(Light* light) = 0; //Cleanup method when a state is exited
    virtual ~LightState() {} //Destructor. Not needed but declared here for best practice.
};

//------------------------------------------------------------------------------
//Light class
//------------------------------------------------------------------------------
//The Light class is what changes based on what it recieves from the state.
//It essentially is the software representation of the hardware
class Light {
  public:
  //explicit is used here to prevent accidental conversions
    explicit Light(uint8_t ledPin) : ledPin_(ledPin), currentState_(nullptr) {}
  
    //initialize hardware + initial state
    void begin();
    //Delegate to current state
    void toggle();
    //Transition hook
    void setState(LightState& s);
  
    //Hardware control helpers
    void setBrightness(uint8_t pwmValue);

  private:
  //ledPin stores the value of the pin that controls the LED
    uint8_t ledPin_;
  //currentState_ points at the current state object. Defaults to no state until begin() is called
    LightState* currentState_;
  
};

//------------------------------------------------------------------------------
//States
//------------------------------------------------------------------------------
//Each state is a singleton meaning there is one instance for the whole program.
//The singleton design pattern is used here to account for memory limitations.
/*
-Nothing is allocated to the heap
-There is no risk of memory fragmentation
-The static object lives forever so there are no lifetime issues
*/
//Every state follows the same pattern
class LightOff : public LightState {
  public:
  //This is the states single instance
    static LightOff& instance() {
      static LightOff s; //This creates the states single static object
      return s; //Return a reference to that same object everytime
    }

    void enter(Light* light) override;
    void toggle(Light* light) override;
    void exit(Light* light) override {}

  private:
    //Private constructor to prevent code outside of the class from creating instances
    LightOff() {} 
    //Private copy constructor that controls copying
    //The private copy contructor deletes any attempt to create an instance of this state object using another instance.
    LightOff(const LightOff&) = delete;
    //Private copy assignment constructor that controls assignment
    //The private copy assignment contructor deletes any attempt to assign an instance of this state object using an existing instance.
    LightOff& operator=(const LightOff&) = delete; 
};

class LowIntensity : public LightState {
    public:
      static LowIntensity& instance() {
        static LowIntensity s;
        return s;
      }
  
      void enter(Light* light) override;
      void toggle(Light* light) override;
      void exit(Light* light) override {}
  
    private:
      LowIntensity() {}
      LowIntensity(const LowIntensity&) = delete;
      LowIntensity& operator=(const LowIntensity&) = delete;
};

class MediumIntensity : public LightState {
    public:
      static MediumIntensity& instance() {
        static MediumIntensity s;
        return s;
      }
  
      void enter(Light* light) override;
      void toggle(Light* light) override;
      void exit(Light* light) override {}

    private:
      MediumIntensity() {}
      MediumIntensity(const MediumIntensity&) = delete;
      MediumIntensity& operator=(const MediumIntensity&) = delete;
};

class HighIntensity : public LightState {
    public:
      static HighIntensity& instance() {
        static HighIntensity s;
        return s;
      }

      void enter(Light* light) override;
      void toggle(Light* light) override;
      void exit(Light* light) override {}

    private:
      HighIntensity() {}
      HighIntensity(const HighIntensity&) = delete;
      HighIntensity& operator=(const HighIntensity&) = delete;
};

//------------------------------------------------------------------------------
//Light method implementations
//------------------------------------------------------------------------------
void Light::begin() {
  pinMode(ledPin_, OUTPUT); //Sets the LED pin as output

  //Initial state off
  currentState_ = &LightOff::instance();
  currentState_->enter(this); //Ensures enter is called on the correct state
}

void Light::toggle() {
  //Delegate decision to current state
  //This allows each state to determine what state can be moved to next.
  //The purpose of this is to limit functionality to strictly what is expected.
  currentState_->toggle(this);
}

/*
This method defines the transition as:
Cleanly exit the current state -> Switch to the next state -> Call the new states enter method
*/

void Light::setState(LightState& s) {
  //If there is a currentState call it's exit method
  if (currentState_) {
    currentState_->exit(this);
  }
  //Set the current state pointer to be the new state
  currentState_ = &s;
  //Call the enter method of the new current state 
  currentState_->enter(this);
}

//This method exists to cleanly seperate concerns. The states should not talk directly to the hardware.
//The Light class represents the hardware so any instructions should be given to it
void Light::setBrightness(uint8_t pwmValue) {
  //Writes PWM value to the chosen pin
  analogWrite(ledPin_, pwmValue);
}


//------------------------------------------------------------------------------
//State implementations
//------------------------------------------------------------------------------
//Thesse methods simply define what happens when each states toggle or enter methods are called.
//When the low intensity state is entered it should make the LED glow at a low intensity and when toggled in that state it should move to the next state
void LightOff::enter(Light* light) {
  light->setBrightness(0);
}

void LightOff::toggle(Light* light) {
  light->setState(LowIntensity::instance());
}

void LowIntensity::enter(Light* light) {
  light->setBrightness(64);
}

void LowIntensity::toggle(Light* light) {
  light->setState(MediumIntensity::instance());
}

void MediumIntensity::enter(Light* light) {
  light->setBrightness(128);
}

void MediumIntensity::toggle(Light* light) {
  light->setState(HighIntensity::instance());
}

void HighIntensity::enter(Light* light) {
  light->setBrightness(255);
}

void HighIntensity::toggle(Light* light) {
  light->setState(LightOff::instance());
}


//LED on pin 9
const uint8_t LED_PIN = 9;

//Button on pin 2
const uint8_t BUTTON_PIN = 2;

//Create a global Light object named light and bound to the chosen pin
Light light(LED_PIN);

//Simple debounce
bool lastButtonReading = HIGH; //The most recent raw read. HIGH = not pressed
bool stableButtonState = HIGH; //Accepted debounce state
unsigned long lastDebounceTime = 0; //When the input last changed
const unsigned long debounceMs = 30; //How long the signal must stay steady


void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP); //Use the internal pull-up resisitor 
  light.begin(); //Initialize the state amchine. This sets the LED pin mode and enters the Off state.

}

void loop() {
  bool reading = digitalRead(BUTTON_PIN); //Set to equal whatever the pin is right now

 
  if (reading != lastButtonReading) { //If the pin has changed since the last reading:
    lastDebounceTime = millis(); //Reset the debounce timer
    lastButtonReading = reading; //Update the reading
  }

  
  if ((millis() - lastDebounceTime) > debounceMs) {//If the reading has been stable long enough:
    if (reading != stableButtonState) { //If the current stable state is different from the saved stable state:
      stableButtonState = reading; //Update the stable button state

      //Detect press
      if (stableButtonState == LOW) {
        light.toggle(); //Change states based on what's defined in the state toggle method
      }
    }
  }

}

/*
Additional notes:
~LightState() {} declares a destructor. The destructor is a special method that runs when an object is destroyed.
This runs automatically when the object is no longer in use and cleans up resources like memory and hardware states.
In the context of this program the destructor is not needed since objects are never destroyed but is included for correctness and future safety.

LightState* currentState_; is an example of a pointer. It stores the memory address of the state object instead of the object itself.
This is useful so that even though the states all have different types they can share the same base class, allowing them to also use the same methods and properties.
This is what allows light.toggle() to be called in the loop using the global light object instead of having to set up a switch-case statement or multiple if-else statements to change from state to state.
C++ accomplishes this using pointers (LightState*) and references (LightState&)

Preventing memory fragmentation is important because after memory is allocated and freed multiple times it becomes broken into small non contiguous chunks.
After many cycles there may be too many small unusable chunks of memory to be able to store objects causing unintended behavior or crashes.
This is prevented in this program by using static singletons and only allocating memory at startup and never touching it again.


*/


/*
Conclusion:
This implementation uses the State Pattern 
the Light class holds a pointer to a LightState, and button presses call currentState_->toggle(this), letting each state decide the next transition while enter() sets the LED output.

State machine logic lives in state objects
Hardware control lives in the light class
Events come from debounced button input and cause transitions
Transitions happen by reassigning the currentState pointer to point to a different state
No dynamic memory allocation

To add a new state:

Create a class "NewStateName: public LightState"
Ensure it includes:
instance() to adhere to the singleton pattern
enter() to define behavior
toggle() to define transition to the next state

Other states toggle() method may need to be updated to include the new state
*/