/*
Name: Claire Perlick
Course Section: 003
Date: 04/18/2025
Brief Decsription:
	--Sends messages to the server and waits for and outputs a message from the server.
	--Calculates round trip time after all messages have been sent
	--Outputs summary of packets and round trip time
*/

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/time.h>

int main(int argc, char *argv[]){
	int socket_desc, errnum;
	struct sockaddr_in server_addr;
	struct addrinfo hints, *result, *rp; //assigns info from hostname 's IP address
	char server_message[2000], client_message[2000];
	int server_struct_length = sizeof(server_addr);
	struct timeval timeout;
	struct timeval tv;
	fd_set fds; // set of file descriptors to check

	// Clean buffers:
	memset(server_message, '\0', sizeof(server_message));
	memset(client_message, '\0', sizeof(client_message));

	strcpy(client_message,"PING");

	// Create socket:
	socket_desc = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

	//checks for correct number of arguments
	if (argc != 3)
        {
                fprintf(stderr,"usage: ./minor3cli <hostname> <port>\n");
                exit(1);
        }

	// checks for error when creating socket
	if(socket_desc < 0)
	{
		printf("Error while creating socket\n");
		return -1;
	}

	// Set port and IP:
	memset(&hints, 0, sizeof(struct addrinfo));
	hints.ai_family = AF_INET; // IPv6 address family
	hints.ai_socktype = SOCK_DGRAM; //datagram socket
	hints.ai_flags = 0;
	hints.ai_protocol = 0; // any protocol
	errnum = getaddrinfo(argv[1], argv[2], &hints, &result);

	if (errnum != 0) //checks for error in accessin address info
	{
		fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(errnum));
		exit(1);
	}

	long double rtt[10]; //stores round trip time of each packet

	//used to count and track the number of packets that have been sent, recieved, and lost for ending summary
	int nsent=0;
        int nrecv=0;
        int nloss=0;

	for(int i=0; i<10; i++)//sends message to server 10 times
	{
		// set up polling
		FD_ZERO(&fds);
		FD_SET(socket_desc,&fds);

		int max_fd=socket_desc+1; //fd's 0 to maxfd-1 checked

		printf("%d: Sent... ", i+1);

		// Send message to all addresses returned by getaddrinfo()
		for (rp = result; rp != NULL; rp = rp->ai_next)
		{
			// Create the address of the server and constructs name of the socket to send to
			memset(&server_addr, 0, sizeof(server_addr));
			memcpy((char *) &server_addr.sin_addr, (char *) &((struct sockaddr_in *)rp->ai_addr)->sin_addr, sizeof(server_addr.sin_addr));
			server_addr.sin_family = AF_INET;
			server_addr.sin_port = htons(atoi(argv[2]));//converts port to network byte order to properly assign the port value

			//gets clock time elasped to track packet time execution interval
			gettimeofday(&tv, NULL);
			long sec1=tv.tv_sec; //stores seconds elasped
			long usec1=tv.tv_usec; //stores microseconds elasped

			// Send the message to the server
			if (sendto(socket_desc, client_message, strlen(client_message), 0,(struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
			{
				printf("Unable to send message\n");
                		return -1;
        		}
			nsent++;

			//Initalizes the wait time for select to 1 second
			timeout.tv_sec = 1;
			timeout.tv_usec = 0;

			// Wait for some input
			int nready = select(max_fd, &fds, NULL, NULL, &timeout);

			// Checks if packet takes longer than the time limit
			if(nready>0)
			{// Receive the server's response:

				// Checks for error in receiving servers message
        			if(recvfrom(socket_desc, server_message, sizeof(server_message), 0, (struct sockaddr*)&server_addr, (socklen_t *)&server_struct_length) <0)
        			{
                			printf("Error while receiving server's msg\n");
                			return -1;
        			}
				else
				{
					nrecv++;
					gettimeofday(&tv, NULL);//accesses stop time
                        		long sec2=tv.tv_sec; //stores seconds elasped
		                        long usec2=tv.tv_usec; //stores microseconds elasped

					// transforms time values into proper units and calculates round trip time
					long double time= ((sec2-sec1)*1000 + (usec2-usec1)/1000.00)/1000.00;
        				printf("RTT: %Lf\n", time);
					rtt[i]=time;//stores the current packet's round trip time
				}
			}
			else
			{
				printf("Timed out\n");
				rtt[i]=0;
				nloss++;
			}
		}
	}

	// Close the socket:
	close(socket_desc);
	freeaddrinfo(result);


	//Calculate and output ping summary
	long double sum=0;
	for(int i=0; i<10; i++)
	{
		sum+=rtt[i];
	}
	long double average=sum/10;

	for(int i=0; i<9; i++)//sort in ascending order
	{
		for(int j=0; j<10-i-1; j++)
		{
			if(rtt[j]>rtt[j+1])
			{
				long double temp=rtt[j];
				rtt[j]=rtt[j+1];
				rtt[j+1]=temp;
			}
		}
	}

	printf("%d pkts xmited, %d pkts rcvd, %d%% pkt loss\n", nsent, nrecv, nloss*10);
	printf("min: %Lf ms, max: %Lf ms, avg: %Lf ms\n", rtt[nloss], rtt[9], average);

	return 0;
}
