#include "logger.h"
#include "util.h"
#include<iostream>
#include<fstream>

using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

// checking whether an entity symbol is recognized by our game.

static bool validSavedSymbol(char symbol)
{

    const char symbols[] = 
    {
        ENT_MASTER_KEY,
        ENT_ENERGY_PACK,
        ENT_EMERGENCY_TOOLKIT,
        ENT_CLUE_4,
        ENT_FUSE,
        ENT_CAT,
        ENT_CONTROL_PANEL,
        ENT_LIFT_PASS,
        ENT_PASSENGER,
        ENT_MEDICAL_KIT,
        ENT_EMERGENCY_CARD,
        ENT_CLUE_2,
        ENT_CLUE_7,
        ENT_CABINET_TRAIN_KEY,
        ENT_CAT_CARRIER,
        ENT_OBSERVATION_TOKEN,
        '\0'
    };

    for(int i=0;symbols[i]!='\0';i++)
    {

        if(symbols[i]==symbol)
        {
            return true;
        }
    }

    return false;
}

// checking whether the numerical values are within their permitted limits.
static bool validSavedValues(int floor,int room,int energy,
                             int time,int score,int trips,int count){

    return floor>=1 && floor<=NUM_FLOORS &&
           room>=1 && room<=ROOMS_PER_FLOOR &&
           energy>=0 && energy<=MAX_ENERGY &&
           time>=0 && time<=MAX_TIME &&
           score>=0 && score<=520 &&
           trips>=0 && trips<=3 &&
           count>=0 && count<=MAX_INVENTORY_CAPACITY;
}

// saving game into a file
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
                         {

    // Validate pointers
    if(filename==nullptr || inventory==nullptr || objectives==nullptr || roomEntities==nullptr || entityCounts==nullptr)
       {

        return false;
    }

    // Validate numerical values
    if(!validSavedValues(playerFloor,playerRoom,energy,time,score, emergencyTripsLeft,inventoryCount))
           {

                     return false;
            }

    // Validate inventory symbols
    for(int i=0;i<inventoryCount;i++)
    {

        if(!validSavedSymbol(inventory[i]))
        {
            return false;
        }
    }

    // Validate room entities
    for(int f=0;f<NUM_FLOORS;f++)
    {

        for(int r=0;r<ROOMS_PER_FLOOR;r++)
        {

            int count =entityCounts[f][r];

            if(count<0 || count>MAX_ENTITIES_PER_ROOM)
            {
                return false;
            }

            for(int i=0;i<count;i++)
            {

                if(!validSavedSymbol(roomEntities[f][r][i]))
                {
                    return false;
                }
            }
        }
    }

    // Open save file
    ofstream file(filename);

    if(!file.is_open())
    {
        return false;
    }

    // Save player information
    file<<playerFloor<<" "<<playerRoom<<endl;
    file<<energy<<" "<<time<<" "<<score<<endl;
    file<<emergencyTripsLeft<<endl;

    // Save inventory
    file<<inventoryCount;

    for(int i=0;i<inventoryCount;i++)
    {
        file<<" "<<inventory[i];
    }

    file<<endl;

    // Save objectives
    for(int i=0;i<NUM_OBJECTIVES;i++)
    {
        file<<objectives[i]<<" ";
    }

    file<<endl;

    // Save room entities
    for(int f=0;f<NUM_FLOORS;f++)
    {

        for(int r=0;r<ROOMS_PER_FLOOR;r++)
        {

            file<<entityCounts[f][r];

            for(int i=0;i<entityCounts[f][r];i++)
            {

                file<<" "<<roomEntities[f][r][i];
            }

            file<<endl;
        }
    }

    // Close file
    file.close();

    return !file.fail();
}

