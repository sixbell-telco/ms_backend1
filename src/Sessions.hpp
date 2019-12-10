
#ifndef __SESSIONS_QEFIQEWJFOQIJWEF__
#define __SESSIONS_QEFIQEWJFOQIJWEF__

#include "UserData.hpp"

#include <iostream>
#include <memory>
#include <mutex>
#include <unordered_map>

class Sessions {
 public:
  void add(std::string key) {
    std::lock_guard<std::mutex> guard(_m);
    _sessions.emplace(key, std::make_shared<UserData>());
  }

  void erase(std::string key) {
    std::lock_guard<std::mutex> guard(_m);
    _sessions.erase(key);
  }

  std::shared_ptr<UserData> &get(std::string key) {
    std::lock_guard<std::mutex> guard(_m);
    return _sessions[key];
  }

 private:
  std::unordered_map<std::string, std::shared_ptr<UserData>> _sessions;
  std::mutex _m;
};
#endif  //__SESSIONS_QEFIQEWJFOQIJWEF__