#include "media_functions.hpp"

#include <fileref.h>
#include <tag.h>

#include <boost/log/trivial.hpp>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <thread>

#include "RTPPayload.hpp"
#include "UserData.hpp"
#include "callbacks.hpp"
#include "mediastreamer2/msfileplayer.h"
#include "mediastreamer2/msfilerec.h"
#include "mediastreamer2/msfilter.h"
#include "ortp/rtcp.h"
#include "ortp/rtp.h"
#include "ortp/rtpsession.h"
#include "packedmessage.h"

const int FAIL = -1;
const int SUCCESS = 0;

extern MSFactory *_factory;

void answer_start_record_done(const std::shared_ptr<hmp_backend::Request> &req,
                              boost::asio::ip::tcp::socket &socket) {
  auto resp{std::make_shared<hmp_backend::Response>()};
  resp->set_type(hmp_backend::Response_ResponseType::
                     Response_ResponseType_START_RECORD_DONE);
  resp->set_session_id(req->session_id());

  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);

  try {
    boost::asio::write(socket, boost::asio::buffer(writebuf));
  } catch (std::exception &e) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]["
        << req->session_id() << "][" << e.what() << "]";
  }
}

void answer_start_playing_done(const std::shared_ptr<hmp_backend::Request> &req,
                               boost::asio::ip::tcp::socket &socket) {
  auto resp{std::make_shared<hmp_backend::Response>()};
  resp->set_type(hmp_backend::Response_ResponseType::
                     Response_ResponseType_START_PLAYING_DONE);
  resp->set_session_id(req->session_id());

  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);

  try {
    boost::asio::write(socket, boost::asio::buffer(writebuf));
  } catch (std::exception &e) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]["
        << req->session_id() << "][" << e.what() << "]";
  }
}

void sync_stop_record(Sessions &sessions,
                      const std::shared_ptr<hmp_backend::Request> &req) {
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] exist?["
                          << sessions.exist(req->session_id()) << "]";

  auto ex{sessions.exist(req->session_id())};

  if (ex) {
    auto &data{sessions.get(req->session_id())};
    data->stopMedia = true;
    auto resourceID = data->resourceID;

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] stopping record in resourceID";

    {
      std::unique_lock<std::mutex> lk(data->mx);
      data->ready = true;
      data->cv.notify_one();
    }
  }
}

void net_sync_stop_record(Sessions &sessions,
                          const std::shared_ptr<hmp_backend::Request> &req,
                          boost::asio::ip::tcp::socket &socket) {
  sync_stop_record(sessions, req);
}

void net_async_start_record(Sessions &sessions,
                            const std::shared_ptr<hmp_backend::Request> &req,
                            MSFactory *factory,
                            boost::asio::ip::tcp::socket &socket) {
  std::thread th([&sessions, req, factory, &socket]() {
    net_sync_start_record(sessions, req, factory, socket);
  });

  th.detach();
}

void net_sync_start_record(Sessions &sessions,
                           const std::shared_ptr<hmp_backend::Request> &req,
                           MSFactory *factory,
                           boost::asio::ip::tcp::socket &socket) {
  sync_start_record(sessions, req, factory, socket);

  auto resp{std::make_shared<hmp_backend::Response>()};
  resp->set_type(hmp_backend::Response_ResponseType::
                     Response_ResponseType_STOP_RECORD_DONE);
  resp->set_session_id(req->session_id());
  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);
  try {
    boost::asio::write(socket, boost::asio::buffer(writebuf));
  } catch (std::exception &e) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]["
        << req->session_id() << "]catch[" << e.what() << "]";
  }
}

