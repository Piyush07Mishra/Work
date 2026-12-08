#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<arpa/inet.h>
#include<sys/socket.h>

#define PORT 9000

int main()
{
    int clientSocket;
    struct sockaddr_in serverAddr;

    int dataLength;

    /* Fixed 11-bit PN Code */

    int pn[11]={1,0,1,1,0,1,0,0,1,0,1};

    int *data;
    int **spread;

    /*--------------- Create Socket ----------------*/

    clientSocket=socket(AF_INET,SOCK_STREAM,0);

    if(clientSocket<0)
    {
        printf("Socket Creation Failed\n");
        return 0;
    }

    printf("Socket Created Successfully\n");

    /*--------------- Server Details ----------------*/

    serverAddr.sin_family=AF_INET;
    serverAddr.sin_port=htons(PORT);
    serverAddr.sin_addr.s_addr=inet_addr("127.0.0.1");

    /*--------------- Connect ----------------*/

    if(connect(clientSocket,
               (struct sockaddr *)&serverAddr,
               sizeof(serverAddr))<0)
    {
        printf("Connection Failed\n");
        return 0;
    }

    printf("Connected To Server\n\n");

    /*--------------- Input ----------------*/

    printf("Enter Number Of Data Bits : ");
    scanf("%d",&dataLength);

    data=(int *)calloc(dataLength,sizeof(int));

    spread=(int **)calloc(dataLength,sizeof(int *));

    for(int i=0;i<dataLength;i++)
        spread[i]=(int *)calloc(11,sizeof(int));

    printf("\nEnter %d Data Bits (0 or 1)\n",dataLength);

    for(int i=0;i<dataLength;i++)
    {
        printf("Bit %d : ",i+1);
        scanf("%d",&data[i]);

        if(data[i]!=0 && data[i]!=1)
        {
            printf("Invalid Input\n");
            return 0;
        }
    }

    printf("\n=========== DSSS TRANSMITTER ===========\n\n");

    printf("Original Data : ");

    for(int i=0;i<dataLength;i++)
        printf("%d",data[i]);

    printf("\n");

    printf("PN Code       : ");

    for(int i=0;i<11;i++)
        printf("%d",pn[i]);

    printf("\n\n");

    printf("----------------------------------------------\n");
    printf("Bit\tSpread Sequence\n");
    printf("----------------------------------------------\n");

    /*--------------- Spreading ----------------*/

    for(int i=0;i<dataLength;i++)
    {
        printf("%d\t",data[i]);

        for(int j=0;j<11;j++)
        {
            spread[i][j]=data[i]^pn[j];

            printf("%d",spread[i][j]);
        }

        printf("\n");
    }

    printf("----------------------------------------------\n");

    /*--------------- Send Data ----------------*/

    send(clientSocket,
         &dataLength,
         sizeof(int),
         0);

    for(int i=0;i<dataLength;i++)
    {
        send(clientSocket,
             spread[i],
             11*sizeof(int),
             0);
    }

    printf("\nSpread Sequences Sent Successfully\n");

    /*--------------- Free Memory ----------------*/

    for(int i=0;i<dataLength;i++)
        free(spread[i]);

    free(spread);
    free(data);

    close(clientSocket);

    return 0;
}
