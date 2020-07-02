#include "callbacks.hpp"

#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>

#include <boost/log/trivial.hpp>
#include <memory>

#include "UserData.hpp"
#include "hmp_backend.pb.h"
#include "packedmessage.h"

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

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << (*pud)->resourceID << "] Receiving telephony event[" << type
        << "] userData[" << userData << "] session[" << session << "]";

    if (type < 16) {
        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << (*pud)->resourceID << "] This is DTMF[" << dtmf_tab[type]
            << "]";
    }

    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
    auto notify = new (hmp_backend::Response_NotifyDtmf);

    notify->set_digit(type);
    resp->set_allocated_notify_dtmf(notify);

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << (*pud)->resourceID << "] no bargein";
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

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << bs->resourceID << "] Receiving telephony event[" << type
        << "] userData[" << userData << "] session[" << session << "]";
    if (type < 16) {
        auto digit = from_digit_to_bitmask(type);

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << bs->resourceID << "] digit[" << digit << "] type[" << type
            << "] mask[" << bs->bargeinMask << "]";

        auto should = should_stop_play(bs->bargeinMask, digit);

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << bs->resourceID << "] This is DTMF[" << dtmf_tab[type]
            << "] should[" << should << "]";

        if (should) {
            bs->bargeinDigit = dtmf_tab[type] - 48;
            BOOST_LOG_TRIVIAL(info)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << bs->resourceID << "] bargein, stop playing!!!!!";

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

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << userData->resourceID << "] Receiving something[" << event
        << "] userData[" << userData << "]";

    switch (event) {
        case MS_FILE_PLAYER_EOF: {
            BOOST_LOG_TRIVIAL(info)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] MS_FILE_PLAYER_EOF";

            {
                std::unique_lock<std::mutex> lk(userData->mx);
                userData->ready = true;
                userData->cv.notify_all();
            }

            break;
        } break;
        default: {
            BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] Event not recognized["
                << event << "]";
        }
    }
}

void play_filter_cb(void *ud, MSFilter *f, unsigned int event,
                    void *eventdata) {
    auto userDataP{static_cast<std::shared_ptr<UserData> *>(ud)};
    auto userData{*userDataP};

    BOOST_LOG_TRIVIAL(info)
        << "[" << static_cast<const char *>(__FUNCTION__) << "]"
        << "[" << userData->resourceID << "] Receiving something 1[" << event
        << "] userData[" << userData << "]";

    switch (event) {
        case MS_FILE_PLAYER_EOF: {
            BOOST_LOG_TRIVIAL(info)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] MS_FILE_PLAYER_EOF";
            {
                std::unique_lock<std::mutex> lk(userData->mx);
                userData->ready = true;
                userData->cv.notify_one();
            }

            break;
        } break;
        default: {
            BOOST_LOG_TRIVIAL(error)
                << "[" << static_cast<const char *>(__FUNCTION__) << "]"
                << "[" << userData->resourceID << "] Event not recognized["
                << event << "]";
        }
    }
}
