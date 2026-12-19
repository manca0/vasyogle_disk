#include <catch2/catch_test_macros.hpp>

#include "logger.h"

TEST_CASE("Logger accepts informational, warning and error messages") {
    vasyoogle::logging::Logger logger;
    CHECK_NOTHROW(logger.Info("Storage module check: info"));
    CHECK_NOTHROW(logger.Warning("Storage module check: warning"));
    CHECK_NOTHROW(logger.Error("Storage module check: error"));
}

TEST_CASE("Logger can be constructed and destroyed repeatedly") {
    CHECK_NOTHROW([]{
        vasyoogle::logging::Logger first;
        vasyoogle::logging::Logger second;
    });
}
