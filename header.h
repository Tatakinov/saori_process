#ifndef SAORI_PROCESS_HEADER_H_
#define SAORI_PROCESS_HEADER_H_

#include <algorithm>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>

namespace Base {

class Header {
  public:
    Header();
    ~Header();
    static Header parse(std::string str);
    static Header parse(std::istringstream iss);
    std::optional<std::string> get(std::string key) const;
    void set(std::string key, std::string value);
    void set(std::string key, const char *value);
    void set(std::string key, long value);
    inline void set(std::string key, int value) { set(key, static_cast<long>(value)); }
    void set(std::string key, bool value);
    void remove(std::string key);
    inline std::optional<std::string> operator[](std::string key) const {return get(key);}
    operator std::string() const {
      std::ostringstream oss;
      std::for_each(map_.begin(), map_.end(), [&oss](decltype(map_)::value_type pair) {
          if (pair.second.has_value()) {
            oss << pair.first << ": " << pair.second.value() << "\x0d\x0a";
          }
      });
      return oss.str();
    }
  private:
    std::unordered_map<std::string, std::optional<std::string> > map_;
};

}

#endif // SAORI_PROCESS_HEADER_H_
