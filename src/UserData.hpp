#ifndef __USERDATA_QIFJQOWEIJFQOWIEFJ__
#define __USERDATA_QIFJQOWEIJFQOWIEFJ__

#include <boost/asio.hpp>
#include <condition_variable>

struct UserData {
    std::condition_variable cv;
    std::mutex mx;

    std::string resourceID{"-1"};
    bool ready{false};
    bool stopMedia{false};
    boost::asio::ip::tcp::socket *socket{nullptr};
};

struct BargeinSession {
    std::condition_variable cv;
    std::mutex mx;

    std::string resourceID{"-1"};
    bool ready{false};
    int bargeinDigit{-1};
    int bargeinMask{-1};
};

#endif  //__USERDATA_QIFJQOWEIJFQOWIEFJ__
