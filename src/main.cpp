
#include "AsioGenericServer.hpp"
#include "MediaProxy.hpp"

#include <boost/program_options.hpp>

#include <iostream>

namespace po = boost::program_options;

const int NUMBER_OF_REPETITIONS = 20;

const int FAIL = -1;
const int SUCCESS = 0;

int main(int argc, char *argv[]) {
  po::options_description desc("Allowed options");
  desc.add_options()("help", "produce help message")(
      "port", po::value<int>(),
      "port where the server will be listening, default - 4448")(
      "ip", po::value<std::string>(),
      "ip where the server will be listening, default - 127.0.0.1");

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
    port = 4448;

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

  try {
    auto rxThreads = std::thread::hardware_concurrency();
    std::cout << "number of threads for messages reception[" << rxThreads
              << "]\n";

    AsioGenericServer<MediaProxy> server(rxThreads);

    server.start(ip, port);

  } catch (std::exception &e) {
    std::cerr << e.what() << std::endl;
  }

  return SUCCESS;
}