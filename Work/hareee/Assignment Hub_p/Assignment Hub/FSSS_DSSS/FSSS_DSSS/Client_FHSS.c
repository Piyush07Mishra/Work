#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<arpa/inet.h>
#include<sys/socket.h>

#define PORT 9000

/*--------------- Fixed Frequency Table ----------------*/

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

/*--------------- Transmitter Function ----------------*/

void tuneTransmitter(int channel)
{
    printf("Transmitter tuned to F%d (%d MHz)\n",
            channel+1,
            frequencyTable[channel]);
}

int main()
{
    int clientSocket;

    struct sockaddr_in serverAddr;

    int hopLength;

    int *hopSequence;

    char message[100];

    int messageLength;

    /*--------------- Create Socket ----------------*/

    clientSocket = socket(AF_INET,SOCK_STREAM,0);

    if(clientSocket<0)
    {
        printf("Socket Creation Failed\n");
        return 0;
    }

    printf("Socket Created Successfully\n");

    /*--------------- Server Details ----------------*/

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    /*--------------- Connect ----------------*/

    if(connect(clientSocket,
               (struct sockaddr *)&serverAddr,
               sizeof(serverAddr))<0)
    {
        printf("Connection Failed\n");
        return 0;
    }

    printf("Connected To Server\n\n");

    /*--------------- Input Hop Sequence ----------------*/

    printf("Available Channels\n\n");

    for(int i=0;i<8;i++)
    {
        printf("F%d -> %d MHz\n",i+1,frequencyTable[i]);
    }

    printf("\n");

    printf("Enter Hop Sequence Length : ");
    scanf("%d",&hopLength);

    hopSequence=(int *)calloc(hopLength,sizeof(int));

    if(hopSequence==NULL)
    {
        printf("Memory Allocation Failed\n");
        return 0;
    }

    printf("\nEnter Hop Sequence (1-8)\n");

    for(int i=0;i<hopLength;i++)
    {
        printf("Hop %d : ",i+1);

        scanf("%d",&hopSequence[i]);

        /* Convert Channel Number To Index */

        hopSequence[i]--;
    }

    /*--------------- Message ----------------*/

    printf("\nEnter Message : ");

    scanf("%s",message);

    messageLength=strlen(message);

    /*--------------- Send Data ----------------*/

    send(clientSocket,
         &hopLength,
         sizeof(int),
         0);

    send(clientSocket,
         hopSequence,
         hopLength*sizeof(int),
         0);

    send(clientSocket,
         &messageLength,
         sizeof(int),
         0);

    printf("\n=========== FHSS TRANSMITTER ===========\n\n");

    printf("-------------------------------------------\n");
    printf("Time\tChannel\tFrequency\tCharacter\n");
    printf("-------------------------------------------\n");

    int index=0;

    for(int i=0;i<messageLength;i++)
    {
        int channel=hopSequence[index];

        printf("%d sec\t",
                i);

        printf("F%d\t",
                channel+1);

        printf("%d MHz\t\t",
                frequencyTable[channel]);

        printf("%c\n",
                message[i]);

        tuneTransmitter(channel);

        printf("\n");

        send(clientSocket,
             &message[i],
             sizeof(char),
             0);

        /* Circular Array */

        index=(index+1)%hopLength;

        sleep(1);
    }

    printf("-------------------------------------------\n");

    printf("\nMessage Sent Successfully\n");

    free(hopSequence);

    close(clientSocket);

    return 0;
}
