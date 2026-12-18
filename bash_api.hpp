/* bash_api.hpp - RAII C++ wrapper over the C API (bash_api.h).
   Header-only; works with -fno-exceptions (no operation throws). */
#ifndef BASH_API_HPP
#define BASH_API_HPP

#include "bash_api.h"

#include <cerrno>
#include <string_view>

class BashSession {
 public:
  BashSession() noexcept : s_(nullptr) {}
  explicit BashSession(const bash_config &cfg) noexcept
      : s_(bash_session_new(&cfg)) {}
  ~BashSession() { close(); }

  BashSession(const BashSession &) = delete;
  BashSession &operator=(const BashSession &) = delete;

  BashSession(BashSession &&other) noexcept : s_(other.s_) { other.s_ = nullptr; }
  BashSession &operator=(BashSession &&other) noexcept {
    if (this != &other) {
      close();
      s_ = other.s_;
      other.s_ = nullptr;
    }
    return *this;
  }

  explicit operator bool() const noexcept { return s_ != nullptr; }
  bash_session *get() const noexcept { return s_; }

  int run(std::string_view script, const bash_io *io = nullptr,
          bash_result *out = nullptr) noexcept {
    if (s_ == nullptr) {
      errno = EINVAL;
      return -1;
    }
    return bash_session_run(s_, script.data(), script.size(), io, out);
  }

  int main(int argc, char **argv, char **envp = nullptr,
           const bash_io *io = nullptr, bash_result *out = nullptr) noexcept {
    if (s_ == nullptr) {
      errno = EINVAL;
      return -1;
    }
    return bash_session_main(s_, argc, argv, envp, io, out);
  }

  int signal(int sig) noexcept {
    if (s_ == nullptr) {
      errno = EINVAL;
      return -1;
    }
    return bash_session_signal(s_, sig);
  }

  int cwd(char *buf, size_t len) noexcept {
    if (s_ == nullptr) {
      errno = EINVAL;
      return -1;
    }
    return bash_session_cwd(s_, buf, len);
  }

  char **exports() noexcept {
    if (s_ == nullptr) {
      errno = EINVAL;
      return nullptr;
    }
    return bash_session_exports(s_);
  }

  static void free_env(char **env) noexcept { bash_session_free_env(env); }

  void close() noexcept {
    if (s_ != nullptr) {
      bash_session_close(s_);
      s_ = nullptr;
    }
  }

 private:
  bash_session *s_;
};

#endif /* BASH_API_HPP */
