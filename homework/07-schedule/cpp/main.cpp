#include <cctype>
#include <condition_variable>
#include <future>
#include <iostream>
#include <iterator>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>
#include <algorithm>
#include <list>
#include <stdexcept>

struct Cursor {
  std::string_view s;
  size_t p;

  void ws() {
    while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) {
      ++p;
    }
  }

  bool eat(char c) {
    ws();
    if (p < s.size() && s[p] == c) {
      ++p;
      return true;
    }
    return false;
  }

  long long num() {
    ws();
    long long sign = 1;
    if (p < s.size() && s[p] == '-') {
      sign = -1;
      ++p;
    }
    long long v = 0;
    while (p < s.size() && std::isdigit(static_cast<unsigned char>(s[p]))) {
      v = v * 10 + (s[p++] - '0');
    }
    return v * sign;
  }

  std::string_view str() {
    ws();
    ++p;
    size_t b = p;
    while (s[p] != '"') {
      ++p;
    }
    return s.substr(b, p++ - b);
  }

  template <class F>
  void arr(F f) {
    eat('[');
    if (eat(']')) {
      return;
    }
    do {
      f();
    } while (eat(','));
    eat(']');
  }
};

static Cursor at(std::string_view s, std::string_view key) {
  const std::string k = "\"" + std::string(key) + "\"";
  for (size_t pos = s.find(k); pos != std::string::npos;
       pos = s.find(k, pos + 1)) {
    Cursor c{s, pos + k.size()};
    if (c.eat(':')) {
      return c;
    }
  }
  return Cursor{s, s.size()};
}

struct Op {
  char code;
  int a, b, c;
};

struct Request {
  char mode;
  int thread;
  long long deadline;
  std::size_t order;
};

struct MutexState {
  int owner = -1;
  int depth = 0;
  std::vector<int> readers;
  std::list<Request> queue;
};

struct Access {
  int thread = -1;
  std::vector<int> locks;
};

struct Variable {
  int value = 0;
  Access writer;
  std::vector<Access> reads;
};

struct Expired {
  int mutex;
  std::list<Request>::iterator position;
};

