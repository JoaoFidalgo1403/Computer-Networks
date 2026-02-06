<h1>Simple Examples of TCP and UDP connections between Client and Server
</h1>

<p>Here you find a file for the UDP client and another for the UDP server. Same goes for the TCP connection.
</p>

<p>To run the client/server using UDP, compile like so:
</p>

```
gcc client_UDP.c -o clientUDP;
gcc server_UDP.c -o serverUDP;
```

<p>Same thing for the connection using TCP:
</p>

```
gcc client_TCP.c -o clientTCP;
gcc server_TCP.c -o serverTCP;
```

<p>To run is simply...</p>

```
./clientUDP
```
```
./serverUDP
```
```
./clientTCP
```
```
./serverTCP
```

<p>Remember to run Clients and Servers on DIFFERENT Terminals.</p>
