// Host.cc
#include <omnetpp.h>
#include "helpers.h"
#include <map>
#include <vector>
#include <cmath>
using namespace omnetpp;
using namespace std;

class Host : public cSimpleModule {
  private:
    string address;
    string department;
    bool ipAssigned = false;
    cMessage *activityTimer = nullptr;

    // Global sequence: {sendTime, srcHostName, dstIP, msgType}
    static const vector<tuple<double, string, string, string>> globalSequence;

    // Get host color based on department
    string getHostColor() {
        if (department == "HR") return "red";
        if (department == "Finance") return "blue";
        if (department == "IT") return "green";
        return "";
    }

    // Reset icon color
    void resetIconColor() {
        cDisplayString& disp = getParentModule()->getDisplayString();
        disp.setTagArg("i", 1, ""); // clear color
    }

    // Set icon color
    void setIconColor(const string& color) {
        cDisplayString& disp = getParentModule()->getDisplayString();
        disp.setTagArg("i", 1, color.c_str());
    }

  protected:
    void initialize() override {
        address = par("address").stringValue();
        department = par("department").stringValue();

        // DHCP Discover
        auto *discover = new cMessage("DHCP_DISCOVER", DHCP_DISCOVER);
        discover->addPar("requesterDept").setStringValue(department.c_str());
        discover->addPar("src").setStringValue("0.0.0.0");
        discover->addPar("dst").setStringValue("255.255.255.255");
        send(discover, "ppp$o");

        // Start activity checker
        activityTimer = new cMessage("activity");
        scheduleAt(simTime() + 1.0, activityTimer);
    }

    void handleMessage(cMessage *msg) override {
        if (!ipAssigned && msg->getKind() == DHCP_OFFER) {
            address = msg->par("ip").stringValue();
            ipAssigned = true;
            EV_INFO << "✅ Host " << address << " (" << department << ") assigned IP\n";
            delete msg;
            return;
        }

        if (msg == activityTimer) {
            checkAndSend();
            delete msg;
            return;
        }

        // Handle application messages
        if (ipAssigned) {
            if (msg->getKind() == DATA_REQUEST) {
                auto *resp = createMessage("response", DATA_RESPONSE,
                    address.c_str(), SRC(msg), department.c_str(), TYPE(msg), uniform(1000, 5000));
                send(resp, "ppp$o");
                EV_INFO << "📨 " << address << " replied to " << SRC(msg) << "\n";
                delete msg;
                return;
            }

            if (msg->getKind() == DATA_RESPONSE) {
                EV_INFO << "✅ " << address << " received response from " << SRC(msg) << "\n";
                resetIconColor(); // reset after receiving
                delete msg;
                return;
            }
        }

        delete msg;
    }

    void checkAndSend() {
        if (!ipAssigned) {
            scheduleAt(simTime() + 0.5, activityTimer);
            return;
        }

        string myName = getParentModule()->getFullName();
        double now = SIMTIME_DBL(simTime());

        for (const auto& [t, srcName, dstIP, msgType] : globalSequence) {
            if (fabs(now - t) < 0.5) { // ±0.5s window
                if (myName == srcName) {
                    // Send message
                    auto *msg = createMessage("request", DATA_REQUEST,
                        address.c_str(), dstIP.c_str(), department.c_str(), msgType.c_str(), uniform(500, 2000));
                    send(msg, "ppp$o");

                    // Set host color
                    setIconColor(getHostColor());

                    EV_INFO << "📤 [" << t << "s] " << address << " (" << department << ") ➜ "
                            << dstIP << " : " << msgType << "\n";

                    // Schedule color reset after 2s
                    cMessage *resetMsg = new cMessage("reset_color");
                    scheduleAt(simTime() + 2.0, resetMsg);
                    return;
                }
            }
        }

        // Keep checking
        scheduleAt(simTime() + 0.5, activityTimer);
    }

    // Handle self-messages (including color reset)
    void handleMessageWhenUp(cMessage *msg) override {
        if (strcmp(msg->getName(), "reset_color") == 0) {
            resetIconColor();
            delete msg;
            return;
        }
        // Fallback to normal handler
        handleMessage(msg);
    }

    void finish() override {
        if (activityTimer) cancelAndDelete(activityTimer);
    }
};

// Global sequence: {time, srcHostName, dstIP, msgType}
const vector<tuple<double, string, string, string>> Host::globalSequence = {
    {5.0,  "hrHost1", "192.16.2.10", "report"},    // HR → Finance
    {15.0, "hrHost1", "192.16.3.11", "ticket"},    // HR → IT
    {25.0, "finHost1", "192.16.1.11", "payroll"},  // Finance → HR
    {35.0, "finHost2", "192.16.3.10", "meeting"},  // Finance → IT
    {45.0, "itHost1", "192.16.1.10", "document"},  // IT → HR
    {55.0, "itHost2", "192.16.2.11", "report"}     // IT → Finance
};
