#ifndef __USERDATA_QIFJQOWEIJFQOWIEFJ__
#define __USERDATA_QIFJQOWEIJFQOWIEFJ__

#include <boost/asio.hpp>
#include <condition_variable>

struct UserData {
  UserData() { ready = false; }
  ~UserData() { ready = false; }

  std::condition_variable cv;
  std::mutex mx;
  bool ready;
  boost::asio::ip::tcp::socket *socket;
  std::string resourceID;
  int bargeinDigit;
  bool bargein;
};

#endif  //__USERDATA_QIFJQOWEIJFQOWIEFJ__