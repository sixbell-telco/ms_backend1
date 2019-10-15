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
};
struct UserData1 {
  UserData1() { ready = false; }
  ~UserData1() { ready = false; }

  bool ready;
  boost::asio::ip::tcp::socket *socket;
  std::string resourceID;
};

#endif  //__USERDATA_QIFJQOWEIJFQOWIEFJ__