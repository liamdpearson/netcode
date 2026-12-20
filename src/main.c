#define PLATFORM_WINDOWS 1
#define PLATFORM_MAC 2
#define PLATFORM_UNIX 3

#if defined(_WIN32)
#define PLATFORM PLATFORM_WINDOWS
#elif defined(__APPLE__)
#define PLATFORM PLATFORM_MAC
#else
#define PLATFORM PLATFORM_UNIX
#endif


#if PLATFORM == PLATFORM_WINDOWS

    #include <winsock2.h>
    #include <ws2tcpip.h>

#elif PLATFORM == PLATFORM_MAC || \
      PLATFORM == PLATFORM_UNIX

    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <fcntl.h>

#endif


#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>


bool InitializeSockets()
{
    #if PLATFORM == PLATFORM_WINDOWS
    WSADATA WsaData;
    return WSAStartup(MAKEWORD(2, 2), &WsaData) == NO_ERROR;
    #else
    return true;
    #endif
}

void ShutdownSockets()
{
    #if PLATFORM == PLATFORM_WINDOWS
    WSACleanup();
    #endif
}

int main() {

    if (!InitializeSockets()) {
        printf("Failed to init sockets");
        return 0;
    }

    int handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (handle <= 0) {
        printf("Failed to create socket\n");
        return 0;
    }
    
    printf("Other ipv4: ");
    unsigned short port = 30000;
    unsigned int a, b, c, d;
    scanf("%d.%d.%d.%d", &a, &b, &c, &d);

    unsigned int addr = (a << 24) | (b << 16) |
                        (c << 8 ) | d;

    struct sockaddr_in this;
    this.sin_family = AF_INET;
    this.sin_addr.s_addr = htonl(INADDR_ANY);
    this.sin_port = htons((unsigned short) port);

    struct sockaddr_in other;
    other.sin_family = AF_INET;
    other.sin_addr.s_addr = htonl(addr);
    other.sin_port = htons((unsigned short) port);

    if (bind(handle, (const struct sockaddr*) &this, sizeof(struct sockaddr_in)) < 0) {
        printf("Failed to bind socket\n");
        return 0;
    }

    #if PLATFORM == PLATFORM_MAC || \
        PLATFORM == PLATFORM_UNIX

        int nonBlocking = 1;
        if (fcntl(handle, F_SETFL, O_NONBLOCK, nonBlocking) == -1) {
            printf("Failed to set as non-blocking\n");
            return 0;
        }

    #elif PLATFORM == PLATFORM_WINDOWS

        DWORD nonBlocking = 1;
        if (ioctlsocket(handle, FIONBIO, &nonBlocking) != 0) {
            printf("Failed to set as non-blocking\n");
            return 0;
        }

    #endif

    unsigned int packet_size = 256;

    while (true) {
        char packet_data[packet_size];

        if (fgets(packet_data, sizeof(packet_data), stdin) != NULL) {

            packet_data[strcspn(packet_data, "\n")] = '\0'; 

            if (strcmp(packet_data, "exit") == 0)
                break;
        }

        int sent_bytes = sendto(handle, (const char*)packet_data,
                                packet_size, 0, (struct sockaddr*)&other,
                                sizeof(struct sockaddr_in));
        
        if (sent_bytes != (int)packet_size) {
            printf("Failed to send packet '%s' size should be %i\n", packet_data, sent_bytes);
            return 0;
        }
        
        unsigned char recv_packet[packet_size];

        #if PLATFORM == PLATFORM_WINDOWS
        typedef int socklen_t;
        #endif

        struct sockaddr_in from;
        socklen_t fromLength = sizeof(from);

        int bytes = recvfrom(handle, (char*)recv_packet, sizeof(recv_packet),
                             0, (struct sockaddr*)&from, &fromLength);

        if (bytes <= 0)
            continue;

        if (recv_packet[0] != '\0') printf("Other: %s\n", recv_packet);
    }

    ShutdownSockets();
    
    return 0;
}
