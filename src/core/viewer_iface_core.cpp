#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include<iostream>

using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

void renderDashboard(int playerFloor, int playerRoom,
                     int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY],
                     int inventoryCount, int emergencyTripsLeft)
                     {

    printHeader("THE LAST TRAIN - DASHBOARD");

    // Validate input
    if(playerFloor<1 || playerFloor>NUM_FLOORS ||
       playerRoom<1 || playerRoom>ROOMS_PER_FLOOR ||
       inventory==nullptr || inventoryCount<0 ||
       inventoryCount>MAX_INVENTORY_CAPACITY)
       {

        cout<<"Invalid dashboard data.\n";
        return;
    }

    // Player information
    cout<<"Location: F"<<playerFloor<<"-R"<<playerRoom<<'\n';

    cout<<"Energy: "<<energy<<" / "<<MAX_ENERGY<<'\n';

    cout<<"Time: "<<time<<" / "<<MAX_TIME<<'\n';

    cout<<"Score: "<<score<<" / 520\n";

    cout<<"Emergency trips left: "<<emergencyTripsLeft<<'\n';

    // Inventory
    cout<<"\nInventory ("<<inventoryCount
        <<"/"<<MAX_INVENTORY_CAPACITY<<"):\n";

    if(inventoryCount==0)
    {
        cout<<"Empty\n";
    }
    else
    {
        for(int i=0;i<inventoryCount;i++)
        {

            cout<<inventory[i]<<" - " <<getEntityName(inventory[i])<<'\n';
        }
    }
}

// room details

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
                       {

    // Validate input
    if(floor<1 || floor>NUM_FLOORS ||
       room<1 || room>ROOMS_PER_FLOOR ||
       roomEntities==nullptr || entityCount<0 ||
       entityCount>MAX_ENTITIES_PER_ROOM)
       {

        cout<<"Invalid room data.\n";
        return;
    }

    // Room names
    const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] = 
    {
        {"Entrance Lobby","Reception","Waiting Area","Utility Room"},
        {"Lounge","Archive","Lab","Meeting Room"},
        {"Stairwell Annex","Security Vestibule","Animal Room","Control Room"},
        {"First Aid Station","Medical Room","Maintenance Corridor","Office"},
        {"Security Room","Train Boarding Platform","Storage Room","Observation Deck"}
    };

    printHeader("ROOM INSPECTION");

    // Display room information
    cout<<"Room: F"<<floor<<"-R"<<room<<'\n';

    cout<<"Name: "<<roomNames[floor-1][room-1]<<'\n';

    // Check empty room
    if(entityCount==0)
    {

        cout<<"No entities in this room.\n";
        return;
    }

    // Display room entities
    cout<<"Entities:\n";

    for(int i=0;i<entityCount;i++)
    {

        char symbol=roomEntities[floor-1][room-1][i];

        cout<<symbol<<" - "<<getEntityName(symbol)<<'\n';
    }
}

// ASCII Building Map

void renderAsciiBuilding(int playerFloor, int playerRoom)
{

    // Validate player location
    if(playerFloor<1 || playerFloor>NUM_FLOORS ||
       playerRoom<1 || playerRoom>ROOMS_PER_FLOOR)
       {

        cout<<"Invalid player location.\n";
        return;
    }

    // Fixed horizontal connections
    const char connections[NUM_FLOORS][ROOMS_PER_FLOOR-1] = 
    {
        {CONN_WINDOW,CONN_NONE,CONN_DOOR},
        {CONN_DOOR,CONN_NONE,CONN_DOOR},
        {CONN_LOCKED_DOOR,CONN_WINDOW,CONN_DOOR},
        {CONN_WINDOW,CONN_SOLID_WALL,CONN_DOOR},
        {CONN_DOOR,CONN_DOOR,CONN_WINDOW}
    };

    printHeader("BUILDING MAP");

    // Display floors from top to bottom
    for(int f=NUM_FLOORS;f>=1;f--){

        // Display rooms
        for(int r=1;r<=ROOMS_PER_FLOOR;r++)
        {

            cout<<"[F"<<f<<"-R"<<r;

            // Mark player location
            if(f==playerFloor && r==playerRoom)
            {

                cout<<" P]";
            }
            else
            {

                cout<<"  ]";
            }

            // Display horizontal connections
            if(r<ROOMS_PER_FLOOR)
            {

                cout<<" "<<connections[f-1][r-1]<<" ";
            }
        }

        cout<<'\n';
    }

    // Map legend
    cout<<"\nP = Player, D = Door, W = Window\n";
    cout<<"L = Locked door, # = Wall, blank = No horizontal passage\n";

    // Staircase connections
    cout<<"\nStairs:\n";
    cout<<"S1: F1-R1 <-> F2-R1\n";
    cout<<"S2: F2-R1 <-> F3-R1\n";
    cout<<"S3: F4-R1 <-> F5-R1\n";

    // Lift connections
    cout<<"\nLifts:\n";
    cout<<"L1: F1-R2/R3 <-> F2-R2/R3\n";
    cout<<"L2: F2-R4, F4-R4, F5-R4 (access requirements apply)\n";
}

// checking which objectives have been completed and which are still pending

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{

    // Validate input
    if(objectives==nullptr)
    {

        cout<<"Invalid objective data.\n";
        return;
    }

    // Objective names
    const char* names[NUM_OBJECTIVES] =
    {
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

    printHeader("OBJECTIVES CHECKLIST");

    // Display all objectives
    for(int i=0;i<NUM_OBJECTIVES;i++)
    {

        if(objectives[i]==true)
        {

            cout<<"[YES] ";
        }
        else
        {

            cout<<"[NO] ";
        }

        cout<<names[i]<<'\n';
    }
}