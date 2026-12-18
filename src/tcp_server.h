#ifndef TCP_SERVER_H_
#define TCP_SERVER_H_

#include <cstdint>

#include "logger.h"
#include "file_storage.h"

namespace vasyoogle::server {

class TcpServer {
public:
    TcpServer(storage::FileStorage& storage, logging::Logger& logger);
    int Run(std::uint16_t port);

private:
    storage::FileStorage& storage_;
    logging::Logger& logger_;
};

}  // namespace vasyoogle::server

#endif  // TCP_SERVER_H_
