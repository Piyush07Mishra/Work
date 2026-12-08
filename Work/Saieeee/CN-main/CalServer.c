#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<netinet/in.h>

int main()
{
    int serversocket, client_socket, bindstatus;

    struct sockaddr_in serveraddress;
    serversocket = socket(AF_INET, SOCK_STREAM, 0);

    if(serversocket < 0)
    {
        printf("Socket Creation Failed\n");
        return 0;
    }

    printf("Socket Created Successfully\n");

    serveraddress.sin_family = AF_INET;
    serveraddress.sin_port = htons(9000);
    serveraddress.sin_addr.s_addr = INADDR_ANY;

    bindstatus = bind(serversocket,
                     (struct sockaddr *)&serveraddress,
                     sizeof(serveraddress));

    if(bindstatus < 0)
    {
        printf("Binding Failed\n");
        return 0;
    }

    printf("Binding Successful\n");

    listen(serversocket,3);

    printf("Waiting for Client...\n");

    client_socket = accept(serversocket,NULL,NULL);

    printf("Client Connected\n");

    int num1, num2, result;
    char op;

    recv(client_socket,&num1,sizeof(num1),0);
    recv(client_socket,&op,sizeof(op),0);
    recv(client_socket,&num2,sizeof(num2),0);

    printf("Received : %d %c %d\n",num1,op,num2);

    switch(op)
    {
        case '+':
            result = num1 + num2;
            break;

        case '-':
            result = num1 - num2;
            break;

        case '*':
            result = num1 * num2;
            break;

        case '/':
            if(num2 != 0)
                result = num1 / num2;
            else
                result = 0;
            break;

        default:
            result = 0;
    }

    send(client_socket,&result,sizeof(result),0);

    printf("Result Sent to Client\n");

    close(client_socket);
    close(serversocket);

    return 0;
}
