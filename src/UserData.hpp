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
    int eofCounter{0};
    int numberOfEof{0};
};

#endif  //__USERDATA_QIFJQOWEIJFQOWIEFJ__
