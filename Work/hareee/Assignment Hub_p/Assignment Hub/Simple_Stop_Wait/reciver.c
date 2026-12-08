#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<string.h>
#include<unistd.h>
#include<netinet/in.h>

int main()
{
    int serverfd = socket(AF_INET , SOCK_STREAM , 0);

    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(5000);
    address.sin_addr.s_addr=htonl(INADDR_ANY);

    // resue the seme server 
    int opt =1;
    setsockopt(serverfd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt));

    bind(serverfd , (struct sockaddr *)&address , sizeof(address));
    listen(serverfd , 5);

    printf("Wating for the sender \n");

    int clientfd=accept(serverfd , NULL ,NULL);
    if(clientfd ==-1){
        perror("socket");
        close(serverfd);
        return 1;
    }

    int count ;
    if(recv(clientfd , &count , sizeof(count) , 0 ) != sizeof(count)){
        printf("    Failed to recieve the fraim count ");
        close(serverfd);
        close(clientfd);
        return 1;
    }

    if (count<1 || count >1000){
        printf("Invalid fraim count ");
        close(clientfd);
        close(serverfd);
        return 1;
    }

    printf("%-12s , %-15s , %-12s " , "Frame no." , "Recived " ,"Ack send" );

    for(int i=1 ; i<=count ; i++){
        char fram[100]={0};
        if(recv(clientfd,fram,sizeof(fram)-1,0)<=0){
            printf("Failed to recieve frame \n");
            break;
        }
        char ack[100];
        snprintf(ack , sizeof(ack),"ACK %d" , i);
        printf("%-12d %-15s %-12s \n", i , fram , ack);
        if(send(clientfd,ack,strlen(ack)+1,0)<=0){
            printf("Failed to send ACK %d \n" , i);
            break;
        }

        
    }

    close(clientfd);
    close(serverfd);
    return 0;
}