static std::vector<std::string> solve(int nthreads, int nmutexes, int nvars,
                                      const std::vector<Op>& ops) {
  std::vector<MutexState> mutexes(nmutexes);
  std::vector<Variable> vars(nvars);
  std::vector<int> waiting(nthreads, -1);
  std::vector<std::string> log;
  long long now = 0;

  auto event = [&](const char* name, int t, int id) {
    log.push_back(std::string(name) + ":" + std::to_string(t) + ":" +
                  std::to_string(id));
  };

  auto acquire = [&](int m, const Request& request) {
    auto& state = mutexes[m];
    if (request.mode == 'S') {
      state.readers.push_back(request.thread);
    } else {
      state.owner = request.thread;
      ++state.depth;
    }
    waiting[request.thread] = -1;
    event("acq", request.thread, m);
  };

  auto wake = [&](int m, bool sharedOnly) {
    auto& state = mutexes[m];
    if (!sharedOnly && !state.readers.empty()) {
      return;
    }
    while (!state.queue.empty() && state.owner == -1) {
      Request request = state.queue.front();
      if (request.mode != 'S' && (sharedOnly || !state.readers.empty())) {
        break;
      }
      state.queue.pop_front();
      acquire(m, request);
    }
  };

  auto cycleMin = [&](int t, int m) {
    std::vector<std::vector<int>> graph(nthreads);
    std::vector<std::vector<int>> reverseGraph(nthreads);
    for (int thread = 0; thread < nthreads; ++thread) {
      int wanted = (thread == t ? m : waiting[thread]);
      if (wanted == -1) { continue; }
      const auto& state = mutexes[wanted];
      if (state.owner != -1 && state.owner != thread) {
        graph[thread].push_back(state.owner);
        reverseGraph[state.owner].push_back(thread);
      }
      for (int reader : state.readers) {
        if (reader != thread) {
          graph[thread].push_back(reader);
          reverseGraph[reader].push_back(thread);
        }
      }
    }

    auto reachable = [&](const std::vector<std::vector<int>>& edges) {
      std::vector<bool> seen(nthreads, false);
      std::vector<int> queue{t};
      seen[t] = true;
      for (std::size_t i = 0; i < queue.size(); ++i) {
        for (int next : edges[queue[i]]) {
          if (!seen[next]) {
            seen[next] = true;
            queue.push_back(next);
          }
        }
      }
      return seen;
    };

    // Участник цикла достижим из t и может вернуться в t.
    const auto fromThread = reachable(graph);
    const auto toThread = reachable(reverseGraph);
    for (int thread = 0; thread < nthreads; ++thread) {
      if (thread != t && fromThread[thread] && toThread[thread]) {
        return std::min(t, thread);
      }
    }
    return -1;
  };

  auto tick = [&](int k) {
    now += k;
    std::vector<Expired> expired;
    for (int m = 0; m < nmutexes; ++m) {
      auto& queue = mutexes[m].queue;
      for (auto it = queue.begin(); it != queue.end(); ++it) {
        if (it->mode == 'Y' && it->deadline <= now) {
          expired.push_back({m, it});
        }
      }
    }
    std::sort(expired.begin(), expired.end(), [](const Expired& a, const Expired& b) {
      if (a.position->deadline != b.position->deadline) {
        return a.position->deadline < b.position->deadline;
      }
      return a.position->order < b.position->order;
    });
    for (const auto& item : expired) {
      auto& queue = mutexes[item.mutex].queue;
      int t = item.position->thread;
      bool wasFirst = item.position == queue.begin();
      queue.erase(item.position);
      waiting[t] = -1;
      event("tmo", t, item.mutex);
      if (wasFirst && item.mutex % 4 == 3) {
        wake(item.mutex, true);
      }
    }
  };

  auto memory = [&](const Op& op) {
    int t = op.a;
    auto& var = vars[op.b];
    Access current{t, std::vector<int>(nmutexes)};
    for (int m = 0; m < nmutexes; ++m) {
      const auto& state = mutexes[m];
      if (state.owner == t) {
        current.locks[m] = 2;
      } else if (std::find(state.readers.begin(), state.readers.end(), t) !=
                 state.readers.end()) {
        current.locks[m] = 1;
      }
    }

    auto conflicts = [&](const Access& previous) {
      if (previous.thread == -1 || previous.thread == t) { return false; }
      for (int m = 0; m < nmutexes; ++m) {
        int a = current.locks[m];
        int b = previous.locks[m];
        if (a > 0 && b > 0 && (a == 2 || b == 2)) { return false; }
      }
      return true;
    };

    bool race = conflicts(var.writer);
    if (op.code == 'W') {
      for (const auto& reader : var.reads) {
        race = race || conflicts(reader);
      }
    }
    if (race) {
      event("race", t, op.b);
    }
    if (op.code == 'R') {
      log.push_back("val:" + std::to_string(t) + ":" + std::to_string(op.b) +
                    ":" + std::to_string(var.value));
      var.reads.push_back(current);
    } else {
      var.value = op.c;
      var.writer = current;
      var.reads.clear();
    }
  };

  std::promise<void> error;
  auto run = [&](const Op& op, std::size_t order) {
    char code = op.code;
    int t = op.a;
    if (code == 'E') {
      try {
        throw std::runtime_error(std::to_string(op.b));
      } catch (...) {
        error.set_exception(std::current_exception());
      }
      return;
    }
    if (code == 'R' || code == 'W') {
      memory(op);
      return;
    }

    int m = op.b;
    auto& state = mutexes[m];
    auto reader = std::find(state.readers.begin(), state.readers.end(), t);
    if (code == 'U') {
      if (state.owner == t) {
        if (--state.depth == 0) {
          state.owner = -1;
        }
      } else if (reader != state.readers.end()) {
        state.readers.erase(reader);
      } else { return; }
      event("rel", t, m);
      wake(m, false);
      return;
    }

    Request request{code, t, now + (code == 'Y' ? op.c : 0), order};
    bool recursive = code == 'L' && m % 4 == 1 && state.owner == t;
    bool onlyOwner = state.owner == t ||
        (reader != state.readers.end() &&
         std::all_of(state.readers.begin(), state.readers.end(),
                     [t](int owner) { return owner == t; }));

    if (!recursive && onlyOwner && !(code == 'Y' && op.c == 0)) {
      log.push_back("deadlock:" + std::to_string(t));
      return;
    }
    bool available = state.owner == -1 && (code == 'S' || state.readers.empty());
    if (recursive || (available && state.queue.empty())) {
      acquire(m, request);
      return;
    }
    if (code == 'Y' && op.c == 0) {
      event("tmo", t, m);
      return;
    }

    int cycle = cycleMin(t, m);
    if (cycle != -1) {
      log.push_back("deadlock:" + std::to_string(cycle));
      return;
    }
    state.queue.push_back(request);
    waiting[t] = m;
    event("wait", t, m);
  };

  std::mutex coordinator;
  std::condition_variable changed;
  std::vector<std::condition_variable> ready(nthreads);
  int turn = -1;
  std::size_t index = 0;
  bool stop = false;
  std::vector<std::thread> workers;
  for (int t = 0; t < nthreads; ++t) {
    workers.emplace_back([&, t] {
      std::unique_lock<std::mutex> lock(coordinator);
      while (true) {
        ready[t].wait(lock, [&] { return stop || turn == t; });
        if (stop) { return; }
        run(ops[index], index);
        turn = -1;
        changed.notify_one();
      }
    });
  }

  {
    std::unique_lock<std::mutex> lock(coordinator);
    for (index = 0; index < ops.size(); ++index) {
      const Op& op = ops[index];
      if (op.code == 'K') {
        tick(op.a);
        continue;
      }
      if (waiting[op.a] != -1) { continue; }

      std::future<void> result;
      if (op.code == 'E') {
        error = std::promise<void>();
        result = error.get_future();
      }
      turn = op.a;
      ready[op.a].notify_one();
      changed.wait(lock, [&] { return turn == -1; });

      if (result.valid()) {
        try {
          result.get();
        } catch (const std::runtime_error& e) {
          log.push_back("exc:" + std::to_string(op.a) + ":" + e.what());
        }
      }
    }
    stop = true;
  }

  for (auto& workerReady : ready) {
    workerReady.notify_one();
  }
  for (auto& worker : workers) {
    worker.join();
  }
  for (int m = 0; m < nmutexes; ++m) {
    if (mutexes[m].owner != -1 || !mutexes[m].readers.empty()) {
      log.push_back("leak:" + std::to_string(m));
    }
  }
  return log;
}

int main() {
  std::ios::sync_with_stdio(false);
  std::string line(std::istreambuf_iterator<char>(std::cin), {});
  int nthreads = (int)at(line, "threads").num();
  int nmutexes = (int)at(line, "mutexes").num();
  int nvars = (int)at(line, "vars").num();

  std::vector<Op> ops;
  Cursor c = at(line, "ops");
  c.arr([&] {
    Op o{};
    int i = 0;
    c.arr([&] {
      if (i == 0) {
        o.code = c.str()[0];
      } else {
        (i == 1 ? o.a : i == 2 ? o.b : o.c) = (int)c.num();
      }
      ++i;
    });
    ops.push_back(o);
  });

  auto res = solve(nthreads, nmutexes, nvars, ops);
  std::string out = "[";
  for (size_t i = 0; i < res.size(); ++i) {
    out += (i ? ",\"" : "\"") + res[i] + "\"";
  }
  std::cout << out << "]";
  return 0;
}
