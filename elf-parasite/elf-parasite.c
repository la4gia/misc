#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/wait.h>

#define PORT 8080
#define BACKLOG 5

int main() {
    int server_fd, client_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    // Step 1: Create a socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Step 2: Bind the socket to an IP and port
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // Step 3: Listen for incoming connections
    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", PORT);

    while (1) {
        // Step 4: Accept a connection
        if ((client_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("accept failed");
            continue;
        }

        // Step 5: Fork a child process to handle the client
        pid_t pid = fork();
        if (pid == 0) { // Child process
            // Step 6: Redirect input/output to the socket
            dup2(client_socket, STDIN_FILENO);  // Redirect stdin to socket
            dup2(client_socket, STDOUT_FILENO); // Redirect stdout to socket

            // Step 7: Execute a new program
            char *argv[] = {"/bin/echo", "Hello from execve", NULL};  // Example: using echo command
            char *envp[] = {NULL};  // No environment variables

            if (execve("/bin/echo", argv, envp) == -1) {
                perror("execve failed");
            }

            close(client_socket);  // Close the socket if execve fails
            exit(EXIT_FAILURE);    // Exit the child process
        } else if (pid > 0) { // Parent process
            // Step 8: Close client socket and continue listening for new clients
            close(client_socket);
            wait(NULL);  // Wait for the child process to finish
        } else {
            perror("fork failed");
            close(client_socket);
        }
    }

    close(server_fd);
    return 0;
}
