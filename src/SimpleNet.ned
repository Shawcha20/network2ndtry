package simple_dns_http;

channel P2P extends ned.DatarateChannel
{
    datarate = 100Mbps;
    delay = 0.2ms;
    per = 0.01; // 1% packet error rate for realism
}

simple Router
{
    parameters:
        string routes = default("");   // routing table entries
        string address = default(""); // router's IP address
        @display("i=device/router");
    gates:
        inout pppg[];  // variable size for flexible connections
}

simple Host
{
    parameters:
        string address;  // IP address
        string department;  // HR, Finance, or IT
        double messageInterval @unit(s) = default(exponential(5s));
        @display("i=device/laptop");
    gates:
        inout ppp;
}

simple Switch
{
    parameters:
        @display("i=device/switch");
    gates:
        inout pppg[];  // variable size for hosts
}

network CompanyNet
{
    submodules:
        hqRouter: Router {
            parameters:
                address = "192.16.0.1";
                routes = "192.16.1.0:0,192.16.2.0:1,192.16.3.0:2";
                @display("p=300,200");
        }
        
        hrRouter: Router {
            parameters:
                address = "192.16.1.1";
                routes = "192.16.0.1:2,192.16.2.0:0,192.16.3.0:1";
                @display("p=100,100");
        }
        hrSwitch: Switch {
            @display("p=100,200");
        }
        hrHost1: Host {
            parameters:
                address = "192.16.1.10";
                department = "HR";
                @display("p=50,300");
        }
        hrHost2: Host {
            parameters:
                address = "192.16.1.11";
                department = "HR";
                @display("p=150,300");
        }
        
        finRouter: Router {
            parameters:
                address = "192.16.2.1";
                routes = "192.16.0.1:2,192.16.1.0:0,192.16.3.0:1";
                @display("p=300,100");
        }
        finSwitch: Switch {
            @display("p=300,300");
        }
        finHost1: Host {
            parameters:
                address = "192.16.2.10";
                department = "Finance";
                @display("p=250,400");
        }
        finHost2: Host {
            parameters:
                address = "192.16.2.11";
                department = "Finance";
                @display("p=350,400");
        }
        
        itRouter: Router {
            parameters:
                address = "192.16.3.1";
                routes = "192.16.0.1:2,192.16.1.0:0,192.16.2.0:1";
                @display("p=500,100");
        }
        itSwitch: Switch {
            @display("p=500,200");
        }
        itHost1: Host {
            parameters:
                address = "192.16.3.10";
                department = "IT";
                @display("p=450,300");
        }
        itHost2: Host {
            parameters:
                address = "192.16.3.11";
                department = "IT";
                @display("p=550,300");
        }
    
    connections:
        // Connect department routers to HQ router
        hrRouter.pppg++ <--> P2P <--> hqRouter.pppg++;
        finRouter.pppg++ <--> P2P <--> hqRouter.pppg++;
        itRouter.pppg++ <--> P2P <--> hqRouter.pppg++;
        
        // Connect switches to department routers
        hrSwitch.pppg++ <--> P2P <--> hrRouter.pppg++;
        finSwitch.pppg++ <--> P2P <--> finRouter.pppg++;
        itSwitch.pppg++ <--> P2P <--> itRouter.pppg++;
        
        // Connect hosts to their department switches
        hrHost1.ppp <--> P2P <--> hrSwitch.pppg++;
        hrHost2.ppp <--> P2P <--> hrSwitch.pppg++;
        finHost1.ppp <--> P2P <--> finSwitch.pppg++;
        finHost2.ppp <--> P2P <--> finSwitch.pppg++;
        itHost1.ppp <--> P2P <--> itSwitch.pppg++;
        itHost2.ppp <--> P2P <--> itSwitch.pppg++;
}