int sync_start_record(Sessions &sessions,
                      const std::shared_ptr<hmp_backend::Request> &req,
                      MSFactory *factory,
                      boost::asio::ip::tcp::socket &socket) {
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] recording....";

  RtpProfile rtp_profile;

  auto &data{session_factory(sessions, req->session_id())};

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] exist?["
                          << sessions.exist(req->session_id()) << "]";

  data->resourceID = req->session_id();
  data->sessions = &sessions;

  RTPPayload p{static_cast<RTPPayload>(req->payload_type())};
  switch (p) {
    case RTPPayload::G729: {
      rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                              &payload_type_g729);
      break;
    }

    default: {
      BOOST_LOG_TRIVIAL(error)
          << "[" << static_cast<const char *>(__FUNCTION__) << "]"
          << "[" << req->session_id()
          << "] this backend does not support codec[" << static_cast<int>(p)
          << "]";

      return FAIL;
    }
  }

  auto pt{rtp_profile_get_payload(&rtp_profile, req->payload_type())};
  if (pt == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] undefined payload type";
    return FAIL;
  }

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] clock rate["
                          << pt->clock_rate << "]";

  auto frecorder{ms_factory_create_filter(factory, MS_FILE_REC_ID)};
  if (frecorder == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a file recorder";

    return FAIL;
  }

  auto decoder{ms_factory_create_decoder(factory, pt->mime_type)};
  if (decoder == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get an decoder";

    return FAIL;
  }

  auto rtprecv{ms_factory_create_filter(factory, MS_RTP_RECV_ID)};
  if (rtprecv == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a rtprecv";

    return FAIL;
  }

  /*create RPT session with oRTP */
  auto rtp_session{rtp_session_new(RTP_SESSION_SENDRECV)};
  if (rtp_session == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a rtp session";
    return FAIL;
  }

  rtp_session_enable_rtcp(rtp_session, TRUE);
  rtp_session_set_local_addr(rtp_session, "0.0.0.0", req->port_local(), -1);
  rtp_session_set_symmetric_rtp(rtp_session, true);

  rtp_session_set_payload_type(rtp_session, req->payload_type());

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] local port for audio[" << req->port_local()
                          << "]";

  ms_filter_call_method(rtprecv, MS_RTP_RECV_SET_SESSION, rtp_session);

  auto sr{8000};
  auto nchannels{1};
  auto wavfile{req->start_record().file()};

  ms_filter_call_method(frecorder, MS_FILE_REC_OPEN, (void *)wavfile.c_str());
  // ms_filter_call_method(decoder, MS_FILTER_SET_SAMPLE_RATE, &sr);
  ms_filter_call_method(rtprecv, MS_FILTER_SET_SAMPLE_RATE, &sr);
  ms_filter_call_method(frecorder, MS_FILTER_SET_SAMPLE_RATE, &sr);
  ms_filter_call_method(frecorder, MS_FILTER_SET_NCHANNELS, &nchannels);

  ms_filter_call_method_noarg(frecorder, MS_FILE_REC_START);
  ms_filter_call_method(rtprecv, MS_RTP_RECV_SET_SESSION, rtp_session);

  ms_filter_link(rtprecv, 0, decoder, 0);
  ms_filter_link(decoder, 0, frecorder, 0);

  auto val{0};
  ms_filter_call_method(frecorder, MS_FILTER_GET_SAMPLE_RATE, &val);

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] sample rate[" << val
                          << "]";

  auto ticker{ms_ticker_new()};
  if (ticker == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to create a ticker";

    return FAIL;
  }
  ms_ticker_attach(ticker, rtprecv);

  auto stats{rtp_session_get_stats(rtp_session)};
  auto rtpJitterStats{rtp_session_get_jitter_stats(rtp_session)};

  // Log the initial statistics
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] Initial RTP Statistics:"
                          << " ssrc=" << rtp_session->snd.ssrc
                          << " packets_sent=" << stats->sent
                          << " packets_recv=" << stats->recv
                          << " packets_lost=" << stats->cum_packet_loss
                          << " jitter=" << rtpJitterStats->jitter;

  // UserData ud;
  ms_filter_add_notify_callback(frecorder, (MSFilterNotifyFunc)play_filter_cb,
                                &data, TRUE);

  auto fut = std::async(std::launch::async, [&req, &socket]() {
    answer_start_record_done(req, socket);
  });

  BOOST_LOG_TRIVIAL(trace) << "[" << static_cast<const char *>(__FUNCTION__)
                           << "]"
                           << "[" << req->session_id() << "] waiting...";
  {
    std::unique_lock<std::mutex> lk(data->mx);
    data->cv.wait(lk, [&data] { return data->ready; });
  }

  BOOST_LOG_TRIVIAL(trace) << "[" << static_cast<const char *>(__FUNCTION__)
                           << "]"
                           << "[" << req->session_id()
                           << "] cancelling  record...";

  // Log the final statistics
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] Final RTP Statistics:"
                          << " ssrc=" << rtp_session->snd.ssrc
                          << " packets_sent=" << stats->sent
                          << " packets_recv=" << stats->recv
                          << " packets_lost=" << stats->cum_packet_loss
                          << " jitter=" << rtpJitterStats->jitter;

  ms_filter_call_method_noarg(frecorder, MS_FILE_REC_STOP);
  ms_filter_call_method_noarg(frecorder, MS_FILE_REC_CLOSE);

  ms_ticker_detach(ticker, frecorder);
  /*destroying everything*/
  ms_filter_unlink(rtprecv, 0, decoder, 0);
  ms_filter_unlink(decoder, 0, frecorder, 0);

  if (rtp_session != nullptr) {
    rtp_session_destroy(rtp_session);
  }
  if (frecorder != nullptr) {
    ms_filter_destroy(frecorder);
  }
  if (decoder != nullptr) {
    ms_filter_destroy(decoder);
  }
  if (rtprecv != nullptr) {
    ms_filter_destroy(rtprecv);
  }
  if (ticker != NULL) {
    ms_ticker_destroy(ticker);
  }

  BOOST_LOG_TRIVIAL(trace) << "[" << static_cast<const char *>(__FUNCTION__)
                           << "]"
                           << "[" << req->session_id()
                           << "] tagging this file [" << wavfile.c_str() << "]";

  /*TagLib::FileRef fileWrite(wavfile.c_str());
  TagLib::Tag *t = fileWrite.tag();
  t->setTitle("mix this wav");
  fileWrite.save();*/

  sessions.erase(req->session_id());

  BOOST_LOG_TRIVIAL(trace) << "[" << static_cast<const char *>(__FUNCTION__)
                           << "]"
                           << "[" << req->session_id()
                           << "] record finished...";

  write_rtp_stats_to_csv(req->session_id(), stats, rtpJitterStats,
                         rtp_session->snd.ssrc);
  return SUCCESS;
}

