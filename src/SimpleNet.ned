// SimpleNet.ned
package simple_dns_http;

channel P2P extends ned.DatarateChannel
{
    datarate = 100Mbps;
    delay = 0.2ms;
    per = 0.01;
}

simple Router
{
    parameters:
        string routes = default("");
        string address = default("");
        @display("i=device/router");
    gates:
        inout pppg[];
}

simple Host
{
    parameters:
        string address = default("0.0.0.0");
        string department;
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
        inout pppg[];
}

simple DHCPServer
{
    parameters:
        string department;
        @display("i=device/server");
    gates:
        inout ppp;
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
                routes = "192.16.1.0:2,default:0";
                @display("p=100,100");
        }
        hrDHCPServer: DHCPServer {
            parameters:
                department = "HR";
                @display("p=100,150");
        }
        hrSwitch: Switch {
            @display("p=100,250");
        }
        hrHost1: Host {
            parameters:
                department = "HR";
                @display("p=50,350");
        }
        hrHost2: Host {
            parameters:
                department = "HR";
                @display("p=150,350");
        }

        finRouter: Router {
            parameters:
                address = "192.16.2.1";
                routes = "192.16.2.0:2,default:0";
                @display("p=300,100");
        }
        finDHCPServer: DHCPServer {
            parameters:
                department = "Finance";
                @display("p=300,150");
        }
        finSwitch: Switch {
            @display("p=300,250");
        }
        finHost1: Host {
            parameters:
                department = "Finance";
                @display("p=250,350");
        }
        finHost2: Host {
            parameters:
                department = "Finance";
                @display("p=350,350");
        }

        itRouter: Router {
            parameters:
                address = "192.16.3.1";
                routes = "192.16.3.0:2,default:0";
                @display("p=500,100");
        }
        itDHCPServer: DHCPServer {
            parameters:
                department = "IT";
                @display("p=500,150");
        }
        itSwitch: Switch {
            @display("p=500,250");
        }
        itHost1: Host {
            parameters:
                department = "IT";
                @display("p=450,350");
        }
        itHost2: Host {
            parameters:
                department = "IT";
                @display("p=550,350");
        }

    connections:
        hrRouter.pppg++ <--> P2P <--> hqRouter.pppg++;
        finRouter.pppg++ <--> P2P <--> hqRouter.pppg++;
        itRouter.pppg++ <--> P2P <--> hqRouter.pppg++;

        hrDHCPServer.ppp <--> P2P <--> hrRouter.pppg++;
        hrSwitch.pppg++ <--> P2P <--> hrRouter.pppg++;
        hrHost1.ppp <--> P2P <--> hrSwitch.pppg++;
        hrHost2.ppp <--> P2P <--> hrSwitch.pppg++;

        finDHCPServer.ppp <--> P2P <--> finRouter.pppg++;
        finSwitch.pppg++ <--> P2P <--> finRouter.pppg++;
        finHost1.ppp <--> P2P <--> finSwitch.pppg++;
        finHost2.ppp <--> P2P <--> finSwitch.pppg++;

        itDHCPServer.ppp <--> P2P <--> itRouter.pppg++;
        itSwitch.pppg++ <--> P2P <--> itRouter.pppg++;
        itHost1.ppp <--> P2P <--> itSwitch.pppg++;
        itHost2.ppp <--> P2P <--> itSwitch.pppg++;
}