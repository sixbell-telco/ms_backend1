
#include "media_functions.hpp"
#include "UserData.hpp"
#include "packedmessage.h"

#include <thread>

const int FAIL = -1;
const int SUCCESS = 0;

extern MSFactory *_factory;

void net_async_play(const std::shared_ptr<hmp_backend::Request> &req,
                    MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
  std::thread th(
      [req, factory, &socket]() { net_sync_play(req, factory, socket); });
  th.detach();
}

void net_async_start_dtmf_rfc2833(
    Sessions &sessions, const std::shared_ptr<hmp_backend::Request> &req,
    MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
  std::thread th([&sessions, req, factory, &socket]() {
    sync_start_dtmf_rfc2833(sessions, req, factory, socket);
  });
  th.detach();
}

void net_sync_play(const std::shared_ptr<hmp_backend::Request> &req,
                   MSFactory *factory, boost::asio::ip::tcp::socket &socket) {
  sync_play(req, factory);

  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
  resp->set_type(
      hmp_backend::Response_ResponseType::Response_ResponseType_PLAY_DONE);
  resp->set_session_id(req->session_id());
  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);
  boost::asio::write(socket, boost::asio::buffer(writebuf));
}

int sync_play(const std::shared_ptr<hmp_backend::Request> &req,
              MSFactory *factory) {
  RtpProfile rtp_profile;

  RTPPayload p = static_cast<RTPPayload>(req->payload_type());
  switch (p) {
    case RTPPayload::G729: {
      rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                              &payload_type_g729);
      break;
    }

    case RTPPayload::G711A: {
      rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                              &payload_type_pcma8000);
      break;
    }

    case RTPPayload::G711U: {
      rtp_profile_set_payload(&rtp_profile, req->payload_type(),
                              &payload_type_pcmu8000);
      break;
    }
  }

  PayloadType *pt = rtp_profile_get_payload(&rtp_profile, req->payload_type());
  if (pt == NULL) {
    std::cerr << "[ERROR] undefined payload type\n";
    return FAIL;
  }

  std::cout << "clock rate[" << pt->clock_rate << "]\n";

  MSFilter *fplayer = ms_factory_create_filter(factory, MS_FILE_PLAYER_ID);
  if (fplayer == NULL) {
    std::cerr << "[ERROR] not able to get a file player\n";
    return FAIL;
  }

  MSFilter *encoder = ms_factory_create_encoder(factory, pt->mime_type);
  if (encoder == NULL) {
    std::cerr << "[ERROR] not able to get an encoder\n";
    return FAIL;
  }

  MSFilter *rtpsend = ms_factory_create_filter(factory, MS_RTP_SEND_ID);
  if (rtpsend == NULL) {
    std::cerr << "[ERROR] not able to get a rtpsend\n";
    return FAIL;
  }

  /*create RPT session with oRTP */
  RtpSession *rtp_session = rtp_session_new(RTP_SESSION_SENDONLY);
  if (rtp_session == NULL) {
    std::cerr << "[ERROR] not able to get a rtp session\n";
    return FAIL;
  }

  rtp_session_set_remote_addr(rtp_session, req->ip_remote().c_str(),
                              req->port_remote());
  rtp_session_set_payload_type(rtp_session, req->payload_type());

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  int sr = 8000;

  std::string wavfile = req->play().file();
  ms_filter_call_method(fplayer, MS_FILE_PLAYER_OPEN, (void *)wavfile.c_str());
  ms_filter_call_method(encoder, MS_FILTER_SET_SAMPLE_RATE, &sr);

  ms_filter_call_method_noarg(fplayer, MS_FILE_PLAYER_START);

  ms_filter_link(fplayer, 0, encoder, 0);
  ms_filter_link(encoder, 0, rtpsend, 0);

  int val = 0;
  ms_filter_call_method(fplayer, MS_FILTER_GET_SAMPLE_RATE, &val);
  std::cout << "sample rate[" << val << "]\n";

  MSTicker *ticker = ms_ticker_new();
  if (ticker == NULL) {
    printf("[ERROR] not able to create a ticker\n");
    return FAIL;
  }
  ms_ticker_attach(ticker, fplayer);

  UserData ud;
  ms_filter_add_notify_callback(fplayer, (MSFilterNotifyFunc)callback, &ud,
                                TRUE);
  {
    std::unique_lock<std::mutex> lk(ud.mx);
    ud.cv.wait(lk, [&ud] { return ud.ready; });
  }

  ms_ticker_detach(ticker, fplayer);
  /*destroying everything*/
  ms_filter_unlink(fplayer, 0, encoder, 0);
  ms_filter_unlink(encoder, 0, rtpsend, 0);

  if (rtp_session != NULL) rtp_session_destroy(rtp_session);
  if (fplayer != NULL) ms_filter_destroy(fplayer);
  if (encoder != NULL) ms_filter_destroy(encoder);
  if (rtpsend != NULL) ms_filter_destroy(rtpsend);

  if (ticker != NULL) ms_ticker_destroy(ticker);

  return SUCCESS;
}

