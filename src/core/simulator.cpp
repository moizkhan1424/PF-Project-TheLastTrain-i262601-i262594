#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include<iostream>

using namespace std;

// Local helpers: room validation, removing room entities, reading a command.
static bool validRoom(int floor,int room)
{
    return floor>=1 && floor<=NUM_FLOORS &&
           room>=1 && room<=ROOMS_PER_FLOOR;
}

static bool removeRoomEntity(char entities[MAX_ENTITIES_PER_ROOM], int& count,char symbol)
{
    if(entities==nullptr || count<0 || count>MAX_ENTITIES_PER_ROOM)
    {
        return false;
    }
    for(int i=0;i<count;i++)
    {
        if(entities[i]==symbol)
        {
            for(int j=i;j<count-1;j++)
            {
                entities[j]=entities[j+1];
            }
            count--;
            entities[count]=ENT_NONE;
            return true;
        }
    }
    return false;
}

// Read one line and split it into at most three words.
// Returns -1 for end of input, 0 for invalid input, or the word count.
static int readCommand(char words[3][MAX_NAME_LEN])
{
    char line[MAX_LINE_LEN];

    if(!cin.getline(line,MAX_LINE_LEN))
    {
        if(cin.eof() || cin.bad())
        {
            return -1;
        }
        cin.clear();
        char ch;
        while(cin.get(ch) && ch!='\n')
        {  
            // discard the rest of the line
        }
         cout<<"Input is too long.\n"; 
        return 0;
    }

    int count=0;
    int i=0;
    while(line[i]!='\0')
    {
        // Skip spaces and tabs between words.
        if(line[i]==' ' || line[i]=='\t' || line[i]=='\r')
        {
            i++;
            continue;
        }
        if(count==3)
        {
            return 0;
        }

        int j=0;
        while(line[i]!='\0' && line[i]!=' ' && line[i]!='\t' && line[i]!='\r')
              {
            if(j>=MAX_NAME_LEN-1)
            {
                return 0;
            }
            words[count][j]=line[i];
            i++;
            j++;
        }
        words[count][j]='\0';
        count++;
    }
    return count;
}

// Floor and room numbers in this building are single digits.
static bool readRoomNumbers(char words[3][MAX_NAME_LEN],int& floor,int& room)
{
    if(words[1][1]!='\0' || words[2][1]!='\0')
    {
        return false;
    }
    if(words[1][0]<'0' || words[1][0]>'9' || words[2][0]<'0' || words[2][0]>'9')
       {
        return false;
    }
    floor=words[1][0]-'0';
    room=words[2][0]-'0';
    return validRoom(floor,room);
}

// Search the current room without changing its contents.
static bool roomHasEntity(const char entities[MAX_ENTITIES_PER_ROOM], int count,char symbol)
{
    if(entities==nullptr || count<0 || count>MAX_ENTITIES_PER_ROOM)
    {
        return false;
    }
    for(int i=0;i<count;i++)
    {
        if(entities[i]==symbol)
        {
            return true;
        }
    }
    return false;
}

// Function 1: move to a directly connected room.
bool handleMoveCommand(int targetFloor,int targetRoom,
                       int& currentFloor,int& currentRoom,
                       int& energy,int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
                       const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,
                       int& emergencyTripsLeft,bool lift2Operational)
                       {
    if(energy<=0 || time<=0)
    {
        return false;
    }
    char connType=CONN_NONE;
    if(!isDirectlyConnected(currentFloor,currentRoom,targetFloor,targetRoom,
                            horizontalConn,connType))
                            {
        return false;
    }
    if(connType=='1' && !canUseLift1(currentFloor,targetFloor))
    {
        return false;
    }
    if(connType=='2' && !canUseLift2(currentFloor,targetFloor,  lift2Operational,emergencyTripsLeft))
    {
        return false;
    }
    if(!canTraverse(targetFloor,targetRoom,connType,inventory,inventoryCount,
                    emergencyTripsLeft,lift2Operational))
                    {
        return false;
    }
    if(connType==CONN_LOCKED_DOOR && !unlockFloor3Door(inventory,inventoryCount))
    {
        return false;
    }
    if(connType==CONN_WINDOW)
    {
        applyResourceDelta(energy,time,COST_MOVE_WINDOW_ENERGY,COST_MOVE_WINDOW_TIME);
    }
    else if(connType=='1' || connType=='2')
    {
        applyResourceDelta(energy,time,COST_MOVE_LIFT_ENERGY,COST_MOVE_LIFT_TIME);
        if(connType=='2' && !lift2Operational)
        {
            emergencyTripsLeft--;
        }
    }
    else
    {
        applyResourceDelta(energy,time,COST_MOVE_ORDINARY_ENERGY,COST_MOVE_ORDINARY_TIME);
    }
    currentFloor=targetFloor;
    currentRoom=targetRoom;
    return true;
}

