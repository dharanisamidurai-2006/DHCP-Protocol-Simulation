#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>
#include <time.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define MAX_CLIENTS 20
#define LEASE_TIME 60

typedef struct
{
    char ip[20];
    int allocated;
    char client[50];
    time_t lease_start;
} IPPool;

IPPool pool[MAX_CLIENTS] =
{
    {"192.168.1.100", 0, "", 0},
    {"192.168.1.101", 0, "", 0},
    {"192.168.1.102", 0, "", 0},
    {"192.168.1.103", 0, "", 0},
    {"192.168.1.104", 0, "", 0},
    {"192.168.1.105", 0, "", 0},
    {"192.168.1.106", 0, "", 0},
    {"192.168.1.107", 0, "", 0},
    {"192.168.1.108", 0, "", 0},
    {"192.168.1.109", 0, "", 0},
    {"192.168.1.110", 0, "", 0},
    {"192.168.1.111", 0, "", 0},
    {"192.168.1.112", 0, "", 0},
    {"192.168.1.113", 0, "", 0},
    {"192.168.1.114", 0, "", 0},
    {"192.168.1.115", 0, "", 0},
    {"192.168.1.116", 0, "", 0},
    {"192.168.1.117", 0, "", 0},
    {"192.168.1.118", 0, "", 0},
    {"192.168.1.119", 0, "", 0}
};

CRITICAL_SECTION pool_lock;

int find_free_ip()
{
    int i;

    for (i = 0; i < MAX_CLIENTS; i++)
    {
        if (pool[i].allocated == 0)
            return i;
    }

    return -1;
}

int find_client_ip(char client_id[], char ip[])
{
    int i;

    for (i = 0; i < MAX_CLIENTS; i++)
    {
        if (pool[i].allocated == 1 &&
            strcmp(pool[i].client, client_id) == 0 &&
            strcmp(pool[i].ip, ip) == 0)
        {
            return i;
        }
    }

    return -1;
}

void release_ip(int index)
{
    if (index >= 0 && index < MAX_CLIENTS)
    {
        pool[index].allocated = 0;
        pool[index].client[0] = '\0';
        pool[index].lease_start = 0;
    }
}

void display_pool()
{
    int i;
    time_t now;
    int remaining;

    EnterCriticalSection(&pool_lock);

    now = time(NULL);

    printf("\n========== IP ADDRESS POOL ==========\n");

    for (i = 0; i < MAX_CLIENTS; i++)
    {
        if (pool[i].allocated)
        {
            remaining =
                LEASE_TIME -
                (int)difftime(now, pool[i].lease_start);

            if (remaining < 0)
                remaining = 0;

            printf(
                "%s -> ALLOCATED -> %s -> %d sec\n",
                pool[i].ip,
                pool[i].client,
                remaining
            );
        }
        else
        {
            printf(
                "%s -> AVAILABLE\n",
                pool[i].ip
            );
        }
    }

    printf("=====================================\n");

    LeaveCriticalSection(&pool_lock);
}

DWORD WINAPI lease_manager(LPVOID arg)
{
    int i;
    time_t now;

    while (1)
    {
        Sleep(1000);

        now = time(NULL);

        EnterCriticalSection(&pool_lock);

        for (i = 0; i < MAX_CLIENTS; i++)
        {
            if (pool[i].allocated)
            {
                if (difftime(now, pool[i].lease_start)
                    >= LEASE_TIME)
                {
                    printf(
                        "\nLEASE EXPIRED: %s -> %s\n",
                        pool[i].client,
                        pool[i].ip
                    );

                    release_ip(i);
                }
            }
        }

        LeaveCriticalSection(&pool_lock);
    }

    return 0;
}

