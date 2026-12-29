#pragma once

#include <string>
#include <vector>

/// Web requests. The client only makes them for the modules that need one, such as the Hive statistics, and for scripts.
namespace Http {
    struct Request {
        std::string url;
        std::string method = "GET";
        std::string body;
        std::vector<std::string> headers;
        long timeoutSeconds = 10;
    };

    struct Response {
        long status = 0; ///< 0 when no server answered
        std::string body;
    };

    /// Waits for the answer: use BackgroundTasks to call it. Gives up when the client shuts down.
    [[nodiscard]] Response send(const Request& request);
}