// Function 2: inspect the current room and discover clues only once.
bool handleInspectCommand(int currentFloor,int currentRoom,
                          int& energy,int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,bool objectives[NUM_OBJECTIVES],int& score)
                          {
    if(!validRoom(currentFloor,currentRoom) || roomEntities==nullptr ||
       objectives==nullptr || entityCount<0 || entityCount>MAX_ENTITIES_PER_ROOM ||
       energy<=0 || time<=0 || objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED])
       {
        return false;
    }
    applyResourceDelta(energy,time,COST_INSPECT_ENERGY,COST_INSPECT_TIME);
    renderRoomDetails(currentFloor,currentRoom,roomEntities,entityCount);
    for(int i=0;i<entityCount;i++)
    {
        char symbol=roomEntities[currentFloor-1][currentRoom-1][i];
        int objective=-1;
        if(symbol==ENT_CLUE_4)
        {
            objective=OBJ_CLUE_4;
        }
        else if(symbol==ENT_CLUE_2)
        {
            objective=OBJ_CLUE_2;
        }
        else if(symbol==ENT_CLUE_7)
        {
            objective=OBJ_CLUE_7;
        }
        if(objective!=-1 && !objectives[objective])
        {
            objectives[objective]=true;

            applyScoreDelta(score,SCORE_CLUE_FOUND);

            cout<<"New clue discovered: "<<symbol<<"\n";
        }
    }
    return true;
}

// Function 3: collect equipment or an immediate resource bonus.

bool handleCollectCommand(char itemSymbol,int currentFloor,int currentRoom,
                          int& energy,int& time,int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
                          {
    if(!validRoom(currentFloor,currentRoom) || roomEntities==nullptr ||
       inventory==nullptr || objectives==nullptr || entityCount<0 ||
       entityCount>MAX_ENTITIES_PER_ROOM || inventoryCount<0 ||
       inventoryCount>MAX_INVENTORY_CAPACITY || energy<=0 || time<=0 ||
       objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED])
       {
        return false;
    }
    char* entities=roomEntities[currentFloor-1][currentRoom-1];
    if(!roomHasEntity(entities,entityCount,itemSymbol))
    {
        return false;
    }
    // Resource pickups are consumed immediately, not added to inventory.
    if(itemSymbol==ENT_ENERGY_PACK || itemSymbol==ENT_EMERGENCY_TOOLKIT ||
       itemSymbol==ENT_OBSERVATION_TOKEN)
       {
        if(itemSymbol==ENT_ENERGY_PACK){
            applyResourceDelta(energy,time,BONUS_ENERGY_PACK,0);
        }
        else if(itemSymbol==ENT_EMERGENCY_TOOLKIT)
        {
            applyResourceDelta(energy,time,BONUS_EMERGENCY_TOOLKIT,0);
        }
        else
        {
            applyResourceDelta(energy,time,0,BONUS_OBSERVATION_TOKEN);
        }
        removeRoomEntity(entities,entityCount,itemSymbol);
        return true;
    }
    int objective=-1;
    int points=0;
    switch(itemSymbol)
    {
        case ENT_MASTER_KEY:
            objective=OBJ_MASTER_KEY;
            points=SCORE_KEY_COLLECT;
            break;
        case ENT_FUSE:
            objective = OBJ_FUSE_COLLECTED;
            break;
        case ENT_LIFT_PASS:
            objective = OBJ_LIFT_PASS;
            points=SCORE_LIFT_PASS;
            break;
        case ENT_CAT_CARRIER:
            objective=OBJ_CAT_CARRIER;
            break;
        case ENT_CABINET_TRAIN_KEY:
            if(!objectives[OBJ_CABINET_UNLOCKED])
            {
                return false;
            }
            objective=OBJ_TRAIN_KEY;
            points=SCORE_TRAIN_KEY;
            break;
        case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD:
            break;
        default:
            return false; // Not a collectible inventory item.
    }
    if(objective!=-1 && objectives[objective])
    {
        return false;
    }
    if(!addItem(inventory,inventoryCount,itemSymbol))
    {
        return false;
    }
    removeRoomEntity(entities,entityCount,itemSymbol);
    if(objective!=-1)
    {
        objectives[objective]=true;
    }
    applyScoreDelta(score,points);
    applyResourceDelta(energy,time,COST_ITEM_PICKUP_ENERGY,COST_ITEM_PICKUP_TIME);
    return true;
}

