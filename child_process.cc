#include "child_process.h"

#include <cstring>
#include <cstdlib>
#include <iostream>
#include <sstream>

const int Process::_R   = 0;
const int Process::_W   = 1;
const int Process::_POOL_SIZE = 100;
std::unordered_map<int, bool> Process::_pool = {};

int Process::_id_counter = 0;
int Process::_used = 0;

Process::Process(SstpClient *client) : _client(client), _is_alive(std::nullopt), _id(-1), _pi({}) {
}

Process::~Process() {
  despawn();
}

int Process::_assignId() {
  if (_used >= _POOL_SIZE) {
    return -1;
  }
  int id  = -1;
  do {
    if (_pool[_id_counter] == false) {
      id  = _id_counter;
      _used++;
    }
    _id_counter = (_id_counter + 1) % _POOL_SIZE;
  } while (id == -1);
  return id;
}

bool Process::spawn(std::string path, std::string cmd_line, bool chdir, std::string event_name) {
  _event_name = event_name;
  _id = _assignId();
  if (_id == -1) {
    return false;
  }
  char buf[512] = {};
  despawn();
  HANDLE tmp;
  CreatePipe(&tmp, &_p2c[_W], NULL, 0);
  DuplicateHandle(
      GetCurrentProcess(), tmp, 
      GetCurrentProcess(), &_p2c[_R],
      0, TRUE, DUPLICATE_SAME_ACCESS);
  CloseHandle(tmp);

  CreatePipe(&_c2p[_R], &tmp, NULL, 0);
  DuplicateHandle(
      GetCurrentProcess(), tmp, 
      GetCurrentProcess(), &_c2p[_W],
      0, TRUE, DUPLICATE_SAME_ACCESS);
  CloseHandle(tmp);

  STARTUPINFO si  = {};
  si.cb           = sizeof(STARTUPINFO);
  si.dwFlags      = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
  si.wShowWindow  = SW_HIDE;
  si.hStdInput    = _p2c[_R];
  si.hStdOutput   = _c2p[_W];
  si.hStdError    = GetStdHandle(STD_ERROR_HANDLE);

  std::string current_directory;
  if (chdir) {
    if (GetFullPathName(path.c_str(), 512, buf, NULL)) {
      std::string full_path = buf;
      current_directory = path.substr(0, full_path.rfind('/'));
      if (full_path.find('\\') != decltype(full_path)::npos) {
        current_directory = full_path.substr(0, full_path.rfind('\\'));
      }
    }
    else {
      // TODO message
    }
  }
  //std::cout << "path: " << path << std::endl;
  //std::cout << "cd  : " << ((current_directory.length() > 0) ? current_directory : "null") << std::endl;

  char *cmd = strdup((std::string("\"") + path + "\" " + cmd_line).c_str());
  //std::cout << "cmd: " << cmd << std::endl;

  if ( ! CreateProcess(
        NULL,
        cmd, // command line
        NULL, NULL,
        TRUE, 0,
        NULL,
        (current_directory.length() > 0) ? current_directory.c_str() : NULL, // current directory
        &si,
        &_pi
        )) {
    std::cout << "Error in CreateProcess()" << std::endl;
    CloseHandle(_p2c[_W]);
    CloseHandle(_c2p[_R]);
  }
  else {
    //std::cout << "Success to CreateProcess()" << std::endl;
    _is_alive  = true;
    _pool[_id]  = true;
    //hThreadは使わないのでcloseする
    CloseHandle(_pi.hThread);
    _th = std::thread([this]{
        //std::cout << "thread0 start" << std::endl;
        this->_recv();
    });
  }
  free(cmd);
  CloseHandle(_p2c[_R]);
  CloseHandle(_c2p[_W]);
  return isAlive();
}

void Process::send(std::string str) {
  if ( ! _is_alive.has_value() || ! _is_alive.value()) {
    std::cout << "Warning: Process does not exist." << std::endl;
    return;
  }
  str += "\x0d\x0a";
  DWORD len;
  WriteFile(_p2c[_W], str.c_str(), str.length(), &len, NULL);
}

void Process::_recv() {
  char buf[1024]  = {};
  std::string buffer;
  DWORD len;
  while (ReadFile(_c2p[_R], buf, 1000, &len, NULL)) {
    std::string str(buf, len);
    auto result = std::remove_if(str.begin(), str.end(),
        [](int ch) {return ch == '\x0d';}
    );
    str.erase(result, str.end());
    str = buffer + str;
    decltype(str)::size_type pos  = str.rfind('\x0a');
    if (pos == decltype(str)::npos) {
      buffer  = str;
      str = "";
    }
    else if (pos < str.length() - 1) {
      buffer  = str.substr(pos + 1);
      str = str.substr(0, pos);
    }
    else {
      buffer  = "";
    }
    std::string line;
    std::istringstream iss(str);
    while (getline(iss, line, '\x0a')) {
      _client->push_data(std::make_tuple(_id, line, _event_name));
    }
  }
  CloseHandle(_p2c[_W]);
  CloseHandle(_c2p[_R]);
  this->_is_alive = false;
}

void Process::despawn() {
  if ( ! _is_alive.has_value()) {
    return;
  }

  // thread0
  DWORD ret = WaitForSingleObject(_pi.hProcess, 0);
  if (ret == WAIT_TIMEOUT) {
    TerminateProcess(_pi.hProcess, 0);
    ret = WaitForSingleObject(_pi.hProcess, INFINITE);
  }
  DWORD exit_code;
  GetExitCodeProcess(_pi.hProcess, &exit_code);
  std::cout << "Process exited at " << exit_code << std::endl;
  CloseHandle(_pi.hProcess);
  _th.join();

  _is_alive = std::nullopt;

  _pool[_id]  = false;
  _used--;
}
