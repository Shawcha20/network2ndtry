
#include <omnetpp.h>
#include "helpers.h"
#include <map>
using namespace omnetpp;
using namespace std;

class Switch : public cSimpleModule {
  private:
    map<string, int> macTable;  // IP address -> port mapping
    
  protected:
    void initialize() override {
        EV_INFO << "Switch initialized\n";
    }

    void handleMessage(cMessage *msg) override {
        string srcAddr = SRC(msg);
        int arrivalPort = msg->getArrivalGate()->getIndex();
        
        // Learn source address
        if (macTable.find(srcAddr) == macTable.end()) {
            macTable[srcAddr] = arrivalPort;
            EV_INFO << "Switch learned: " << srcAddr << " -> port " << arrivalPort << "\n";
        }
        
        // Forward message
        string destAddr = DST(msg);
        auto it = macTable.find(destAddr);
        
        if (it != macTable.end() && it->second != arrivalPort) {
            // Known destination - forward to specific port
            send(msg, "pppg$o", it->second);
            EV_INFO << "Switch forwarding to known port " << it->second << "\n";
        } else {
            // Unknown destination or same port - flood
            for (int i = 0; i < gateSize("pppg"); i++) {
                if (i != arrivalPort) {
                    send(msg->dup(), "pppg$o", i);
                }
            }
            delete msg;
            EV_INFO << "Switch flooding message\n";
        }
    }
};
Define_Module(Switch);



