
#ifndef __SESSIONS_QEFIQEWJFOQIJWEF__
#define __SESSIONS_QEFIQEWJFOQIJWEF__

#include <memory>
#include <mutex>
#include <unordered_map>

#include "UserData.hpp"

class Sessions {
   public:
    void add(std::string key) {
        std::lock_guard<std::mutex> guard(_m);
        sessions_.emplace(key, std::make_shared<UserData>());
    }

    void erase(std::string key) {
        std::lock_guard<std::mutex> guard(_m);
        sessions_.erase(key);
    }

    std::shared_ptr<UserData> &get(std::string key) {
        std::lock_guard<std::mutex> guard(_m);
        return sessions_[key];
    }

    bool exist(const std::string id) {
        if (sessions_.find(id) == sessions_.end()) {
            return false;
        };

        return true;
    }

   private:
    std::unordered_map<std::string, std::shared_ptr<UserData>> sessions_;
    std::mutex _m;
};
#endif  //__SESSIONS_QEFIQEWJFOQIJWEF__