void net_async_multi_play(Sessions &sessions,
                          const std::shared_ptr<hmp_backend::Request> &req,
                          MSFactory *factory,
                          boost::asio::ip::tcp::socket &socket) {
  std::thread th([&sessions, req, factory, &socket]() {
    net_sync_multi_play(sessions, req, factory, socket);
  });
  th.detach();
}

void net_async_play(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
  std::thread th([&sessions, req, factory, &socket]() {
    net_sync_play(sessions, req, factory, socket);
  });
  th.detach();
}

void net_sync_multi_play(Sessions &sessions,
                         const std::shared_ptr<hmp_backend::Request> &req,
                         MSFactory *factory,
                         boost::asio::ip::tcp::socket &socket) {
  sync_multi_play(sessions, req, factory);

  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
  resp->set_type(
      hmp_backend::Response_ResponseType::Response_ResponseType_PLAY_DONE);
  resp->set_session_id(req->session_id());
  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] answering to api play done";

  try {
    boost::asio::write(socket, boost::asio::buffer(writebuf));
  } catch (std::exception &e) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]["
        << req->session_id() << "]catch[" << e.what() << "]";
  }
}

void net_sync_play(Sessions &sessions,
                   const std::shared_ptr<hmp_backend::Request> &req,
                   MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
  sync_play(sessions, req, factory, socket);

  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
  resp->set_type(
      hmp_backend::Response_ResponseType::Response_ResponseType_PLAY_DONE);
  resp->set_session_id(req->session_id());
  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] answering to api play done";

  try {
    boost::asio::write(socket, boost::asio::buffer(writebuf));
  } catch (std::exception &e) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]["
        << req->session_id() << "]catch[" << e.what() << "]";
  }
}

