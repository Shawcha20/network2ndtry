#include <omnetpp.h>
#include "helpers.h"
#include <map>
#include <sstream>
#include <string>
using namespace omnetpp;
using namespace std;

class Router : public cSimpleModule {
  private:
    map<string, int> rt;  // destination subnet -> output gate index
    string address;      // router's IP address
  protected:
    void initialize() override {
        address = par("address").stringValue();
        const char* s = par("routes").stringValue();
        stringstream ss(s ? s : "");
        string item;
        while (getline(ss, item, ',')) {
            if (item.empty()) continue;
            string subnet;
            int gate;
            size_t pos = item.find(':');
            if (pos != string::npos) {
                subnet = item.substr(0, pos);
                gate = stoi(item.substr(pos + 1));
                rt[subnet] = gate;
            }
        }
    }

    void handleMessage(cMessage *msg) override {
        string dst = msg->par("dst").stringValue();
        
        // Extract subnet from destination IP (first three octets)
        size_t lastDot = dst.find_last_of('.');
        string subnet = dst.substr(0, lastDot) + ".0";
        
        // Find route
        auto it = rt.find(subnet);
        if (it != rt.end()) {
            int g = it->second;
            if (g >= 0 && g < gateSize("pppg")) {
                // Simulate random packet drops (0.1% chance)
                if (uniform(0, 1) > 0.001) {
                    // Add routing delay
                    simtime_t delay = exponential(0.1e-3); // 0.1ms average delay
                    sendDelayed(msg, delay, "pppg$o", g);
                    return;
                } else {
                    EV << "Router " << address << " dropping packet to " << dst << "\n";
                }
            }
        }
        
        // If no route found or packet dropped, delete the message
        delete msg;
    }
};

Define_Module(Router);