int sync_start_dtmf_rfc2833(Sessions &sessions,
                            const std::shared_ptr<hmp_backend::Request> &req,
                            MSFactory *factory,
                            boost::asio::ip::tcp::socket &socket) {
  std::cout << "[" << req->session_id() << "][sync_start_dtmf_rfc2833]\n";
  std::cout << "[" << req->session_id() << "][sync_start_dtmf_rfc2833] ["
            << &sessions << "]\n";

  UserData *ud = new UserData();
  sessions.add(req->session_id(), ud);
  // sessions.add(req->session_id());
  // auto &data = sessions.get(req->session_id());

  auto payloadType = 96;

  RtpProfile *rtp_profile = new RtpProfile();
  rtp_profile_set_payload(rtp_profile, payloadType,
                          &payload_type_telephone_event);

  MSFilter *rtprecv = ms_factory_create_filter(factory, MS_RTP_RECV_ID);
  if (rtprecv == NULL) {
    std::cerr << "[ERROR] not able to get a rtprecv\n";
    return FAIL;
  }

  MSFilter *voidsink = ms_factory_create_filter(factory, MS_VOID_SINK_ID);
  if (voidsink == NULL) {
    std::cerr << "[ERROR] not able to get a void filter\n";
    return FAIL;
  }

  /*create RPT session with oRTP */
  RtpSession *rtp_session = rtp_session_new(RTP_SESSION_RECVONLY);
  if (rtp_session == NULL) {
    std::cerr << "[ERROR] not able to get a rtp session\n";
    return FAIL;
  }

  auto rtpPort = 6004;
  auto rtpIP = "0.0.0.0";

  std::cout << "3\n";
  rtp_session_set_local_addr(rtp_session, rtpIP, rtpPort, -1);
  std::cout << "4\n";
  rtp_session_set_recv_payload_type(rtp_session, req->payload_type());
  std::cout << "4.1rtp_session[" << &rtp_session << "] rtp_profile["
            << rtp_profile << "]\n";
  rtp_session_set_profile(rtp_session, rtp_profile);
  std::cout << "4.2\n";
  rtp_session_set_payload_type(rtp_session, payloadType);
  std::cout << "5\n";
  /*rtp_session_set_scheduling_mode(rtp_session, 1);
  rtp_session_set_blocking_mode(rtp_session, 1);*/
  rtp_session_set_recv_buf_size(rtp_session, 256);

  ms_filter_call_method(rtprecv, MS_RTP_RECV_SET_SESSION, rtp_session);

  ms_filter_link(rtprecv, 0, voidsink, 0);

  MSTicker *ticker = ms_ticker_new();
  if (ticker == NULL) {
    printf("[ERROR] not able to create a ticker\n");
    return FAIL;
  }
  ms_ticker_attach(ticker, rtprecv);

  // UserData ud;
  ud->resourceID = req->session_id();
  ud->socket = &socket;
  rtp_session_signal_connect(rtp_session, "telephone-event",
                             (RtpCallback)recv_tev_cb, ud);

  std::cout << "waiting for events\n";
  {
    std::unique_lock<std::mutex> lk(ud->mx);
    ud->cv.wait(lk, [&ud] { return ud->ready; });
  }

  std::cout << "done reveiving RFC2833\n";

  ms_ticker_detach(ticker, rtprecv);
  ms_filter_unlink(rtprecv, 0, voidsink, 0);

  if (rtp_session != NULL) rtp_session_destroy(rtp_session);
  if (rtprecv != NULL) ms_filter_destroy(rtprecv);
  if (voidsink != NULL) ms_filter_destroy(voidsink);

  if (ticker != NULL) ms_ticker_destroy(ticker);

  return SUCCESS;
}

