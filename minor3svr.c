/*
Name: Claire Perlick
Course Section: 003
Date: 04/18/2025
Brief Decsription:
	--Simulates 30% packet loss
        --Sends messages to the client and waits for and outputs a message from the client.
*/

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char *argv[]){
	int socket_desc;
	struct sockaddr_in server_addr, client_addr;
	char server_message[2000], client_message[2000];
	socklen_t client_struct_length = sizeof(client_addr);

	// Clean buffers:
	memset(server_message, '\0', sizeof(server_message));
	memset(client_message, '\0', sizeof(client_message));

	if (argc != 2)
        {
                fprintf(stderr,"usage: ./minor3svr <port>\n");
                exit(1);
        }

	// Create UDP socket:
	socket_desc = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

	if(socket_desc < 0)
	{
		printf("Error while creating socket\n");
		return -1;
	}

	printf("[server]: ready to accept data...\n");

	// Set port and IP:
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(atoi(argv[1]));
	server_addr.sin_addr.s_addr = INADDR_ANY;

	// Bind to the set port and IP:
	if(bind(socket_desc, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)
	{
		printf("Couldn't bind to the port\n");
		return -1;
	}

	srand(time(NULL));//initalize rand()

	while(1)
	{
		// Receive client's message:
		if (recvfrom(socket_desc, client_message, sizeof(client_message), 0, (struct sockaddr*)&client_addr, &client_struct_length) < 0)
		{
			printf("Couldn't receive\n");
			return -1;
		}
		strcpy(server_message, client_message);


		//Check if the random number between 1 and 10 is less than 3 to simulate 30% packet loss
		int num = rand()%10;
		if(num<3)
		{
			printf("[server]: dropped packet\n");
		}
		else
		{
			strcpy(server_message, "PONG");
			printf("[client]: %s\n", client_message);

			// respond to client:
			if (sendto(socket_desc, server_message, strlen(server_message), 0, (struct sockaddr*)&client_addr, client_struct_length) < 0)
			{
				printf("Can't send\n");
				return -1;
			}
		}
	}
	// Close the socket:
	close(socket_desc);

	return 0;
}
