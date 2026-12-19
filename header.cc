#include "header.h"

namespace Base {

Header::Header() {}

Header::~Header() {}

Header Header::parse(std::string str) {
  auto result = std::remove_if(str.begin(), str.end(),
      [](int ch) {return ch == '\x0d';}
  );
  str.erase(result, str.end());
  return parse(std::istringstream(str));
}

Header Header::parse(std::istringstream iss) {
  Header tmp;
  std::string header;
  while (std::getline(iss, header, '\x0a')) {
    decltype(header)::size_type pos  = header.find(':');
    if (pos == decltype(header)::npos) {
      // TODO warnings
      continue;
    }
    std::string key = header.substr(0, pos);
    std::string value = header.substr(pos + 2);
    tmp.set(key, value);
  }
  return tmp;
}

std::optional<std::string> Header::get(std::string key) const {
  try {
    return map_.at(key);
  }
  catch (std::exception e) {
    // TODO warnings
    return std::nullopt;
  }
}

void Header::set(std::string key, std::string value) {
  map_[key] = value;
}

void Header::set(std::string key, const char *value) {
  map_[key] = value;
}

void Header::set(std::string key, long value) {
  set(key, std::to_string(value));
}

void Header::set(std::string key, bool value) {
  set(key, value ? "true" : "false");
}

}
