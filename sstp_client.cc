#include "sstp_client.h"

#include <iostream>
#include <random>

#include "request.h"
#include "response.h"

std::string getSakuraObject();

SstpClient::SstpClient() {
}

SstpClient::~SstpClient() {
}

void SstpClient::initializeWindow() {
  _output_th  = std::thread([this]{
      this->_createWindow();
  });
  {
    std::unique_lock<std::mutex> lock(_output_mtx);
    _output_cv.wait(lock, [this]{return this->_h_invisible.has_value();});
  }
  _input_th = std::thread([this]{
      this->_loop();
  });
}

void SstpClient::_createWindow() {
  HINSTANCE h_instance  = GetModuleHandle(NULL);
  MSG msg;
  std::random_device  rng;
  std::string class_name  = "SAORI_Invisible_Window";
  class_name.append(std::to_string(rng()));
  class_name.append("@");
  class_name.append(std::to_string(reinterpret_cast<unsigned long>(h_instance)));

  WNDCLASS wc;
  wc.style  = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc  = _wndProc;
  wc.cbClsExtra = 0;
  wc.cbWndExtra = 0;
  wc.hInstance  = h_instance;
  wc.hIcon  = LoadIcon(NULL, IDI_APPLICATION);
  wc.hCursor  = LoadCursor(NULL, IDC_ARROW);
  wc.hbrBackground  = (HBRUSH)(COLOR_WINDOW + 1);
  wc.lpszMenuName = "SAORI_Invisible_Window";
  wc.lpszClassName  = class_name.c_str();

  ATOM id  = RegisterClass(&wc);
  if (id == NULL) {
    // TODO message
    std::cout << "Failed to RegisterClass" << std::endl;
    std::cout << GetLastError() << std::endl;
    return;
  }

  {
    std::lock_guard<std::mutex> lock(_output_mtx);
    _h_invisible = CreateWindow(
      class_name.c_str(), "Invisible", WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, CW_USEDEFAULT,
      CW_USEDEFAULT, CW_USEDEFAULT,
      NULL, NULL,
      h_instance, this);
    _output_cv.notify_one();
    //std::cout << "handle: " << _h_invisible.value() << std::endl;
  }

  if ( ! _h_invisible.value()) {
    // TODO message
    std::cout << "Failed to CreateWindow" << std::endl;
    std::cout << GetLastError() << std::endl;
    return;
  }

  //std::cout << "CreateWindow successfully" << std::endl;

  while (GetMessage(&msg, NULL, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  UnregisterClass(class_name.c_str(), h_instance);

  //std::cout << "thread2 finish" << std::endl;
}

void SstpClient::finalizeWindow() {
  // thread1
  if (_input_th.joinable()) {
    {
      std::lock_guard<std::mutex> lock(_input_mtx);
      _input_queue.push(std::make_tuple(0, "dummy", "dummy"));
      _input_loop  = false;
      _input_cv.notify_one();
    }
    _input_th.join();
  }

  if (_h_invisible.has_value() && _h_invisible.value()) {
    SendMessage(_h_invisible.value(), WM_CLOSE, 0, 0);
    _output_th.join();
    _h_invisible = std::nullopt;
  }
}

LRESULT CALLBACK SstpClient::_wndProc(HWND hwnd, UINT umsg, WPARAM wparam, LPARAM lparam) {
  switch (umsg) {
    case WM_CREATE: {
      CREATESTRUCT *cs  = reinterpret_cast<CREATESTRUCT *>(lparam);
      SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG>(cs->lpCreateParams));
      break;
    }
    case WM_CLOSE: {
      SstpClient *client  = reinterpret_cast<SstpClient *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
      DestroyWindow(client->_h_invisible.value());
    }
    case WM_DESTROY: {
      PostQuitMessage(0);
      break;
    }
    case WM_COPYDATA: {
      SstpClient *client  = reinterpret_cast<SstpClient *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
      COPYDATASTRUCT *cds  = reinterpret_cast<COPYDATASTRUCT *>(lparam);
      std::string data  = std::string(reinterpret_cast<char *>(cds->lpData), cds->cbData);
      Base::Response res  = Base::Response::parse(data);
      {
        std::lock_guard<std::mutex> lock(client->_output_mtx);
        // TODO resの値によって変える
        client->_output_data  = true;
        client->_output_cv.notify_one();
      }
      break;
    }
    default: {
      return DefWindowProc(hwnd, umsg, wparam, lparam);
    }
  }
  return 0;
}

void SstpClient::_loop() {
  data_t line;
  bool is_success;
  _input_loop = true;
  while (_h_invisible.value()) {
    {
      std::unique_lock<std::mutex> lock(_input_mtx);
      _input_cv.wait(lock, [this]{return ! this->_input_queue.empty();});
      line  = _input_queue.front();
    }
    if ( ! _input_loop) {
      break;
    }
    {
      std::unique_lock<std::mutex> lock(_output_mtx);
      _output_data = std::nullopt;
    }
    _send(line);
    {
      std::unique_lock<std::mutex> lock(_output_mtx);
      _output_cv.wait(lock, [this]{return this->_output_data.has_value();});
      is_success  = _output_data.value();
    }
    if (is_success) {
      std::unique_lock<std::mutex> lock(_input_mtx);
      _input_queue.pop();
    }
  }
  //std::cout << "thread1 finish" << std::endl;
}

void SstpClient::_send(data_t data) {
  COPYDATASTRUCT cds;
  LRESULT result;
  HWND  hwnd  = NULL;

  if (_uniq_id.length() == 0) {
    // TODO error message?
    std::cout << "invalid uniqid" << std::endl;
    return;
  }

  Base::Request req{"NOTIFY", "SSTP/1.1"};
  req.set("Charset", "Shift_JIS");
  req.set("Sender", "SAORI_ChildProcess");
  req.set("Event", std::get<2>(data));
  req.set("ID", _uniq_id);
  if (_h_invisible) {
    req.set("HWnd", reinterpret_cast<long>(_h_invisible.value()));
  }
  else {
    req.set("HWnd", "0");
  }
  if (std::get<2>(data) == "OnReceiveFromChildProcess") {
    req.set("Reference0", std::get<0>(data));
    req.set("Reference1", std::get<1>(data));
  }
  else {
    req.set("Reference0", std::get<1>(data));
  }
  std::string str = getSakuraObject();
  std::istringstream iss(str);
  std::string line;
  while (getline(iss, line, '\x0a')) {
    decltype(str)::size_type pos  = line.find(_uniq_id + ".hwnd\x01");
    if (pos != decltype(str)::npos) {
      // TODO 雑なのを修正
      std::string tmp = line.substr(line.find("\x01") + 1);
      //std::cout << "HWND: " << tmp << std::endl;
      hwnd  = reinterpret_cast<HWND>(std::atol(tmp.c_str()));
      _hwnd = hwnd;
      break;
    }
  }
  if (hwnd == NULL) {
    // TODO error message
    // 前回取得したHWNDを使う
    hwnd = _hwnd;
  }
  std::string tmp = req;
  //std::cout << "Request" << std::endl;
  //std::cout << tmp << std::endl;
  cds.dwData  = 0;  //unused
  cds.lpData  = reinterpret_cast<PVOID>(const_cast<char *>(tmp.c_str()));
  cds.cbData  = tmp.length(); // 末尾のNULL文字は含まなくてよい
  result  = SendMessage(hwnd, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&cds));
}