// Function 4: use inventory equipment at the correct room.
bool handleUseCommand(char itemSymbol,int currentFloor,int currentRoom,
                      int& energy,int& time,int& score,
                      char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
                      {
    if(!validRoom(currentFloor,currentRoom) || inventory==nullptr || objectives==nullptr ||
       energy<=0 || time<=0 || objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED] ||
       !hasItem(inventory,inventoryCount,itemSymbol))
       {
        return false;
    }
    if(itemSymbol==ENT_FUSE)
    {
        if(currentFloor!=3 || currentRoom!=4 || !installFuseControlPanel(inventory,inventoryCount,objectives,score))
        {
            return false;
        }
    }
    else if(itemSymbol==ENT_MEDICAL_KIT)
    {
        if(currentFloor!=4 || currentRoom!=1 || objectives[OBJ_PASSENGER_RESCUED])
        {
            return false;
        }
        if(!removeItem(inventory,inventoryCount,ENT_MEDICAL_KIT)){
            return false;
        }
        objectives[OBJ_PASSENGER_RESCUED]=true;
        applyScoreDelta(score,SCORE_RESCUE_PASSENGER);
    }
    else if(itemSymbol==ENT_CAT_CARRIER)
    {
        if(currentFloor!=3 || currentRoom!=3 || objectives[OBJ_CAT_SECURED])
        {
            return false;
        }
        objectives[OBJ_CAT_SECURED]=true;
        applyScoreDelta(score,SCORE_SECURE_CAT);
    }
    else if(itemSymbol==ENT_CABINET_TRAIN_KEY)
    {
        if(currentFloor!=5 || currentRoom!=2 || objectives[OBJ_TRAIN_PREPARED] ||
           !objectives[OBJ_TRAIN_KEY] || !objectives[OBJ_CABINET_UNLOCKED] ||
           !objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7] ||
           !objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED] ||
           !objectives[OBJ_FUSE_INSTALLED] || !objectives[OBJ_LIFT_PASS])
           {
            return false;
        }
        // Preparing and boarding are one successful final action.
        objectives[OBJ_TRAIN_PREPARED]=true;
        objectives[OBJ_MISSION_WON]=true;
        applyScoreDelta(score,SCORE_PREPARE_TRAIN);
        applyScoreDelta(score,SCORE_MISSION_VICTORY);
    }
    else
    {
        return false;
    }
    applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
    return true;
}

// Function 5: unlock the cabinet. The caller applies the puzzle resource cost.
bool handleUnlockCabinetCommand(const char* code,int currentFloor,int currentRoom,
                                bool objectives[NUM_OBJECTIVES],int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
                                {
    if(currentFloor!=5 || currentRoom!=1 || objectives==nullptr || roomEntities==nullptr ||
       entityCount<0 || entityCount>MAX_ENTITIES_PER_ROOM || objectives[OBJ_CABINET_UNLOCKED])
       {
        return false;
    }
    if(!roomHasEntity(roomEntities[4][0],entityCount,ENT_CABINET_TRAIN_KEY) ||
       !verifyCabinetCode(code,objectives))
       {
        return false;
    }
    objectives[OBJ_CABINET_UNLOCKED]=true;
    applyScoreDelta(score,SCORE_CABINET_UNLOCK);
    // The ^ marker remains until the player collects the Train Key.
    return true;
}

// Function 6: true means the game has ended, not necessarily that it was won.
bool checkEndConditions(int energy,int time,const bool objectives[NUM_OBJECTIVES])
{
    if(objectives==nullptr)
    {
        return true;
    }
    return objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED] || energy<=0 || time<=0;
}

// Function 7: starting menu, commands, saving and final result.

