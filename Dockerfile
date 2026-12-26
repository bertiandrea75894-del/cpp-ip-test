FROM gcc:latest

WORKDIR /app

COPY server.cpp .

RUN g++ -std=c++17 -O2 server.cpp -o server

EXPOSE 10000

CMD ["./server"]
