
#ifndef NN_NETWORK_H
#define NN_NETWORK_H

#include <atomic>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "nn-executor.hpp"

#define ROOT_SOCKET_INDEX 0

// Socket functions
void initSockets();
void cleanupSockets();
void setReuseAddr(int socket);
void writeSocket(int socket, const void* data, NnSize size);
void readSocket(int socket, void* data, NnSize size);
int createServerSocket(const char* host, int port);
void destroySocket(int serverSocket);

// Socket exceptions
class NnConnectionSocketException : public std::runtime_error {
public:
    explicit NnConnectionSocketException(const std::string message);
};

class NnTransferSocketException : public std::runtime_error {
public:
    int code;

    NnTransferSocketException(int code, const std::string message);
};

// Socket wrapper
class NnSocket {
public:
    int fd;

    NnSocket();
    NnSocket(NnSocket&& other);
    NnSocket(int fd);
    ~NnSocket();

    void assign(int fd);
    int release();
};

// Socket accept handler
class NnAccept {
private:
    int listener;
    std::atomic<bool> interrupted;

#ifdef _WIN32
    HANDLE stopEvent;
    HANDLE acceptEvent;
#else
    int stopPipe[2];
    int listenerFlags;
#endif

public:
    explicit NnAccept(int socket);
    ~NnAccept();

    int accept();
    void interrupt();
};

// Socket IO structure
struct NnSocketIo {
    NnUint socketIndex;
    const void* data;
    NnSize size;
};

// Network
class NnNetwork {
private:
    int* sockets;
    NnSize* sentBytes;
    NnSize* recvBytes;

public:
    NnUint nSockets;

    static std::unique_ptr<NnNetwork> serve(
        const char* host,
        int port
    );

    static std::unique_ptr<NnNetwork> connect(
        NnUint nSockets,
        char** hosts,
        NnUint* ports
    );

    NnNetwork(std::vector<NnSocket>* sockets);
    ~NnNetwork();

    void setTurbo(bool enabled);

    void write(
        NnUint socketIndex,
        const void* data,
        NnSize size
    );

    void read(
        NnUint socketIndex,
        void* data,
        NnSize size
    );

    void writeAck(NnUint socketIndex);
    void readAck(NnUint socketIndex);

    bool tryReadWithMaxAttempts(
        NnUint socketIndex,
        void* data,
        NnSize size,
        unsigned long maxAttempts
    );

    void writeMany(NnUint n, NnSocketIo* ios);
    void writeAll(void* data, NnSize size);
    void readMany(NnUint n, NnSocketIo* ios);

    void getStats(NnSize* sentBytes, NnSize* recvBytes);
    void resetStats();
};

// Network synchronization
class NnNetworkNodeSynchronizer : public NnNodeSynchronizer {
private:
    NnNetwork* network;
    NnNetExecution* execution;
    NnNetConfig* netConfig;
    NnNodeConfig* nodeConfig;

public:
    NnNetworkNodeSynchronizer(
        NnNetwork* network,
        NnNetExecution* execution,
        NnNetConfig* netConfig,
        NnNodeConfig* nodeConfig
    );

    ~NnNetworkNodeSynchronizer() override {}

    void sync(
        NnUint segmentIndex,
        NnUint nThreads,
        NnUint threadIndex
    ) override;
};

// Root configuration writer
class NnRootConfigWriter {
private:
    NnNetwork* network;

public:
    explicit NnRootConfigWriter(NnNetwork* network);

    void writeNet(NnUint socketIndex, NnNetConfig* config);
    void writeNode(NnUint socketIndex, NnNodeConfig* config);

    void writeToWorkers(
        NnNetConfig* netConfig,
        NnNodeConfig* nodeConfigs
    );
};

// Worker configuration reader
class NnWorkerConfigReader {
private:
    NnNetwork* network;

public:
    explicit NnWorkerConfigReader(NnNetwork* network);

    NnNetConfig readNet();
    NnNodeConfig readNode();
};

// Root weight loader
class NnRootWeightLoader {
private:
    NnExecutor* executor;
    NnNetwork* network;
    NnUint nNodes;
    NnByte* temp;
    NnSize tempSize;

    void allocate(NnSize size);

public:
    NnRootWeightLoader(
        NnExecutor* executor,
        NnNetwork* network,
        NnUint nNodes
    );

    ~NnRootWeightLoader();

    void writeWeight(
        NnUint nodeIndex,
        const char* opName,
        NnUint opIndex,
        NnSize offset,
        NnSize nBytes,
        NnByte* weight
    );

    NnSize loadRoot(
        const char* opName,
        NnUint opIndex,
        NnSize nBytes,
        NnByte* weight
    );

    NnSize loadAll(
        const char* opName,
        NnUint opIndex,
        NnSize nBytes,
        NnByte* weight
    );

    NnSize loadRowMatmulSlices(
        const char* opName,
        NnUint opIndex,
        NnUint expertIndex,
        NnRowMatmulSlice* slice,
        NnByte* weight
    );

    NnSize loadColMatmulSlices(
        const char* opName,
        NnUint opIndex,
        NnUint expertIndex,
        NnColMatmulSlice* slice,
        NnByte* weight
    );

    void finish();
};

// Worker weight reader
class NnWorkerWeightReader {
private:
    NnExecutor* executor;
    NnNetwork* network;
    NnByte* temp;
    NnSize tempSize;

    void allocate(NnSize size);

public:
    NnWorkerWeightReader(
        NnExecutor* executor,
        NnNetwork* network
    );

    ~NnWorkerWeightReader();

    void read();
};

#endif
