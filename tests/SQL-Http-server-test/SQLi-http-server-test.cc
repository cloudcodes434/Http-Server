// Copyright (c) 2026 cloudcodes434
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

constexpr uint16_t kSqliServerPort = 8083;
constexpr int LISTEN_BACKLOG = 10;

bool send_all(int fd, const std::string& data) {
    size_t sent = 0;
    while (sent < data.size()) {  // e.g., 0 < 400 -> true;
        // sends remaining bytes; n records how many bytes was
        // accepted. if(n <= 1 && errno == EINTR) continue;
        ssize_t n = send(fd, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
        if (n == -1 && errno == EINTR) continue;
        if (n <= 0) return false;
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

int main(int argc, char* argv[]) {
    // Ensures IPv4 & TCP enable
    int server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    int opt_val = 1;
    if (server_fd == -1) {
        perror("Error[Sockfd]\n");
        return EXIT_FAILURE;
    } else {
        std::printf("successfully init [socketfd]\n");
    }

    int port = (argc > 1) ? std::stoi(argv[1]) : kSqliServerPort;
    // Tells the OS-kerenl to make 127.0.0.1:8080 reusable
    // when recompiled instead of waiting ~60-seconds;
    // Instead of returning `EADDRINUSE`
    int sock_opt = setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt_val,
                              sizeof(&opt_val));
    if (sock_opt == -1) {
        perror("ERROR[sock_opt]");
        return EXIT_FAILURE;
    }

    sockaddr_in addr{};         // Allocate a 16-byte block memory for `addr`
    addr.sin_family = AF_INET;  // Creates our configuration for IPv4 for (BIND())
    addr.sin_port = htons(port);  // Sets our PORT in network bytre order
    // Creates our IP-address and convert it into a
    // network-structure(Binary)
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    //---------------Peer-Addr-section----------------//
    sockaddr_in peer_addr{};
    /*
     * Inside of addr it has:
     *      struct in_addr = sin_addr;
     *   which is pre-defined inside sys/sock
     */
    if (bind(server_fd, reinterpret_cast<struct sockaddr*>(&addr),
        sizeof(addr)) == -1) {  // bind sock FD to 127.0.0.1:8080
            perror("ERROR[BIND]\n");
            return EXIT_FAILURE;
        } else {
            std::printf("Successfully init [BIND]\n");
        }

        // Listens for requests e.g., who opened 127.0.0.1
        if (listen(server_fd, LISTEN_BACKLOG) == -1) {
            perror("ERROR [LISTEN]\n");
            return EXIT_FAILURE;
        } else {
            std::printf("Successfully init [Listen]\n");
        }

        std::printf("Awaitng a HOST-Connection: \n");
        char recv_buff[4024];  // Buffer for incoming client/Nmap requests

        while (true) {
            // ensures it's a 16-byte block of memory
            socklen_t peer_addr_size = sizeof(peer_addr);
            // Accepts server_fd connections requst, store
            // it inside of `peer_addr`, and create a new
            // client_fd for that client.
            int client_fd =
            accept(server_fd, reinterpret_cast<struct sockaddr*>(&peer_addr),
                   &peer_addr_size);
            if (client_fd == -1) {
                perror("ERROR withen [CLIENT_FD]");
                close(client_fd);
                return EXIT_FAILURE;
            } else {
                std::printf("client_fd [INIT]\n");
            }

            timeval timeout{5, 0};
            if (setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout,
                sizeof(timeout)) == -1) {
                perror("socketopt");
            close(client_fd);
            continue;
                } else {
                    std::printf("sockopt timeout [INIT]\n");
                }
                if (client_fd == -1) {
                    perror("Connection");
                    continue;
                }
                if (client_fd >= 0) {
                    // Allocates a 16-bytes buffer to hold an
                    // IPv4 address string [`client-addr`]
                    char client_IP[INET_ADDRSTRLEN];
                    // Convert the binary for`peer-addr`  into a
                    // readable string
                    inet_ntop(AF_INET, &peer_addr.sin_addr, client_IP, INET_ADDRSTRLEN);
                    std::printf("[+] Connection from %s\n", client_IP);
                }

                // Sets the arguments for read and also allocate space for '\0'.
                ssize_t byte_read = recv(client_fd, recv_buff, sizeof(recv_buff) - 1, 0);
                const char* SQLi_HTML_Addr =
                "tests/SQL-Http-server-test/public/index-SQLi.html";
                    std::ifstream file(SQLi_HTML_Addr, std::ios::binary | std::ios::ate);
                    if (!file.is_open()) {
                        std::printf("Failed to open file\n");
                        return EXIT_FAILURE;
                    }
                    // Create a new file and set the contents of that new file \0s
                    std::string html(file.tellg(), '\0');
                    file.seekg(0);  // move the cursor all the way up to the file
                    file.read(&html[0], html.size());

                    std::string response =
                    "HTTP/1.1 200 OK \r\n"
                    "Content-Type: text/html\r\n"
                    "Content-Length: " +
                    std::to_string(html.size()) +
                    "\r\n"
                    "Connection: close\r\n"
                    "\r\n";
                if (!send_all(client_fd, response) || !send_all(client_fd, html)) {
                    perror("Failed sending data to the client\n");
                    close(client_fd);
                } else {
                    std::printf("All the data was sent over the client[SUCCESS]\n");
                }

                if (byte_read > 0) {
                    // sets '\0' to our buffer to prevent a 'Buffer-Over-Read'
                    recv_buff[byte_read] = '\0';
                    //Copy recv_buff data up-to byte_read
                    std::string request(recv_buff, static_cast<size_t>(byte_read));
                    size_t start = request.find("\r\n\r\n");
                    if (start != std::string::npos) {
                        std::string body = request.substr(start + 4);
                        for (size_t i = 0; i < body.size(); ++i) {
                            if (body[i] == '%' && i + 2 < body.size() &&
                                std::isxdigit(static_cast<unsigned char>(body[i + 1])) &&
                                std::isxdigit(static_cast<unsigned char>(body[i + 2]))) {
                                int ASCI_Val = std::stoi(body.substr(i + 1, 2), nullptr, 16);
                            std::printf("%c", static_cast<char>(ASCI_Val));
                            i += 2;
                                } else if (body[i] == '=') {
                                    std::printf(": ");
                                } else if (body[i] == '&') {
                                    std::printf("\n");
                                } else {
                                    std::printf("%c", body[i]);
                                }
                        }
                        std::printf("\n");
                    }
                } else {
                    if (byte_read == 0) perror("ERROR[byte_read]");
                    close(client_fd);
                    continue;
                }
                if (client_fd == -1) {
                    perror("Error [client_Fd]");
                    return EXIT_FAILURE;
                } else {
                    std::printf("Waiting for HOST:\n");
                }
                close(client_fd);
        }
        close(server_fd);
}
