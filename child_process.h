#ifndef SAORI_PROCESS_CHILD_PROCESS_H_
#define SAORI_PROCESS_CHILD_PROCESS_H_

#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>
#include <unordered_map>
#include <windows.h>

#include "sstp_client.h"

class Process {
  private:
    static const int _R;
    static const int _W;
    static const int _POOL_SIZE;
    static std::unordered_map<int, bool> _pool;
    static int _id_counter;
    static int _used;
    SstpClient *_client;
    std::string _event_name;
    std::optional<bool> _is_alive;
    int _id;
    std::thread _th;
    HANDLE _p2c[2], _c2p[2];
    PROCESS_INFORMATION _pi;

    static int _assignId();
    void _recv();
    void _sendToBaseware(std::string line);

  public:
    Process(SstpClient *client);
    ~Process();

    bool spawn(std::string path, std::string cmd_line, bool chdir, std::string event_name);
    inline int getId() { return _id; }
    inline bool isAlive() { return _is_alive.has_value() ? _is_alive.value() : false; }
    void despawn();
    void send(std::string str);
};

#endif // SAORI_PROCESS_CHILD_PROCESS_H_
