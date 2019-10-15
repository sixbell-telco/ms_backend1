
#ifndef __SESSIONS_QEFIQEWJFOQIJWEF__
#define __SESSIONS_QEFIQEWJFOQIJWEF__

#include "UserData.hpp"

#include <iostream>
#include <map>
#include <memory>
#include <mutex>

class Sessions {
 public:
  void add(std::string key, UserData *data) {
    std::cout << "[add]1 size[" << _sessions.size() << "]\n";
    std::lock_guard<std::mutex> guard(_m);
    std::cout << "[add]2\n";
    _sessions[key] = data;
    std::cout << "[add]3 size[" << _sessions.size() << "]\n";
  }

  void erase(std::string key) {
    std::lock_guard<std::mutex> guard(_m);
    _sessions.erase(key);
  }

  UserData *get(std::string key) {
    std::lock_guard<std::mutex> guard(_m);
    return _sessions[key];
  }

 private:
  std::map<std::string, UserData *> _sessions;
  std::mutex _m;
};

#endif  //__SESSIONS_QEFIQEWJFOQIJWEF__