void runSimulation(int& playerFloor,int& playerRoom,int& energy,int& time,int& score,
                   char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES],int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
                   {
    if(inventory==nullptr || objectives==nullptr || horizontalConn==nullptr ||  roomEntities==nullptr || entityCounts==nullptr)
       {
        cout<<"Invalid game state.\n";
        return;
    }

    const char* savePath="out/savegame.txt";
    const char* reportPath="out/game_summary.txt";
    char words[3][MAX_NAME_LEN];

    // Display the startup guide once, before accepting any command.
    printHeader("WELCOME TO THE LAST TRAIN");
    cout<<"Rescue the passenger and cat, restore the lift and catch the last train.\n";
    cout<<"Choose your starting room or resume a saved game.\n\n";
    cout<<"Map preview: P marks the default room before you choose or load.\n";
    renderAsciiBuilding(playerFloor,playerRoom);

    printHeader("GAME COMMANDS");
    cout<<"STARTING COMMANDS:\n";
    cout<<"new F R        - Start a new game (example: new 1 1)\n";
    cout<<"load           - Resume a saved game\n";
    cout<<"quit           - Exit the game\n\n";
    cout<<"COMMANDS DURING GAMEPLAY:\n";
    cout<<"move F R       - Move to a floor and room\n";
    cout<<"inspect        - Inspect the current room\n";
    cout<<"collect SYMBOL - Collect an item\n";
    cout<<"use SYMBOL     - Use an inventory item\n";
    cout<<"unlock CODE    - Unlock the cabinet\n";
    cout<<"map            - Display the building map\n";
    cout<<"objectives     - Display the objective checklist\n";
    cout<<"save           - Save the game\n";
    cout<<"pause          - Save and exit\n";
    cout<<"quit           - Exit without saving\n\n";

    printHeader("INVENTORY ITEM GUIDE");
    cout<<"< - Master Key (opens locked door automatically)\n";
    cout<<"* - Fuse (repair Lift 2 at the Control Panel)\n";
    cout<<"( - Lift Pass (normal Lift 2 access)\n";
    cout<<"% - Medical Kit (rescue passenger)\n";
    cout<<"$ - Emergency Access Card (up to 3 emergency lift trips)\n";
    cout<<"@ - Cat Carrier (secure cat)\n";
    cout<<"^ - Train Key (collect after unlocking the cabinet)\n\n";

    printHeader("RESOURCE PICKUPS");
    cout<<") - Energy Pack (+"<<BONUS_ENERGY_PACK<<" Energy)\n";
    cout<<"\\ - Emergency Toolkit (+"<<BONUS_EMERGENCY_TOOLKIT<<" Energy)\n";
    cout<<"& - Observation Token (+"<<BONUS_OBSERVATION_TOKEN<<" Time)\n";
    cout<<"Resource pickups are used immediately, not stored in inventory.\n\n";

    // Start a new game or load a saved game.
    while(true)
    {
        cout<<"\nStart: new F R | load | quit\n> ";
        int count=readCommand(words);
        if(count==-1)
        {
            return;
        }
        if(count==3 && stringEquals(words[0],"new"))
        {
            int f,r;
            if(readRoomNumbers(words,f,r) && validateStartingRoom(f,r,horizontalConn))
            {
                playerFloor=f;
                playerRoom=r;
                break;
            }
            cout<<"Invalid or unreachable starting room.\n";
        }
        else if(count==1 && stringEquals(words[0],"load"))
        {
            if(loadGameStateFromFile(savePath,playerFloor,playerRoom,energy,time,score,
                                     inventory,inventoryCount,objectives,emergencyTripsLeft,
                                     roomEntities,entityCounts))
                                     {
                cout<<"Game loaded.\n";
                break;
            }
            cout<<"Could not load saved game.\n";
        }
        else if(count==1 && stringEquals(words[0],"quit"))
        {
            return;
        }
        else
        {
            cout<<"Invalid starting command.\n";
        }
    }

    if(!validRoom(playerFloor,playerRoom))
    {
        cout<<"Invalid player location.\n";
        return;
    }

    // Main gameplay loop.
    while(!checkEndConditions(energy,time,objectives))
    {
        renderDashboard(playerFloor,playerRoom,energy,time,score,inventory,
                        inventoryCount,emergencyTripsLeft);
        cout<<"\nCommands: MOVE Floor Room | INSPECT | COLLECT Symbol | USE Symbol\n";
        cout<<"UNLOCK Code | MAP | OBJECTIVES | SAVE | PAUSE | QUIT\n> ";

        int count=readCommand(words);
        if(count==-1)
        {
            // End of input: save progress, then exit.
            if(!saveGameStateToFile(savePath,playerFloor,playerRoom,energy,time,score,
                                    inventory,inventoryCount,objectives,emergencyTripsLeft,
                                    roomEntities,entityCounts))
                                    {
                cout<<"Could not save game."<<endl;
            }
            return;
        }
        if(count==0)
        {
            cout<<"Invalid command."<<endl;
            continue;
        }

        bool success = false;
        int f = playerFloor-1;
        int r = playerRoom-1;

        if(count==3 && stringEquals(words[0],"move"))
        {
            int targetF,targetR;
            if(readRoomNumbers(words,targetF,targetR))
            {
                success=handleMoveCommand(targetF,targetR,playerFloor,playerRoom,
                                          energy,time,horizontalConn,inventory,
                                          inventoryCount,emergencyTripsLeft,
                                          objectives[OBJ_FUSE_INSTALLED]);
            }
        }
        else if(count==1 && stringEquals(words[0],"inspect"))
        {
            success=handleInspectCommand(playerFloor,playerRoom,energy,time,
                                         roomEntities,entityCounts[f][r],objectives,score);
        }
        else if(count==2 && stringEquals(words[0],"collect") && words[1][1]=='\0')  
        {
            char symbol=words[1][0];
            success = handleCollectCommand(symbol,playerFloor,playerRoom,energy,time,score,
                                         roomEntities,entityCounts[f][r],inventory,
                                         inventoryCount,objectives);
            if(success && symbol==ENT_EMERGENCY_CARD)
            {
                emergencyTripsLeft = 3;
            }
        }
        else if(count==2 && stringEquals(words[0],"use") && words[1][1]=='\0')
        {
            char symbol=words[1][0];

            // A rescue or repair requires its target to be in the room.
            bool targetPresent=true;
            if(symbol==ENT_MEDICAL_KIT)
            {
                targetPresent=roomHasEntity(roomEntities[f][r],entityCounts[f][r],ENT_PASSENGER);
            }
            else if(symbol==ENT_CAT_CARRIER)
            {
                targetPresent = roomHasEntity(roomEntities[f][r],entityCounts[f][r],ENT_CAT);
            }
            else if(symbol==ENT_FUSE)
            {
                targetPresent=roomHasEntity(roomEntities[f][r],entityCounts[f][r],ENT_CONTROL_PANEL);
            }

            if(targetPresent)
            {
                success =handleUseCommand(symbol,playerFloor,playerRoom,energy,time,score,
                                         inventory,inventoryCount,objectives);
            }
            if(success && symbol==ENT_MEDICAL_KIT)
            {
                removeRoomEntity(roomEntities[f][r],entityCounts[f][r],ENT_PASSENGER);
            }
            else if(success && symbol==ENT_CAT_CARRIER)
            {
                removeRoomEntity(roomEntities[f][r],entityCounts[f][r],ENT_CAT);
            }
        }
        else if(count==2 && stringEquals(words[0],"unlock"))
        {
            success=handleUnlockCabinetCommand(words[1],playerFloor,playerRoom,
                                               objectives,score,roomEntities,entityCounts[f][r]);
            if(success)
            {
                applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
            }
        }
        else if(count==1 && stringEquals(words[0],"map"))
        {
            renderAsciiBuilding(playerFloor,playerRoom);
            continue;
        }
        else if(count==1 && stringEquals(words[0],"objectives"))
        {
            renderObjectivesChecklist(objectives);
            continue;
        }
        else if(count==1 && (stringEquals(words[0],"save") || stringEquals(words[0],"pause")))
        {
            if(saveGameStateToFile(savePath,playerFloor,playerRoom,energy,time,score,
                                   inventory,inventoryCount,objectives,emergencyTripsLeft,
                                   roomEntities,entityCounts))
                                   {
                cout<<"Game saved."<<endl;
                if(stringEquals(words[0],"pause"))
                {
                    return;
                }
            }
            else
            {
                cout<<"Could not save game."<<endl;
            }
            continue;
        }
        else if(count==1 && stringEquals(words[0],"quit"))
        {
            cout<<"Game exited without saving."<<endl;
            return;
        }

        if(success)
        {
            cout<<"Action successful."<<endl;
        }
        else
        {
            cout<<"Invalid or rejected action."<<endl;
        }
    }

    // Game ends only on victory or defeat, not on pause.
    bool victory=objectives[OBJ_MISSION_WON];
    if(!victory)
    {
        objectives[OBJ_MISSION_FAILED]=true;
    }
    renderDashboard(playerFloor,playerRoom,energy,time,score,inventory,
                    inventoryCount,emergencyTripsLeft);
    renderObjectivesChecklist(objectives);
    if(victory)
    {
        cout<<"MISSION VICTORY!\n";
    }
    else
    {
        cout<<"MISSION DEFEAT!\n";
    }
    writeGameSummaryReport(reportPath,score,energy,time,objectives,victory);

    if(!saveGameStateToFile(savePath,playerFloor,playerRoom,energy,time,score,
                            inventory,inventoryCount,objectives,emergencyTripsLeft,
                            roomEntities,entityCounts))
                            {
        cout<<"Could not save final game state."<<endl;
    }
}