DWORD WINAPI client_handler(LPVOID socket_pointer)
{
    SOCKET client_socket;
    char buffer[200];
    char message[200];

    char client_id[50];
    char requested_ip[20];

    int index;
    int received;

    client_socket = *(SOCKET *)socket_pointer;

    free(socket_pointer);

    memset(buffer, 0, sizeof(buffer));

    received = recv(
        client_socket,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (received <= 0)
    {
        closesocket(client_socket);
        return 0;
    }

    buffer[received] = '\0';

    printf(
        "\nReceived: %s\n",
        buffer
    );

    if (strncmp(buffer, "DHCPDISCOVER", 12) == 0)
    {
        sscanf(
            buffer,
            "DHCPDISCOVER %49s",
            client_id
        );

        printf(
            "Client requesting IP: %s\n",
            client_id
        );

        EnterCriticalSection(&pool_lock);

        index = find_free_ip();

        if (index == -1)
        {
            LeaveCriticalSection(&pool_lock);

            strcpy(
                message,
                "DHCPNAK NO_IP_AVAILABLE"
            );

            send(
                client_socket,
                message,
                (int)strlen(message),
                0
            );

            printf(
                "NO IP AVAILABLE for %s\n",
                client_id
            );

            closesocket(client_socket);

            return 0;
        }

        pool[index].allocated = 1;

        strcpy(
            pool[index].client,
            client_id
        );

        pool[index].lease_start = time(NULL);

        strcpy(
            requested_ip,
            pool[index].ip
        );

        LeaveCriticalSection(&pool_lock);

        sprintf(
            message,
            "DHCPOFFER %s",
            requested_ip
        );

        send(
            client_socket,
            message,
            (int)strlen(message),
            0
        );

        printf(
            "DHCPOFFER sent to %s: %s\n",
            client_id,
            requested_ip
        );

        memset(buffer, 0, sizeof(buffer));

        received = recv(
            client_socket,
            buffer,
            sizeof(buffer) - 1,
            0
        );

        if (received <= 0)
        {
            EnterCriticalSection(&pool_lock);

            index = find_client_ip(
                client_id,
                requested_ip
            );

            if (index != -1)
                release_ip(index);

            LeaveCriticalSection(&pool_lock);

            closesocket(client_socket);

            return 0;
        }

        buffer[received] = '\0';

        printf(
            "Received: %s\n",
            buffer
        );

        if (strncmp(buffer, "DHCPREQUEST", 11) == 0)
        {
            sscanf(
                buffer,
                "DHCPREQUEST %19s",
                requested_ip
            );

            EnterCriticalSection(&pool_lock);

            index = find_client_ip(
                client_id,
                requested_ip
            );

            if (index != -1)
            {
                pool[index].lease_start = time(NULL);

                LeaveCriticalSection(&pool_lock);

                sprintf(
                    message,
                    "DHCPACK %s LEASE=%d",
                    requested_ip,
                    LEASE_TIME
                );

                send(
                    client_socket,
                    message,
                    (int)strlen(message),
                    0
                );

                printf(
                    "DHCPACK sent: %s -> %s\n",
                    client_id,
                    requested_ip
                );

                while (1)
                {
                    memset(buffer, 0, sizeof(buffer));

                    received = recv(
                        client_socket,
                        buffer,
                        sizeof(buffer) - 1,
                        0
                    );

                    if (received <= 0)
                        break;

                    buffer[received] = '\0';

                    if (strncmp(
                        buffer,
                        "DHCPRELEASE",
                        11
                    ) == 0)
                    {
                        EnterCriticalSection(&pool_lock);

                        index = find_client_ip(
                            client_id,
                            requested_ip
                        );

                        if (index != -1)
                        {
                            release_ip(index);

                            printf(
                                "DHCPRELEASE: %s released %s\n",
                                client_id,
                                requested_ip
                            );
                        }

                        LeaveCriticalSection(&pool_lock);

                        break;
                    }
                }
            }
            else
            {
                LeaveCriticalSection(&pool_lock);

                strcpy(
                    message,
                    "DHCPNAK"
                );

                send(
                    client_socket,
                    message,
                    (int)strlen(message),
                    0
                );
            }
        }
    }

    closesocket(client_socket);

    display_pool();

    return 0;
}

int main()
{
    WSADATA wsa;

    SOCKET server_socket;
    SOCKET client_socket;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    int client_size;

    HANDLE lease_thread;

    if (WSAStartup(
        MAKEWORD(2, 2),
        &wsa
    ) != 0)
    {
        printf("WSAStartup failed.\n");
        return 1;
    }

    InitializeCriticalSection(&pool_lock);

    server_socket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (server_socket == INVALID_SOCKET)
    {
        printf("Socket creation failed.\n");

        DeleteCriticalSection(&pool_lock);
        WSACleanup();

        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(
        server_socket,
        (struct sockaddr *)&server_addr,
        sizeof(server_addr)
    ) == SOCKET_ERROR)
    {
        printf("Bind failed.\n");

        closesocket(server_socket);
        DeleteCriticalSection(&pool_lock);
        WSACleanup();

        return 1;
    }

    if (listen(
        server_socket,
        SOMAXCONN
    ) == SOCKET_ERROR)
    {
        printf("Listen failed.\n");

        closesocket(server_socket);
        DeleteCriticalSection(&pool_lock);
        WSACleanup();

        return 1;
    }

    printf("\n");
    printf("========================================\n");
    printf("        DHCP SERVER STARTED\n");
    printf("========================================\n");
    printf("Server Port : %d\n", PORT);
    printf("IP Pool     : 20 Addresses\n");
    printf("Lease Time  : %d Seconds\n", LEASE_TIME);
    printf("Multi-client: ENABLED\n");
    printf("========================================\n");

    lease_thread = CreateThread(
        NULL,
        0,
        lease_manager,
        NULL,
        0,
        NULL
    );

    if (lease_thread == NULL)
    {
        printf("Lease manager creation failed.\n");
    }

    while (1)
    {
        client_size = sizeof(client_addr);

        client_socket = accept(
            server_socket,
            (struct sockaddr *)&client_addr,
            &client_size
        );

        if (client_socket == INVALID_SOCKET)
        {
            printf("Accept failed.\n");
            continue;
        }

        SOCKET *socket_pointer =
            (SOCKET *)malloc(sizeof(SOCKET));

        if (socket_pointer == NULL)
        {
            closesocket(client_socket);
            continue;
        }

        *socket_pointer = client_socket;

        CreateThread(
            NULL,
            0,
            client_handler,
            socket_pointer,
            0,
            NULL
        );
    }

    closesocket(server_socket);

    DeleteCriticalSection(&pool_lock);

    WSACleanup();

    return 0;
}