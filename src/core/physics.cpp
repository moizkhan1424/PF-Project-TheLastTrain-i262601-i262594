#include "physics.h"
#include "util.h"
#include "switches.h"
using namespace std;

// Movement validation and resource adjustments without structures


bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
                         char& outConnType)
                         {

                         outConnType=CONN_NONE;

    // Validating floor and room numbers
    if(horizontalConn==nullptr ||
       fromF<1 || fromF>NUM_FLOORS ||
       toF<1 || toF>NUM_FLOORS ||
       fromR<1 || fromR>ROOMS_PER_FLOOR ||
       toR<1 || toR>ROOMS_PER_FLOOR)
       {

        return false;
    }

    // Horizontal movement
    if(fromF==toF)
    {

        int index;

        if(toR==fromR+1)
        {
            index=fromR-1;
        }
        else if(toR==fromR-1)
        {
            index=toR-1;
        }
        else
        {
            return false;
        }

        char conn=horizontalConn[fromF-1][index];

        if(conn==CONN_DOOR ||
           conn==CONN_WINDOW ||
           conn==CONN_LOCKED_DOOR)
           {

            outConnType=conn;
            return true;
         }

        return false;
    }

    // Staircase movement
    if(fromR==1 && toR==1)
    {

        if((fromF==1 && toF==2) ||
           (fromF==2 && toF==1) ||
           (fromF==2 && toF==3) ||
           (fromF==3 && toF==2) ||
           (fromF==4 && toF==5) ||
           (fromF==5 && toF==4))
           {

            outConnType='S';
            return true;
        }
    }

    // Lift 1 movement
    if(((fromF==1 && toF==2) ||
        (fromF==2 && toF==1)) &&
       (fromR==2 || fromR==3) &&
       (toR==2 || toR==3))
       {

        outConnType='1';
        return true;
    }

    // Lift 2 movement
    if(fromR==4 && toR==4 &&
       (fromF==2 || fromF==4 || fromF==5) &&
       (toF==2 || toF==4 || toF==5))
       {

        outConnType='2';
        return true;
    }

    // No direct connection
    return false;
}

// transverese section

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational){

    // Validate input
    if(targetFloor<1 || targetFloor>NUM_FLOORS ||
       targetRoom<1 || targetRoom>ROOMS_PER_FLOOR ||
       inventory==nullptr || inventoryCount<0 ||
       inventoryCount>MAX_INVENTORY_CAPACITY){

        return false;
    }

    // Unrestricted movement
    if(connType==CONN_DOOR ||
       connType==CONN_WINDOW ||
       connType=='S' ||
       connType=='1'){

        return true;
    }

    // Locked door
   if(connType==CONN_LOCKED_DOOR)
   {

    return unlockFloor3Door(inventory,inventoryCount);
   }

    // Lift 2
    if(connType=='2')
    {

        // Normal operation
        if(lift2Operational)
        {

            return hasItem(inventory,inventoryCount,ENT_LIFT_PASS);
        }

        // Emergency operation
        return emergencyTripsLeft>0 &&
               emergencyTripsLeft<=3 &&
               hasItem(inventory,inventoryCount,ENT_EMERGENCY_CARD);
    }

    // Invalid connection
    return false;
}

// apply resource delta function to  maintain energy and time

void applyResourceDelta(int& energy, int& time,
                        int deltaEnergy, int deltaTime)
                        {

    energy+=deltaEnergy;
    time+=deltaTime;

    energy=clampInt(energy,0,MAX_ENERGY);
    time=clampInt(time,0,MAX_TIME);
}

// maintaining score of player

void applyScoreDelta(int& score, int deltaScore)
{
    score+=deltaScore;
}

// inventory management

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY],
             int inventoryCount, char itemSymbol)
             {

    // Validate input
    if(inventory==nullptr ||
       inventoryCount<0 ||
       inventoryCount>MAX_INVENTORY_CAPACITY ||
       itemSymbol==ENT_NONE)
       {

          return false;
       }

    // Search inventory
    for(int i=0;i<inventoryCount;i++)
    {

        if(inventory[i]==itemSymbol)
        {
            return true;
        }
    }

    // Item not found
    return false;
}

// storing inventory item

bool addItem(char inventory[MAX_INVENTORY_CAPACITY],
             int& inventoryCount, char itemSymbol)
             {

    // Validate input
    if(inventory==nullptr ||
       inventoryCount<0 ||
       inventoryCount>=MAX_INVENTORY_CAPACITY ||
       itemSymbol==ENT_NONE)
       {

        return false;
    }

    // Prevent duplicate items
    if(hasItem(inventory,inventoryCount,itemSymbol))
    {
        return false;
    }

    // Add item to inventory
    inventory[inventoryCount]=itemSymbol;

    // Increase inventory count
    inventoryCount++;

    return true;
}

// removing inventory item

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY],
                int& inventoryCount, char itemSymbol)
                {

    // Validate input
    if(inventory==nullptr ||
       inventoryCount<=0 ||
       inventoryCount>MAX_INVENTORY_CAPACITY ||
       itemSymbol==ENT_NONE)
       {

        return false;
    }

    // Find item index
    int index=-1;

    for(int i=0;i<inventoryCount;i++)
    {

        if(inventory[i]==itemSymbol)
        {
            index=i;
            break;
        }
    }

    // Item not found
    if(index==-1)
    {
        return false;
    }

    // Shift remaining items
    for(int i=index;i<inventoryCount-1;i++)
    {

        inventory[i]=inventory[i+1];
    }

    // Decrease inventory count
    inventoryCount--;

    // Clear old last position
    inventory[inventoryCount]=ENT_NONE;

    return true;
}