// load game from file

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
                           {

    // Validate pointers
    if(filename==nullptr || inventory==nullptr || objectives==nullptr || roomEntities==nullptr ||  entityCounts==nullptr)
       {

        return false;
    }

    // Open saved file
    ifstream file(filename);

    if(!file.is_open())
    {
        return false;
    }

    // Temporary variables and arrays
    int f,r,e,t,s,trips,count;

    char tempInventory[MAX_INVENTORY_CAPACITY];

    bool tempObjectives[NUM_OBJECTIVES];

    char tempEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];

    int tempCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    // Read numerical information
    if(!(file>>f>>r>>e>>t>>s>>trips>>count))
    {
        return false;
    }

    // Validate numerical information
    if(!validSavedValues(f,r,e,t,s,trips,count))
    {
        return false;
    }

    // Read inventory
    for(int i=0;i<MAX_INVENTORY_CAPACITY;i++)
    {

        tempInventory[i]=ENT_NONE;

        if(i<count)
        {

            if(!(file>>tempInventory[i]) ||
               !validSavedSymbol(tempInventory[i]))
               {

                return false;
            }
        }
    }

    // Read objectives
    for(int i=0;i<NUM_OBJECTIVES;i++)
    {

        int flag;

        if(!(file>>flag) || (flag!=0 && flag!=1))
        {
            return false;
        }

        tempObjectives[i]=(flag==1);
    }

    // Read room entities
    for(int a=0;a<NUM_FLOORS;a++)
    {

        for(int b=0;b<ROOMS_PER_FLOOR;b++)
        {

            if(!(file>>tempCounts[a][b]))
            {
                return false;
            }

            if(tempCounts[a][b]<0 ||
               tempCounts[a][b]>MAX_ENTITIES_PER_ROOM)
               {

                return false;
            }

            for(int i=0;i<MAX_ENTITIES_PER_ROOM;i++)
            {

                tempEntities[a][b][i]=ENT_NONE;

                if(i<tempCounts[a][b])
                {

                    if(!(file>>tempEntities[a][b][i]) ||
                       !validSavedSymbol(tempEntities[a][b][i]))
                       {

                        return false;
                    }
                }
            }
        }
    }

    // Reject unexpected extra data
    char extra;

    if(file>>extra)
    {
        return false;
    }

    if(!file.eof() || file.bad())
    {
        return false;
    }

    // Restore original numerical variables
    playerFloor=f;
    playerRoom=r;
    energy=e;
    time=t;
    score=s;
    emergencyTripsLeft=trips;
    inventoryCount=count;

    // Restore inventory
    for(int i=0;i<MAX_INVENTORY_CAPACITY;i++)
    {

        inventory[i]=tempInventory[i];
    }

    // Restore objectives
    for(int i=0;i<NUM_OBJECTIVES;i++)
    {

        objectives[i]=tempObjectives[i];
    }

    // Restore room entities
    for(int a=0;a<NUM_FLOORS;a++)
    {

        for(int b=0;b<ROOMS_PER_FLOOR;b++)
        {

            entityCounts[a][b]=tempCounts[a][b];

            for(int i=0;i<MAX_ENTITIES_PER_ROOM;i++)
            {

                roomEntities[a][b][i]=tempEntities[a][b][i];
            }
        }
    }

    return true;
}

// summary of game

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy,
                            int remainingTime,
                            const bool objectives[NUM_OBJECTIVES],
                            bool victory){

    // Validate input
    if(filename==nullptr || objectives==nullptr){

        cerr<<"Invalid report data.\n";
        return;
    }

    // Open summary file
    ofstream file(filename);

    if(!file.is_open()){

        cerr<<"Could not open summary file.\n";
        return;
    }

    // Objective names
    const char* names[NUM_OBJECTIVES]={
        "Master Key collected",
        "Clue 4 discovered",
        "Clue 2 discovered",
        "Clue 7 discovered",
        "Cabinet unlocked",
        "Train Key collected",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass collected",
        "Lift 2 active",
        "Passenger rescued",
        "Cat Carrier collected",
        "Cat secured",
        "Train prepared",
        "Mission won",
        "Mission failed"
    };

    // Report heading
    file<<"========================================\n";
    file<<"THE LAST TRAIN - GAME SUMMARY\n";
    file<<"========================================\n";

    // Final game result
    file<<"Result: "<<(victory?"VICTORY":"DEFEAT")<<'\n';

    file<<"Final score: "<<score<<" / 520\n";

    file<<"Remaining Energy: "<<remainingEnergy<<'\n';

    file<<"Remaining Time: "<<remainingTime<<'\n';

    // Objective checklist
    file<<"\nOBJECTIVE CHECKLIST\n";

    int completed=0;

    for(int i=0;i<NUM_OBJECTIVES;i++){

        file<<names[i]<<": "
            <<(objectives[i]?"YES":"NO")<<'\n';

        if(objectives[i] &&
           i!=OBJ_MISSION_WON &&
           i!=OBJ_MISSION_FAILED){

            completed++;
        }
    }

    // Final-state audit

    file<<"\nSESSION AUDIT (FINAL STATE)\n";

    file<<"Objective flags completed (excluding outcome): "
        <<completed<<" / "<<NUM_OBJECTIVES-2<<endl;

    file<<"Energy depleted: "
        <<(remainingEnergy==0?"YES":"NO")<<endl;

    file<<"Time depleted: "
        <<(remainingTime==0?"YES":"NO")<<endl;

    // Close file
    file.close();

    if(file.fail())
    {

        cerr<<"Could not finish writing summary file.\n";
    }
}