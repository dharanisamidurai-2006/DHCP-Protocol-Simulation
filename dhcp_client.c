#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080

int main()
{
    WSADATA wsa;

    SOCKET client_socket;

    struct sockaddr_in server_addr;

    char client_id[50];
    char buffer[200];
    char offered_ip[20];

    int received;

    if (WSAStartup(
        MAKEWORD(2, 2),
        &wsa
    ) != 0)
    {
        printf("WSAStartup failed.\n");
        return 1;
    }

    printf("\n");
    printf("========================================\n");
    printf("             DHCP CLIENT\n");
    printf("========================================\n");

    printf("Enter Client ID: ");
    scanf("%49s", client_id);

    client_socket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (client_socket == INVALID_SOCKET)
    {
        printf("Socket creation failed.\n");

        WSACleanup();

        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    if (connect(
        client_socket,
        (struct sockaddr *)&server_addr,
        sizeof(server_addr)
    ) == SOCKET_ERROR)
    {
        printf("Connection failed.\n");

        closesocket(client_socket);
        WSACleanup();

        return 1;
    }

    printf("\n========== DHCP PROCESS ==========\n");

    sprintf(
        buffer,
        "DHCPDISCOVER %s",
        client_id
    );

    printf(
        "\nClient : DHCPDISCOVER\n"
    );

    send(
        client_socket,
        buffer,
        (int)strlen(buffer),
        0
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
        printf("Server disconnected.\n");

        closesocket(client_socket);
        WSACleanup();

        return 0;
    }

    buffer[received] = '\0';

    printf(
        "Server : %s\n",
        buffer
    );

    if (strncmp(
        buffer,
        "DHCPOFFER",
        9
    ) != 0)
    {
        printf(
            "\nNo IP address available.\n"
        );

        closesocket(client_socket);
        WSACleanup();

        return 0;
    }

    sscanf(
        buffer,
        "DHCPOFFER %19s",
        offered_ip
    );

    printf(
        "Client : DHCPREQUEST %s\n",
        offered_ip
    );

    sprintf(
        buffer,
        "DHCPREQUEST %s",
        offered_ip
    );

    send(
        client_socket,
        buffer,
        (int)strlen(buffer),
        0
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
        printf("Server disconnected.\n");

        closesocket(client_socket);
        WSACleanup();

        return 0;
    }

    buffer[received] = '\0';

    printf(
        "Server : %s\n",
        buffer
    );

    if (strncmp(
        buffer,
        "DHCPACK",
        7
    ) == 0)
    {
        printf("\n");
        printf("========================================\n");
        printf("       IP ALLOCATION SUCCESSFUL\n");
        printf("========================================\n");

        printf(
            "Client ID : %s\n",
            client_id
        );

        printf(
            "IP Address: %s\n",
            offered_ip
        );

        printf(
            "Status    : ACTIVE\n"
        );

        printf(
            "========================================\n"
        );

        printf(
            "\nPress ENTER to release the IP...\n"
        );

        getchar();
        getchar();

        strcpy(
            buffer,
            "DHCPRELEASE"
        );

        send(
            client_socket,
            buffer,
            (int)strlen(buffer),
            0
        );

        printf(
            "DHCPRELEASE sent.\n"
        );

        printf(
            "IP %s released.\n",
            offered_ip
        );
    }
    else
    {
        printf(
            "\nIP allocation failed.\n"
        );
    }

    closesocket(client_socket);

    WSACleanup();

    return 0;
}
