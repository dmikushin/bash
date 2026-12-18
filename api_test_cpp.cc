// api_test_cpp.cc - the C++ RAII wrapper over the C API (stage 8).
#include "bash_api.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <string>
#include <unistd.h>

namespace {

int failures = 0;

#define CHECK(cond)                                                         \
  do {                                                                      \
    if (!(cond)) {                                                          \
      std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
      failures++;                                                           \
    }                                                                       \
  } while (0)

char *base_env[] = {const_cast<char *>("PATH=/usr/local/bin:/usr/bin:/bin"),
                    const_cast<char *>("LANG=C"),
                    const_cast<char *>("LC_ALL=C"), nullptr};

struct Capture {
  std::string text;
  int status = 0;
  int rc = 0;
  int err = 0;
};

Capture run_capture(const bash_config &cfg, std::string_view script,
                    const bash_io *extra_io = nullptr) {
  Capture c;
  bash_io io;
  int p[2];
  int devnull = ::open("/dev/null", O_RDONLY | O_CLOEXEC);
  if (::pipe(p) < 0) {
    c.rc = -1;
    c.err = errno;
    ::close(devnull);
    return c;
  }
  io.fd[0] = devnull;
  io.fd[1] = p[1];
  io.fd[2] = p[1];
  (void)extra_io;
  BashSession s(cfg);
  if (!s) {
    c.rc = -1;
    c.err = errno;
    ::close(p[0]);
    ::close(p[1]);
    ::close(devnull);
    return c;
  }
  bash_result res;
  res.status = -1;
  c.rc = s.run(script, &io, &res);
  c.err = errno;
  c.status = res.status;
  ::close(devnull);
  ::close(p[1]);
  char buf[4096];
  for (;;) {
    ssize_t n = ::read(p[0], buf, sizeof buf);
    if (n < 0 && errno == EINTR)
      continue;
    if (n <= 0)
      break;
    c.text.append(buf, static_cast<size_t>(n));
  }
  ::close(p[0]);
  return c;
}

void test_basic() {
  char dir[] = "/tmp/bash-api-cpp-XXXXXX";
  CHECK(::mkdtemp(dir) != nullptr);
  char *env[] = {base_env[0], base_env[1], base_env[2],
                 const_cast<char *>("FOO=cpp"), nullptr};
  bash_config cfg;
  bash_config_init(&cfg);
  cfg.envp = env;
  cfg.cwd = dir;
  cfg.has_umask = 1;
  cfg.umask = 027;

  Capture c = run_capture(cfg, "echo \"$FOO $PWD\"; echo $((40+2)); umask");
  CHECK(c.rc == 0);
  CHECK(c.status == 0);
  CHECK(c.text.find("FOO=cpp") == std::string::npos);  // it prints value only
  CHECK(c.text.find("cpp ") != std::string::npos);
  CHECK(c.text.find(dir) != std::string::npos);
  CHECK(c.text.find("\n42\n") != std::string::npos);
  CHECK(c.text.find("0027") != std::string::npos);

  // RAII: cwd, exports, move, implicit close on scope exit
  {
    BashSession s(cfg);
    CHECK(static_cast<bool>(s));
    bash_result res;
    CHECK(s.run("export K=V; cd /; true", nullptr, &res) == 0);
    CHECK(res.status == 0);
    char buf[4096];
    CHECK(s.cwd(buf, sizeof buf) == 0);
    CHECK(std::strcmp(buf, "/") == 0);
    char **exps = s.exports();
    CHECK(exps != nullptr);
    bool have_k = false, have_foo = false;
    for (char **e = exps; e && *e; ++e) {
      if (std::strcmp(*e, "K=V") == 0)
        have_k = true;
      if (std::strcmp(*e, "FOO=cpp") == 0)
        have_foo = true;
    }
    CHECK(have_k);
    CHECK(have_foo);
    BashSession::free_env(exps);
    // second run refused
    errno = 0;
    CHECK(s.run("true") == -1);
    CHECK(errno == EALREADY);

    BashSession moved(std::move(s));
    CHECK(static_cast<bool>(moved));
    CHECK(!static_cast<bool>(s));
    CHECK(moved.signal(SIGUSR1) == 0);
  }
}

void test_virtual_kill_self() {
  bash_config cfg;
  bash_config_init(&cfg);
  cfg.envp = base_env;
  Capture c = run_capture(
      cfg, "trap 'echo got; exit 9' TERM; kill -TERM $$; echo after");
  CHECK(c.rc == 0);
  CHECK(c.status == 9);
  CHECK(c.text.find("got") != std::string::npos);
  if (c.status != 9)
    std::fprintf(stderr, "virtual kill: rc=%d status=%d text=[%s]\n", c.rc,
                 c.status, c.text.c_str());
}

struct ThreadArg {
  int id;
  char dir[128];
  bool ok = false;
  std::string text;
};

void *thread_body(void *p) {
  ThreadArg *a = static_cast<ThreadArg *>(p);
  char env_id[32];
  std::snprintf(env_id, sizeof env_id, "ID=%d", a->id);
  char *env[] = {base_env[0], base_env[1], base_env[2], env_id, nullptr};
  bash_config cfg;
  bash_config_init(&cfg);
  cfg.envp = env;
  cfg.cwd = a->dir;
  Capture c = run_capture(
      cfg,
      "for k in 1 2 3; do echo \"$ID:$(pwd):$((ID*2)):$k:$(echo q | tr q z)\"; done");
  a->text = c.text;
  a->ok = c.rc == 0 && c.status == 0;
  if (a->ok) {
    char want[256];
    std::snprintf(want, sizeof want, "%d:%s:%d:", a->id, a->dir, a->id * 2);
    if (c.text.find(want) == std::string::npos)
      a->ok = false;
  }
  return nullptr;
}

void test_concurrent() {
  constexpr int N = 6;
  pthread_t th[N];
  ThreadArg a[N];
  for (int i = 0; i < N; ++i) {
    a[i].id = 100 + i;
    std::snprintf(a[i].dir, sizeof a[i].dir, "/tmp/bash-api-cpp-c%d-XXXXXX",
                  i);
    CHECK(::mkdtemp(a[i].dir) != nullptr);
  }
  for (int i = 0; i < N; ++i)
    CHECK(::pthread_create(&th[i], nullptr, thread_body, &a[i]) == 0);
  for (int i = 0; i < N; ++i)
    ::pthread_join(th[i], nullptr);
  for (int i = 0; i < N; ++i) {
    if (!a[i].ok) {
      std::fprintf(stderr, "FAIL cpp concurrent %d: [%s]\n", a[i].id,
                   a[i].text.c_str());
      failures++;
    }
  }
}

}  // namespace

int main() {
  test_basic();
  test_virtual_kill_self();
  test_concurrent();
  if (failures) {
    std::fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
  }
  std::printf("bash-api-test-cpp: all checks passed\n");
  return 0;
}
