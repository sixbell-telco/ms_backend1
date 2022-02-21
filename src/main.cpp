
#include <boost/log/core.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/trivial.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>
#include <boost/log/utility/setup/file.hpp>
#include <boost/program_options.hpp>

#include "AsioGenericServer.hpp"
#include "MediaProxy.hpp"

namespace po = boost::program_options;
namespace logging = boost::log;
namespace keywords = boost::log::keywords;

const int FAIL = -1;
const int SUCCESS = 0;

void init_logging(const int port) {
    logging::register_simple_formatter_factory<logging::trivial::severity_level,
                                               char>("Severity");

    logging::core::get()->set_filter(logging::trivial::severity >=
                                     logging::trivial::trace);

    logging::add_common_attributes();
}

int main(int argc, char *argv[]) {
    po::options_description desc("Allowed options");
    desc.add_options()("help", "produce help message")(
        "port", po::value<int>(),
        "port where the server will be listening, "
        "default - 4448")("ip", po::value<std::string>(),
                          "ip where the server will be "
                          "listening, default - "
                          "127.0.0.1")("rxThreads", po::value<int>(),
                                       "set the number "
                                       "of threads "
                                       "used to "
                                       "receive "
                                       "incoming "
                                       "connections, "
                                       "default "
                                       " - number of "
                                       "cores of the "
                                       "machine");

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

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "port was set to[" << port << "]";
    } else {
        port = 4448;

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "port was not specified, default[" << port << "]";
    }

    std::string ip = "127.0.0.1";
    if (vm.count("ip") != 0) {
        ip = vm["ip"].as<std::string>();

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "ip was set to[" << ip << "]";

    } else {
        ip = "127.0.0.1";

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "ip was not specified, default[" << ip << "]";
    }

    auto rxThreads{-1};
    if (vm.count("rxThreads") != 0) {
        rxThreads = vm["rxThreads"].as<int>();

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "reception threads number was set to[" << rxThreads << "]";
    } else {
        rxThreads = std::thread::hardware_concurrency();

        BOOST_LOG_TRIVIAL(info)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "reception thread's number was not specified, "
               "using hardware automatic detection["
            << rxThreads << "]";
    }

    init_logging(port);

    /* BOOST_LOG_TRIVIAL(trace) << "This is an informational severity message";
    BOOST_LOG_TRIVIAL(debug) << "This is an informational severity message";
    BOOST_LOG_TRIVIAL(info) << "This is an informational severity message";
    BOOST_LOG_TRIVIAL(warning) << "This is an informational severity message";
    BOOST_LOG_TRIVIAL(error) << "This is an informational severity message";
    BOOST_LOG_TRIVIAL(fatal) << "This is an informational severity message";*/

    try {
        AsioGenericServer<MediaProxy> server(rxThreads);

        server.start(ip, port);

    } catch (std::exception &e) {
        BOOST_LOG_TRIVIAL(error)
            << "[" << static_cast<const char *>(__FUNCTION__) << "]"
            << "[" << e.what() << "]";
    }

    return SUCCESS;
}
