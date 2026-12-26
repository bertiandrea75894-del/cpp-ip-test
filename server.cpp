#include <iostream>
#include <string>
#include <cstdlib>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(10000);

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 10);

    std::cout << "Server avviato sulla porta 10000" << std::endl;

    while (true) {
        int client = accept(server_fd, nullptr, nullptr);

        if (client < 0) continue;

        std::string html =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=UTF-8\r\n"
            "Connection: close\r\n\r\n"
            "<html><body>"
            "<h1>Test del server C++</h1>"
            "<p>Server funzionante!</p>"
            "<p>Questa pagina non raccoglie dati personali.</p>"
            "</body></html>";

        send(client, html.c_str(), html.size(), 0);
        close(client);
    }

    close(server_fd);
    return 0;
}
