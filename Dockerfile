FROM gcc:latest

RUN apt-get update && apt-get install -y \
    libcurl4-openssl-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY server.cpp .

RUN g++ -std=c++17 -O2 server.cpp -o server -lcurl

EXPOSE 10000

CMD ["./server"]
