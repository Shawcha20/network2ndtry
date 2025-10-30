// Switch.cc
#include <omnetpp.h>
#include "helpers.h"
#include <map>
using namespace omnetpp;
using namespace std;

class Switch : public cSimpleModule {
  private:
    map<string, int> forwardingTable;  // Using IP-like node ID -> port

  protected:
    void initialize() override {
        EV_INFO << "Switch initialized\n";
    }

    void handleMessage(cMessage *msg) override {
        // Check if message has src parameter
        if (!msg->hasPar("src")) {
            // It's a DHCP message — flood it
            int n = gateSize("pppg");
            for (int i = 0; i < n; i++) {
                if (i != msg->getArrivalGate()->getIndex()) {
                    send(msg->dup(), "pppg$o", i);
                }
            }
            delete msg;
            EV_INFO << "Switch flooding DHCP message\n";
            return;
        }

        string srcAddr = SRC(msg);
        int arrivalPort = msg->getArrivalGate()->getIndex();

        // Learn source address
        if (forwardingTable.find(srcAddr) == forwardingTable.end()) {
            forwardingTable[srcAddr] = arrivalPort;
            EV_INFO << "Switch learned: " << srcAddr << " -> port " << arrivalPort << "\n";
        }

        string destAddr = DST(msg);
        auto it = forwardingTable.find(destAddr);

        if (it != forwardingTable.end() && it->second != arrivalPort) {
            send(msg, "pppg$o", it->second);
            EV_INFO << "Switch forwarding to known port " << it->second << "\n";
        } else {
            // Unknown destination or same port - flood
            int n = gateSize("pppg");
            for (int i = 0; i < n; i++) {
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
