// helpers.h
#ifndef MODULES_HELPERS_H_
#define MODULES_HELPERS_H_

#include <omnetpp.h>
#include <map>
#include <sstream>
using namespace omnetpp;
using namespace std;

enum {
    DATA_REQUEST = 1,
    DATA_RESPONSE = 2,
    DHCP_DISCOVER = 3,
    DHCP_OFFER = 4
};

static cMessage* createMessage(const char* name, int kind, const char* src, const char* dst,
                               const char* dept, const char* type, long size) {
    auto *m = new cMessage(name, kind);
    m->addPar("src").setStringValue(src);
    m->addPar("dst").setStringValue(dst);
    m->addPar("department").setStringValue(dept);
    m->addPar("type").setStringValue(type);
    m->addPar("size").setLongValue(size);
    return m;
}

static inline const char* SRC(cMessage* m) { return m->par("src").stringValue(); }
static inline const char* DST(cMessage* m) { return m->par("dst").stringValue(); }
static inline const char* DEPT(cMessage* m) { return m->par("department").stringValue(); }
static inline const char* TYPE(cMessage* m) { return m->par("type").stringValue(); }
static inline long MSG_SIZE(cMessage* m) { return m->par("size").longValue(); }

#endif /* MODULES_HELPERS_H_ */
