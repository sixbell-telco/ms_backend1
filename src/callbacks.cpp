#include "callbacks.hpp"

#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>

#include <boost/log/trivial.hpp>
#include <memory>

#include "Sessions.hpp"
#include "UserData.hpp"
#include "hmp_backend.pb.h"
#include "packedmessage.h"

void play_filter_cb(void *ud, MSFilter *f, unsigned int event,
                    void *eventdata) {
    auto userDataP{static_cast<std::shared_ptr<UserData> *>(ud)};
    auto userData{*userDataP};
    auto sessions = userData->sessions;

    switch (event) {
        case MS_FILE_PLAYER_EOF: {
            BOOST_LOG_TRIVIAL(info)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] MS_FILE_PLAYER_EOF";

            if (sessions->isReleasing(userData->resourceID)) {
                BOOST_LOG_TRIVIAL(trace)
                    << "[" << static_cast<const char *>(__FUNCTION__) << "]["
                    << userData->resourceID << "]IS SAFE TO RELEASE";
                {
                    std::unique_lock<std::mutex> lk(userData->mx);
                    userData->ready = true;
                    userData->cv.notify_one();
                }
            } else {
                BOOST_LOG_TRIVIAL(trace)
                    << "[" << static_cast<const char *>(__FUNCTION__) << "]["
                    << userData->resourceID << "]IS NOT SAFE TO RELEASE";
            }

            break;
        } break;
        default: {
            /*BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] Event not recognized["
                << event << "]";*/
        }
    }
}

void multiplay_filter_cb(void *ud, MSFilter *f, unsigned int event,
                         void *eventdata) {
    auto userDataP{static_cast<std::shared_ptr<UserData> *>(ud)};
    auto userData{*userDataP};
    auto sessions = userData->sessions;

    switch (event) {
        case MS_FILE_PLAYER_EOF: {
            ++userData->eofCounter;
            BOOST_LOG_TRIVIAL(info)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] MS_FILE_PLAYER_EOF ready["
                << userData->ready << "] numberOfEof[" << userData->numberOfEof
                << "] eofCounter[" << userData->eofCounter << "]";

            if (sessions->isReleasing(userData->resourceID)) {
                BOOST_LOG_TRIVIAL(trace)
                    << "[" << static_cast<const char *>(__FUNCTION__) << "]["
                    << userData->resourceID << "]IS SAFE TO RELEASE";

                if ((!userData->ready) &&
                    (userData->numberOfEof == userData->eofCounter)) {
                    std::unique_lock<std::mutex> lk(userData->mx);
                    userData->ready = true;
                    BOOST_LOG_TRIVIAL(info)
                        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                        << "[" << userData->resourceID << "] notifying.....";
                    userData->cv.notify_one();
                }
            } else {
                BOOST_LOG_TRIVIAL(trace)
                    << "[" << static_cast<const char *>(__FUNCTION__) << "]["
                    << userData->resourceID << "]IS NOT SAFE TO RELEASE";
            }

            break;
        } break;
        default: {
            /*BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] Event not recognized["
                << event << "]";*/
        }
    }
}
