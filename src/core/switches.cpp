#include "switches.h"
#include "util.h"
#include "physics.h"
using namespace std;

// Door lock mechanics, lifts, and cabinet verification without structures

// lift 1
bool canUseLift1(int fromFloor, int toFloor){

    if(fromFloor==1 && toFloor==2){
        return true;
    }
    else if(fromFloor==2 && toFloor==1){
        return true;
    }
    else{
        return false;
    }
}

// lift 2
bool canUseLift2(int fromFloor, int toFloor,
                 bool lift2Operational, int emergencyTripsLeft)
                 {

    // Validate starting floor
    if(fromFloor!=2 && fromFloor!=4 && fromFloor!=5)
    {
        return false;
    }

    // Validate destination floor
    if(toFloor!=2 && toFloor!=4 && toFloor!=5)
    {
        return false;
    }

    // Reject same-floor movement
    if(fromFloor==toFloor)
    {
        return false;
    }

    // Validate emergency trips
    if(emergencyTripsLeft<0 || emergencyTripsLeft>3)
    {
        return false;
    }

    // Normal operation
    if(lift2Operational==true)
    {
        return true;
    }

    // Emergency operation
    if(emergencyTripsLeft>0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

// wehther the player unlock the door on floor 3
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY],
                      int inventoryCount){

    if(hasItem(inventory,inventoryCount,ENT_MASTER_KEY)){
        return true;
    }
    else{
        return false;
    }
}

// repairirng lift 2 and installing fuse panel

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],
                             int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES],
                             int& score)
                             {

    // Validate input
    if(inventory==nullptr || objectives==nullptr ||
       inventoryCount<0 ||
       inventoryCount>MAX_INVENTORY_CAPACITY)
       {

        return false;
    }

    // Prevent repeated installation
    if(objectives[OBJ_FUSE_INSTALLED]==true)
    {
        return false;
    }

    // Check and remove Fuse
    if(removeItem(inventory,inventoryCount,ENT_FUSE)==false)
    {
        return false;
    }

    // Update objectives
    objectives[OBJ_FUSE_INSTALLED]=true;
    objectives[OBJ_LIFT2_ACTIVE]=true;

    // Award score
    applyScoreDelta(score,SCORE_INSTALL_FUSE);

    return true;
}

// Security Cabinet Code 427

bool verifyCabinetCode(const char* enteredCode,
                       const bool objectives[NUM_OBJECTIVES])
                       {

    // Validate input
    if(enteredCode==nullptr || objectives==nullptr)
    {
        return false;
    }

    // Check all three clues
    if(!objectives[OBJ_CLUE_4] ||
       !objectives[OBJ_CLUE_2] ||
       !objectives[OBJ_CLUE_7])
       {

        return false;
    }

    // Verify cabinet password
    return stringEquals(enteredCode,"427");
}

