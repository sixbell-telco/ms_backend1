#ifndef __USERDATA_QIFJQOWEIJFQOWIEFJ__
#define __USERDATA_QIFJQOWEIJFQOWIEFJ__

#include <boost/asio.hpp>
#include <condition_variable>

struct UserData {
  UserData() { ready = false; }
  ~UserData() { ready = false; }

  std::condition_variable cv;
  std::mutex mx;
  std::string resourceID;
  bool ready;
  boost::asio::ip::tcp::socket *socket;
};

struct BargeinSession {
  std::condition_variable cv;
  std::mutex mx;

  std::string resourceID;
  bool ready;
  int bargeinDigit;
  bool bargein;
};

#endif  //__USERDATA_QIFJQOWEIJFQOWIEFJ__