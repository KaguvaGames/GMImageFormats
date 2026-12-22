// Damaged files: every reference file with random bytes changed, cut short or repeated. Nothing may crash (run it with
// SAN=address,undefined). Usage: fuzz <folder of gmif_tests> [rounds per file]
#include "imageformats.h"

#include <cstdio>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace gmif;

int main(int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    const int rounds = argc > 2 ? std::atoi(argv[2]) : 300;
    std::ifstream mf(dir + "/manifest.txt");
    std::mt19937 rng(12345);
    Limits l;
    l.maxPixels = 4096 * 4096; // damaged headers may ask for a lot: keep the run quick
    setLimits(l);
    long runs = 0, decoded = 0;
    for (std::string line; std::getline(mf, line);)
    {
        std::stringstream ss(line);
        std::string file;
        ss >> file;
        if (file == "crc")
            continue;
        std::ifstream f(dir + "/" + file, std::ios::binary);
        const std::vector<std::uint8_t> orig{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
        for (int r = 0; r < rounds; ++r)
        {
            auto b = orig;
            const int kind = static_cast<int>(rng() % 4);
            const int n = 1 + static_cast<int>(rng() % 8);
            for (int k = 0; k < n && !b.empty(); ++k)
            {
                const std::size_t at = rng() % b.size();
                if (kind == 0)
                    b[at] = static_cast<std::uint8_t>(rng());
                else if (kind == 1)
                    b[at] ^= static_cast<std::uint8_t>(1u << (rng() % 8));
                else if (kind == 2)
                    b.resize(at);
                else
                    b.insert(b.begin() + static_cast<long>(at), b.begin() + static_cast<long>(at), b.begin() + static_cast<long>(std::min(b.size(), at + 16)));
            }
            Image im;
            Fail fail;
            Info i;
            info(Bytes{b.data(), b.size()}, i, fail);
            decoded += decode(Bytes{b.data(), b.size()}, r % 2 ? FirstFrameOnly : 0, im, fail) ? 1 : 0;
            ++runs;
        }
        std::printf("%s done\n", file.c_str());
        std::fflush(stdout);
    }
    std::printf("%ld damaged files, %ld still decoded\nRESULT=PASS\n", runs, decoded);
    return 0;
}
