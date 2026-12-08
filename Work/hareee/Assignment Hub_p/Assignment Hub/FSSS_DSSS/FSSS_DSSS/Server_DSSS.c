#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<string.h>
#include<arpa/inet.h>
#include<sys/socket.h>

#define PORT 9000

int main()
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddr;

    int dataLength;

    /* Fixed 11-bit PN Code */

    int pn[11]={1,0,1,1,0,1,0,0,1,0,1};

    int **spread;
    int *recovered;

    /*---------------- Socket Creation ----------------*/

    serverSocket=socket(AF_INET,SOCK_STREAM,0);

    if(serverSocket<0)
    {
        printf("Socket Creation Failed\n");
        return 0;
    }

    printf("Socket Created Successfully\n");

    /*---------------- Server Address ----------------*/

    serverAddr.sin_family=AF_INET;
    serverAddr.sin_port=htons(PORT);
    serverAddr.sin_addr.s_addr=INADDR_ANY;

    /*---------------- Bind ----------------*/

    if(bind(serverSocket,
            (struct sockaddr *)&serverAddr,
            sizeof(serverAddr))<0)
    {
        printf("Binding Failed\n");
        return 0;
    }

    printf("Binding Successful\n");

    /*---------------- Listen ----------------*/

    listen(serverSocket,5);

    printf("Waiting For Client...\n");

    /*---------------- Accept ----------------*/

    clientSocket=accept(serverSocket,NULL,NULL);

    if(clientSocket<0)
    {
        printf("Connection Failed\n");
        return 0;
    }

    printf("Client Connected Successfully\n\n");

    /*---------------- Receive Data Length ----------------*/

    recv(clientSocket,
         &dataLength,
         sizeof(int),
         0);

    /*---------------- Dynamic Allocation ----------------*/

    recovered=(int *)calloc(dataLength,sizeof(int));

    spread=(int **)calloc(dataLength,sizeof(int *));

    for(int i=0;i<dataLength;i++)
    {
        spread[i]=(int *)calloc(11,sizeof(int));
    }

    /*---------------- Receive Spread Matrix ----------------*/

    for(int i=0;i<dataLength;i++)
    {
        recv(clientSocket,
             spread[i],
             11*sizeof(int),
             0);
    }

    printf("=========== DSSS RECEIVER ===========\n\n");

    printf("Received Spread Sequences\n\n");

    for(int i=0;i<dataLength;i++)
    {
        printf("Sequence %d : ",i+1);

        for(int j=0;j<11;j++)
            printf("%d",spread[i][j]);

        printf("\n");
    }

    printf("\n");

    /*---------------- Despreading ----------------*/

    printf("Recovering Original Data...\n\n");

    printf("--------------------------------------------\n");
    printf("Bit\tRecovered Data\n");
    printf("--------------------------------------------\n");

    for(int i=0;i<dataLength;i++)
    {
        int ones=0;

        printf("%d\t",i+1);

        for(int j=0;j<11;j++)
        {
            int decoded=spread[i][j]^pn[j];

            if(decoded==1)
                ones++;
        }

        if(ones==11)
            recovered[i]=1;
        else
            recovered[i]=0;

        printf("%d\n",recovered[i]);
    }

    printf("--------------------------------------------\n");

    printf("\nOriginal Data : ");

    for(int i=0;i<dataLength;i++)
        printf("%d",recovered[i]);

    printf("\n");

    /*---------------- Free Memory ----------------*/

    for(int i=0;i<dataLength;i++)
        free(spread[i]);

    free(spread);
    free(recovered);

    close(clientSocket);
    close(serverSocket);

    return 0;
}