std::string getSakuraObject() {
  HANDLE handle;
  void *addr;
  unsigned long size;
  char *buf;
  std::string str;

  // http://ssp.shillest.net/ukadoc/manual/spec_fmo_mutex.html
  HANDLE mutex  = OpenMutex(MUTEX_ALL_ACCESS, FALSE, "SakuraFMO");;
  bool has_control  = true;

  if (mutex) {
    DWORD result  = WaitForSingleObject(mutex, 100);
    if (result != WAIT_OBJECT_0) {
      has_control  = false;
    }
  }

  // FileMapping: http://usada.sakura.vg/contents/objects.html (Shift_JIS)
  handle  = OpenFileMapping(FILE_MAP_READ, FALSE, "Sakura");
  if (handle == NULL) {
    return str;
  }
  addr  = MapViewOfFile(handle, FILE_MAP_READ, 0, 0, 0);
  CopyMemory(&size, addr, 4);
  buf = (char *) calloc(size + 1, sizeof(char));
  if (buf == NULL) {
    UnmapViewOfFile(addr);
    CloseHandle(handle);
    return str;
  }
  CopyMemory(buf, (char *)addr + 4, size - 4);
  UnmapViewOfFile(addr);
  CloseHandle(handle);

  if (mutex) {
    if (has_control) {
      ReleaseMutex(mutex);
    }
    CloseHandle(mutex);
  }

  str = buf;
  //debug
  //std::cout << "----" << std::endl;
  //std::cout << str << std::endl;
  //std::cout << "----" << std::endl;

  free(buf);

  auto result = std::remove_if(str.begin(), str.end(),
      [](int ch) {return ch == '\x0d';}
  );
  str.erase(result, str.end());

  return str;
}

void SstpClient::push_data(data_t data) {
  std::lock_guard<std::mutex> lock(_input_mtx);
  _input_queue.push(data);
  _input_cv.notify_one();
}
