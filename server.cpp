#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include <cstdlib>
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

    if (bind(server_fd, (sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Errore bind\n";
        return 1;
    }

    listen(server_fd, 10);

    std::cout << "Network Test avviato\n";

    while (true) {
        int client = accept(server_fd, nullptr, nullptr);
        if (client < 0) continue;

        char buffer[8192] = {0};
        recv(client, buffer, sizeof(buffer) - 1, 0);

        std::string request(buffer);
        std::string browser = "Non disponibile";
        std::string ip = "Non disponibile";

        // Legge User-Agent
        size_t ua = request.find("User-Agent:");
        if (ua != std::string::npos) {
            size_t start = ua + 11;
            size_t end = request.find("\r\n", start);
            browser = request.substr(start, end - start);
        }

        // L'IP del client dietro Render può essere fornito dal proxy.
        size_t forwarded = request.find("X-Forwarded-For:");
        if (forwarded != std::string::npos) {
            size_t start = forwarded + 16;
            size_t end = request.find("\r\n", start);
            ip = request.substr(start, end - start);
        }

        std::string html =
            "<!DOCTYPE html><html><head><meta charset='UTF-8'>"
            "<title>Network Test</title></head>"
            "<body style='font-family:Arial;max-width:650px;margin:60px auto;padding:20px'>"
            "<h1>Network Test</h1>"
            "<p>Hai aperto volontariamente il test tecnico. "
            "Il server mostra le informazioni della richiesta, senza creare un archivio.</p>"
            "<h3>Indirizzo IP comunicato dal proxy</h3>"
            "<p>" + ip + "</p>"
            "<h3>Browser dichiarato</h3>"
            "<p>" + browser + "</p>"
            "<p>Questi dati non identificano con certezza una persona o la sua posizione.</p>"
            "</body></html>";

        std::string response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=UTF-8\r\n"
            "Connection: close\r\n"
            "Content-Length: " + std::to_string(html.size()) + "\r\n\r\n" + html;

        send(client, response.c_str(), response.size(), 0);
        close(client);
    }

    close(server_fd);
    return 0;
}