int sync_play(Sessions &sessions,
              const std::shared_ptr<hmp_backend::Request> &req,
              MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
  RtpProfile rtp_profile;

  auto &data{session_factory(sessions, req->session_id())};

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] exist?["
                          << sessions.exist(req->session_id()) << "]";

  data->resourceID = req->session_id();
  data->sessions = &sessions;

  RTPPayload p{static_cast<RTPPayload>(req->payload_type())};
  switch (p) {
    case RTPPayload::G729: {
      rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                              &payload_type_g729);
      break;
    }

    default: {
      BOOST_LOG_TRIVIAL(error)
          << "[" << static_cast<const char *>(__FUNCTION__) << "]"
          << "[" << req->session_id()
          << "] this backend does not support codec[" << static_cast<int>(p)
          << "]";

      return FAIL;
    }
  }

  auto pt{rtp_profile_get_payload(&rtp_profile, req->payload_type())};
  if (pt == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] undefined payload type";
    return FAIL;
  }

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] clock rate["
                          << pt->clock_rate << "]";

  auto fplayer{ms_factory_create_filter(factory, MS_FILE_PLAYER_ID)};
  if (fplayer == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a file player";

    return FAIL;
  }

  auto encoder{ms_factory_create_encoder(factory, pt->mime_type)};
  if (encoder == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get an encoder";

    return FAIL;
  }

  auto rtpsend{ms_factory_create_filter(factory, MS_RTP_SEND_ID)};
  if (rtpsend == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a rtpsend";

    return FAIL;
  }

  /*create RPT session with oRTP */
  auto rtp_session{rtp_session_new(RTP_SESSION_SENDRECV)};
  if (rtp_session == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a rtp session";
    return FAIL;
  }

  rtp_session_enable_rtcp(rtp_session, TRUE);
  rtp_session_set_symmetric_rtp(rtp_session, true);

  rtp_session_set_local_addr(rtp_session, "0.0.0.0", req->port_local(),
                             req->port_local() + 1);
  rtp_session_set_remote_addr(rtp_session, req->ip_remote().c_str(),
                              req->port_remote());
  rtp_session_set_payload_type(rtp_session, req->payload_type());

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] local port for audio[" << req->port_local()
                          << "]";

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  auto sr{8000};
  auto wavfile{req->play().file()};

  ms_filter_call_method(fplayer, MS_FILE_PLAYER_OPEN, (void *)wavfile.c_str());
  ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);

  ms_filter_call_method_noarg(fplayer, MS_FILE_PLAYER_START);

  ms_filter_link(fplayer, 0, encoder, 0);
  ms_filter_link(encoder, 0, rtpsend, 0);

  auto val{0};
  ms_filter_call_method(fplayer, MS_FILTER_GET_SAMPLE_RATE, &val);

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] sample rate[" << val
                          << "]";

  auto ticker{ms_ticker_new()};
  if (ticker == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to create a ticker";

    return FAIL;
  }
  ms_ticker_attach(ticker, fplayer);

  auto stats{rtp_session_get_stats(rtp_session)};
  auto rtpJitterStats{rtp_session_get_jitter_stats(rtp_session)};

  // Log the initial statistics
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] Initial RTP Statistics:"
                          << " ssrc=" << rtp_session->snd.ssrc
                          << " packets_sent=" << stats->sent
                          << " packets_recv=" << stats->recv
                          << " packets_lost=" << stats->cum_packet_loss
                          << " jitter=" << rtpJitterStats->jitter;

  // UserData ud;
  ms_filter_add_notify_callback(fplayer, (MSFilterNotifyFunc)play_filter_cb,
                                &data, TRUE);

  // Send START_PLAYING_DONE response asynchronously just before starting to
  // play
  auto fut = std::async(std::launch::async, [&req, &socket]() {
    answer_start_playing_done(req, socket);
  });

  BOOST_LOG_TRIVIAL(trace) << "[" << static_cast<const char *>(__FUNCTION__)
                           << "]"
                           << "[" << req->session_id() << "] waiting...";
  {
    std::unique_lock<std::mutex> lk(data->mx);
    data->cv.wait(lk, [&data] { return data->ready; });
  }
  BOOST_LOG_TRIVIAL(trace) << "[" << static_cast<const char *>(__FUNCTION__)
                           << "]"
                           << "[" << req->session_id() << "] cancelled play...";
  // Log the final statistics
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] Final RTP Statistics:"
                          << " ssrc=" << rtp_session->snd.ssrc
                          << " packets_sent=" << stats->sent
                          << " packets_recv=" << stats->recv
                          << " packets_lost=" << stats->cum_packet_loss
                          << " jitter=" << rtpJitterStats->jitter;
  {
    std::unique_lock<std::mutex> lk(data->playDoneStopMediaMX);
    data->playDestruction = true;

    ms_ticker_detach(ticker, fplayer);
    /*destroying everything*/
    ms_filter_unlink(fplayer, 0, encoder, 0);
    ms_filter_unlink(encoder, 0, rtpsend, 0);

    if (rtp_session != nullptr) {
      rtp_session_destroy(rtp_session);
    }
    if (fplayer != nullptr) {
      ms_filter_destroy(fplayer);
    }
    if (encoder != nullptr) {
      ms_filter_destroy(encoder);
    }
    if (rtpsend != nullptr) {
      ms_filter_destroy(rtpsend);
    }
    if (ticker != NULL) {
      ms_ticker_destroy(ticker);
    }

    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] erasing session";
    // data->playDestruction = false;
    // logging if the sessions exists
    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] session exist["
        << sessions.exist(req->session_id()) << "]";

    sessions.erase(req->session_id());

    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] play finished...";
  }

  write_rtp_stats_to_csv(req->session_id(), stats, rtpJitterStats,
                         rtp_session->snd.ssrc);
  return SUCCESS;
}

