#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<netinet/in.h>

int main()
{
    int clientsocket;

    struct sockaddr_in serveraddress;

    clientsocket = socket(AF_INET, SOCK_STREAM, 0);

    if(clientsocket < 0)
        printf("Socket is not created\n");
    else
        printf("Socket is created successfully\n");

    serveraddress.sin_family = AF_INET;
    serveraddress.sin_port = htons(9000);
    serveraddress.sin_addr.s_addr = INADDR_ANY;

    int constatus = connect(clientsocket,(struct sockaddr *)&serveraddress,sizeof(serveraddress));

    if(constatus == -1)
    {
        printf("Connection Failed\n");
        return 0;
    }

    printf("Connected to Server\n");

    int num1, num2, result;
    char op;

    printf("Enter First Number : ");
    scanf("%d",&num1);

    printf("Enter Operator (+,-,*,/) : ");
    scanf(" %c",&op);

    printf("Enter Second Number : ");
    scanf("%d",&num2);

    send(clientsocket,&num1,sizeof(num1),0);
    send(clientsocket,&op,sizeof(op),0);
    send(clientsocket,&num2,sizeof(num2),0);

    recv(clientsocket,&result,sizeof(result),0);

    printf("Result = %d\n",result);

    close(clientsocket);

    return 0;
}
