#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include <cstdlib>
#include <curl/curl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

size_t writeCallback(void* contents, size_t size, size_t nmemb, std::string* output) {
    output->append((char*)contents, size * nmemb);
    return size * nmemb;
}

std::string geoLookup(const std::string& ip) {
    CURL* curl = curl_easy_init();
    if (!curl) return "Servizio non disponibile";

    std::string result;
    std::string url = "https://ipapi.co/" + ip + "/json/";

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &result);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) return "Geolocalizzazione non disponibile";

    return result;
}

int main() {
    curl_global_init(CURL_GLOBAL_DEFAULT);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(10000);

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(server_fd, (sockaddr*)&address, sizeof(address)) < 0) return 1;
    listen(server_fd, 10);

    while (true) {
        int client = accept(server_fd, nullptr, nullptr);
        if (client < 0) continue;

        char buffer[8192] = {};
        recv(client, buffer, sizeof(buffer) - 1, 0);

        std::string request(buffer);
        std::string html;

        if (request.find("GET /lookup") == 0) {
            html = "<h1>Test non disponibile</h1>"
                   "<p>Per motivi di sicurezza, la ricerca IP deve essere "
                   "avviata dal visitatore sul proprio dispositivo.</p>";
        } else {
            html = R"HTML(
<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="UTF-8">
<title>Network Test</title>
</head>
<body style="font-family:Arial;max-width:650px;margin:50px auto;padding:20px">
<h1>Network Test</h1>
<p>Questo test mostra una stima geografica del tuo indirizzo IP pubblico.</p>
<p>L'indirizzo IP sarà comunicato a ipapi.co per ottenere la città e la regione approssimative.</p>
<button onclick="startTest()">Acconsento e avvia il test</button>
<div id="result"></div>
<script>
async function startTest() {
  const result = document.getElementById("result");
  result.textContent = "Test in corso...";
  try {
    const response = await fetch("https://ipapi.co/json/");
    const data = await response.json();

    result.innerHTML =
      "<h3>Risultato approssimativo</h3>" +
      "<p>Paese: " + data.country_name + "</p>" +
      "<p>Regione: " + data.region + "</p>" +
      "<p>Città: " + data.city + "</p>" +
      "<p>IP: " + data.ip + "</p>" +
      "<p>La posizione può essere imprecisa e non identifica un indirizzo.</p>" +
      "<iframe width='100%' height='350' src='https://www.openstreetmap.org/export/embed.html?marker=" +
      data.latitude + "," + data.longitude + "'></iframe>";
  } catch (e) {
    result.textContent = "Impossibile completare il test.";
  }
}
</script>
</body>
</html>
)HTML";
        }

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
    curl_global_cleanup();
    return 0;
}
