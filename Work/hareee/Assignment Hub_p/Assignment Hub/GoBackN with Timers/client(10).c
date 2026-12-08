
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <time.h>

typedef struct Node
{
    int data;
    int cycle;
    int relseq;
    struct Node *next;
} node;

typedef struct Queue
{
    node *front;
    node *rear;
} queue;

double start_time;

double getTime()
{
    struct timeval t;
    gettimeofday(&t, NULL);
    return (t.tv_sec + t.tv_usec / 1000000.0) - start_time;
}

int isEmpty(queue *q)
{
    return q->rear == NULL;
}

queue *createQueue()
{
    queue *q = malloc(sizeof(queue));
    q->front = q->rear = NULL;
    return q;
}

node *createNode(int data, int cycle, int relseq)
{
    node *n = malloc(sizeof(node));
    n->data = data;
    n->cycle = cycle;
    n->relseq = relseq;
    n->next = NULL;
    return n;
}

void Enqueue(queue *q, int data, int cycle, int relseq)
{
    node *n = createNode(data, cycle, relseq);

    if (isEmpty(q))
        q->front = q->rear = n;
    else
    {
        q->rear->next = n;
        q->rear = n;
    }
}

void Dequeue(queue *q)
{
    if (isEmpty(q))
        return;

    node *temp = q->front;
    q->front = q->front->next;

    if (q->front == NULL)
        q->rear = NULL;

    free(temp);
}

void printQueue(queue *q)
{
    node *temp = q->front;

    printf("Sender Window: ");

    while (temp != NULL)
    {
        printf("%d(C%d:%d) ",
               temp->data, temp->cycle, temp->relseq);
        temp = temp->next;
    }

    printf("\n");
}

int main()
{
    int sock;
    struct sockaddr_in receiver;
    socklen_t len = sizeof(receiver);

    int tp, tt, loss;
    int total_packets, window_size;
    int total_transmissions = 0;

    printf("Enter number of packets to transmit: ");
    scanf("%d", &total_packets);

    printf("Enter window size (N): ");
    scanf("%d", &window_size);

    printf("Enter Transmission Time (Tt): ");
    scanf("%d", &tt);

    printf("Enter Propagation Time (Tp): ");
    scanf("%d", &tp);

    printf("Enter loss interval: ");
    scanf("%d", &loss);

    if (loss < 2)
        loss = 2;

    if (total_packets < 1 || window_size < 1 ||
        window_size > total_packets || tt < 0 || tp < 0)
    {
        printf("Invalid input.\n");
        return 1;
    }

    gettimeofday(&(struct timeval){0}, NULL);

    struct timeval start;
    gettimeofday(&start, NULL);
    start_time = start.tv_sec + start.tv_usec / 1000000.0;

    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(9000);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    sendto(sock, &total_packets, sizeof(total_packets), 0,
           (struct sockaddr *)&receiver, sizeof(receiver));

    sendto(sock, &window_size, sizeof(window_size), 0,
           (struct sockaddr *)&receiver, sizeof(receiver));

    sendto(sock, &tt, sizeof(tt), 0,
           (struct sockaddr *)&receiver, sizeof(receiver));

    sendto(sock, &tp, sizeof(tp), 0,
           (struct sockaddr *)&receiver, sizeof(receiver));

    sendto(sock, &loss, sizeof(loss), 0,
           (struct sockaddr *)&receiver, sizeof(receiver));

    struct timeval timeout;
    timeout.tv_sec = tt + 2 * tp + 1;
    timeout.tv_usec = 0;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    queue *window = createQueue();

    int base = 1;
    int next = 1;
    int cycle = 1;

    printf("\nSender Started (Go-Back-N)\n");
    printf("Timeout duration: %d seconds\n\n",
           tt + 2 * tp + 1);

    while (base <= total_packets)
    {
        int relseq = 0;

        while (next <= total_packets &&
               next < base + window_size)
        {
            sleep(tt);

            sendto(sock, &next, sizeof(next), 0,
                   (struct sockaddr *)&receiver, sizeof(receiver));

            Enqueue(window, next, cycle, relseq++);

            total_transmissions++;

            printf("[Time: %.2f] Cycle %d: Sent Packet %d\n",
                   getTime(), cycle, next);

            printQueue(window);

            next++;
        }

        if (isEmpty(window))
            continue;

        printf("[Time: %.2f] Timer running for oldest "
               "unacknowledged packet %d\n",
               getTime(), base);

        int ack;

        int result = recvfrom(sock, &ack, sizeof(ack), 0,
                              (struct sockaddr *)&receiver, &len);

        if (result > 0)
        {
            printf("[Time: %.2f] Cumulative ACK %d received\n",
                   getTime(), ack);

            if (ack >= base && ack < next)
            {
                base = ack + 1;

                while (!isEmpty(window) &&
                       window->front->data <= ack)
                {
                    Dequeue(window);
                }

                cycle++;

                printQueue(window);
            }
            else
            {
                printf("Duplicate or invalid ACK received.\n");
            }
        }
        else
        {
            printf("\n[Time: %.2f] TIMEOUT!\n", getTime());

            printf("Go-Back-N: Retransmitting packets "
                   "from %d to %d\n", base, next - 1);

            int rseq = 0;
            node *temp = window->front;

            while (temp != NULL)
            {
                sleep(tt);

                sendto(sock, &temp->data, sizeof(int), 0,
                       (struct sockaddr *)&receiver,
                       sizeof(receiver));

                temp->cycle = cycle + 1;
                temp->relseq = rseq++;

                total_transmissions++;

                printf("[Time: %.2f] Retransmitted Packet %d\n",
                       getTime(), temp->data);

                temp = temp->next;
            }

            cycle++;
            printQueue(window);
        }
    }

    printf("\nAll packets transmitted successfully.\n");

    printf("Total elapsed time at Sender: %.2f seconds\n",
           getTime());

    printf("Total transmissions: %d\n", total_transmissions);

    close(sock);
    return 0;
}
