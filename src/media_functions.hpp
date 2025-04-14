#ifndef __MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__
#define __MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__

#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>
#include <mediastreamer2/msticker.h>
#include <ortp/rtpsession.h>

#include <boost/asio.hpp>

#include "Sessions.hpp"
#include "hmp_backend.pb.h"
#include "src/persistent_stats.hpp"

void net_sync_stop_record(Sessions &sessions,
                          const std::shared_ptr<hmp_backend::Request> &req,
                          boost::asio::ip::tcp::socket &socket);

void sync_stop_record(Sessions &sessions,
                      const std::shared_ptr<hmp_backend::Request> &req);

void net_async_start_record(Sessions &sessions,
                            const std::shared_ptr<hmp_backend::Request> &req,
                            MSFactory *factory,
                            boost::asio::ip::tcp::socket &socket);

void net_sync_start_record(Sessions &sessions,
                           const std::shared_ptr<hmp_backend::Request> &req,
                           MSFactory *factory,
                           boost::asio::ip::tcp::socket &socket);

int sync_start_record(Sessions &sessions,
                      const std::shared_ptr<hmp_backend::Request> &req,
                      MSFactory *factory, boost::asio::ip::tcp::socket &socket);

void net_async_play(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory, boost::asio::ip::tcp::socket &socket,
                    stats_tracker_t *tracker);
void net_async_multi_play(Sessions &sessions,
                          const std::shared_ptr<hmp_backend::Request> &req,
                          MSFactory *factory,
                          boost::asio::ip::tcp::socket &socket);

void net_sync_play(Sessions &sessions,
                   const std::shared_ptr<hmp_backend::Request> &req,
                   MSFactory *factory, boost::asio::ip::tcp::socket &socket,
                   stats_tracker_t *tracker);
void net_sync_multi_play(Sessions &sessions,
                         const std::shared_ptr<hmp_backend::Request> &req,
                         MSFactory *factory,
                         boost::asio::ip::tcp::socket &socket);
int sync_play(Sessions &sessions,
              const std::shared_ptr<hmp_backend::Request> &req,
              MSFactory *factory, stats_tracker_t *tracker);
int sync_multi_play(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory);

void net_sync_stop_media(Sessions &sessions,
                         const std::shared_ptr<hmp_backend::Request> &req,
                         boost::asio::ip::tcp::socket &socket);
void sync_stop_media(Sessions &sessions,
                     const std::shared_ptr<hmp_backend::Request> &req);

#endif //__MEDIA_FUNCTIONS_IFOJIEORIJFEOIRFJ__
