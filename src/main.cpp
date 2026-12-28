#include "trawl.hpp"
#include <span>
auto main(int argc, char const *argv[]) -> int {
    trawl::trawl trw;
    return trw.start(argc, argv);
}
