#include "callbacks.hpp"
#include "UserData.hpp"
#include "packedmessage.h"

#include "hmp_backend.pb.h"

#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>

#include <memory>

static int dtmf_tab[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                           '8', '9', '*', '#', 'A', 'B', 'C', 'D'};

void recv_tev_cb(RtpSession *session, unsigned long type, void *userData,
                 unsigned long dummy) {
  std::shared_ptr<UserData> *pud =
      static_cast<std::shared_ptr<UserData> *>(userData);
  std::cout << "[" << (*pud)->resourceID << "]Receiving telephony event["
            << type << "] userData[" << userData << "] session[" << session
            << "]\n";
  if (type < 16) {
    std::cout << "[" << (*pud)->resourceID << "] This is dtmf ["
              << dtmf_tab[type] << "]\n";
  }
  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
  auto notify = new (hmp_backend::Response_NotifyDtmf);

  notify->set_digit(type);
  resp->set_allocated_notify_dtmf(notify);

  if ((*pud)->bargein) {
    std::cout << "[recv_tev_cb] bargein, stop playing!!!!!!!!!!n";
  } else {
    std::cout << "[recv_tev_cb] no bargein\n";
    /*responding via networking*/
    resp->set_type(
        hmp_backend::Response_ResponseType::Response_ResponseType_NOTIFY_DTMF);
    std::vector<uint8_t> writebuf;
    PackedMessage<hmp_backend::Response> resp_msg(resp);
    resp_msg.pack(writebuf);
    boost::asio::write(*((*pud)->socket), boost::asio::buffer(writebuf));
  }
}

void recv_tev_cb1(RtpSession *session, unsigned long type, void *userData,
                  unsigned long dummy) {
  UserData *ud = static_cast<UserData *>(userData);
  std::cout << "[" << ud->resourceID << "]Receiving telephony event[" << type
            << "] userData[" << userData << "] session[" << session << "]\n";
  if (type < 16) {
    std::cout << "[" << ud->resourceID << "] This is dtmf [" << dtmf_tab[type]
              << "]\n";
  }
  std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
  auto notify = new (hmp_backend::Response_NotifyDtmf);

  notify->set_digit(type);
  resp->set_allocated_notify_dtmf(notify);

  if (ud->bargein) {
    std::cout << "[recv_tev_cb] bargein, stop playing!!!!!!!!!!\n";
    {
      std::unique_lock<std::mutex> lk(ud->mx);
      ud->ready = true;
      ud->cv.notify_all();
    }
  } else {
    std::cout << "[recv_tev_cb] no bargein\n";
    /*responding via networking*/
    resp->set_type(
        hmp_backend::Response_ResponseType::Response_ResponseType_NOTIFY_DTMF);
    std::vector<uint8_t> writebuf;
    PackedMessage<hmp_backend::Response> resp_msg(resp);
    resp_msg.pack(writebuf);
    boost::asio::write(*(ud->socket), boost::asio::buffer(writebuf));
  }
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