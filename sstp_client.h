#ifndef SAORI_PROCESS_SSTP_CLIENT_H_
#define SAORI_PROCESS_SSTP_CLIENT_H_

#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>
#include <tuple>
#include <windows.h>

class SstpClient {
  typedef std::tuple<int, std::string, std::string> data_t;
  private:
    std::string _uniq_id;
    HWND _hwnd;
    std::optional<HWND> _h_invisible;
    std::thread _input_th;
    bool _input_loop;
    std::mutex _input_mtx;
    std::condition_variable _input_cv;
    std::queue<data_t> _input_queue;
    std::thread _output_th;
    std::mutex _output_mtx;
    std::condition_variable _output_cv;
    std::optional<bool> _output_data;

    static LRESULT CALLBACK _wndProc(HWND hwnd, UINT umsg, WPARAM wparam, LPARAM lparam);
    void _createWindow();
    void _loop();
    void _send(data_t data);
  public:
    SstpClient();
    ~SstpClient();
    void initializeWindow();
    void finalizeWindow();
    inline void setUniqId(std::string uniq_id) { _uniq_id = uniq_id; }
    void push_data(data_t data);
};

#endif // SAORI_PROCESS_SSTP_CLIENT_H_