int sync_multi_play(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory) {
  RtpProfile rtp_profile;

  auto &data{session_factory(sessions, req->session_id())};

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] exist?["
                          << sessions.exist(req->session_id()) << "]";

  data->resourceID = req->session_id();
  data->sessions = &sessions;

  RTPPayload p{static_cast<RTPPayload>(req->payload_type())};
  switch (p) {
    case RTPPayload::G729: {
      rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                              &payload_type_g729);
      break;
    }

    default: {
      BOOST_LOG_TRIVIAL(error)
          << "[" << static_cast<const char *>(__FUNCTION__) << "]"
          << "[" << req->session_id()
          << "] this backend does not support codec[" << static_cast<int>(p)
          << "]";

      return FAIL;
    }
  }

  auto pt{rtp_profile_get_payload(&rtp_profile, req->payload_type())};
  if (pt == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] undefined payload type";
    return FAIL;
  }

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] clock rate["
                          << pt->clock_rate << "]";

  auto fplayer{ms_factory_create_filter(factory, MS_FILE_PLAYER_ID)};
  if (fplayer == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a file player";

    return FAIL;
  }

  auto encoder{ms_factory_create_encoder(factory, pt->mime_type)};
  if (encoder == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get an encoder";

    return FAIL;
  }

  auto rtpsend{ms_factory_create_filter(factory, MS_RTP_SEND_ID)};
  if (rtpsend == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a rtpsend";

    return FAIL;
  }

  /*create RPT session with oRTP */
  auto rtp_session{rtp_session_new(RTP_SESSION_SENDRECV)};
  if (rtp_session == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to get a rtp session";
    return FAIL;
  }

  rtp_session_set_local_addr(rtp_session, "0.0.0.0", req->port_local(), -1);
  rtp_session_enable_rtcp(rtp_session, TRUE);
  rtp_session_set_symmetric_rtp(rtp_session, true);

  rtp_session_set_remote_addr(rtp_session, req->ip_remote().c_str(),
                              req->port_remote());
  rtp_session_set_payload_type(rtp_session, req->payload_type());

  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] local port for audio[" << req->port_local()
                          << "]";

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  auto sr{8000};

  auto files{req->multi_play().files()};

  ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);
  ms_filter_link(fplayer, 0, encoder, 0);
  ms_filter_link(encoder, 0, rtpsend, 0);

  auto ticker{ms_ticker_new()};
  if (ticker == nullptr) {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] not able to create a ticker";

    return FAIL;
  }
  ms_ticker_attach(ticker, fplayer);

  auto stats{rtp_session_get_stats(rtp_session)};
  auto rtpJitterStats{rtp_session_get_jitter_stats(rtp_session)};

  // Log the initial statistics
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] Initial RTP Statistics:"
                          << " ssrc=" << rtp_session->snd.ssrc
                          << " packets_sent=" << stats->sent
                          << " packets_recv=" << stats->recv
                          << " packets_lost=" << stats->cum_packet_loss
                          << " jitter=" << rtpJitterStats->jitter;

  for (auto i{0}; i < files.size(); ++i) {
    ms_filter_call_method(fplayer, MS_FILE_PLAYER_OPEN,
                          (void *)files[i].c_str());

    ms_filter_call_method_noarg(fplayer, MS_FILE_PLAYER_START);

    auto val{0};
    ms_filter_call_method(fplayer, MS_FILTER_GET_SAMPLE_RATE, &val);

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] sample rate[" << val << "]";

    data->numberOfEof = i + 1;

    ms_filter_add_notify_callback(
        fplayer, (MSFilterNotifyFunc)multiplay_filter_cb, &data, TRUE);

    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] playing[" << files[i] << "]";
    {
      std::unique_lock<std::mutex> lk(data->mx);
      BOOST_LOG_TRIVIAL(info)
          << "[" << static_cast<const char *>(__FUNCTION__) << "]"
          << "[" << data->resourceID << "] waiting.....";
      data->cv.wait(lk, [&data] { return data->ready; });
      BOOST_LOG_TRIVIAL(info)
          << "[" << static_cast<const char *>(__FUNCTION__) << "]"
          << "[" << data->resourceID << "] releasing.....";
    }
    BOOST_LOG_TRIVIAL(trace)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id() << "] ended playing[" << files[i] << "]";

    data->ready = false;
    data->eofCounter = 0;

    /*if (ticker != NULL) {
        ms_ticker_destroy(ticker);
    }*/
    if (data->stopMedia) {
      break;
    }
  }
  ms_ticker_detach(ticker, fplayer);

  // Log the final statistics
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id()
                          << "] Final RTP Statistics:"
                          << " ssrc=" << rtp_session->snd.ssrc
                          << " packets_sent=" << stats->sent
                          << " packets_recv=" << stats->recv
                          << " packets_lost=" << stats->cum_packet_loss
                          << " jitter=" << rtpJitterStats->jitter;

  ms_filter_unlink(fplayer, 0, encoder, 0);
  ms_filter_unlink(encoder, 0, rtpsend, 0);

  if (rtp_session != nullptr) {
    rtp_session_destroy(rtp_session);
  }
  if (fplayer != nullptr) {
    ms_filter_destroy(fplayer);
  }
  if (encoder != nullptr) {
    ms_filter_destroy(encoder);
  }
  if (rtpsend != nullptr) {
    ms_filter_destroy(rtpsend);
  }
  if (ticker != NULL) {
    ms_ticker_destroy(ticker);
  }

  sessions.erase(req->session_id());

  BOOST_LOG_TRIVIAL(trace) << "[" << static_cast<const char *>(__FUNCTION__)
                           << "]"
                           << "[" << req->session_id() << "] play finished...";

  write_rtp_stats_to_csv(req->session_id(), stats, rtpJitterStats,
                         rtp_session->snd.ssrc);
  return SUCCESS;
}

