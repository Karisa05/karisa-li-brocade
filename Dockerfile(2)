FROM gcc:13
WORKDIR /app
COPY server.cpp index.html ./
RUN g++ -O2 -std=c++17 -o server server.cpp
CMD ["./server"]
