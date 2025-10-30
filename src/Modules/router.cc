// Router.cc
#include <omnetpp.h>
#include "helpers.h"
#include <map>
#include <sstream>
#include <string>
#include <vector>
using namespace omnetpp;
using namespace std;

class DHCPServer : public cSimpleModule {
  private:
    string department;
    vector<string> ipPool;
    int nextIndex = 0;

  protected:
    void initialize() override {
        department = par("department").stringValue();
        string base = "192.16.";
        if (department == "HR") base += "1.";
        else if (department == "Finance") base += "2.";
        else if (department == "IT") base += "3.";
        else base = "192.16.0.";

        for (int i = 10; i <= 19; i++) {
            ipPool.push_back(base + to_string(i));
        }

        EV_INFO << "DHCP Server for " << department << " initialized with pool: "
                << ipPool[0] << " - " << ipPool.back() << "\n";
    }

    void handleMessage(cMessage *msg) override {
        if (msg->getKind() != DHCP_DISCOVER) {
            delete msg;
            return;
        }

        string reqDept = msg->par("requesterDept").stringValue();
        if (reqDept != department) {
            EV_WARN << "DHCP: Ignoring request from wrong department (" << reqDept << ")\n";
            delete msg;
            return;
        }

        if (nextIndex >= (int)ipPool.size()) {
            EV_ERROR << "DHCP: No more IPs available for " << department << "\n";
            delete msg;
            return;
        }

        string assignedIP = ipPool[nextIndex++];
        EV_INFO << "DHCP: Assigning " << assignedIP << " to host in " << department << "\n";

        auto *offer = new cMessage("DHCP_OFFER", DHCP_OFFER);
        offer->addPar("ip").setStringValue(assignedIP.c_str());
        offer->addPar("src").setStringValue("0.0.0.0");  // DHCP server has no fixed IP yet
        offer->addPar("dst").setStringValue("255.255.255.255"); // Broadcast back
        send(offer, "ppp$o");

        delete msg;
    }
};

Define_Module(DHCPServer);

class Router : public cSimpleModule {
  private:
    map<string, int> rt;
    string address;

  protected:
    void initialize() override {
        address = par("address").stringValue();
        const char* s = par("routes").stringValue();
        stringstream ss(s ? s : "");
        string item;
        while (getline(ss, item, ',')) {
            if (item.empty()) continue;
            size_t pos = item.find(':');
            if (pos != string::npos) {
                string key = item.substr(0, pos);
                int gate = stoi(item.substr(pos + 1));
                rt[key] = gate;
            }
        }
    }

    void handleMessage(cMessage *msg) override {
        string dst = DST(msg);

        size_t lastDot = dst.find_last_of('.');
        string subnet = (lastDot != string::npos) ? dst.substr(0, lastDot) + ".0" : dst;

        auto it = rt.find(subnet);
        if (it == rt.end()) {
            it = rt.find("default");
        }

        if (it != rt.end()) {
            int g = it->second;
            if (g >= 0 && g < gateSize("pppg")) {
                if (uniform(0, 1) > 0.001) {
                    simtime_t delay = exponential(0.1e-3);
                    sendDelayed(msg, delay, "pppg$o", g);
                    return;
                } else {
                    EV << "Router " << address << " dropping packet to " << dst << "\n";
                }
            }
        }

        delete msg;
    }
};

Define_Module(Router);
