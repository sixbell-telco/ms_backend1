
#ifndef __MEDIA_FUNCTIONS_QIQWEOIFHQOWEHF__
#define __MEDIA_FUNCTIONS_QIQWEOIFHQOWEHF__

#include "Sessions.hpp"

#include "hmp_backend.pb.h"

#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

void async_bargein_rfc2833(Sessions &sessions,
                           const std::shared_ptr<hmp_backend::Request> &req,
                           MSFactory *factory,
                           boost::asio::ip::tcp::socket &socket);

int sync_play_bargein(const std::shared_ptr<hmp_backend::Request> &req,
                      MSFactory *factory, std::condition_variable &cv,
                      std::mutex &mx, bool &ready, UserData &dataS,
                      UserData &ud);

int sync_start_dtmf_bargein_rfc2833(
    Sessions &sessions, const std::shared_ptr<hmp_backend::Request> &req,
    MSFactory *factory, boost::asio::ip::tcp::socket &socket,
    std::condition_variable &cv, std::mutex &mx, bool &ready, UserData &dataS,
    UserData &ud);

#endif  //__MEDIA_FUNCTIONS_QIQWEOIFHQOWEHF__