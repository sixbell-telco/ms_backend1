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
  bool ready{false};
  boost::asio::ip::tcp::socket *socket;
};

struct BargeinSession {
  std::condition_variable cv;
  std::mutex mx;

  std::string resourceID;
  bool ready{false};
  int bargeinDigit{-1};
  int bargeinMask{-1};
};

#endif  //__USERDATA_QIFJQOWEIJFQOWIEFJ__