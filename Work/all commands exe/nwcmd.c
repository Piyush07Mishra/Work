=========================================================

EXPERIMENT NO. 1
TITLE: Study and Implement Various Networking Commands
       on Terminal

AIM:
To study and execute Linux networking commands for
network configuration, connectivity testing, DNS lookup,
routing, and network traffic monitoring.

OPERATING SYSTEM: Ubuntu Linux
=========================================================


1. ifconfig
------------

COMMAND:
ifconfig

ALTERNATIVE:
ip addr

OBSERVATION:
Displays network interfaces, IP addresses, MAC addresses,
and interface status.

If ifconfig is not installed:
sudo apt install net-tools


2. ip
------

COMMAND:
ip a

OTHER COMMANDS:
ip route
ip link

OBSERVATION:
Displays network interfaces, IP addresses, link status,
and routing information.


3. traceroute
-------------

COMMAND:
traceroute google.com

WITHOUT DNS LOOKUP:
traceroute -n google.com

OBSERVATION:
Displays the network hops between the local system and
the destination, along with approximate response times.

IF NOT INSTALLED:
sudo apt install traceroute


4. tracepath
------------

COMMAND:
tracepath google.com

OBSERVATION:
Traces the route toward the destination and displays
information about hops and network delays.

IF NOT INSTALLED:
sudo apt install iputils-tracepath


5. ping
-------

COMMAND:
ping -c 4 google.com

LOCALHOST TEST:
ping -c 4 127.0.0.1

OBSERVATION:
Checks connectivity using ICMP echo requests and replies.
Displays packet loss and response time.

NOTE:
-c 4 sends four requests and then stops.


6. netstat
----------

COMMAND:
netstat -an

SHOW ROUTING TABLE:
netstat -rn

SHOW TCP CONNECTIONS:
netstat -at

SHOW UDP CONNECTIONS:
netstat -au

OBSERVATION:
Displays network connections, listening ports, protocol
statistics, and routing information.

IF NOT INSTALLED:
sudo apt install net-tools


7. ss
-----

COMMAND:
ss -a

TCP LISTENING SOCKETS:
ss -lt

UDP SOCKETS:
ss -ua

ALL TCP CONNECTIONS:
ss -ta

OBSERVATION:
Displays socket information, including TCP connections,
UDP sockets, listening ports, and connection states.


8. dig
------

COMMAND:
dig google.com

QUERY MX RECORDS:
dig google.com MX

QUERY NS RECORDS:
dig google.com NS

OBSERVATION:
Queries DNS servers and displays DNS records, IP address
information, and query details.

IF NOT INSTALLED:
sudo apt install dnsutils


9. nslookup
-----------

COMMAND:
nslookup google.com

OBSERVATION:
Queries DNS to find the IP address associated with a
domain name.

IF NOT INSTALLED:
sudo apt install dnsutils


10. route
---------

COMMAND:
route -n

ALTERNATIVE:
ip route

OBSERVATION:
Displays the routing table, destination networks, gateways,
and network interfaces.

IF route IS NOT INSTALLED:
sudo apt install net-tools


11. host
--------

COMMAND:
host google.com

REVERSE LOOKUP EXAMPLE:
host 8.8.8.8

OBSERVATION:
Looks up IP addresses for domain names and can perform
reverse DNS lookups for IP addresses.

IF NOT INSTALLED:
sudo apt install bind9-dnsutils


12. arp
-------

COMMAND:
arp -n

ALTERNATIVE:
ip neigh

OBSERVATION:
Displays cached IP-to-MAC address mappings for devices
on the local network.

IF arp IS NOT INSTALLED:
sudo apt install net-tools


13. iwconfig
------------

COMMAND:
iwconfig

OBSERVATION:
Displays wireless network interface information, where
supported, including wireless settings.

IF NOT INSTALLED:
sudo apt install wireless-tools

NOTE:
Modern Wi-Fi drivers may not expose information through
iwconfig. Use this command if supported by your system.


14. hostname
------------

COMMAND:
hostname

DISPLAY FULL HOSTNAME:
hostname -f

DISPLAY SYSTEM INFORMATION:
hostnamectl

OBSERVATION:
Displays the computer's hostname and, where configured,
its fully qualified domain name and system information.


15. curl
--------

COMMAND:
curl -I https://example.com

DOWNLOAD A WEB PAGE:
curl -L https://example.com -o page.html

OBSERVATION:
Tests HTTP/HTTPS connectivity and displays response
headers or downloads content.

WGET COMMAND:
wget https://example.com

IF NOT INSTALLED:
sudo apt install curl wget


16. mtr
-------

COMMAND:
mtr google.com

REPORT MODE:
mtr --report --report-cycles 5 google.com

OBSERVATION:
Combines ping and route tracing to display hop-by-hop
latency and packet-loss information.

IF NOT INSTALLED:
sudo apt install mtr-tiny


17. whois
---------

COMMAND:
whois example.com

OBSERVATION:
Displays available domain registration and registry
information, depending on the domain and registry.

IF NOT INSTALLED:
sudo apt install whois


18. ifplugstatus
----------------

COMMAND:
ifplugstatus

OBSERVATION:
Reports cable/link status for supported network
interfaces. It is mainly useful for wired Ethernet.

IF NOT INSTALLED:
sudo apt install ifplugd

NOTE:
The result depends on the interface and system support.


19. iftop
---------

COMMAND:
sudo iftop

SHOW TRAFFIC BY PORT:
sudo iftop -P

OBSERVATION:
Displays live network traffic rates and communication
between hosts on a selected interface.

IF NOT INSTALLED:
sudo apt install iftop

NOTE:
Use Ctrl+C to stop the live display.


20. tcpdump
-----------

COMMAND:
sudo tcpdump -i any -c 10

CAPTURE TCP PACKETS:
sudo tcpdump -i any tcp -c 10

CAPTURE UDP PACKETS:
sudo tcpdump -i any udp -c 10

CAPTURE PACKETS ON PORT 80:
sudo tcpdump -i any port 80 -c 10

SAVE CAPTURE TO A FILE:
sudo tcpdump -i any -c 20 -w capture.pcap

READ THE CAPTURE FILE:
tcpdump -r capture.pcap

OBSERVATION:
Captures and displays network packets, including protocol,
source/destination addresses, and ports when applicable.

NOTE:
sudo may be required to capture packets. Use only on
systems and networks you are authorized to inspect.


=========================================================
RESULT:
The Linux networking commands were studied and executed
to inspect network interfaces, test connectivity, perform
DNS queries, view routing tables, and monitor network
traffic.
=========================================================
