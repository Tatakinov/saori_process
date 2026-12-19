#include "saori.h"

#include <cstdlib>
#include <iostream>
#include <optional>
#include <sstream>
#include <unordered_map>

#include "child_process.h"
#include "request.h"
#include "response.h"
#include "sstp_client.h"

static SstpClient client  = SstpClient();
static std::unordered_map<int, std::shared_ptr<Process>> list = std::unordered_map<int, std::shared_ptr<Process>>();

void __initialize() {
}

void __finalize() {
  for (auto pair : list) {
    pair.second->despawn();
  }
  client.finalizeWindow();
}

bool __load(std::string path) {
  client.initializeWindow();
  return true;
}

bool __unload() {
  __finalize();
  return true;
}

std::string __request(std::string request) {
  Base::Request req = Base::Request::parse(request);
  //std::cout << static_cast<std::string>(req) << std::endl;
  if (req.getCommand() == "GET Version") {
    Base::Response res{204, "No Content", "SAORI/1.0"};
    return res;
  }
  if ( ! req["Argument0"].has_value()) {
    Base::Response res{400, "Bad Request", "SAORI/1.0"};
    return res;
  }
  std::string command = req["Argument0"].value();
  if (command == "uniqueid") {
    if ( ! req["Argument1"].has_value()) {
      Base::Response res{400, "Bad Request", "SAORI/1.0"};
      return res;
    }
    //std::cout << "UniqId" << std::endl;
    //std::cout << req["Argument1"].value() << std::endl;
    client.setUniqId(req["Argument1"].value());
    Base::Response res{204, "No Content", "SAORI/1.0"};
    return res;
  }
  else if (command == "spawn") {
    std::string cmd_line;
    bool  chdir = true;
    std::string event_name  = "OnReceiveFromChildProcess";
    std::shared_ptr<Process> process  = std::make_shared<Process>(&client);
    if ( ! req["Argument1"].has_value()) {
      Base::Response res{400, "Bad Request", "SAORI/1.0"};
      return res;
    }
    if (req["Argument2"].has_value()) {
      std::cout << "Argument2" << std::endl;
      cmd_line  = req["Argument2"].value();
    }
    if (req["Argument3"].has_value()) {
      //std::cout << "Argument3" << std::endl;
      chdir = (req["Argument3"].value() != "false");
    }
    if (req["Argument4"].has_value()) {
      event_name  = req["Argument4"].value();
    }
    if (process->spawn(req["Argument1"].value(), cmd_line, chdir, event_name)) {
      Base::Response res{200, "OK", "SAORI/1.0"};
      std::cout << "new process id: " << process->getId() << std::endl;
      list.emplace(process->getId(), process);
      res.set("Result", process->getId());
      return res;
    }
    Base::Response res{200, "OK", "SAORI/1.0"};
    res.set("Result", -1);
    return res;
  }
  else if (command == "despawn") {
    if ( ! req["Argument1"].has_value()) {
      Base::Response res{400, "Bad Request", "SAORI/1.0"};
      return res;
    }
    std::istringstream iss(req["Argument1"].value());
    int id  = -1;
    iss >> id;
    try {
      std::cout << "delete process id: " << list.at(id)->getId() << std::endl;
      list.at(id)->despawn();
      list.erase(id);
    }
    catch (std::out_of_range &err) {
      std::cout << "invalid index: " << id << std::endl;
    }
    Base::Response res{204, "No Content", "SAORI/1.0"};
    return res;
  }
  else if (command == "send") {
    if ( ! req["Argument1"].has_value() || ! req["Argument2"].has_value()) {
      Base::Response res{400, "Bad Request", "SAORI/1.0"};
      return res;
    }
    std::istringstream iss(req["Argument1"].value());
    int id  = -1;
    iss >> id;
    try {
      list.at(id)->send(req["Argument2"].value());
    }
    catch (std::out_of_range &err) {
      std::cout << "invalid index: " << id << std::endl;
    }
  }
  Base::Response res{204, "No Content", "SAORI/1.0"};
  return res;
}
