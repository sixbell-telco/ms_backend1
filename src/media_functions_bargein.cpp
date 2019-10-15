
#include "media_functions_bargein.hpp"
#include "packedmessage.h"

#include <thread>

void async_bargein_rfc2833(Sessions &sessions,
                           const std::shared_ptr<hmp_backend::Request> &req,
                           MSFactory *factory,
                           boost::asio::ip::tcp::socket &socket) {
  std::cout << "[" << req->session_id() << "] [async_bargein_rfc2833]\n";
  std::thread th([&sessions, req, factory, &socket]() {
    std::condition_variable cv;
    std::mutex mx;
    bool ready = false;
    UserData dataS;
    dataS.resourceID = req->session_id();
    dataS.bargeinDigit = -1;

    std::thread playWorker([req, factory, &cv, &mx, &ready, &dataS]() {
      sync_play_bargein(req, factory, cv, mx, ready, dataS);
    });

    std::thread dtmfWorker(
        [&sessions, req, factory, &socket, &cv, &mx, &ready, &dataS]() {
          sync_start_dtmf_bargein_rfc2833(sessions, req, factory, socket, cv,
                                          mx, ready, dataS);
        });

    std::cout << "[" << req->session_id() << "]waiting for workers...\n";

    playWorker.join();

    std::cout << "[" << req->session_id() << "]play done!!!!["
              << /*dataS.secondaryLoop*/ 0 << "]";

    dtmfWorker.join();

    std::cout << "[" << req->session_id() << "]dtmf done!!!!";

    std::shared_ptr<hmp_backend::Response> resp(new hmp_backend::Response);
    auto playDone = new (hmp_backend::Response_PlayDone);

    playDone->set_bargein_digit(dataS.bargeinDigit);
    resp->set_allocated_play_done(playDone);
    resp->set_type(
        hmp_backend::Response_ResponseType::Response_ResponseType_PLAY_DONE);
    resp->set_session_id(req->session_id());

    std::vector<uint8_t> writebuf;
    PackedMessage<hmp_backend::Response> resp_msg(resp);
    resp_msg.pack(writebuf);
    boost::asio::write(socket, boost::asio::buffer(writebuf));
  });
  th.detach();
}

void sync_play_bargein(const std::shared_ptr<hmp_backend::Request> &req,
                       MSFactory *factory, std::condition_variable &cv,
                       std::mutex &mx, bool &ready, UserData &dataS) {
  std::cout << "[" << req->session_id() << "] [sync_play_bargein]\n";
}
void sync_start_dtmf_bargein_rfc2833(
    Sessions &sessions, const std::shared_ptr<hmp_backend::Request> &req,
    MSFactory *factory, boost::asio::ip::tcp::socket &socket,
    std::condition_variable &cv, std::mutex &mx, bool &ready, UserData &dataS) {
  std::cout << "[" << req->session_id()
            << "] [sync_start_dtmf_bargein_rfc2833]\n";
}