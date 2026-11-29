#include "level.h"
#include "util.h"
#include<iostream>
#include<fstream>
using namespace std;

// Modular implementation using primitive arrays for map parsing and verification

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
                     {

    if(filename==nullptr)
    {
        return false;
    }

    ifstream file(filename);

    if(!file)
    {
        return false;
    }

    // Initialize arrays
    for(int f=0;f<NUM_FLOORS;f++)
    {

        for(int c=0;c<ROOMS_PER_FLOOR-1;c++)
        {
            horizontalConn[f][c]=CONN_NONE;
        }

        for(int r=0;r<ROOMS_PER_FLOOR;r++)
        {

            entityCounts[f][r]=0;

            for(int e=0;e<MAX_ENTITIES_PER_ROOM;e++)
            {
                roomEntities[f][r][e]=ENT_NONE;
            }
        }
    }

    char line[MAX_LINE_LEN];
    bool loaded[NUM_FLOORS]={false};
    int floorsLoaded=0;

    const char validEntities[]="<)\\4*~;(!%$27^@&";

    // Read the building file
    while(floorsLoaded<NUM_FLOORS &&
          file.getline(line,MAX_LINE_LEN))
          {

        int length=0;

        while(line[length]!='\0')
        {
            length++;
        }

        // Identify room-name lines
        if(length<57 || line[10]!='F' || line[12]!='-' || line[13]!='R')
           {
            continue;
           }

        // Convert floor number into index
        int f=line[11]-'1';

        if(f<0 || f>=NUM_FLOORS || loaded[f])
        {
            return false;
        }

        // Validatation of all room names
        for(int r=0;r<ROOMS_PER_FLOOR;r++)
        {

            int p=10+12*r;

            if(line[p]!='F' || line[p+1]!='1'+f || line[p+2]!='-' || line[p+3]!='R' || line[p+4]!='1'+r)
               {
                  return false;
               }
        }

        // Extracting horizontal connections
        for(int c=0;c<ROOMS_PER_FLOOR-1;c++)
        {

            int p=20+12*c;

            char connection=line[p];

            // Handling Lift 1 marker
            if(line[p-1] == 'L' && connection == '1' && c==1 && (f==0 || f==1))
               {
                  connection=CONN_NONE;
              }

            // Validatation of connection symbol
            if(connection!=CONN_DOOR &&
               connection!=CONN_WINDOW &&
               connection!=CONN_LOCKED_DOOR &&
               connection!=CONN_SOLID_WALL &&
               connection!=CONN_NONE)
               {
                return false;
              }

            horizontalConn[f][c]=connection;
        }

        // Reading the entity line
        if(!file.getline(line,MAX_LINE_LEN))
        {
            return false;
        }

        length=0;

        while(line[length]!='\0')
        {
            length++;
        }

        if(length<57)
        {
            return false;
        }

        // Validatation of room boundaries
        for(int r=0;r<=ROOMS_PER_FLOOR;r++)
        {
            if(line[8+12*r]!='|')
            {
                return false;
            }
        }

        // Extracting room entities
        for(int r=0;r<ROOMS_PER_FLOOR;r++)
        {

            int left=8+12*r;

            for(int p=left+1;p<left+12;p++)
            {

                char symbol=line[p];

                if(symbol==' ')
                {
                    continue;
                }

                bool valid=false;

                for(int j=0;validEntities[j]!='\0';j++)
                {
                    if(symbol==validEntities[j])
                    {
                        valid=true;
                    }
                }

                if(!valid || entityCounts[f][r]>=MAX_ENTITIES_PER_ROOM)
                   {
                    return false;
                   }

                roomEntities[f][r][entityCounts[f][r]]=symbol;

                entityCounts[f][r]++;
            }
        }

        loaded[f]=true;
        floorsLoaded++;
    }

    // Ensuring thar all floors are loaded
    if(floorsLoaded!=NUM_FLOORS)
    {
        return false;
    }

    // Counting Energy Packs in F1-R4
    int packs=0;

    for(int e=0;e<entityCounts[0][3];e++)
    {
        if(roomEntities[0][3][e]==ENT_ENERGY_PACK)
        {
            packs++;
        }
    }

    // One map marker represents two Energy Packs
    if(packs==1)
    {

        if(entityCounts[0][3]>=MAX_ENTITIES_PER_ROOM)
        {
            return false;
        }

        roomEntities[0][3][entityCounts[0][3]]=ENT_ENERGY_PACK;

        entityCounts[0][3]++;
    }

    file.close();

    return true;
}