void sync_stop_media(Sessions &sessions,
                     const std::shared_ptr<hmp_backend::Request> &req) {
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "] exist?["
                          << sessions.exist(req->session_id()) << "]";

  auto ex{sessions.exist(req->session_id())};
  if (ex) {
    auto &data{sessions.get(req->session_id())};
    {
      std::unique_lock<std::mutex> lk(data->playDoneStopMediaMX);
      if (sessions.exist(req->session_id())) {
        if (data != nullptr) {
          data->stopMedia = true;
          auto resourceID = data->resourceID;

          BOOST_LOG_TRIVIAL(info)
              << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "[" << req->session_id()
              << "] stopping media in resourceID ex[" << ex << "]";

          {
            std::unique_lock<std::mutex> lk(data->mx);
            data->ready = true;
            data->cv.notify_one();
          }
        } else {
          BOOST_LOG_TRIVIAL(error)
              << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "[" << req->session_id()
              << "] data is nullptr, data not found on sessions map";
        }
      } else {
        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << req->session_id() << "] play is destroying the session";
      }
    }
  } else {
    BOOST_LOG_TRIVIAL(error)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << req->session_id()
        << "] session was already erase from sessions";
  }
}

void net_sync_stop_media(Sessions &sessions,
                         const std::shared_ptr<hmp_backend::Request> &req,
                         boost::asio::ip::tcp::socket &socket) {
  BOOST_LOG_TRIVIAL(info) << "[" << static_cast<const char *>(__FUNCTION__)
                          << "]"
                          << "[" << req->session_id() << "]";

  sync_stop_media(sessions, req);
}

void write_rtp_stats_to_csv(const std::string &session_id,
                            const rtp_stats_t *stats,
                            const jitter_stats_t *jitter_stats, uint32_t ssrc) {
  // Get current timestamp
  auto now = std::chrono::system_clock::now();
  auto now_time_t = std::chrono::system_clock::to_time_t(now);
  std::string timestamp = std::ctime(&now_time_t);
  timestamp = timestamp.substr(0, timestamp.length() - 1);  // Remove newline

  // Write CSV header
  std::cout << "timestamp,session_id,ssrc,packets_sent,packets_recv,packets_"
               "lost,jitter\n";

  // Write statistics
  std::cout << timestamp << "," << session_id << "," << ssrc << ","
            << stats->sent << "," << stats->recv << ","
            << stats->cum_packet_loss << "," << jitter_stats->jitter << "\n";
}
