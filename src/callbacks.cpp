#include "callbacks.hpp"
#include "UserData.hpp"
#include "packedmessage.h"

#include "hmp_backend.pb.h"

#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>

#include <memory>

int from_digit_to_bitmask(const int digit) {
  auto table =
      std::array<int, 12>{1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048};

  return table.at(digit);
}

bool should_stop_play(const unsigned int base, const unsigned int digit) {
  return (base & digit) != 0;
}

static const int dtmf_tab[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                                 '8', '9', '*', '#', 'A', 'B', 'C', 'D'};

void collect_rtp_cb(RtpSession *session, unsigned long type, void *userData,
                    unsigned long dummy) {
  auto pud{static_cast<std::shared_ptr<UserData> *>(userData)};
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

  std::cout << "[recv_tev_cb] no bargein\n";
  /*responding via networking*/
  resp->set_type(
      hmp_backend::Response_ResponseType::Response_ResponseType_NOTIFY_DTMF);
  std::vector<uint8_t> writebuf;
  PackedMessage<hmp_backend::Response> resp_msg(resp);
  resp_msg.pack(writebuf);
  boost::asio::write(*((*pud)->socket), boost::asio::buffer(writebuf));
}

void bargein_rtp_cb(RtpSession *session, unsigned long type, void *userData,
                    unsigned long dummy) {
  auto bs{static_cast<BargeinSession *>(userData)};
  std::cout << "[" << bs->resourceID << "]Receiving telephony event[" << type
            << "] userData[" << userData << "] session[" << session << "]\n";
  if (type < 16) {
    bs->bargeinDigit = dtmf_tab[type];

    auto digit = from_digit_to_bitmask(type);
    std::cout << "[" << bs->resourceID << "]  digit [" << digit << "] type["
              << type << "] mask[" << bs->bargeinMask << "]\n";
    auto should = should_stop_play(bs->bargeinMask, digit);

    std::cout << "[" << bs->resourceID << "] This is dtmf [" << dtmf_tab[type]
              << "] should[" << should << "]\n";

    if (should) {
      std::cout << "[recv_tev_cb] bargein, stop playing!!!!!!!!!!\n";
      {
        std::unique_lock<std::mutex> lk(bs->mx);
        bs->ready = true;
        bs->cv.notify_all();
      }
    }
  }
}

void play_bargein_filter_cb(void *ud, MSFilter *f, unsigned int event,
                            void *eventdata) {
  auto userData{static_cast<BargeinSession *>(ud)};

  switch (event) {
    case MS_FILE_PLAYER_EOF: {
      std::cout << "MS_FILE_PLAYER_EOF\n";

      {
        std::unique_lock<std::mutex> lk(userData->mx);
        userData->ready = true;
        userData->cv.notify_all();
      }

      ms_message("EndOfFile received");

      break;
    } break;
    default: { std::cout << "Event not recognized [" << event << "]\n"; }
  }
}

void play_filter_cb(void *ud, MSFilter *f, unsigned int event,
                    void *eventdata) {
  auto userDataP{static_cast<std::shared_ptr<UserData> *>(ud)};
  auto userData{*userDataP};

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