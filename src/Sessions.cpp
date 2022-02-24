#include "Sessions.hpp"

#include <boost/log/trivial.hpp>
#include <memory>

#include "src/UserData.hpp"

std::shared_ptr<UserData>& session_factory(Sessions& sessions,
                                           const std::string& id) {
    std::lock_guard<std::mutex> guard(sessions.m_);

    if (!sessions.unsafeExist(id)) {
        BOOST_LOG_TRIVIAL(trace)
            << "[" << static_cast<const char*>(__FUNCTION__) << "][" << id
            << "]session does NOT exist";
        sessions.sessions_.emplace(id, std::make_shared<UserData>());
        // sessions.sessions_[id].get()->mainPipe.set(id);
        // sessions.semaphores_[id] = true;
    } else {
        BOOST_LOG_TRIVIAL(trace)
            << "[" << static_cast<const char*>(__FUNCTION__) << "][" << id
            << "]session does exist";
    }
    return sessions.sessions_[id];
}
