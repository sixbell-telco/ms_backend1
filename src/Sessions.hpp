
#ifndef __SESSIONS_QEFIQEWJFOQIJWEF__
#define __SESSIONS_QEFIQEWJFOQIJWEF__

#include <memory>
#include <mutex>
#include <unordered_map>

#include "UserData.hpp"

class Sessions {
   public:
    Sessions() = default;
    Sessions(const Sessions&) = delete;
    Sessions& operator=(const Sessions&) = delete;

    friend std::shared_ptr<UserData>& session_factory(Sessions& sessions,
                                                      const std::string& id);

    void erase(std::string key) {
        std::lock_guard<std::mutex> guard(m_);
        sessions_.erase(key);
    }

    std::shared_ptr<UserData>& get(std::string key) {
        std::lock_guard<std::mutex> guard(m_);
        return sessions_[key];
    }

    bool exist(const std::string id) {
        std::lock_guard<std::mutex> guard(m_);
        if (sessions_.find(id) == sessions_.end()) {
            return false;
        }

        return true;
    }

    void releasing(const std::string key) {
        std::lock_guard<std::mutex> guard(m_);
        semaphores_[key] = false;
    }

    bool isReleasing(const std::string key) {
        std::lock_guard<std::mutex> guard(m_);
        return semaphores_[key];
    }

   private:
    bool unsafeExist(const std::string id) {
        if (semaphores_[id] != false) {
            if (sessions_.find(id) == sessions_.end()) {
                return false;
            }

        } else {
            return false;
        }
        return true;
    }

   private:
    std::unordered_map<std::string, std::shared_ptr<UserData>> sessions_;
    std::unordered_map<std::string, bool> semaphores_;
    std::mutex m_;
};
#endif  //__SESSIONS_QEFIQEWJFOQIJWEF__
