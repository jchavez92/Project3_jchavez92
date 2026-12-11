#include <iostream>
#include <string>
#include <vector>
#include "acequia_manager.h"
#include "gate_controller.h"

struct ResidentGate //struct to link each resident to their turnout gate
{
    std::string resName; //resident name
    std::string gateName; //turnout gate name
};

// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
double getWaterLeft(const WaterManager& manager, const std::string& resName) //function to get remaining water needed for a resident
{
    const std::vector<Resident*>& residents = manager.getResidents(); //get list of residents
    for (size_t i = 0; i < residents.size(); i++) //loop through all residents
    {
        if (residents[i] != nullptr && residents[i]->getName() == resName) //check for matching resident name
        {
            double waterLeft = residents[i]->getDemand() - residents[i]->getReceived(); //calculate water still needed
            if (waterLeft < 0.0) //check if value went negative
            { waterLeft = 0.0; } //set negative value to zero
            return waterLeft; //return remaining water needed
        }
    }
    return 0.0; //return zero if resident not found
}
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void adjustTurnout(GateController* ctrl, const std::string& gateName, double waterLeft, double fastOpen, double slowOpen, double slowThreshold) //function to set turnout opening based on water left
{
    if (waterLeft <= 0.0) //check if resident has enough water
    { ctrl->closeGate(gateName); } //close turnout gate
    else if (waterLeft <= slowThreshold) //check if resident is close to target
    { ctrl->setOpening(gateName, slowOpen); } //lower turnout opening near target
    else //resident still needs a lot of water
    { ctrl->setOpening(gateName, fastOpen); } //open turnout for normal filling
}
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void solveProblems(WaterManager& manager) //main function to control check gates and turnouts
{
    GateController* ctrl = manager.getController(); //get pointer to gate controller
    if (ctrl == nullptr) //check if controller is null
    { return; } //exit if no controller

    double fastOpen = 0.85; //normal turnout opening while filling
    double slowOpen = 0.45; //smaller turnout opening when close to target
    double slowThreshold = 20.0; //water left threshold to slow down flow

    double chk1Hold = 0.25; //CHK-1 hold setting while Reach 1 fills
    double chk1Open = 0.85; //CHK-1 opening after Reach 1 is done
    double chk2Hold = 0.30; //CHK-2 hold setting while upstream fills
    double chk2Open = 0.65; //CHK-2 opening for Reach 3 to avoid overflow

    ResidentGate gateList[6] = { //array of resident and turnout gate pairs
        {"Res_1A", "TO-1A"}, //Reach 1 resident A
        {"Res_1B", "TO-1B"}, //Reach 1 resident B
        {"Res_1C", "TO-1C"}, //Reach 1 resident C
        {"Res_2A", "TO-2A"}, //Reach 2 resident A
        {"Res_2B", "TO-2B"}, //Reach 2 resident B
        {"Res_3A", "TO-3A"}  //Reach 3 resident A
    };

    while (!manager.allResidentsSatisfied() && manager.hasStepsRemaining()) //loop until all residents satisfied or max steps reached
    {
        int step = manager.getStepCount(); //get current simulation step

        double waterLeft[6]; //array to store water left for each resident
        for (int i = 0; i < 6; i++) //loop through all 6 residents
        {
            waterLeft[i] = getWaterLeft(manager, gateList[i].resName); //get water left for current resident
            adjustTurnout(ctrl, gateList[i].gateName, waterLeft[i], fastOpen, slowOpen, slowThreshold); //update turnout gate opening
        }

        bool reach1Done = (waterLeft[0] <= 0.0 && waterLeft[1] <= 0.0 && waterLeft[2] <= 0.0); //check if Reach 1 residents are done
        bool reach2Done = (waterLeft[3] <= 0.0 && waterLeft[4] <= 0.0); //check if Reach 2 residents are done

        if (reach1Done) //check if Reach 1 is finished
        { ctrl->setOpening("CHK-1", chk1Open); } //open CHK-1 to fill Reach 2
        else //Reach 1 still needs water
        { ctrl->setOpening("CHK-1", chk1Hold); } //keep CHK-1 low while Reach 1 fills

        if (reach1Done && reach2Done) //check if Reach 1 and Reach 2 are finished
        { ctrl->setOpening("CHK-2", chk2Open); } //open CHK-2 to fill Reach 3
        else //upstream reaches still need water
        { ctrl->setOpening("CHK-2", chk2Hold); } //keep CHK-2 low while upstream fills

        std::cout << "Step: " << step << std::endl; //print current step
        manager.printNetworkReport(); //print canal and resident status

        manager.step(); //advance simulation by one step
    }
}