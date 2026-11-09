#include "probe.h"
#include <iostream>
int main(int argc, char **argv) {
  const auto result =
      argc > 1 && std::string(argv[1]) == "bench" ? lab::benchmark(120) : lab::capabilities();
  std::cout << result << '\n';
  return result.find("\"error\"") == std::string::npos ? 0 : 1;
}
