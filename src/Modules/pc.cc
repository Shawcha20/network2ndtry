#include <omnetpp.h>
#include "helpers.h"
#include <map>
#include <vector>
using namespace omnetpp;
using namespace std;

class Host : public cSimpleModule {
  private:
    string address;
    string department;
    cMessage *sendTimer = nullptr;
    vector<string> messageTypes = {"payroll", "ticket", "report", "meeting", "document"};

  protected:
    void initialize() override {
        address = par("address").stringValue();
        department = par("department").stringValue();
        
        // Start sending messages
        sendTimer = new cMessage("sendTimer");
        scheduleAt(simTime() + par("messageInterval").doubleValue(), sendTimer);
        
        EV_INFO << "Host " << address << " (" << department << ") initialized\n";
    }

    void handleMessage(cMessage *msg) override {
        if (msg->isSelfMessage()) {
            // Time to send a new message
            sendRandomMessage();
            // Schedule next sending time
            scheduleAt(simTime() + par("messageInterval").doubleValue(), msg);
            return;
        }

        // Handle incoming messages
        switch (msg->getKind()) {
            case DATA_REQUEST: {
                // Create and send response
                auto *response = createMessage(
                    "response",
                    DATA_RESPONSE,
                    address.c_str(),
                    SRC(msg),
                    department.c_str(),
                    TYPE(msg),
                    uniform(1000, 5000)  // Random response size
                );
                send(response, "ppp$o");
                EV_INFO << "Host " << address << " sent response to " << SRC(msg) << "\n";
                break;
            }
            case DATA_RESPONSE: {
                EV_INFO << "Host " << address << " received " << MSG_SIZE(msg) 
                       << " bytes response from " << SRC(msg) << " (" << DEPT(msg) 
                       << ") for " << TYPE(msg) << "\n";
                break;
            }
        }
        delete msg;
    }

    void sendRandomMessage() {
        // Select random destination department
        vector<string> depts = {"HR", "Finance", "IT"};
        string destDept;
        do {
            destDept = depts[intuniform(0, depts.size()-1)];
        } while (destDept == department);

        // Select random destination host in that department
        string destAddr = "192.16.";
        if (destDept == "HR") destAddr += "1.";
        else if (destDept == "Finance") destAddr += "2.";
        else destAddr += "3.";
        destAddr += to_string(10 + intuniform(0,1)); // Host number (10 or 11)

        // Select random message type
        string msgType = messageTypes[intuniform(0, messageTypes.size()-1)];

        // Create and send message
        auto *msg = createMessage(
            "request",
            DATA_REQUEST,
            address.c_str(),
            destAddr.c_str(),
            department.c_str(),
            msgType.c_str(),
            uniform(500, 2000)  // Random request size
        );
        send(msg, "ppp$o");
        EV_INFO << "Host " << address << " sent " << msgType << " request to " << destAddr << "\n";
    }

    void finish() override {
        cancelAndDelete(sendTimer);
        sendTimer = nullptr;
    }
};
Define_Module(Host);

