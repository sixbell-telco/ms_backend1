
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

  try {
    AsioGenericServer<MediaProxy> server(2);

    std::cout << "1\n";
    server.start("127.0.0.1", 4446);
    std::cout << "2\n";

  } catch (std::exception &e) {
    std::cerr << e.what() << std::endl;
  }

  /*for (int i = 0; i < NUMBER_OF_REPETITIONS; ++i) {
    std::cout << "\nplaying number[" << i << "]\n";

    int ret = play(ip, port);
    if (ret != SUCCESS) {
      std::cerr << "[ERROR] not able to play file, exiting!!!!!\n";
      return FAIL;
    }
  }*/

  return SUCCESS;
}