// loading initial state

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)
                      {

    if(filename==nullptr)
    {
        return false;
    }

    ifstream file(filename);

    if(!file)
    {
        return false;
    }

    // Expected configuration fields
    const int FIELD_COUNT=17;

    const char keys[FIELD_COUNT][MAX_NAME_LEN]  =
    {
        "GAME_STATUS",
        "START_ROOM",
        "INITIAL_ENERGY",
        "INITIAL_TIME",
        "INITIAL_SCORE",
        "MAX_ENERGY",
        "MAX_TIME",
        "INITIAL_INVENTORY",
        "PASSENGER_RESCUED",
        "CAT_RESCUED",
        "CLUES_COLLECTED",
        "CABINET_UNLOCKED",
        "TRAIN_KEY_COLLECTED",
        "FUSE_INSTALLED",
        "LIFT_PASS_COLLECTED",
        "TRAIN_PREPARED",
        "PLAYER_AT_TRAIN"
    };

    // Expected text values
    const char expected[FIELD_COUNT][MAX_NAME_LEN] =
    {
        "NOT_STARTED",
        "PLAYER_SELECTS",
        "",
        "",
        "",
        "",
        "",
        "NONE",
        "NO",
        "NO",
        "NONE",
        "NO",
        "NO",
        "NO",
        "NO",
        "NO",
        "NO"
    };

    const int requiredNumbers[5] =
    {
        INITIAL_ENERGY,
        INITIAL_TIME,
        INITIAL_SCORE,
        MAX_ENERGY,
        MAX_TIME
    };

    int numbers[5]={0};

    bool seen[FIELD_COUNT]={false};

    char line[MAX_LINE_LEN];

    // Reading configuration file
    while(file.getline(line,MAX_LINE_LEN))
    {

        trimWhitespace(line);

        // Skipping empty lines
        if(line[0]=='\0'){
            continue;
        }

        // Finding colon
        int colon=0;

        while(line[colon]!='\0' && line[colon]!=':'){
            colon++;
        }

        if(line[colon]!=':'){
            return false;
        }

        // Separatating key and value
        line[colon]='\0';

        char* value=&line[colon+1];

        trimWhitespace(line);
        trimWhitespace(value);

        // Identifying the key
        int index=-1;

        for(int i=0;i<FIELD_COUNT;i++){

            if(stringEquals(line,keys[i])){
                index=i;
                break;
            }
        }

        // Rejecting unknown or duplicate fields
        if(index==-1 || seen[index]){
            return false;
        }

        // Processing numerical values
        if(index>=2 && index<=6){

            if(value[0]=='\0'){
                return false;
            }

            int number=0;

            for(int i=0;value[i]!='\0';i++){

                if(value[i]<'0' || value[i]>'9'){
                    return false;
                }

                number=number*10+(value[i]-'0');

                if(number>100){
                    return false;
                }
            }

            if(number!=requiredNumbers[index-2]){
                return false;
            }

            numbers[index-2]=number;
        }
        else{

            // Validatation text values
            if(!stringEquals(value,expected[index])){
                return false;
            }
        }

        seen[index]=true;
    }

    // Checking file reading errors
    if(file.bad() || !file.eof()){
        return false;
    }

    // Checking missing fields
    for(int i=0;i<FIELD_COUNT;i++){

        if(seen[i]==false){
            return false;
        }
    }

    // Initializing player location
    playerFloor=1;
    playerRoom=1;

    // Initializing resources
    energy=numbers[0];
    time=numbers[1];
    score=numbers[2];

    // Initializing inventory
    inventoryCount=0;

    for(int i=0;i<MAX_INVENTORY_CAPACITY;i++){
        inventory[i]=ENT_NONE;
    }

    // Initializing objectives
    for(int i=0;i<NUM_OBJECTIVES;i++){
        objectives[i]=false;
    }

    // Initializing emergency trips
    emergencyTripsLeft=0;

    file.close();

    return true;
}

