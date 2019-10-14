#ifndef __MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__
#define __MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__

#include "hmp_backend.pb.h"

#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>
#include <mediastreamer2/mssndcard.h>
#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

#include <boost/asio.hpp>

#include <condition_variable>
#include <thread>

struct UserData {
  UserData();
  ~UserData();

  std::condition_variable cv;
  std::mutex mx;
  bool ready;
  boost::asio::ip::tcp::socket *socket;
};

enum class RTPPayload { G711U, G711A = 8, G729 = 18 };

void callback(void *user_data, MSFilter *f, unsigned int event,
              void *eventdata);
void recv_tev_cb(RtpSession *session, unsigned long type, void *userData,
                 unsigned long dummy);
void net_async_play(const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory, boost::asio::ip::tcp::socket &socket);
void net_async_start_dtmf_rfc2833(
    const std::shared_ptr<hmp_backend::Request> &req, MSFactory *factory,
    boost::asio::ip::tcp::socket &socket);

void net_sync_play(const std::shared_ptr<hmp_backend::Request> &req,
                   MSFactory *factory, boost::asio::ip::tcp::socket &socket);
int sync_play(const std::shared_ptr<hmp_backend::Request> &req,
              MSFactory *factory);
int sync_start_dtmf_rfc2833(const std::shared_ptr<hmp_backend::Request> &req,
                            MSFactory *factory,
                            boost::asio::ip::tcp::socket &socket);
void net_sync_stop_dtmf(const std::shared_ptr<hmp_backend::Request> &req,
                        MSFactory *factory,
                        boost::asio::ip::tcp::socket &socket);
void sync_stop_dtmf(const std::shared_ptr<hmp_backend::Request> &req);

#endif  //__MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__