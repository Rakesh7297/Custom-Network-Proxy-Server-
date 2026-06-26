#define _WIN32_WINNT 0x0600

#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <fstream>
#include <unordered_set>
#include <unordered_map>
#include <list>
#include <thread>
#include <mutex>
#include <chrono>
#include <ctime>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

string resolveHost(const string &host)
{
    addrinfo hints{};
    addrinfo *result = nullptr;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int status = getaddrinfo(
        host.c_str(),
        nullptr,
        &hints,
        &result);

    if (status != 0)
    {
        return "DNS Resolution Failed";
    }

    sockaddr_in *ipv4 = (sockaddr_in *)result->ai_addr;

    string ip = inet_ntoa(ipv4->sin_addr);

    freeaddrinfo(result);

    return ip;
}

unordered_set<string> blacklist;

const int CACHE_SIZE = 5;

struct CacheEntry
{
    string key;
    string response;
};
list<CacheEntry> cacheList;

unordered_map<string, list<CacheEntry>::iterator> cacheMap;

string getFromCache(const string &key)
{
    auto it = cacheMap.find(key);

    if (it == cacheMap.end())
    {
        return "";
    }

    cacheList.splice(
        cacheList.begin(),
        cacheList,
        it->second);

    return it->second->response;
}
void putInCache(
    const string &key,
    const string &response)
{
    auto it =
        cacheMap.find(key);

    if (it != cacheMap.end())
    {
        cacheList.erase(
            it->second);

        cacheMap.erase(it);
    }

    cacheList.push_front(
        {key, response});

    cacheMap[key] =
        cacheList.begin();

    if (cacheList.size() > CACHE_SIZE)
    {
        auto last =
            cacheList.back();

        cacheMap.erase(
            last.key);

        cacheList.pop_back();
    }
}

mutex logMutex;
ofstream logFile;

void loadBlacklist()
{
    ifstream file("domains.txt");

    string domain;

    while (getline(file, domain))
    {
        if (!domain.empty())
        {
            blacklist.insert(domain);
        }
    }

    cout << "Loaded " << blacklist.size() << " blocked domains" << endl;
}

string getTimestamp()
{
    auto now =
        chrono::system_clock::now();

    time_t currentTime =
        chrono::system_clock::to_time_t(now);

    string timeStr =
        ctime(&currentTime);

    timeStr.pop_back();

    return timeStr;
}

void logMessage(
    const string &msg)
{
    lock_guard<mutex> lock(
        logMutex);

    string finalMessage =
        "[" +
        getTimestamp() +
        "] " +
        msg;

    cout
        << finalMessage
        << endl;

    logFile
        << finalMessage
        << endl;
}

void forwardData(
    SOCKET source,
    SOCKET destination)
{
    char buffer[4096];

    while (true)
    {
        int bytes =
            recv(
                source,
                buffer,
                sizeof(buffer),
                0);

        if (bytes <= 0)
        {
            break;
        }

        int sent =
            send(
                destination,
                buffer,
                bytes,
                0);

        if (sent <= 0)
        {
            break;
        }
    }

    shutdown(source, SD_BOTH);
    shutdown(destination, SD_BOTH);
}

