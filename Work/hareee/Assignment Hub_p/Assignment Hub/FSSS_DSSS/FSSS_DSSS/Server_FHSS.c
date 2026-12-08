#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<arpa/inet.h>
#include<sys/socket.h>

#define PORT 9000

/*---------------- Fixed Frequency Table ----------------*/

int frequencyTable[8] =
{
    901,    //F1
    903,    //F2
    905,    //F3
    907,    //F4
    909,    //F5
    911,    //F6
    913,    //F7
    915     //F8
};

/*---------------- Receiver Function ----------------*/

void tuneReceiver(int channel)
{
    printf("Receiver tuned to F%d (%d MHz)\n",
            channel+1,
            frequencyTable[channel]);
}

/*----------------------------------------------------*/

int main()
{
    int serverSocket;
    int clientSocket;

    struct sockaddr_in serverAddr;

    int hopLength;

    int *hopSequence;

    int messageLength;

    char *message;

    char ch;

    /*--------------- Create Socket ----------------*/

    serverSocket = socket(AF_INET,SOCK_STREAM,0);

    if(serverSocket<0)
    {
        printf("Socket Creation Failed\n");
        return 0;
    }

    printf("Socket Created Successfully\n");

    /*--------------- Server Address ----------------*/

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    /*--------------- Bind ----------------*/

    if(bind(serverSocket,
            (struct sockaddr *)&serverAddr,
            sizeof(serverAddr))<0)
    {
        printf("Bind Failed\n");
        return 0;
    }

    printf("Binding Successful\n");

    /*--------------- Listen ----------------*/

    listen(serverSocket,5);

    printf("Waiting For Client...\n");

    /*--------------- Accept ----------------*/

    clientSocket = accept(serverSocket,NULL,NULL);

    if(clientSocket<0)
    {
        printf("Connection Failed\n");
        return 0;
    }

    printf("Client Connected Successfully\n\n");

    /*--------------- Receive Hop Length ----------------*/

    recv(clientSocket,
         &hopLength,
         sizeof(int),
         0);

    /* Allocate Hop Sequence */

    hopSequence = (int *)calloc(hopLength,sizeof(int));

    /* Receive Hop Sequence */

    recv(clientSocket,
         hopSequence,
         hopLength*sizeof(int),
         0);

    /* Receive Message Length */

    recv(clientSocket,
         &messageLength,
         sizeof(int),
         0);

    /* Allocate Message */

    message = (char *)calloc(messageLength+1,sizeof(char));

    printf("=========== FHSS RECEIVER ===========\n\n");

    printf("Hop Sequence Received\n");

    for(int i=0;i<hopLength;i++)
    {
        printf("F%d ",hopSequence[i]+1);
    }

    printf("\n\n");

    printf("-------------------------------------------\n");

    printf("Time\tChannel\tFrequency\tCharacter\n");

    printf("-------------------------------------------\n");

    int index=0;

    /* Receive Characters */

    for(int i=0;i<messageLength;i++)
    {
        recv(clientSocket,
             &ch,
             sizeof(char),
             0);

        message[i]=ch;

        int channel = hopSequence[index];

        printf("%d sec\t",
                i);

        printf("F%d\t",
                channel+1);

        printf("%d MHz\t\t",
                frequencyTable[channel]);

        printf("%c\n",
                ch);

        tuneReceiver(channel);

        printf("\n");

        index=(index+1)%hopLength;
    }

    printf("-------------------------------------------\n");

    printf("\nMessage Received : %s\n",
            message);

    free(hopSequence);

    free(message);

    close(clientSocket);

    close(serverSocket);

    return 0;
}
