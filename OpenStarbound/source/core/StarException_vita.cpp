#include "StarException.hpp"
#include "StarCasting.hpp"
#include "StarLogging.hpp"

#include <cstdlib>

// PS Vita variant of StarException_unix.cpp.
//
// vitasdk's newlib does not provide <execinfo.h> / backtrace(), and cpptrace
// is disabled on Vita, so stack traces are not captured here. Everything else
// mirrors the unix implementation.

namespace Star {

StarException::StarException() noexcept
  : StarException(std::string("StarException")) {}

StarException::~StarException() noexcept {}

StarException::StarException(std::string message, bool genStackTrace) noexcept
  : StarException("StarException", std::move(message), genStackTrace) {}

StarException::StarException(std::exception const& cause) noexcept
  : StarException("StarException", std::string(), cause) {}

StarException::StarException(std::string message, std::exception const& cause) noexcept
  : StarException("StarException", std::move(message), cause) {}

const char* StarException::what() const throw() {
  if (m_whatBuffer.empty()) {
    std::ostringstream os;
    m_printException(os, false);
    m_whatBuffer = os.str();
  }
  return m_whatBuffer.c_str();
}

StarException::StarException(char const* type, std::string message, bool genStackTrace) noexcept {
  _unused(genStackTrace);

  auto printException = [](std::ostream& os, bool fullStacktrace, char const* type, std::string message) {
    _unused(fullStacktrace);

    os << "(" << type << ")";
    if (!message.empty())
      os << " " << message;
  };

  m_printException = bind(printException, _1, _2, type, std::move(message));
}

StarException::StarException(char const* type, std::string message, std::exception const& cause) noexcept
  : StarException(type, std::move(message)) {
  auto printException = [](std::ostream& os, bool fullStacktrace, function<void(std::ostream&, bool)> self, function<void(std::ostream&, bool)> cause) {
    self(os, fullStacktrace);
    os << std::endl << "Caused by: ";
    cause(os, fullStacktrace);
  };

  std::function<void(std::ostream&, bool)> printCause;
  if (auto starException = as<StarException>(&cause)) {
    printCause = bind(starException->m_printException, _1, _2);
  } else {
    printCause = bind([](std::ostream& os, std::string causeWhat) {
      os << "std::exception: " << causeWhat;
    }, _1, std::string(cause.what()));
  }

  m_printException = bind(printException, _1, _2, m_printException, std::move(printCause));
}

std::string printException(std::exception const& e, bool fullStacktrace) {
  std::ostringstream os;
  printException(os, e, fullStacktrace);
  return os.str();
}

void printException(std::ostream& os, std::exception const& e, bool fullStacktrace) {
  if (auto starException = as<StarException>(&e))
    starException->m_printException(os, fullStacktrace);
  else
    os << "std::exception: " << e.what();
}

OutputProxy outputException(std::exception const& e, bool fullStacktrace) {
  if (auto starException = as<StarException>(&e))
    return OutputProxy(bind(starException->m_printException, _1, fullStacktrace));
  else
    return OutputProxy(bind([](std::ostream& os, std::string what) { os << "std::exception: " << what; }, _1, std::string(e.what())));
}

void printStack(char const* message) {
  // No stack trace support on PS Vita.
  _unused(message);
}

void fatalError(char const* message, bool showStackTrace) {
  _unused(showStackTrace);
  Logger::error("Fatal Error: {}", message);
  std::abort();
}

void fatalException(std::exception const& e, bool showStackTrace) {
  _unused(showStackTrace);
  Logger::error("Fatal Exception caught: {}", outputException(e, showStackTrace));
  std::abort();
}

}
