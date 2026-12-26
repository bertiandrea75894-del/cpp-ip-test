
#include <iostream>
#include <string>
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

    if (bind(server_fd, (sockaddr*)&address, sizeof(address)) < 0)
        return 1;

    listen(server_fd, 10);

    while (true) {
        int client = accept(server_fd, nullptr, nullptr);
        if (client < 0) continue;

        char buffer[8192] = {};
        recv(client, buffer, sizeof(buffer) - 1, 0);

        std::string html = R"HTML(
<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Network Test</title>
<style>
body {
    font-family: Arial, sans-serif;
    max-width: 650px;
    margin: 50px auto;
    padding: 20px;
    background: #f5f6fa;
}
main {
    background: white;
    padding: 25px;
    border-radius: 12px;
}
iframe {
    width: 100%;
    height: 350px;
    border: 0;
}
</style>
</head>
<body>
<main>
<h1>Network Test</h1>

<p>
Questo test utilizza il tuo IP pubblico per stimare
la tua posizione geografica tramite ipapi.co.
</p>

<p>
Continuando, accetti che il tuo IP venga comunicato
a ipapi.co. La posizione è approssimativa.
</p>

<div id="result">Caricamento in attesa del consenso...</div>

<script>
const result = document.getElementById("result");

const accepted = confirm(
    "Acconsenti a condividere il tuo IP pubblico con ipapi.co " +
    "per ottenere una stima della posizione geografica?"
);

if (accepted) {
    loadLocation();
} else {
    result.textContent = "Test annullato.";
}

async function loadLocation() {
    result.textContent = "Test in corso...";

    try {
        const response = await fetch("https://ipapi.co/json/");

        if (!response.ok) {
            throw new Error("Servizio non disponibile");
        }

        const data = await response.json();

        if (!data.latitude || !data.longitude) {
            throw new Error("Coordinate non disponibili");
        }

        result.innerHTML = `
            <h2>Risultato</h2>
            <p><b>IP pubblico:</b> ${data.ip || "Non disponibile"}</p>
            <p><b>Paese:</b> ${data.country_name || "Non disponibile"}</p>
            <p><b>Regione:</b> ${data.region || "Non disponibile"}</p>
            <p><b>Città:</b> ${data.city || "Non disponibile"}</p>
            <p>La posizione è una stima basata sull'IP,
            non indica l'indirizzo preciso.</p>
            <iframe
                src="https://www.openstreetmap.org/export/embed.html?marker=${data.latitude},${data.longitude}">
            </iframe>
        `;
    } catch (error) {
        result.textContent = "Impossibile completare il test.";
    }
}
</script>
</main>
</body>
</html>
)HTML";

        std::string response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=UTF-8\r\n"
            "Connection: close\r\n"
            "Content-Length: " + std::to_string(html.size()) +
            "\r\n\r\n" + html;

        send(client, response.c_str(), response.size(), 0);
        close(client);
    }

    close(server_fd);
    return 0;
}
