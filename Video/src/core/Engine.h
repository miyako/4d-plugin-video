// All 50 commands on plain values, the token registry and the per-process error store. Knows nothing about 4D or an OS.
#pragma once
#include <unordered_map>

#include "Session.h"

namespace vid {

struct Arg {
    double number = 0;
    bool flag = false;
    std::string text;
    std::optional<Object> object;  // empty when omitted
};
struct Result {
    Value value;                  // status, number, text, object or collection
    Image image;                  // a picture result is either an image to encode as PNG ...
    std::vector<uint8_t> picture;  // ... or bytes that are already encoded
};

class Engine {
public:
    explicit Engine(Env env, int32_t firstToken = 1) : env_(std::move(env)), next_(firstToken) {}
    ~Engine() { shutdown(); }

    Result call(int32_t process, int32_t selector, const std::vector<Arg>& args);
    std::shared_ptr<Session> open(int32_t process, bool offscreen, const Settings& settings);  // null: no token left
    std::shared_ptr<Session> find(int32_t token);
    bool close(int32_t token);
    void processClosed(int32_t process);
    bool key(Session& session, Key key, bool shift);
    void shutdown();
    static Settings settingsFromProperties(const Object& properties);  // wrong or missing fields keep their defaults
    const Env& env() const { return env_; }

private:
    int32_t setSource(Session&, const std::vector<Arg>&, ErrorInfo&);
    int32_t helper(const std::vector<Arg>&, int32_t selector, Result&, ErrorInfo&);
    Env env_;
    std::mutex m_;
    int32_t next_;
    bool stop_ = false;
    std::unordered_map<int32_t, std::shared_ptr<Session>> sessions_;
    std::unordered_map<int32_t, ErrorInfo> processErrors_;
};

}  // namespace vid