void sync_stop_dtmf(Sessions &sessions,
                    const std::shared_ptr<hmp_backend::Request> &req) {
  std::cout << "[" << req->session_id() << "][sync_stop_dtmf]\n";
  auto ud = sessions.get(req->session_id());

  std::cout << "[sync_stop_dtmd] resourceID[" << ud->resourceID << "]\n";

  // GstMessage *msg = gst_message_new_eos(nullptr);

  /*UserData userData;
  userData.loop = &(data->loop);
  userData.socket = nullptr;
  userData.bargein = false;
  userData.sessionID = req->session_id();

  net_bus_call(nullptr, msg, &userData);*/
  {
    std::unique_lock<std::mutex> lk(ud->mx);
    ud->ready = true;
    ud->cv.notify_one();
  }

  std::cout << "[sync_stop_dtmd] Stop DTMF done!!! resourceID["
            << ud->resourceID << "]\n";
}

void net_sync_stop_dtmf(Sessions &sessions,
                        const std::shared_ptr<hmp_backend::Request> &req,
                        MSFactory *factory,
                        boost::asio::ip::tcp::socket &socket) {
  std::cout << "[" << req->session_id() << "][net_sync_stop_dtmf]\n";
  sync_stop_dtmf(sessions, req);

  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
  resp->set_type(
      hmp_backend::Response_ResponseType::Response_ResponseType_STOP_DTMF_DONE);
  resp->set_session_id(req->session_id());

  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);
  boost::asio::write(socket, boost::asio::buffer(writebuf));
}

static int dtmf_tab[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                           '8', '9', '*', '#', 'A', 'B', 'C', 'D'};

void recv_tev_cb(RtpSession *session, unsigned long type, void *userData,
                 unsigned long dummy) {
  UserData *ud = static_cast<UserData *>(userData);
  std::cout << "[" << ud->resourceID << "]Receiving telephony event[" << type
            << "] userData[" << userData << "] session[" << session << "]\n";
  if (type < 16) {
    std::cout << "[" << ud->resourceID << "] This is dtmf [" << dtmf_tab[type]
              << "]\n";
  }
  // dtmf_count++;
  /*UserData *ud = static_cast<UserData *>(userData);
  {
    std::unique_lock<std::mutex> lk(ud->mx);
    ud->ready = true;
    ud->cv.notify_one();
  }*/
  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
  auto notify = new (hmp_backend::Response_NotifyDtmf);

  notify->set_digit(type);
  resp->set_allocated_notify_dtmf(notify);

  /*responding via networking*/
  resp->set_type(
      hmp_backend::Response_ResponseType::Response_ResponseType_NOTIFY_DTMF);
  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);
  // std::cout << "sending back message to client with digit [" << type <<
  // "]\n";
  boost::asio::write(*(ud->socket), boost::asio::buffer(writebuf));
}

void callback(void *ud, MSFilter *f, unsigned int event, void *eventdata) {
  UserData *userData = static_cast<UserData *>(ud);

  switch (event) {
    case MS_FILE_PLAYER_EOF: {
      std::cout << "MS_FILE_PLAYER_EOF\n";

      {
        std::unique_lock<std::mutex> lk(userData->mx);
        userData->ready = true;
        userData->cv.notify_one();
      }

      ms_message("EndOfFile received");

      break;
    } break;
    default: { std::cout << "Event not recognized [" << event << "]\n"; }
  }
}