void handleClient(SOCKET clientSocket)
{
    {
        lock_guard<mutex> lock(logMutex);

        cout
            << "\nClient Connected | Thread ID: "
            << std::this_thread::get_id()
            << endl;
    }

    char buffer[1025];

    int bytesReceived = recv(
        clientSocket,
        buffer,
        sizeof(buffer) - 1,
        0);

    if (bytesReceived <= 0)
    {
        closesocket(clientSocket);
        return;
    }

    buffer[bytesReceived] = '\0';

    cout << "\n===== REQUEST RECEIVED =====\n";
    cout << buffer << endl;
    cout << "===========================\n";

    string request(buffer);
    bool isConnect = request.find("CONNECT") == 0;
    string connectHost;
    int connectPort = 443;

    if (isConnect)
    {
        logMessage("HTTPS CONNECT detected");

        size_t start = 8;

        size_t end =
            request.find(' ', start);

        string target =
            request.substr(
                start,
                end - start);

        size_t colon =
            target.find(':');

        if (colon != string::npos)
        {
            connectHost =
                target.substr(
                    0,
                    colon);

            connectPort =
                stoi(
                    target.substr(
                        colon + 1));
        }
        else
        {
            connectHost = target;
        }

        logMessage(
            "HTTPS Host : " +
            connectHost);

        logMessage(
            "HTTPS Port : " +
            to_string(connectPort));
    }

    size_t hostPos = request.find("Host: ");

    if (hostPos == string::npos)
    {
        closesocket(clientSocket);
        return;
    }

    hostPos += 6;

    size_t hostEnd =
        request.find("\r\n", hostPos);

    string host =
        request.substr(
            hostPos,
            hostEnd - hostPos);

    string domain = host;
    int port = 80;

    string cacheKey = domain;

    size_t colonPos =
        domain.find(':');

    if (colonPos != string::npos)
    {
        port =
            stoi(
                domain.substr(
                    colonPos + 1));

        domain =
            domain.substr(
                0,
                colonPos);
    }

    cout << "Domain: " << domain << endl;
    cout << "Port: " << port << endl;

    if (blacklist.count(domain))
    {
        cout
            << "\nBLOCKED DOMAIN: "
            << domain
            << endl;

        string forbiddenResponse =
            "HTTP/1.1 403 Forbidden\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 27\r\n"
            "\r\n"
            "Access Denied By AegisProxy";

        send(
            clientSocket,
            forbiddenResponse.c_str(),
            forbiddenResponse.length(),
            0);

        closesocket(clientSocket);
        return;
    }

    string cachedResponse =
        getFromCache(cacheKey);

    if (!cachedResponse.empty())
    {
        logMessage(
            "CACHE HIT : " + cacheKey);

        send(
            clientSocket,
            cachedResponse.c_str(),
            cachedResponse.size(),
            0);

        closesocket(clientSocket);
        return;
    }

    logMessage(
        "CACHE MISS : " + cacheKey);

    cout
        << "\nTarget Host: "
        << host
        << endl;

    string ip =
        resolveHost(domain);

    cout
        << "Resolved IP: "
        << ip
        << endl;

    SOCKET targetSocket =
        socket(
            AF_INET,
            SOCK_STREAM,
            IPPROTO_TCP);

    sockaddr_in targetAddr;

    targetAddr.sin_family = AF_INET;
    targetAddr.sin_port = htons(port);
    targetAddr.sin_addr.s_addr =
        inet_addr(ip.c_str());

    int result =
        connect(
            targetSocket,
            (sockaddr *)&targetAddr,
            sizeof(targetAddr));

    if (result != 0)
    {
        cout << "Connection Failed\n";

        closesocket(targetSocket);
        closesocket(clientSocket);
        return;
    }

    if (isConnect)
    {
        string response =
            "HTTP/1.1 200 Connection Established\r\n"
            "Proxy-Agent: AegisProxy\r\n"
            "\r\n";

        send(
            clientSocket,
            response.c_str(),
            response.length(),
            0);

        logMessage(
            "200 Connection Established Sent");

        thread t1(
            forwardData,
            clientSocket,
            targetSocket);

        thread t2(
            forwardData,
            targetSocket,
            clientSocket);

        t1.join();
        t2.join();

        closesocket(targetSocket);
        closesocket(clientSocket);

        return;
    }

    logMessage(
        "Connected To " + domain + ":" + to_string(port));

    int bytesSent =
        send(
            targetSocket,
            buffer,
            bytesReceived,
            0);

    logMessage("Bytes Sent: " + to_string(bytesSent));

    if (bytesSent == SOCKET_ERROR)
    {
        cout << "Send Failed\n";

        closesocket(targetSocket);
        closesocket(clientSocket);
        return;
    }

    cout << "Request Forwarded!\n";

    char responseBuffer[4096];
    string completeResponse;

    int responseBytes;

    while (
        (responseBytes =
             recv(
                 targetSocket,
                 responseBuffer,
                 sizeof(responseBuffer) - 1,
                 0)) > 0)
    {
        responseBuffer[responseBytes] = '\0';

        completeResponse.append(
            responseBuffer,
            responseBytes);

        int responseSent =
            send(
                clientSocket,
                responseBuffer,
                responseBytes,
                0);

        if (responseSent == SOCKET_ERROR)
        {
            break;
        }
    }

    if (!completeResponse.empty())
    {
        cout << "Reached Cache Storage" << endl;
        putInCache(
            cacheKey,
            completeResponse);

        logMessage(
            "Stored Response In Cache");
    }

    closesocket(targetSocket);
    closesocket(clientSocket);
}

    int main()
    {
        // Initialize Winsock
        WSADATA wsaData;

        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
        {
            cout << "WSAStartup Failed\n";
            return 1;
        }
        loadBlacklist();

        logFile.open(
            "proxy.log",
            ios::app);

        if (!logFile.is_open())
        {
            cout
                << "Cannot Open Log File\n";

            return 1;
        }

        // Create Server Socket
        SOCKET serverSocket = socket(
            AF_INET,
            SOCK_STREAM,
            IPPROTO_TCP);

        if (serverSocket == INVALID_SOCKET)
        {
            cout << "Socket Creation Failed\n";
            logFile.close();
            WSACleanup();
            return 1;
        }

        // Configure Address
        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(8080);
        serverAddr.sin_addr.s_addr = INADDR_ANY;

        // Bind Socket
        if (::bind(
                serverSocket,
                (sockaddr *)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR)
        {
            cout << "Bind Failed\n";
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }

        // Start Listening
        if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR)
        {
            cout << "Listen Failed\n";
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }

        cout << "Server Listening On Port 8080...\n";

        // Keep accepting clients forever
        while (true)
        {
            sockaddr_in clientAddr;
            int clientSize = sizeof(clientAddr);

            SOCKET clientSocket = accept(
                serverSocket,
                (sockaddr *)&clientAddr,
                &clientSize);

            if (clientSocket == INVALID_SOCKET)
            {
                cout << "Accept Failed\n";
                continue;
            }

            std::thread t(handleClient, clientSocket);

            t.detach();
        }

        closesocket(serverSocket);
        WSACleanup();

        return 0;
    }