// validation of starting room

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1])
                          {

    // Validatation of floor and room numbers
    if(startFloor<1 || startFloor>NUM_FLOORS || startRoom<1 || startRoom>ROOMS_PER_FLOOR || horizontalConn==nullptr)
       {
            return false;
       }

    // Initializing reachable rooms
    bool reachable[NUM_FLOORS][ROOMS_PER_FLOOR]={false};

    reachable[startFloor-1][startRoom-1]=true;

    const int stairs[3][2] =
    {
        {0,1},
        {1,2},
        {3,4}
    };

    for(int pass=0;pass<TOTAL_ROOMS;pass++)
    {

        // Checking access to Master Key
        bool masterKey=reachable[0][1];

        // Checking possible access to Lift 2
        bool lift2Access=reachable[3][1] ||
                         (reachable[2][1] && reachable[2][3]);

        // Checking horizontal connections
        for(int f=0;f<NUM_FLOORS;f++)
        {

            for(int r=0;r<ROOMS_PER_FLOOR-1;r++)
            {

                char conn=horizontalConn[f][r];

                if(conn==CONN_DOOR ||
                   conn==CONN_WINDOW ||
                   (conn==CONN_LOCKED_DOOR && masterKey))
                   {

                    if(reachable[f][r] || reachable[f][r+1])
                    {

                        reachable[f][r]=true;
                        reachable[f][r+1]=true;
                    }
                }
            }
        }

        // Checking staircases
        for(int i=0;i<3;i++)
        {

            int a=stairs[i][0];
            int b=stairs[i][1];

            if(reachable[a][0] || reachable[b][0])
            {

                reachable[a][0]=true;
                reachable[b][0]=true;
            }
        }

        // Checking Lift 1
        if(reachable[0][1] || reachable[0][2] ||
           reachable[1][1] || reachable[1][2])
           {

            for(int f=0;f<2;f++)
            {

                for(int r=1;r<=2;r++)
                {

                    reachable[f][r]=true;
                }
            }
        }

        // Checking for Lift 2
        if(lift2Access &&
           (reachable[1][3] ||
            reachable[3][3] ||
            reachable[4][3]))
            {

            reachable[1][3]=true;
            reachable[3][3]=true;
            reachable[4][3]=true;
           }
    }

    // Checking whether all rooms are reachable
    for(int f=0;f<NUM_FLOORS;f++)
    {

        for(int r=0;r<ROOMS_PER_FLOOR;r++)
        {

            if(!reachable[f][r])
            {
                return false;
            }
        }
    }

    return true;
}


// getting entity names

const char* getEntityName(char entitySymbol)
{

    switch(entitySymbol)
    {

        case ENT_NONE:
            return "No Entity";

        case ENT_MASTER_KEY:
            return "Master Key";

        case ENT_ENERGY_PACK:
            return "Energy Pack";

        case ENT_EMERGENCY_TOOLKIT:
            return "Emergency Toolkit";

        case ENT_CLUE_4:
            return "Clue Digit 4";

        case ENT_FUSE:
            return "Fuse";

        case ENT_CAT:
            return "Cat";

        case ENT_CONTROL_PANEL:
            return "Control Panel";

        case ENT_LIFT_PASS:
            return "Lift Pass";

        case ENT_PASSENGER:
            return "Injured Passenger";

        case ENT_MEDICAL_KIT:
            return "Medical Kit";

        case ENT_EMERGENCY_CARD:
            return "Emergency Access Card";

        case ENT_CLUE_2:
            return "Clue Digit 2";

        case ENT_CLUE_7:
            return "Clue Digit 7";

        case ENT_CABINET_TRAIN_KEY:
            return "Cabinet / Train Key";

        case ENT_CAT_CARRIER:
            return "Cat Carrier";

        case ENT_OBSERVATION_TOKEN:
            return "Observation Token";

        default:
            return "Unknown Entity";
    }
}