#include <mediastreamer2/mscommon.h>
#include <mediastreamer2/msfileplayer.h>
#include <mediastreamer2/msrtp.h>
#include <mediastreamer2/mssndcard.h>
#include <mediastreamer2/msticker.h>

#include <ortp/rtpsession.h>

#include <boost/program_options.hpp>

#include <condition_variable>
#include <iostream>

namespace po = boost::program_options;

const int NUMBER_OF_REPETITIONS = 20;
const int PAYLOAD_TYPE = 18;

const int FAIL = -1;
const int SUCCESS = 0;

void callback(void *user_data, MSFilter *f, unsigned int event,
              void *eventdata);

struct UserData {
  UserData();
  ~UserData();

  std::condition_variable cv;
  std::mutex mx;
  bool ready;
};

UserData::UserData() { ready = false; }
UserData::~UserData() { ready = false; }

int play(std::string ip, int port) {
  RtpProfile rtp_profile;
  MSFactory *_factory = NULL;
  ortp_init();

  rtp_profile_set_payload(&rtp_profile, PAYLOAD_TYPE, &payload_type_g729);
  PayloadType *pt = rtp_profile_get_payload(&rtp_profile, PAYLOAD_TYPE);
  if (pt == NULL) {
    std::cerr << "[ERROR] undefined payload type\n";
    return FAIL;
  }

  std::cout << "payload[" << pt->mime_type << "]\n";
  std::cout << "clock rate[" << pt->clock_rate << "]\n";

  _factory = ms_factory_new_with_voip();

  MSFilter *fplayer = ms_factory_create_filter(_factory, MS_FILE_PLAYER_ID);
  if (fplayer == NULL) {
    std::cerr << "[ERROR] not able to get a file player\n";
    return FAIL;
  }

  MSFilter *encoder = ms_factory_create_encoder(_factory, pt->mime_type);
  if (encoder == NULL) {
    std::cerr << "[ERROR] not able to get an encoder\n";
    return FAIL;
  }

  MSFilter *rtpsend = ms_factory_create_filter(_factory, MS_RTP_SEND_ID);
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

  rtp_session_set_remote_addr(rtp_session, ip.c_str(), port);
  rtp_session_set_payload_type(rtp_session, PAYLOAD_TYPE);

  ms_filter_call_method(rtpsend, MS_RTP_SEND_SET_SESSION, rtp_session);

  int sr = 8000;
  int chan = 1;

  std::string wavfile = "bienvenidoTmp.wav";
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
  if (_factory != NULL) ms_factory_destroy(_factory);

  return SUCCESS;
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

int main(int argc, char *argv[]) {
  po::options_description desc("Allowed options");
  desc.add_options()("help", "produce help message")(
      "port", po::value<int>(),
      "port where audio will be send, default - 6002")(
      "ip", po::value<std::string>(),
      "ip where audio will be send, default - 127.0.0.1");

  po::variables_map vm;
  po::store(po::parse_command_line(argc, argv, desc), vm);
  po::notify(vm);

  if (vm.count("help") != 0) {
    std::cout << desc << '\n';
    return -1;
  }

  int port = -1;
  if (vm.count("port") != 0) {
    port = vm["port"].as<int>();

    std::cout << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "port was set to[" << port << "]\n";
  } else {
    port = 6002;

    std::cout << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "port was not specified, default[" << port << "]\n";
  }

  std::string ip = "127.0.0.1";
  if (vm.count("ip") != 0) {
    ip = vm["ip"].as<std::string>();

    std::cout << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "ip was set to[" << ip << "]\n";
  } else {
    ip = "127.0.0.1";

    std::cout << "[" << static_cast<const char *>(__FUNCTION__) << "]"
              << "ip was not specified, default[" << ip << "]\n";
  }

  for (int i = 0; i < NUMBER_OF_REPETITIONS; ++i) {
    std::cout << "\nplaying number[" << i << "]\n";

    int ret = play(ip, port);
    if (ret != SUCCESS) {
      std::cerr << "[ERROR] not able to play file, exiting!!!!!\n";
      return FAIL;
    }
  }

  return SUCCESS;
}